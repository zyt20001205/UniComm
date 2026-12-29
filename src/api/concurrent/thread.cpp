#include "api/concurrent/thread.h"

#include <QThread>
#include <sol/error.hpp>
#include <sol/variadic_args.hpp>

#include "globals.h"
#include "api/concurrent/closure.h"
#include "core/globalManager.h"
#include "runtime/luaInterpreter.h"
#include "runtime/threadpoolModule.h"

// public
void Thread::bind(LuaInterpreter *interpreter) {
    auto &lua = interpreter->luaGet();
    lua.new_usertype<Thread>(
        "Thread",
        sol::no_constructor,
        "__close", [](const Thread &worker, const sol::object &) { worker.stop(); },
        "id", &Thread::id,
        "invoke", &Thread::invoke,
        "async", [](const Thread &worker, const sol::protected_function &fn) {
            return sol::as_function([worker, fn](const sol::variadic_args &args) {
                return worker.invoke(fn, args);
            });
        },
        "stop", &Thread::stop
    );
    auto thread = lua.create_table();
    thread.set_function("exec", &LuaInterpreter::exec, interpreter);
    thread.set_function("quit", &LuaInterpreter::quit, interpreter);
    thread.set_function("sleep", &Thread::sleep);
    thread.set_function("start", [interpreter](const sol::variadic_args &args) {
        if (args.size() != 0) throw sol::error("Thread.start() takes no arguments; use Task.run(fn, ...) for a single task");
        return start(interpreter->sessionGet().value("mode").value<RunMode::Value>());
    });
    lua["Thread"] = thread;
}

void Thread::sleep(const int ms) {
    int elapsed = 0;
    while (elapsed < ms) {
        constexpr int INTERVAL = 100;
        if (QThread::currentThread()->isInterruptionRequested()) return;
        const int sleepTime = qMin(INTERVAL, ms - elapsed);
        QThread::msleep(sleepTime);
        elapsed += sleepTime;
    }
}

Thread Thread::start(const RunMode::Value mode) {
    QString threadId{};
    auto *threadpool = g_globalManager->threadpoolModuleGet();
    auto *owner = QThread::currentThread();
    QMetaObject::invokeMethod(threadpool, [threadpool, owner, mode] {
        const auto id = threadpool->threadStart(mode).id;
        if (const auto *interpreter = threadpool->interpreterGet(id)) {
            QObject::connect(owner, &QThread::finished, interpreter->thread(), [threadpool, id] {
                threadpool->threadStatusSet(id, ThreadStatus::Terminating);
            });
        }
        return id;
    }, Qt::BlockingQueuedConnection, &threadId);
    if (threadId.isEmpty()) throw sol::error("could not start thread");
    return Thread(std::move(threadId));
}

std::string Thread::id() const {
    return m_threadId.toStdString();
}

Task Thread::invoke(const sol::object &fn, const sol::variadic_args &args) const {
    Job job{.entry = Closure(fn, args, "Thread:invoke")};
    job.promise.start();
    Task task(job.promise.future());
    auto *threadpool = g_globalManager->threadpoolModuleGet();
    QMetaObject::invokeMethod(threadpool, [threadpool, id = m_threadId, job = std::move(job)]() mutable {
        if (auto *interpreter = threadpool->interpreterGet(id)) interpreter->invoke(std::move(job));
    }, Qt::QueuedConnection);
    return task;
}

void Thread::stop() const {
    auto *threadpool = g_globalManager->threadpoolModuleGet();
    QMetaObject::invokeMethod(threadpool, &ThreadpoolModule::threadStatusSet, Qt::QueuedConnection, m_threadId, ThreadStatus::Terminating);
}

// private
Thread::Thread(QString threadId)
    : m_threadId(std::move(threadId)) {
}
