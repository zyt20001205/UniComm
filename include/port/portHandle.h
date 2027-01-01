#ifndef UNICOMM_PORTHANDLE_H
#define UNICOMM_PORTHANDLE_H

#include <QJsonObject>
#include <exception>
#include <functional>
#include <type_traits>
#include <utility>
#include <variant>

#include "basePort.h"

class PortHandle {
public:
    PortHandle() = default;

    explicit PortHandle(BasePort *port);

    [[nodiscard]] bool isNull() const { return m_port.isNull(); }

    [[nodiscard]] PortType::Value type() const;

    [[nodiscard]] QJsonObject config() const;

    [[nodiscard]] QVariantHash info() const;

    [[nodiscard]] bool open() const;

    void close() const;

    void clear() const;

    [[nodiscard]] auto transaction() const { return portGet()->transaction(); }

    [[nodiscard]] bool write(const QByteArray &txData, const QString &logFormat) const;

    [[nodiscard]] QByteArray read(int length, int timeout, const QStringList &source = {}) const;

    [[nodiscard]] QByteArray peek(int length, int timeout, const QStringList &source = {}) const;

    [[nodiscard]] QByteArray readUntil(const QByteArray &text, int timeout, const QStringList &source = {}) const;

    [[nodiscard]] QByteArray peekUntil(const QByteArray &text, int timeout, const QStringList &source = {}) const;

    template<typename... Args>
    QMetaObject::Connection connect(Args &&...args) const {
        return QObject::connect(portGet(), std::forward<Args>(args)...);
    }

    template<typename F>
    auto dispatch(F &&fn) const {
        auto *port = portGet();
        if (port->thread() == QThread::currentThread()) return std::invoke(fn, port);

        using Result = std::invoke_result_t<F &, BasePort *>;
        std::conditional_t<std::is_void_v<Result>, std::monostate, Result> result{};
        std::exception_ptr error;
        const bool invoked = QMetaObject::invokeMethod(port, [&] {
            try {
                if constexpr (std::is_void_v<Result>) std::invoke(fn, port);
                else result = std::invoke(fn, port);
            } catch (...) {
                error = std::current_exception();
            }
        }, Qt::BlockingQueuedConnection);
        if (error) std::rethrow_exception(error);
        if (!invoked || !m_port) throw std::runtime_error("port is no longer available");
        if constexpr (!std::is_void_v<Result>) return result;
    }

private:
    [[nodiscard]] BasePort *portGet() const;

    [[nodiscard]] std::shared_ptr<RingBuffer> bufferGet(const QStringList &source) const;

    QPointer<BasePort> m_port{};
};

#endif //UNICOMM_PORTHANDLE_H
