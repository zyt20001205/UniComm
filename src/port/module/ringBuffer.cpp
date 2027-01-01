#include "port/module/ringBuffer.h"

#include <QDeadlineTimer>
#include <QThread>
#include <QVarLengthArray>

// public
RingBuffer::RingBuffer(const qsizetype capacity, const bool overwrite)
    : m_capacity(capacity > 0 ? capacity : 0),
      m_overwrite(overwrite),
      m_buffer(m_capacity, 0) {
}

qsizetype RingBuffer::write(const QByteArray &data) {
    const auto length = qMin(data.size(), m_capacity);
    if (length == 0) return 0;
    {
        QMutexLocker locker(&m_mutex);
        if (m_closed || (!m_overwrite && data.size() > m_capacity - m_used)) return 0;
        const auto *source = data.constData() + (data.size() - length);
        const qsizetype firstChunk = qMin(length, m_capacity - m_writePos);
        const qsizetype secondChunk = length - firstChunk;
        m_buffer.replace(m_writePos, firstChunk, source, firstChunk);
        if (secondChunk > 0) m_buffer.replace(static_cast<qsizetype>(0), secondChunk, source + firstChunk, secondChunk);

        m_writePos = (m_writePos + length) % m_capacity;
        m_used = qMin(m_used + length, m_capacity);
        if (m_used == m_capacity) m_readPos = m_writePos;
        ++m_writeCount;
    }
    m_readyRead.wakeAll();
    return data.size();
}

QByteArray RingBuffer::read(const qsizetype length, const int timeout) {
    return _read(length, timeout, false);
}

QByteArray RingBuffer::peek(const qsizetype length, const int timeout) {
    return _read(length, timeout, true);
}

QByteArray RingBuffer::readUntil(const QByteArray &text, const int timeout) {
    return _read(QByteArrayView{text}, timeout, false);
}

QByteArray RingBuffer::peekUntil(const QByteArray &text, const int timeout) {
    return _read(QByteArrayView{text}, timeout, true);
}

qsizetype RingBuffer::used() {
    QMutexLocker locker(&m_mutex);
    return m_used;
}

quint64 RingBuffer::readCount() {
    QMutexLocker locker(&m_mutex);
    return m_readCount;
}

quint64 RingBuffer::writeCount() {
    QMutexLocker locker(&m_mutex);
    return m_writeCount;
}

qsizetype RingBuffer::distance(const QByteArray &text) {
    QMutexLocker locker(&m_mutex);
    return _distance(text);
}

void RingBuffer::clear() {
    QMutexLocker locker(&m_mutex);
    m_readPos = 0;
    m_writePos = 0;
    m_used = 0;
}

void RingBuffer::close() {
    QMutexLocker locker(&m_mutex);
    m_closed = true;
    m_readyRead.wakeAll();
}

// private
QByteArray RingBuffer::_read(const std::variant<qsizetype, QByteArrayView> &target, const int timeout, const bool peek) {
    if (timeout < -1 || m_capacity == 0) return {};
    const bool until = std::holds_alternative<QByteArrayView>(target);
    const auto text = until ? std::get<QByteArrayView>(target) : QByteArrayView{};
    const auto requested = until ? 0 : std::get<qsizetype>(target);
    if (until && (text.isEmpty() || text.size() > m_capacity)) return {};
    if (requested < 0 || requested > m_capacity) return {};

    const QDeadlineTimer deadline(timeout);
    QMutexLocker locker(&m_mutex);
    qsizetype length;
    const auto *thread = QThread::currentThread();
    if (thread->isInterruptionRequested()) return {};
    while (true) {
        if (until) length = _distance(text);
        else length = requested == 0 ? m_used : requested;
        if (length > 0 && length <= m_used) break;

        // Overwriting a full buffer changes its contents without changing m_used.
        const auto writes = m_writeCount;
        while (writes == m_writeCount) {
            if (m_closed || deadline.hasExpired()) return {};
            m_readyRead.wait(&m_mutex, qMin(deadline, QDeadlineTimer(50)));
            if (thread->isInterruptionRequested()) return {};
        }
    }

    QByteArray data;
    data.reserve(length);
    const qsizetype firstChunk = qMin(length, m_capacity - m_readPos);
    const qsizetype secondChunk = length - firstChunk;
    if (firstChunk > 0) data.append(m_buffer.constData() + m_readPos, firstChunk);
    if (secondChunk > 0) data.append(m_buffer.constData(), secondChunk);

    if (!peek) {
        m_readPos = (m_readPos + length) % m_capacity;
        m_used -= length;
        ++m_readCount;
    }
    return data;
}

qsizetype RingBuffer::_distance(const QByteArrayView text) const {
    const qsizetype textSize = text.size();
    if (textSize == 0 || textSize > m_used || m_capacity == 0) return -1;

    const char *pattern = text.constData();
    QVarLengthArray<qsizetype, 64> prefix(textSize, 0);
    for (qsizetype i = 1, matched = 0; i < textSize; ++i) {
        while (matched > 0 && pattern[i] != pattern[matched]) matched = prefix[matched - 1];
        if (pattern[i] == pattern[matched]) ++matched;
        prefix[i] = matched;
    }

    qsizetype matched = 0;
    qsizetype bufferIndex = m_readPos;
    for (qsizetype offset = 0; offset < m_used; ++offset) {
        const char value = m_buffer[bufferIndex];
        while (matched > 0 && value != pattern[matched]) matched = prefix[matched - 1];
        if (value == pattern[matched]) ++matched;
        if (matched == textSize) return offset + 1;

        ++bufferIndex;
        if (bufferIndex == m_capacity) bufferIndex = 0;
    }
    return -1;
}
