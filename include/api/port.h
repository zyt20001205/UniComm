#ifndef UNICOMM_PORT_H
#define UNICOMM_PORT_H

#include <QObject>
#include <QPointer>
#include <QString>
#include <optional>
#include <sol/object.hpp>
#include <sol/table.hpp>
#include <sol/variadic_results.hpp>

#include "types/portTypes.h"

class BasePort;
class LuaInterpreter;

class Port final : public QObject {
    Q_OBJECT

public:
    static void bind(LuaInterpreter *interpreter);

    explicit Port(QString portName, QObject *parent = nullptr);

    ~Port() override = default;

    [[nodiscard]] static sol::table list(sol::this_state ts);

    [[nodiscard]] static sol::table enumerate(sol::this_state ts, PortType::Value portType);

    [[nodiscard]] static Port *create(const sol::table &config, QObject *parent);

    [[nodiscard]] static Port *get(const std::string &portName, QObject *parent);

    static void remove(const std::string &portName);

    [[nodiscard]] sol::object info(sol::this_state ts) const;

    void open() const;

    void close() const;

    void clear() const;

    void write(const std::string &data, std::optional<WebSocketMessageType::Value> messageType, const std::optional<std::string> &peerIp) const;

    void write(const std::string &data, int mode, const std::string &serviceUuid, const std::string &characteristicUuid) const;

    void write(const std::string &data, const std::string &serviceUuid, const std::string &characteristicUuid, const std::string &descriptorUuid) const;

    [[nodiscard]] sol::variadic_results read(sol::this_state ts, std::optional<int> length, std::optional<int> timeout, const std::optional<std::string> &peerIp,
                                             bool peek = false) const;

    [[nodiscard]] sol::object read(sol::this_state ts, const std::string &serviceUuid, const std::string &characteristicUuid,
                                   std::optional<std::string> descriptorUuid = std::nullopt) const;

    [[nodiscard]] sol::object read(sol::this_state ts, int length, int timeout, const std::string &serviceUuid, const std::string &characteristicUuid, bool peek = false) const;

    [[nodiscard]] sol::object readUntil(sol::this_state ts, const std::optional<std::string> &text, std::optional<int> timeout, const std::optional<std::string> &peerIp,
                                        bool peek = false) const;

    [[nodiscard]] sol::object readUntil(sol::this_state ts, const std::string &text, int timeout, const std::string &serviceUuid, const std::string &characteristicUuid,
                                        bool peek = false) const;

    void subscribe(int mode, const std::string &serviceUuid, const std::string &characteristicUuid) const;

    void unsubscribe(const std::string &serviceUuid, const std::string &characteristicUuid) const;

private:
    QString m_portName{};
    QPointer<BasePort> m_port{};
};

#endif //UNICOMM_PORT_H
