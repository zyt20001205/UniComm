#include "api/port.h"

#include <QThread>
#include <sol/as_args.hpp>
#include <sol/state_view.hpp>
#include <sol/table_core.hpp>
#include <exception>
#include <utility>
#include <vector>

#include "globals.h"
#include "api/io.h"
#include "core/globalManager.h"
#include "port/basePort.h"
#include "port/bluetoothLe.h"
#include "port/portModule.h"
#include "port/sslServer.h"
#include "port/tcpServer.h"
#include "port/vision.h"
#include "port/webSocketClient.h"
#include "port/webSocketServer.h"
#include "runtime/luaInterpreter.h"
#include "util/uniCast.h"

void Port::bind(LuaInterpreter *interpreter) {
    auto &lua = interpreter->luaGet();
    lua.new_usertype<Port>(
        "Port",
        sol::no_constructor,
        sol::meta_function::garbage_collect, [](Port *) {
        },
        "info", &Port::info,
        "open", &Port::open,
        "close", &Port::close,
        "clear", &Port::clear,
        "listen", &Port::listen,
        "write", sol::overload(
            [](const Port &port, const std::string &data, const std::string &serviceUuid, const std::string &characteristicUuid, const std::string &descriptorUuid) {
                port.write(data, serviceUuid, characteristicUuid, descriptorUuid);
            },
            [](const Port &port, const std::string &data, const int mode, const std::string &serviceUuid, const std::string &characteristicUuid) {
                port.write(data, mode, serviceUuid, characteristicUuid);
            },
            // References prevent this sol2 version from detecting optional arity.
            [](const Port &port, const std::string &data, const int messageType, const std::optional<std::string> peerIp) {
                port.write(data, static_cast<WebSocketMessageType::Value>(messageType), peerIp);
            },
            [](const Port &port, const std::string &data, const std::optional<std::string> peerIp) { port.write(data, std::nullopt, peerIp); }
        ),
        "read", sol::overload(
            [](const Port &port, const sol::this_state ts, const std::string &serviceUuid, const std::string &characteristicUuid,
               const std::optional<std::string> descriptorUuid) {
                return port.read(ts, serviceUuid, characteristicUuid, descriptorUuid);
            },
            [](const Port &port, const sol::this_state ts, const int length, const int timeout, const std::string &serviceUuid, const std::string &characteristicUuid) {
                return port.read(ts, length, timeout, serviceUuid, characteristicUuid);
            },
            [](const Port &port, const sol::this_state ts, const std::optional<int> length, const std::optional<int> timeout, const std::optional<std::string> peerIp) {
                return port.read(ts, length, timeout, peerIp);
            }
        ),
        "peek", sol::overload(
            [](const Port &port, const sol::this_state ts, const int length, const int timeout, const std::string &serviceUuid, const std::string &characteristicUuid) {
                return port.read(ts, length, timeout, serviceUuid, characteristicUuid, true);
            },
            [](const Port &port, const sol::this_state ts, const std::optional<int> length, const std::optional<int> timeout, const std::optional<std::string> peerIp) {
                return port.read(ts, length, timeout, peerIp, true);
            }
        ),
        "readUntil", sol::overload(
            [](const Port &port, const sol::this_state ts, const std::string &text, const int timeout, const std::string &serviceUuid, const std::string &characteristicUuid) {
                return port.readUntil(ts, text, timeout, serviceUuid, characteristicUuid);
            },
            [](const Port &port, const sol::this_state ts, const std::optional<std::string> text, const std::optional<int> timeout, const std::optional<std::string> peerIp) {
                return port.readUntil(ts, text, timeout, peerIp);
            }
        ),
        "peekUntil", sol::overload(
            [](const Port &port, const sol::this_state ts, const std::string &text, const int timeout, const std::string &serviceUuid, const std::string &characteristicUuid) {
                return port.readUntil(ts, text, timeout, serviceUuid, characteristicUuid, true);
            },
            [](const Port &port, const sol::this_state ts, const std::optional<std::string> text, const std::optional<int> timeout, const std::optional<std::string> peerIp) {
                return port.readUntil(ts, text, timeout, peerIp, true);
            }
        ),
        "subscribe", &Port::subscribe,
        "unsubscribe", &Port::unsubscribe
    );
    auto port = lua.create_table();
    auto portType = lua.create_table();
    portType["SerialPort"] = PortType::SerialPort;
    portType["Vision"] = PortType::Vision;
    portType["TcpClient"] = PortType::TcpClient;
    portType["TcpServer"] = PortType::TcpServer;
    portType["SslClient"] = PortType::SslClient;
    portType["SslServer"] = PortType::SslServer;
    portType["WebSocketClient"] = PortType::WebSocketClient;
    portType["WebSocketServer"] = PortType::WebSocketServer;
    portType["UdpSocket"] = PortType::UdpSocket;
    portType["BluetoothLe"] = PortType::BluetoothLe;
    portType["Hid"] = PortType::Hid;
    port["Type"] = portType;
    port.set_function("list", &Port::list);
    port.set_function("enumerate", &Port::enumerate);
    port.set_function("create", [interpreter](const sol::table &config) { return create(config, interpreter); });
    port.set_function("get", [interpreter](const std::string &portName) { return get(portName, interpreter); });
    port.set_function("remove", &Port::remove);
    lua["Port"] = port;
}

