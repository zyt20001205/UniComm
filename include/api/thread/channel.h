#ifndef UNICOMM_THREAD_CHANNEL_H
#define UNICOMM_THREAD_CHANNEL_H

#include <QCborValue>
#include <QMutex>
#include <QQueue>
#include <QWaitCondition>
#include <functional>
#include <optional>
#include <sol/forward.hpp>

class Channel final {
public:
    Channel(std::optional<int> capacity, std::optional<bool> overwrite);

    [[nodiscard]] bool write(const sol::object &data, std::optional<int> timeout);

    [[nodiscard]] sol::object read(sol::this_state ts, std::optional<int> timeout, bool peek = false);

    [[nodiscard]] QCborValue read();

    void listen(std::function<void()> notify);

    [[nodiscard]] qsizetype used() const;

    void clear();

    void close();

private:
    const int m_capacity;
    const bool m_overwrite;
    bool m_closed = false;
    QQueue<QCborValue> m_queue{};
    mutable QMutex m_mutex{};
    QWaitCondition m_readable{};
    QWaitCondition m_writable{};
    std::function<void()> m_notify{};

    [[nodiscard]] QCborValue readLocked(bool peek = false);

    bool wait(QWaitCondition &condition, const QDeadlineTimer &deadline) const;
};

#endif //UNICOMM_THREAD_CHANNEL_H
