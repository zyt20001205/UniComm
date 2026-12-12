#include "api/thread/task.h"

#include <QThread>
#include <sol/sol.hpp>

#include "globals.h"
#include "api/thread/closure.h"
#include "core/globalManager.h"
#include "runtime/luaInterpreter.h"
#include "runtime/threadpoolModule.h"

Task::Task(QString threadId, QPointer<LuaInterpreter> interpreter, QFuture<QCborValue> future)
    : m_threadId(std::move(threadId)),
      m_interpreter(std::move(interpreter)),
      m_future(std::move(future)) {
}

std::string Task::id() const {
    return m_threadId.toStdString();
}

void Task::stop() const {
    auto *threadpool = g_globalManager->threadpoolModuleGet();
    QMetaObject::invokeMethod(threadpool, [threadpool, id = m_threadId, interpreter = m_interpreter] {
        // the thread address may have been reused by the time this request runs
        if (!interpreter || threadpool->interpreterGet(id) != interpreter.data()) return;
        threadpool->threadStatusSet(id, ThreadStatus::Terminating);
    }, Qt::QueuedConnection);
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
    return Closure::restore(ts, m_future.result());
}

QFuture<QCborValue> Task::future() const {
    return m_future;
}