Port::Port(QString portName, LuaInterpreter *interpreter)
    : QObject(interpreter),
      m_portName(std::move(portName)),
      m_port(g_globalManager->portModuleGet()->m_portHash.value(m_portName)) {
    connect(this, &Port::stdErr, interpreter->ioGet(), &IO::stdErr);
    connect(interpreter, &LuaInterpreter::exit, this, &Port::unlisten);
    connect(m_port, &QObject::destroyed, this, &Port::unlisten);
}

sol::table Port::list(const sol::this_state ts) {
    QSet<QString> portSet{};

    QMetaObject::invokeMethod(g_globalManager->portModuleGet(), [&portSet] {
        portSet = g_globalManager->portModuleGet()->portList();
    }, Qt::BlockingQueuedConnection);
    return uni_cast<sol::table>(ts, portSet);
}

sol::table Port::enumerate(const sol::this_state ts, const PortType::Value portType) {
    QVariantList devices{};
    if (portType == PortType::Vision) {
        QMetaObject::invokeMethod(g_globalManager->portModuleGet(), [] {
            return PortModule::portEnumerate(PortType::Vision);
        }, Qt::BlockingQueuedConnection, &devices);
    } else {
        try {
            devices = PortModule::portEnumerate(portType);
        } catch (const std::exception &error) {
            throw sol::error(error.what());
        } catch (...) {
            throw sol::error("Failed to enumerate devices.");
        }
    }
    return uni_cast<sol::table>(ts, devices);
}

Port *Port::create(const sol::table &config, LuaInterpreter *interpreter) {
    auto portConfig = uni_cast<QJsonObject>(config);
    QString error{};
    QMetaObject::invokeMethod(g_globalManager->portModuleGet(), [&error, &portConfig] {
        error = g_globalManager->portModuleGet()->portInsert(-1, portConfig);
    }, Qt::BlockingQueuedConnection);
    if (!error.isEmpty()) throw sol::error(error.toStdString());
    return new Port(portConfig["portName"].toString(), interpreter); // NOLINT
}

Port *Port::get(const std::string &portName, LuaInterpreter *interpreter) {
    const auto name = QString::fromStdString(portName);
    if (!g_globalManager->portModuleGet()->m_portHash.contains(name)) throw sol::error(portName + " does not exist");
    return new Port(name, interpreter); // NOLINT
}

void Port::remove(const std::string &portName) {
    QString error{};
    QMetaObject::invokeMethod(g_globalManager->portModuleGet(), [&error, &portName] {
        error = g_globalManager->portModuleGet()->portRemove(QString::fromStdString(portName));
    }, Qt::BlockingQueuedConnection);
    if (!error.isEmpty()) throw sol::error(error.toStdString());
}

