#include "api/port.h"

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
    using Transaction = decltype(PortHandle{}.transaction());
    lua.new_usertype<Transaction>(
        "PortTransaction",
        sol::no_constructor,
        "__close", [](Transaction &transaction, const sol::object &) {
            // Multiple <close> locals can refer to the same guard.
            const auto guard = std::move(transaction);
        }
    );
    lua.new_usertype<Port>(
        "Port",
        sol::no_constructor,
        sol::meta_function::garbage_collect, [](Port *) {
        },
        "info", &Port::info,
        "open", &Port::open,
        "close", &Port::close,
        "clear", &Port::clear,
        "transaction", [](const Port &port) { return port.m_port.transaction(); },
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

Port::Port(const std::string &portName, LuaInterpreter *interpreter)
    : QObject(interpreter),
      m_port(portName) {
    connect(this, &Port::stdErr, interpreter->ioGet(), &IO::stdErr);
    connect(interpreter, &LuaInterpreter::exit, this, &Port::unlisten);
    m_port.connect(&QObject::destroyed, this, &Port::unlisten);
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
    return new Port(portConfig["portName"].toString().toStdString(), interpreter); // NOLINT
}

Port *Port::get(const std::string &portName, LuaInterpreter *interpreter) {
    return new Port(portName, interpreter); // NOLINT
}

void Port::remove(const std::string &portName) {
    QString error{};
    QMetaObject::invokeMethod(g_globalManager->portModuleGet(), [&error, &portName] {
        error = g_globalManager->portModuleGet()->portRemove(QString::fromStdString(portName));
    }, Qt::BlockingQueuedConnection);
    if (!error.isEmpty()) throw sol::error(error.toStdString());
}

sol::object Port::info(const sol::this_state ts) const {
    return uni_cast<sol::object>(ts, m_port.info());
}

void Port::open() const {
    const auto transaction = m_port.transaction();
    if (!m_port.open()) throw sol::error("failed to open port: " + m_port.name());
}

void Port::close() const {
    m_port.close();
}

void Port::clear() const {
    const auto transaction = m_port.transaction();
    m_port.clear();
}

void Port::listen(const sol::object &callback) {
    if (callback.get_type() == sol::type::nil) return unlisten();
    if (callback.get_type() != sol::type::function) throw sol::error("port:listen expects a function or nil");

    if (!m_connection) {
        m_connection = m_port.connect(&BasePort::readyRead, this, [this](const QStringList &source) {
            if (!m_listener.valid() || m_port.isNull() || QThread::currentThread()->isInterruptionRequested()) return;
            // The callback may replace or unregister itself.
            const auto fn = m_listener;
            std::vector<std::string> args;
            for (const auto &item: source) args.push_back(item.toStdString());
            const auto result = fn(sol::as_args(args));
            if (!result.valid()) {
                const sol::error error = result;
                emit stdErr("port [" + QByteArray::fromStdString(m_port.name()) + "]: " + error.what() + '\n');
            }
        });
    }
    m_listener = callback.as<sol::main_protected_function>();
}

void Port::write(const std::string &data, const std::optional<WebSocketMessageType::Value> messageType, const std::optional<std::string> &peerIp) const {
    const auto transaction = m_port.transaction();
    const QByteArray txData(data.data(), static_cast<qsizetype>(data.size()));
    const auto _messageType = messageType.value_or(WebSocketMessageType::Binary);
    const auto peer = QString::fromStdString(peerIp.value_or(""));
    bool status;
    switch (m_port.type()) {
        case PortType::TcpServer:
            status = m_port.dispatch([&](BasePort *port) { return static_cast<TcpServer *>(port)->write(txData, peer, ""); });
            break;
        case PortType::SslServer:
            status = m_port.dispatch([&](BasePort *port) { return static_cast<SslServer *>(port)->write(txData, peer, ""); });
            break;
        case PortType::WebSocketClient:
            status = m_port.dispatch([&](BasePort *port) { return static_cast<WebSocketClient *>(port)->write(txData, _messageType, ""); });
            break;
        case PortType::WebSocketServer:
            status = m_port.dispatch([&](BasePort *port) { return static_cast<WebSocketServer *>(port)->write(txData, _messageType, peer, ""); });
            break;
        case PortType::BluetoothLe:
            throw sol::error(m_port.name() + ": Bluetooth LE writes require mode, service UUID and characteristic UUID");
        default:
            status = m_port.write(txData, "");
            break;
    }
    if (!status) throw sol::error("failed to write port: " + m_port.name());
}

void Port::write(const std::string &data, const int mode, const std::string &serviceUuid, const std::string &characteristicUuid) const {
    const auto transaction = m_port.transaction();
    if (mode != BluetoothLe::Capability::WriteRequest && mode != BluetoothLe::Capability::WriteCommand)
        throw sol::error(m_port.name() + ": invalid BLE write mode (expected 1 or 2)");
    const auto service = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(serviceUuid)).value;
    const auto characteristic = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(characteristicUuid)).value;
    if (service.isEmpty())
        throw sol::error(m_port.name() + ": invalid service UUID");
    if (characteristic.isEmpty())
        throw sol::error(m_port.name() + ": invalid characteristic UUID");

    const QByteArray txData(data.data(), static_cast<qsizetype>(data.size()));
    QString exception{};
    m_port.dispatch([&](BasePort *port) {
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
    });
    if (!exception.isEmpty()) throw sol::error(m_port.name() + ": " + exception.toStdString());
}

