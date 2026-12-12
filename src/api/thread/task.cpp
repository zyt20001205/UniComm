#include "api/thread/task.h"

#include <QThread>
#include <sol/sol.hpp>

#include "globals.h"
#include "api/thread/closure.h"
#include "core/globalManager.h"
#include "runtime/threadpoolModule.h"

Task::Task(QString threadId, QFuture<QCborValue> future)
    : m_threadId(std::move(threadId)),
      m_future(std::move(future)) {
}

std::string Task::id() const {
    return m_threadId.toStdString();
}

void Task::stop() const {
    auto *threadpool = g_globalManager->threadpoolModuleGet();
    QMetaObject::invokeMethod(threadpool, &ThreadpoolModule::threadStatusSet, Qt::QueuedConnection, m_threadId, ThreadStatus::Terminating);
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