sol::object Port::info(const sol::this_state ts) const {
    if (m_port.isNull()) throw sol::error(m_portName.toStdString() + ": port is no longer available");
    QVariantHash infoHash{};
    auto *port = m_port.data();

    QMetaObject::invokeMethod(port, [&infoHash, &port] {
        infoHash = port->info();
    }, Qt::BlockingQueuedConnection);
    return uni_cast<sol::object>(ts, infoHash);
}

void Port::open() const {
    if (m_port.isNull()) throw sol::error(m_portName.toStdString() + ": port is no longer available");
    bool status = false;
    auto *port = m_port.data();

    QMetaObject::invokeMethod(port, [&status, &port] {
        status = port->open();
    }, Qt::BlockingQueuedConnection);
    if (!status) throw sol::error("failed to open port: " + m_portName.toStdString());
}

void Port::close() const {
    if (m_port.isNull()) throw sol::error(m_portName.toStdString() + ": port is no longer available");
    auto *port = m_port.data();

    QMetaObject::invokeMethod(port, [&port] {
        port->close();
    }, Qt::BlockingQueuedConnection);
}

void Port::clear() const {
    if (m_port.isNull()) throw sol::error(m_portName.toStdString() + ": port is no longer available");
    auto *port = m_port.data();

    QMetaObject::invokeMethod(port, [&port] {
        port->clear();
    }, Qt::BlockingQueuedConnection);
}

void Port::listen(const sol::object &callback) {
    if (callback.get_type() == sol::type::nil) return unlisten();
    if (callback.get_type() != sol::type::function) throw sol::error("port:listen expects a function or nil");
    if (m_port.isNull()) throw sol::error(m_portName.toStdString() + ": port is no longer available");

    m_listener = sol::protected_function(sol::main_thread(callback.lua_state()), callback);
    if (m_connection) return;
    m_connection = connect(m_port, &BasePort::readyRead, this, [this](const QStringList &source) {
        if (!m_listener.valid() || m_port.isNull() || QThread::currentThread()->isInterruptionRequested()) return;
        // The callback may replace or unregister itself.
        const auto fn = m_listener;
        std::vector<std::string> args;
        for (const auto &item: source) args.push_back(item.toStdString());
        const auto result = fn(sol::as_args(args));
        if (!result.valid()) {
            const sol::error error = result;
            emit stdErr("port [" + m_portName.toUtf8() + "]: " + error.what() + '\n');
        }
    });
}

void Port::write(const std::string &data, const std::optional<WebSocketMessageType::Value> messageType, const std::optional<std::string> &peerIp) const {
    if (m_port.isNull()) throw sol::error(m_portName.toStdString() + ": port is no longer available");
    if (m_port->type() == PortType::BluetoothLe)
        throw sol::error(m_portName.toStdString() + ": Bluetooth LE writes require mode, service UUID and characteristic UUID");
    bool status = false;
    auto *port = m_port.data();
    const QByteArray txData(data.data(), static_cast<qsizetype>(data.size()));
    const auto _messageType = messageType.value_or(WebSocketMessageType::Binary);
    const auto peer = QString::fromStdString(peerIp.value_or(""));

    QMetaObject::invokeMethod(port, [&status, port, &txData, &peer, _messageType] {
        switch (port->type()) {
            case PortType::TcpServer:
                status = static_cast<TcpServer *>(port)->write(txData, peer, "", "");
                break;
            case PortType::SslServer:
                status = static_cast<SslServer *>(port)->write(txData, peer, "", "");
                break;
            case PortType::WebSocketClient:
                status = static_cast<WebSocketClient *>(port)->write(txData, _messageType, "", "");
                break;
            case PortType::WebSocketServer:
                status = static_cast<WebSocketServer *>(port)->write(txData, _messageType, peer, "", "");
                break;
            default:
                status = port->write(txData, "", "");
                break;
        }
    }, Qt::BlockingQueuedConnection);
    if (!status) throw sol::error("failed to write port: " + m_portName.toStdString());
}