void Port::write(const std::string &data, const std::string &serviceUuid, const std::string &characteristicUuid, const std::string &descriptorUuid) const {
    const auto transaction = m_port.transaction();
    const auto service = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(serviceUuid)).value;
    const auto characteristic = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(characteristicUuid)).value;
    const auto descriptor = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(descriptorUuid)).value;
    if (service.isEmpty())
        throw sol::error(m_port.name() + ": invalid service UUID");
    if (characteristic.isEmpty())
        throw sol::error(m_port.name() + ": invalid characteristic UUID");
    if (descriptor.isEmpty())
        throw sol::error(m_port.name() + ": invalid descriptor UUID");

    const QByteArray txData(data.data(), static_cast<qsizetype>(data.size()));
    QString exception{};
    m_port.dispatch([&](BasePort *port) {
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
    });
    if (!exception.isEmpty()) throw sol::error(m_port.name() + ": " + exception.toStdString());
}

sol::variadic_results Port::read(const sol::this_state ts, const std::optional<int> length, const std::optional<int> timeout, const std::optional<std::string> &peerIp,
                                 const bool peek) const {
    const auto transaction = m_port.transaction();
    if (m_port.type() == PortType::BluetoothLe)
        throw sol::error(m_port.name() + ": Bluetooth LE buffer reads require service UUID and characteristic UUID");
    const sol::state_view lua(ts);
    sol::variadic_results values{};
    const auto _timeout = timeout.value_or(0);

    if (m_port.type() == PortType::Vision) {
        if (peek) throw sol::error(m_port.name() + ": vision ports do not support peek");
        const auto result = m_port.dispatch([_timeout](BasePort *port) { return static_cast<Vision *>(port)->read(_timeout); });
        values.push_back(uni_cast<sol::object>(ts, result.recognition));
        values.push_back(sol::make_object(lua, result.frame.toStdString()));
        return values;
    }
    const auto _length = length.value_or(0);
    const auto source = peerIp && !peerIp->empty() ? QStringList{QString::fromStdString(*peerIp)} : QStringList{};
    const auto rxData = peek ? m_port.peek(_length, _timeout, source) : m_port.read(_length, _timeout, source);
    values.push_back(sol::make_object(lua, rxData.toStdString()));
    return values;
}

sol::object Port::read(const sol::this_state ts, const std::string &serviceUuid, const std::string &characteristicUuid, const std::optional<std::string> descriptorUuid) const {
    const auto transaction = m_port.transaction();
    const auto service = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(serviceUuid)).value;
    const auto characteristic = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(characteristicUuid)).value;
    if (service.isEmpty())
        throw sol::error(m_port.name() + ": invalid service UUID");
    if (characteristic.isEmpty())
        throw sol::error(m_port.name() + ": invalid characteristic UUID");

    std::optional<QString> descriptor{};
    if (descriptorUuid.has_value()) {
        descriptor = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(descriptorUuid.value())).value;
        if (descriptor.value().isEmpty()) throw sol::error(m_port.name() + ": invalid descriptor UUID");
    }
    QByteArray rxData{};
    QString exception{};
    m_port.dispatch([&](BasePort *port) {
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
    });
    if (!exception.isEmpty()) throw sol::error(m_port.name() + ": " + exception.toStdString());
    const sol::state_view lua(ts);
    return sol::make_object(lua, std::string(rxData.constData(), static_cast<std::string::size_type>(rxData.size())));
}

