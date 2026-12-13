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
    const bool empty = m_queue.isEmpty();
    if (m_queue.size() == m_capacity) m_queue.dequeue();
    m_queue.enqueue(std::move(message));
    m_readable.wakeAll();
    if (empty && m_notify) m_notify();
    return true;
}

sol::object Channel::read(const sol::this_state ts, const std::optional<int> timeout, const bool peek) {
    if (timeout.value_or(0) < -1) throw sol::error("invalid channel timeout");
    const QDeadlineTimer deadline(timeout.value_or(0));
    QVariant message{};
    {
        const QMutexLocker locker(&m_mutex);
        while (!m_closed && m_queue.isEmpty() && (peek || !m_notify)) {
            if (!wait(m_readable, deadline)) break;
        }
        if (!peek && m_notify) throw sol::error("cannot read while channel has a listener");
        if (!m_queue.isEmpty()) message = readLocked(peek);
    }
    return Closure::restore(ts, message);
}

QVariant Channel::read() {
    const QMutexLocker locker(&m_mutex);
    if (!m_queue.isEmpty()) return readLocked();
    // invalid means empty; a typed null ends the listener
    return m_closed ? QVariant::fromValue(nullptr) : QVariant{};
}

void Channel::listen(std::function<void()> notify) {
    const QMutexLocker locker(&m_mutex);
    if (notify && m_notify) throw sol::error("channel already has a listener");
    m_notify = std::move(notify);
    m_readable.wakeAll();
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
    if (m_closed) return;
    m_closed = true;
    m_readable.wakeAll();
    m_writable.wakeAll();
    if (m_notify) m_notify();
}

// private
QVariant Channel::readLocked(const bool peek) {
    if (peek) return m_queue.head();
    m_writable.wakeOne();
    return m_queue.dequeue();
}

bool Channel::wait(QWaitCondition &condition, const QDeadlineTimer &deadline) const {
    if (deadline.hasExpired()) return false;
    // requestInterruption does not wake a wait condition
    condition.wait(&m_mutex, qMin(deadline, QDeadlineTimer(50)));
    if (QThread::currentThread()->isInterruptionRequested()) throw sol::error("terminated");
    return true;
}