void Port::write(const std::string &data, const int mode, const std::string &serviceUuid, const std::string &characteristicUuid) const {
    if (m_port.isNull()) throw sol::error(m_portName.toStdString() + ": port is no longer available");
    if (mode != BluetoothLe::Capability::WriteRequest && mode != BluetoothLe::Capability::WriteCommand)
        throw sol::error(m_portName.toStdString() + ": invalid BLE write mode (expected 1 or 2)");
    const auto service = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(serviceUuid)).value;
    const auto characteristic = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(characteristicUuid)).value;
    if (service.isEmpty())
        throw sol::error(m_portName.toStdString() + ": invalid service UUID");
    if (characteristic.isEmpty())
        throw sol::error(m_portName.toStdString() + ": invalid characteristic UUID");

    const QByteArray txData(data.data(), static_cast<qsizetype>(data.size()));
    QString exception{};
    auto *port = m_port.data();
    QMetaObject::invokeMethod(port, [port, &exception, &txData, &service, &characteristic, mode] {
        if (port->type() != PortType::BluetoothLe) {
            exception = "UUID writes require a Bluetooth LE port";
            return;
        }
        auto *ble = static_cast<BluetoothLe *>(port);
        exception = ble->check(service, characteristic, std::nullopt, mode);
        if (!exception.isEmpty()) return;
        try {
            ble->write(txData, mode, service, characteristic);
        } catch (const std::exception &error) {
            exception = QString::fromUtf8(error.what());
        } catch (...) {
            exception = "failed to write characteristic";
        }
    }, Qt::BlockingQueuedConnection);
    if (!exception.isEmpty()) throw sol::error(m_portName.toStdString() + ": " + exception.toStdString());
}

void Port::write(const std::string &data, const std::string &serviceUuid, const std::string &characteristicUuid, const std::string &descriptorUuid) const {
    if (m_port.isNull()) throw sol::error(m_portName.toStdString() + ": port is no longer available");
    const auto service = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(serviceUuid)).value;
    const auto characteristic = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(characteristicUuid)).value;
    const auto descriptor = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(descriptorUuid)).value;
    if (service.isEmpty())
        throw sol::error(m_portName.toStdString() + ": invalid service UUID");
    if (characteristic.isEmpty())
        throw sol::error(m_portName.toStdString() + ": invalid characteristic UUID");
    if (descriptor.isEmpty())
        throw sol::error(m_portName.toStdString() + ": invalid descriptor UUID");

    const QByteArray txData(data.data(), static_cast<qsizetype>(data.size()));
    QString exception{};
    auto *port = m_port.data();
    QMetaObject::invokeMethod(port, [port, &exception, &txData, &service, &characteristic, &descriptor] {
        if (port->type() != PortType::BluetoothLe) {
            exception = "descriptor writes require a Bluetooth LE port";
            return;
        }
        auto *ble = static_cast<BluetoothLe *>(port);
        exception = ble->check(service, characteristic, descriptor);
        if (!exception.isEmpty()) return;
        try {
            ble->write(txData, service, characteristic, descriptor);
        } catch (const std::exception &error) {
            exception = QString::fromUtf8(error.what());
        } catch (...) {
            exception = "failed to write descriptor";
        }
    }, Qt::BlockingQueuedConnection);
    if (!exception.isEmpty()) throw sol::error(m_portName.toStdString() + ": " + exception.toStdString());
}

