#ifndef UNICOMM_PORTHANDLE_H
#define UNICOMM_PORTHANDLE_H

#include <QJsonObject>
#include <QPointer>
#include <QScopeGuard>
#include <exception>
#include <functional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

#include "basePort.h"

class PortHandle {
public:
    PortHandle() = default;

    explicit PortHandle(const std::string &name);

    [[nodiscard]] const std::string &name() const { return m_name; }

    [[nodiscard]] bool isNull() const { return m_port.isNull(); }

    [[nodiscard]] PortType::Value type() const;

    [[nodiscard]] QJsonObject config() const;

    [[nodiscard]] QVariantHash info() const;

    [[nodiscard]] bool open() const;

    void close() const;

    void clear() const;

    [[nodiscard]] auto transaction() const {
        thread_local int depth{};
        const auto mutex = portGet()->m_mutex;
        const auto *thread = QThread::currentThread();
        // Never wait for another port while holding a transaction.
        if (depth > 0) {
            if (!mutex->tryLock()) throw std::runtime_error("port is busy");
        } else {
            while (!mutex->tryLock(50)) {
                if (thread->isInterruptionRequested()) throw std::runtime_error("terminated");
            }
        }

        ++depth;
        auto guard = qScopeGuard([mutex] {
            --depth;
            mutex->unlock();
        });
        if (!m_port) throw std::runtime_error(m_name + ": port is no longer available");
        if (thread->isInterruptionRequested()) throw std::runtime_error("terminated");
        return guard;
    }

    [[nodiscard]] bool write(const QByteArray &txData, const QString &logFormat) const;

    [[nodiscard]] QByteArray read(int length, int timeout, const QStringList &source = {}) const;

    [[nodiscard]] QByteArray read(int length, const QDeadlineTimer &deadline, const QStringList &source = {}) const;

    [[nodiscard]] QByteArray peek(int length, int timeout, const QStringList &source = {}) const;

    [[nodiscard]] QByteArray peek(int length, const QDeadlineTimer &deadline, const QStringList &source = {}) const;

    [[nodiscard]] QByteArray readUntil(const QByteArray &text, int timeout, const QStringList &source = {}) const;

    [[nodiscard]] QByteArray readUntil(const QByteArray &text, const QDeadlineTimer &deadline, const QStringList &source = {}) const;

    [[nodiscard]] QByteArray peekUntil(const QByteArray &text, int timeout, const QStringList &source = {}) const;

    [[nodiscard]] QByteArray peekUntil(const QByteArray &text, const QDeadlineTimer &deadline, const QStringList &source = {}) const;

    template<typename... Args>
    QMetaObject::Connection connect(Args &&... args) const {
        return QObject::connect(portGet(), std::forward<Args>(args)...);
    }

    template<typename F>
    auto dispatch(F &&fn) const {
        auto *port = portGet();

        using Result = std::invoke_result_t<F &, BasePort *>;
        std::conditional_t<std::is_void_v<Result>, std::monostate, Result> result{};
        std::exception_ptr error;
        QMetaObject::invokeMethod(port, [&] {
            try {
                if constexpr (std::is_void_v<Result>) std::invoke(fn, port);
                else result = std::invoke(fn, port);
            } catch (...) {
                error = std::current_exception();
            }
        }, Qt::BlockingQueuedConnection);
        if (error) std::rethrow_exception(error);
        if constexpr (!std::is_void_v<Result>) return result;
    }

private:
    [[nodiscard]] BasePort *portGet() const;

    [[nodiscard]] std::shared_ptr<RingBuffer> bufferGet(const QStringList &source) const;

    std::string m_name{};
    QPointer<BasePort> m_port{};
};

#endif //UNICOMM_PORTHANDLE_H
