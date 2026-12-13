#include "api/thread/task.h"

#include <QThread>
#include <sol/sol.hpp>

#include "api/thread/closure.h"

Task::Task(QFuture<QVariant> future)
    : m_future(std::move(future)) {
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

QFuture<QVariant> Task::future() const {
    return m_future;
}