sol::variadic_results Port::read(const sol::this_state ts, const std::optional<int> length, const std::optional<int> timeout, const std::optional<std::string> &peerIp,
                                 const bool peek) const {
    if (m_port.isNull()) throw sol::error(m_portName.toStdString() + ": port is no longer available");
    if (m_port->type() == PortType::BluetoothLe)
        throw sol::error(m_portName.toStdString() + ": Bluetooth LE buffer reads require service UUID and characteristic UUID");
    const sol::state_view lua(ts);
    sol::variadic_results values{};
    auto *port = m_port.data();
    const auto _timeout = timeout.value_or(0);

    if (port->type() == PortType::Vision) {
        if (peek) throw sol::error(m_portName.toStdString() + ": vision ports do not support peek");
        Vision::Result result{};
        auto *vision = static_cast<Vision *>(port);
        QMetaObject::invokeMethod(vision, [vision, _timeout] { return vision->read(_timeout); }, Qt::BlockingQueuedConnection, &result);
        values.push_back(uni_cast<sol::object>(ts, result.recognition));
        values.push_back(sol::make_object(lua, result.frame.toStdString()));
        return values;
    }
    QByteArray rxData{};
    const auto _length = length.value_or(0);
    const auto peer = QString::fromStdString(peerIp.value_or(""));
    QMetaObject::invokeMethod(port, [&rxData, port, _length, _timeout, &peer, peek] {
        if (!peer.isEmpty()) {
            switch (port->type()) {
                case PortType::TcpServer:
                    rxData = static_cast<TcpServer *>(port)->read(_length, _timeout, peer, "", peek);
                    return;
                case PortType::SslServer:
                    rxData = static_cast<SslServer *>(port)->read(_length, _timeout, peer, "", peek);
                    return;
                case PortType::WebSocketServer:
                    rxData = static_cast<WebSocketServer *>(port)->read(_length, _timeout, peer, "", peek);
                    return;
                default:
                    break;
            }
        }
        rxData = port->read(_length, _timeout, "", peek);
    }, Qt::BlockingQueuedConnection);
    values.push_back(sol::make_object(lua, rxData.toStdString()));
    return values;
}

sol::object Port::read(const sol::this_state ts, const std::string &serviceUuid, const std::string &characteristicUuid, const std::optional<std::string> descriptorUuid) const {
    if (m_port.isNull()) throw sol::error(m_portName.toStdString() + ": port is no longer available");
    const auto service = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(serviceUuid)).value;
    const auto characteristic = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(characteristicUuid)).value;
    if (service.isEmpty())
        throw sol::error(m_portName.toStdString() + ": invalid service UUID");
    if (characteristic.isEmpty())
        throw sol::error(m_portName.toStdString() + ": invalid characteristic UUID");

    std::optional<QString> descriptor{};
    if (descriptorUuid.has_value()) {
        descriptor = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(descriptorUuid.value())).value;
        if (descriptor.value().isEmpty()) throw sol::error(m_portName.toStdString() + ": invalid descriptor UUID");
    }
    QByteArray rxData{};
    QString exception{};
    auto *port = m_port.data();
    QMetaObject::invokeMethod(port, [port, &rxData, &exception, &service, &characteristic, &descriptor] {
        if (port->type() != PortType::BluetoothLe) {
            exception = "UUID reads require a Bluetooth LE port";
            return;
        }
        auto *ble = static_cast<BluetoothLe *>(port);
        exception = descriptor.has_value()
                        ? ble->check(service, characteristic, descriptor)
                        : ble->check(service, characteristic, std::nullopt, BluetoothLe::Capability::Read);
        if (!exception.isEmpty()) return;
        try {
            rxData = ble->read(service, characteristic, descriptor);
        } catch (const std::exception &error) {
            exception = QString::fromUtf8(error.what());
        } catch (...) {
            exception = descriptor.has_value() ? "failed to read descriptor" : "failed to read characteristic";
        }
    }, Qt::BlockingQueuedConnection);
    if (!exception.isEmpty()) throw sol::error(m_portName.toStdString() + ": " + exception.toStdString());
    const sol::state_view lua(ts);
    return sol::make_object(lua, std::string(rxData.constData(), static_cast<std::string::size_type>(rxData.size())));
}

