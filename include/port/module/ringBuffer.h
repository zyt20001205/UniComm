#ifndef UNICOMM_RINGBUFFER_H
#define UNICOMM_RINGBUFFER_H

#include <QMutexLocker>
#include <QWaitCondition>
#include <variant>

class RingBuffer final {
public:
    explicit RingBuffer(qsizetype capacity, bool overwrite);

    [[nodiscard]] qsizetype write(const QByteArray &data);

    [[nodiscard]] QByteArray read(qsizetype length, int timeout);

    [[nodiscard]] QByteArray peek(qsizetype length, int timeout);

    [[nodiscard]] QByteArray readUntil(const QByteArray &text, int timeout);

    [[nodiscard]] QByteArray peekUntil(const QByteArray &text, int timeout);

    [[nodiscard]] qsizetype used() const {
        QMutexLocker locker(&m_mutex);
        return m_used;
    }

    [[nodiscard]] quint64 readCount() const {
        QMutexLocker locker(&m_mutex);
        return m_readCount;
    }

    [[nodiscard]] quint64 writeCount() const {
        QMutexLocker locker(&m_mutex);
        return m_writeCount;
    }

    [[nodiscard]] bool isClosed() const {
        QMutexLocker locker(&m_mutex);
        return m_closed;
    }

    [[nodiscard]] qsizetype distance(const QByteArray &text) const;

    void clear();

    void close();

private:
    QByteArray read(qsizetype, bool) = delete;

    QByteArray readUntil(const QByteArray &, bool) = delete;

    [[nodiscard]] QByteArray _read(const std::variant<qsizetype, QByteArrayView> &target, int timeout, bool peek);

    [[nodiscard]] qsizetype _distance(QByteArrayView text) const;

    const qsizetype m_capacity{};
    const bool m_overwrite{};

    QByteArray m_buffer{};
    qsizetype m_readPos{};
    qsizetype m_writePos{};
    qsizetype m_used{};

    quint64 m_readCount{};
    quint64 m_writeCount{};

    mutable QMutex m_mutex{};
    QWaitCondition m_readyRead{};
    bool m_closed{};
};

#endif //UNICOMM_RINGBUFFER_H
