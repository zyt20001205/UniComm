#ifndef UNICOMM_CONCURRENT_CHANNEL_H
#define UNICOMM_CONCURRENT_CHANNEL_H

#include <QMutex>
#include <QQueue>
#include <QVariant>
#include <QWaitCondition>
#include <functional>
#include <optional>
#include <sol/forward.hpp>

class LuaInterpreter;

class Channel final {
public:
    static void bind(LuaInterpreter *interpreter);

    Channel(std::optional<int> capacity, std::optional<bool> overwrite);

    [[nodiscard]] bool write(const sol::object &data, std::optional<int> timeout);

    [[nodiscard]] sol::object read(sol::this_state ts, std::optional<int> timeout, bool peek = false);

    [[nodiscard]] QVariant read();

    void listen(std::function<void()> notify);

    [[nodiscard]] qsizetype used() const;

    void clear();

    void close();

private:
    const int m_capacity;
    const bool m_overwrite;
    bool m_closed = false;
    QQueue<QVariant> m_queue{};
    mutable QMutex m_mutex{};
    QWaitCondition m_readable{};
    QWaitCondition m_writable{};
    std::function<void()> m_notify{};

    [[nodiscard]] QVariant readLocked(bool peek = false);

    bool wait(QWaitCondition &condition, const QDeadlineTimer &deadline) const;
};

#endif //UNICOMM_CONCURRENT_CHANNEL_H