sol::object Port::read(const sol::this_state ts, const int length, const int timeout, const std::string &serviceUuid, const std::string &characteristicUuid,
                       const bool peek) const {
    if (m_port.isNull()) throw sol::error(m_portName.toStdString() + ": port is no longer available");
    const auto service = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(serviceUuid)).value;
    const auto characteristic = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(characteristicUuid)).value;
    if (service.isEmpty())
        throw sol::error(m_portName.toStdString() + ": invalid service UUID");
    if (characteristic.isEmpty())
        throw sol::error(m_portName.toStdString() + ": invalid characteristic UUID");

    QByteArray rxData{};
    QString exception{};
    auto *port = m_port.data();
    QMetaObject::invokeMethod(port, [port, &rxData, &exception, &service, &characteristic, length, timeout, peek] {
        if (port->type() != PortType::BluetoothLe) {
            exception = "UUID buffer reads require a Bluetooth LE port";
            return;
        }
        auto *ble = static_cast<BluetoothLe *>(port);
        exception = ble->check(service, characteristic);
        if (!exception.isEmpty()) return;
        rxData = ble->read(length, timeout, service, characteristic, peek);
    }, Qt::BlockingQueuedConnection);
    if (!exception.isEmpty()) throw sol::error(m_portName.toStdString() + ": " + exception.toStdString());
    const sol::state_view lua(ts);
    return sol::make_object(lua, std::string(rxData.constData(), static_cast<std::string::size_type>(rxData.size())));
}

sol::object Port::readUntil(const sol::this_state ts, const std::optional<std::string> &text, const std::optional<int> timeout, const std::optional<std::string> &peerIp,
                            const bool peek) const {
    if (m_port.isNull()) throw sol::error(m_portName.toStdString() + ": port is no longer available");
    if (m_port->type() == PortType::BluetoothLe)
        throw sol::error(m_portName.toStdString() + ": Bluetooth LE buffer reads require service UUID and characteristic UUID");
    const sol::state_view lua(ts);
    QByteArray rxData{};
    auto *port = m_port.data();
    if (peek && port->type() == PortType::Vision) throw sol::error(m_portName.toStdString() + ": vision ports do not support peekUntil");
    const auto textData = QByteArray::fromStdString(text.value_or("\r\n"));
    const auto _timeout = timeout.value_or(0);
    const auto peer = QString::fromStdString(peerIp.value_or(""));

    QMetaObject::invokeMethod(port, [&rxData, port, &textData, _timeout, &peer, peek] {
        if (!peer.isEmpty()) {
            switch (port->type()) {
                case PortType::TcpServer:
                    rxData = static_cast<TcpServer *>(port)->readUntil(textData, _timeout, peer, "", peek);
                    return;
                case PortType::SslServer:
                    rxData = static_cast<SslServer *>(port)->readUntil(textData, _timeout, peer, "", peek);
                    return;
                case PortType::WebSocketServer:
                    rxData = static_cast<WebSocketServer *>(port)->readUntil(textData, _timeout, peer, "", peek);
                    return;
                default:
                    break;
            }
        }
        rxData = port->readUntil(textData, _timeout, "", peek);
    }, Qt::BlockingQueuedConnection);
    return sol::make_object(lua, std::string(rxData.constData(), static_cast<std::string::size_type>(rxData.size())));
}

