#include "api/thread/channel.h"

#include <QDeadlineTimer>
#include <QThread>
#include <sol/sol.hpp>

#include "api/thread/closure.h"

// public
Channel::Channel(const std::optional<int> capacity, const std::optional<bool> overwrite)
    : m_capacity(capacity.value_or(64)),
      m_overwrite(overwrite.value_or(false)) {
    if (m_capacity < 1) throw sol::error("channel capacity must be positive");
}

bool Channel::write(const sol::object &data, const std::optional<int> timeout) {
    if (!data.valid()) throw sol::error("channel cannot write nil");
    if (timeout.value_or(0) < -1) throw sol::error("invalid channel timeout");
    auto message = Closure::snapshot(data, "channel message");
    const QDeadlineTimer deadline(timeout.value_or(0));
    const QMutexLocker locker(&m_mutex);
    while (!m_closed && !m_overwrite && m_queue.size() == m_capacity) {
        if (!wait(m_writable, deadline)) return false;
    }
    if (m_closed) return false;
    if (m_queue.size() == m_capacity) m_queue.dequeue();
    m_queue.enqueue(std::move(message));
    m_readable.wakeAll();
    return true;
}

sol::object Channel::read(const sol::this_state ts, const std::optional<int> timeout, const bool peek) {
    if (timeout.value_or(0) < -1) throw sol::error("invalid channel timeout");
    const QDeadlineTimer deadline(timeout.value_or(0));
    QCborValue message = QCborValue::Null;
    {
        const QMutexLocker locker(&m_mutex);
        while (!m_closed && m_queue.isEmpty()) {
            if (!wait(m_readable, deadline)) break;
        }
        if (!m_queue.isEmpty()) {
            message = peek ? m_queue.head() : m_queue.dequeue();
            if (!peek) m_writable.wakeOne();
        }
    }
    return Closure::restore(ts, message);
}

qsizetype Channel::used() const {
    const QMutexLocker locker(&m_mutex);
    return m_queue.size();
}

void Channel::clear() {
    const QMutexLocker locker(&m_mutex);
    m_queue.clear();
    m_writable.wakeAll();
}

void Channel::close() {
    const QMutexLocker locker(&m_mutex);
    m_closed = true;
    m_readable.wakeAll();
    m_writable.wakeAll();
}

// private
bool Channel::wait(QWaitCondition &condition, const QDeadlineTimer &deadline) const {
    if (deadline.hasExpired()) return false;
    // requestInterruption does not wake a wait condition
    condition.wait(&m_mutex, qMin(deadline, QDeadlineTimer(50)));
    if (QThread::currentThread()->isInterruptionRequested()) throw sol::error("terminated");
    return true;
}