sol::object Port::read(const sol::this_state ts, const int length, const int timeout, const std::string &serviceUuid, const std::string &characteristicUuid,
                       const bool peek) const {
    const auto transaction = m_port.transaction();
    const auto source = subscriptionSource(serviceUuid, characteristicUuid);
    const auto rxData = peek ? m_port.peek(length, timeout, source) : m_port.read(length, timeout, source);
    return sol::make_object(sol::state_view(ts), rxData.toStdString());
}

sol::object Port::readUntil(const sol::this_state ts, const std::optional<std::string> &text, const std::optional<int> timeout, const std::optional<std::string> &peerIp,
                            const bool peek) const {
    const auto transaction = m_port.transaction();
    if (m_port.type() == PortType::BluetoothLe)
        throw sol::error(m_port.name() + ": Bluetooth LE buffer reads require service UUID and characteristic UUID");
    const sol::state_view lua(ts);
    if (peek && m_port.type() == PortType::Vision) throw sol::error(m_port.name() + ": vision ports do not support peekUntil");
    const auto textData = QByteArray::fromStdString(text.value_or("\r\n"));
    const auto _timeout = timeout.value_or(0);
    const auto source = peerIp && !peerIp->empty() ? QStringList{QString::fromStdString(*peerIp)} : QStringList{};
    const auto rxData = peek ? m_port.peekUntil(textData, _timeout, source) : m_port.readUntil(textData, _timeout, source);
    return sol::make_object(lua, rxData.toStdString());
}

sol::object Port::readUntil(const sol::this_state ts, const std::string &text, const int timeout, const std::string &serviceUuid, const std::string &characteristicUuid,
                            const bool peek) const {
    const auto transaction = m_port.transaction();
    const auto source = subscriptionSource(serviceUuid, characteristicUuid);
    const auto textData = QByteArray::fromStdString(text);
    const auto rxData = peek ? m_port.peekUntil(textData, timeout, source) : m_port.readUntil(textData, timeout, source);
    return sol::make_object(sol::state_view(ts), rxData.toStdString());
}

void Port::subscribe(const int mode, const std::string &serviceUuid, const std::string &characteristicUuid) const {
    const auto transaction = m_port.transaction();
    if (mode != BluetoothLe::Capability::Notify && mode != BluetoothLe::Capability::Indicate)
        throw sol::error(m_port.name() + ": invalid BLE subscription mode (expected 3 or 4)");
    const auto service = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(serviceUuid)).value;
    const auto characteristic = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(characteristicUuid)).value;
    if (service.isEmpty())
        throw sol::error(m_port.name() + ": invalid service UUID");
    if (characteristic.isEmpty())
        throw sol::error(m_port.name() + ": invalid characteristic UUID");

    QString exception{};
    m_port.dispatch([&](BasePort *port) {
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
    });
    if (!exception.isEmpty()) throw sol::error(m_port.name() + ": " + exception.toStdString());
}

void Port::unsubscribe(const std::string &serviceUuid, const std::string &characteristicUuid) const {
    const auto service = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(serviceUuid)).value;
    const auto characteristic = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(characteristicUuid)).value;
    if (service.isEmpty())
        throw sol::error(m_port.name() + ": invalid service UUID");
    if (characteristic.isEmpty())
        throw sol::error(m_port.name() + ": invalid characteristic UUID");

    QString exception{};
    m_port.dispatch([&](BasePort *port) {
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
    });
    if (!exception.isEmpty()) throw sol::error(m_port.name() + ": " + exception.toStdString());
}

// private
QStringList Port::subscriptionSource(const std::string &serviceUuid, const std::string &characteristicUuid) const {
    const auto service = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(serviceUuid)).value;
    const auto characteristic = uni_cast<QBluetoothUuidNormalized>(QString::fromStdString(characteristicUuid)).value;
    if (service.isEmpty())
        throw sol::error(m_port.name() + ": invalid service UUID");
    if (characteristic.isEmpty())
        throw sol::error(m_port.name() + ": invalid characteristic UUID");

    if (m_port.type() != PortType::BluetoothLe) throw sol::error(m_port.name() + ": UUID buffer reads require a Bluetooth LE port");
    const auto exception = m_port.dispatch([&](BasePort *port) {
        return static_cast<BluetoothLe *>(port)->check(service, characteristic);
    });
    if (!exception.isEmpty()) throw sol::error(m_port.name() + ": " + exception.toStdString());
    return {service, characteristic};
}

void Port::unlisten() {
    disconnect(m_connection);
    m_connection = {};
    m_listener = sol::main_protected_function{};
}
