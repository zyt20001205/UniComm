#include "api/concurrent/task.h"

#include <QThread>
#include <sol/sol.hpp>

#include "globals.h"
#include "api/concurrent/closure.h"
#include "core/globalManager.h"
#include "runtime/luaInterpreter.h"
#include "runtime/threadpoolModule.h"

// public
void Task::bind(LuaInterpreter *interpreter) {
    auto &lua = interpreter->luaGet();
    lua.new_usertype<Task>(
        "Task",
        sol::no_constructor,
        "done", &Task::done,
        "result", &Task::result
    );
    const auto mode = interpreter->sessionGet().value("mode").value<RunMode::Value>();
    auto task = lua.create_table();
    task.set_function("run", [mode](const sol::object &fn, const sol::variadic_args &args) {
        return run(fn, args, mode);
    });
    task.set_function("async", [mode](const sol::protected_function &fn) {
        return sol::as_function([fn, mode](const sol::variadic_args &args) {
            return run(fn, args, mode);
        });
    });
    lua["Task"] = task;
}

Task::Task(QFuture<QVariant> future)
    : m_future(std::move(future)) {
}

Task Task::run(const sol::object &fn, const sol::variadic_args &args, const RunMode::Value mode) {
    Closure closure(fn, args, "Task.run");
    ThreadHandle handle{};
    auto *threadpool = g_globalManager->threadpoolModuleGet();
    QMetaObject::invokeMethod(threadpool, [threadpool, mode, &closure] {
        return threadpool->threadStart(mode, std::move(closure));
    }, Qt::BlockingQueuedConnection, &handle);
    if (handle.id.isEmpty()) throw sol::error("could not start thread");
    return Task(std::move(handle.future));
}

bool Task::done() const {
    return m_future.isFinished();
}

sol::object Task::result(const sol::this_state ts) const {
    // keep the waiting interpreter interruptible without dispatching Lua callbacks
    while (!done()) {
        if (QThread::currentThread()->isInterruptionRequested()) throw sol::error("terminated");
        QThread::msleep(10);
    }
    const auto results = m_future.results();
    if (results.isEmpty()) throw sol::error("terminated");
    return Closure::restore(ts, results.first());
}

QFuture<QVariant> Task::future() const {
    return m_future;
}