sol::object Port::readUntil(const sol::this_state ts, const std::string &text, const int timeout, const std::string &serviceUuid, const std::string &characteristicUuid,
                            const bool peek) const {
    if (m_port.isNull()) throw sol::error(m_portName.toStdString() + ": port is no longer available");
    const auto service = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(serviceUuid)).value;
    const auto characteristic = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(characteristicUuid)).value;
    if (service.isEmpty())
        throw sol::error(m_portName.toStdString() + ": invalid service UUID");
    if (characteristic.isEmpty())
        throw sol::error(m_portName.toStdString() + ": invalid characteristic UUID");

    const QByteArray textData(text.data(), static_cast<qsizetype>(text.size()));
    QByteArray rxData{};
    QString exception{};
    auto *port = m_port.data();
    QMetaObject::invokeMethod(port, [port, &rxData, &exception, &textData, &service, &characteristic, timeout, peek] {
        if (port->type() != PortType::BluetoothLe) {
            exception = "UUID buffer reads require a Bluetooth LE port";
            return;
        }
        auto *ble = static_cast<BluetoothLe *>(port);
        exception = ble->check(service, characteristic);
        if (!exception.isEmpty()) return;
        rxData = ble->readUntil(textData, timeout, service, characteristic, peek);
    }, Qt::BlockingQueuedConnection);
    if (!exception.isEmpty()) throw sol::error(m_portName.toStdString() + ": " + exception.toStdString());
    const sol::state_view lua(ts);
    return sol::make_object(lua, std::string(rxData.constData(), static_cast<std::string::size_type>(rxData.size())));
}

void Port::subscribe(const int mode, const std::string &serviceUuid, const std::string &characteristicUuid) const {
    if (m_port.isNull()) throw sol::error(m_portName.toStdString() + ": port is no longer available");
    if (mode != BluetoothLe::Capability::Notify && mode != BluetoothLe::Capability::Indicate)
        throw sol::error(m_portName.toStdString() + ": invalid BLE subscription mode (expected 3 or 4)");
    const auto service = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(serviceUuid)).value;
    const auto characteristic = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(characteristicUuid)).value;
    if (service.isEmpty())
        throw sol::error(m_portName.toStdString() + ": invalid service UUID");
    if (characteristic.isEmpty())
        throw sol::error(m_portName.toStdString() + ": invalid characteristic UUID");

    QString exception{};
    auto *port = m_port.data();
    QMetaObject::invokeMethod(port, [port, &exception, &service, &characteristic, mode] {
        if (port->type() != PortType::BluetoothLe) {
            exception = "subscriptions require a Bluetooth LE port";
            return;
        }
        auto *ble = static_cast<BluetoothLe *>(port);
        exception = ble->check(service, characteristic, std::nullopt, mode);
        if (!exception.isEmpty()) return;
        try {
            ble->subscribe(mode, service, characteristic);
        } catch (const std::exception &error) {
            exception = QString::fromUtf8(error.what());
        } catch (...) {
            exception = "failed to subscribe characteristic";
        }
    }, Qt::BlockingQueuedConnection);
    if (!exception.isEmpty()) throw sol::error(m_portName.toStdString() + ": " + exception.toStdString());
}

void Port::unsubscribe(const std::string &serviceUuid, const std::string &characteristicUuid) const {
    if (m_port.isNull()) throw sol::error(m_portName.toStdString() + ": port is no longer available");
    const auto service = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(serviceUuid)).value;
    const auto characteristic = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(characteristicUuid)).value;
    if (service.isEmpty())
        throw sol::error(m_portName.toStdString() + ": invalid service UUID");
    if (characteristic.isEmpty())
        throw sol::error(m_portName.toStdString() + ": invalid characteristic UUID");

    QString exception{};
    auto *port = m_port.data();
    QMetaObject::invokeMethod(port, [port, &exception, &service, &characteristic] {
        if (port->type() != PortType::BluetoothLe) {
            exception = "subscriptions require a Bluetooth LE port";
            return;
        }
        auto *ble = static_cast<BluetoothLe *>(port);
        exception = ble->check(service, characteristic);
        if (!exception.isEmpty()) return;
        try {
            ble->unsubscribe(service, characteristic);
        } catch (const std::exception &error) {
            exception = QString::fromUtf8(error.what());
        } catch (...) {
            exception = "failed to unsubscribe characteristic";
        }
    }, Qt::BlockingQueuedConnection);
    if (!exception.isEmpty()) throw sol::error(m_portName.toStdString() + ": " + exception.toStdString());
}

// private
void Port::unlisten() {
    disconnect(m_connection);
    m_connection = {};
    m_listener = sol::protected_function{};
}
