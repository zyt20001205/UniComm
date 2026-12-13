#include "runtime/luaInterpreter.h"

#include <QDebug>
#include <QEventLoop>
#include <QThread>
#include <QTimer>
#include <sol/sol.hpp>

#include <tuple>

#include "globals.h"
#include "api/ftp.h"
#include "api/http.h"
#include "api/imap.h"
#include "api/io.h"
#include "api/key.h"
#include "api/port.h"
#include "api/modbusAscii.h"
#include "api/modbusRtu.h"
#include "api/modbusTcp.h"
#include "api/mouse.h"
#include "api/mqtt.h"
#include "api/smtp.h"
#include "api/string.h"
#include "api/thread/channel.h"
#include "api/thread/task.h"
#include "api/thread/thread.h"
#include "api/ui/qml.h"
#include "api/ui/ui.h"
#include "core/globalManager.h"
#include "debug/breakpointModule.h"
#include "util/uniCast.h"

// public
LuaInterpreter::LuaInterpreter(const QVariantMap &luaSession, QObject *parent)
    : QObject(parent),
      m_luaSession(luaSession),
      m_io(new IO(this)),
      m_key(new Key(this)),
      m_mouse(new Mouse(this)),
      m_string(new String(this)),
      m_ui(new Ui(this)) {
    // LuaStandard lib
    {
        m_lua.open_libraries();
        connect(m_io, &IO::writeTerminal, this, &LuaInterpreter::writeTerminal, Qt::DirectConnection);
        m_lua.set_function("print", &IO::print, m_io);
        // add workspace to search path
        sol::table package = m_lua["package"];
        const std::string currentPath = package["path"];
        const QString workspacePath = QString("%1/?.lua;%1/?/init.lua").arg(m_luaSession["workspaceUrl"].toUrl().toLocalFile());
        const QString newPath = QString("%1;%2").arg(QString::fromStdString(currentPath), workspacePath);
        package["path"] = newPath.toStdString();
    }
    // Ftp lib (instance)
    {
        m_lua.new_usertype<Ftp>(
            "Ftp",
            sol::no_constructor,
            sol::meta_function::garbage_collect, [](Ftp *) {
            },
            "login", &Ftp::login,
            "pwd", &Ftp::pwd,
            "cd", &Ftp::cd,
            "list", &Ftp::list,
            "stat", &Ftp::stat,
            "exists", &Ftp::exists,
            "mkdir", &Ftp::mkdir,
            "rmdir", &Ftp::rmdir,
            "delete", &Ftp::remove,
            "rename", &Ftp::rename,
            "download", &Ftp::download,
            "upload", &Ftp::upload,
            "quit", &Ftp::quit
        );
        auto ftp = m_lua.create_table();
        ftp.set_function("new", [this](const std::string &portName, const std::optional<int> timeout) {
            auto *obj = new Ftp(this);
            obj->init(portName, timeout);
            return obj;
        });
        m_lua["Ftp"] = ftp;
    }
    // Http lib (instance)
    {
        m_lua.new_usertype<Http>(
            "Http",
            sol::no_constructor,
            sol::meta_function::garbage_collect, [](Http *) {
            },
            "request", &Http::request,
            "stream", &Http::stream
        );
        auto http = m_lua.create_table();
        http.set_function("new", [this](const std::string &portName, const std::optional<int> timeout) {
            auto *obj = new Http(this);
            obj->init(portName, timeout);
            return obj;
        });
        m_lua["Http"] = http;
    }
    // Imap lib (instance)
    {
        m_lua.new_usertype<Imap>(
            "Imap",
            sol::no_constructor,
            sol::meta_function::garbage_collect, [](Imap *) {
            },
            "login", &Imap::login,
            "receive", &Imap::receive,
            "logout", &Imap::logout
        );
        auto imap = m_lua.create_table();
        imap.set_function("new", [this](const std::string &portName, const std::optional<int> timeout) {
            auto *obj = new Imap(this);
            obj->init(portName, timeout);
            return obj;
        });
        m_lua["Imap"] = imap;
    }
    // IO lib
    {
        auto io = m_lua["io"].get_or_create<sol::table>();
        io.set_function("speak", &IO::speak);
        m_lua["io"] = io;
    }
    // Key lib
    {
        auto key = m_lua.create_table();
        key.set_function("down", &Key::down, m_key);
        key.set_function("up", &Key::up, m_key);
        key.set_function("tap", &Key::tap, m_key);
        key.set_function("type", &Key::type);
        m_lua["key"] = key;
    }
    // ModbusAscii lib (instance)
    {
        m_lua.new_usertype<ModbusAscii>(
            "ModbusAscii",
            sol::no_constructor,
            sol::meta_function::garbage_collect, [](ModbusAscii *) {
            },
            "readCoils", &ModbusAscii::readCoils,
            "readDiscreteInputs", &ModbusAscii::readDiscreteInputs,
            "readHoldingRegisters", &ModbusAscii::readHoldingRegisters,
            "readInputRegisters", &ModbusAscii::readInputRegisters,
            "writeSingleCoil", &ModbusAscii::writeSingleCoil,
            "writeSingleRegister", &ModbusAscii::writeSingleRegister,
            "writeMultipleCoils", &ModbusAscii::writeMultipleCoils,
            "writeMultipleRegisters", &ModbusAscii::writeMultipleRegisters
        );
        auto modbusAscii = m_lua.create_table();
        modbusAscii.set_function("new", [this](const std::string &portName, const int slaveAddr, const std::optional<int> timeout) {
            auto *obj = new ModbusAscii(this);
            obj->init(portName, slaveAddr, timeout);
            return obj;
        });
        m_lua["ModbusAscii"] = modbusAscii;
    }
    // ModbusRtu lib (instance)
    {
        m_lua.new_usertype<ModbusRtu>(
            "ModbusRtu",
            sol::no_constructor,
            sol::meta_function::garbage_collect, [](ModbusRtu *) {
            },
            "readCoils", &ModbusRtu::readCoils,
            "readDiscreteInputs", &ModbusRtu::readDiscreteInputs,
            "readHoldingRegisters", &ModbusRtu::readHoldingRegisters,
            "readInputRegisters", &ModbusRtu::readInputRegisters,
            "writeSingleCoil", &ModbusRtu::writeSingleCoil,
            "writeSingleRegister", &ModbusRtu::writeSingleRegister,
            "writeMultipleCoils", &ModbusRtu::writeMultipleCoils,
            "writeMultipleRegisters", &ModbusRtu::writeMultipleRegisters
        );
        auto modbusRtu = m_lua.create_table();
        modbusRtu.set_function("new", [this](const std::string &portName, const int slaveAddr, const std::optional<int> timeout) {
            auto *obj = new ModbusRtu(this);
            obj->init(portName, slaveAddr, timeout);
            return obj;
        });
        m_lua["ModbusRtu"] = modbusRtu;
    }
    // ModbusTcp lib (instance)
    {
        m_lua.new_usertype<ModbusTcp>(
            "ModbusTcp",
            sol::no_constructor,
            sol::meta_function::garbage_collect, [](ModbusTcp *) {
            },
            "readCoils", &ModbusTcp::readCoils,
            "readDiscreteInputs", &ModbusTcp::readDiscreteInputs,
            "readHoldingRegisters", &ModbusTcp::readHoldingRegisters,
            "readInputRegisters", &ModbusTcp::readInputRegisters,
            "writeSingleCoil", &ModbusTcp::writeSingleCoil,
            "writeSingleRegister", &ModbusTcp::writeSingleRegister,
            "writeMultipleCoils", &ModbusTcp::writeMultipleCoils,
            "writeMultipleRegisters", &ModbusTcp::writeMultipleRegisters
        );
        auto modbusTcp = m_lua.create_table();
        modbusTcp.set_function("new", [this](const std::string &portName, const int transactionId, const int unitId, const std::optional<int> timeout) {
            auto *obj = new ModbusTcp(this);
            obj->init(portName, transactionId, unitId, timeout);
            return obj;
        });
        m_lua["ModbusTcp"] = modbusTcp;
    }
    // Mouse lib
    {
        auto mouse = m_lua.create_table();
        mouse.set_function("position", [] {
            const auto position = Mouse::position();
            return std::make_tuple(position.x(), position.y());
        });
        mouse.set_function("move", &Mouse::move);
        mouse.set_function("down", &Mouse::down, m_mouse);
        mouse.set_function("up", &Mouse::up, m_mouse);
        mouse.set_function("click", &Mouse::click, m_mouse);
        mouse.set_function("doubleClick", &Mouse::doubleClick, m_mouse);
        mouse.set_function("scroll", &Mouse::scroll);
        m_lua["mouse"] = mouse;
    }
    // Mqtt lib (instance)
    {
        m_lua.new_usertype<Mqtt>(
            "Mqtt",
            sol::no_constructor,
            sol::meta_function::garbage_collect, [](Mqtt *) {
            },
            "connect", &Mqtt::connect,
            "subscribe", &Mqtt::subscribe,
            "publish", &Mqtt::publish,
            "disconnect", &Mqtt::disconnect,
            "consume", &Mqtt::consume
        );
        auto mqtt = m_lua.create_table();
        mqtt.set_function("new", [this](const std::string &portName, const std::optional<int> timeout) {
            auto *obj = new Mqtt(this);
            obj->init(portName, timeout);
            return obj;
        });
        m_lua["Mqtt"] = mqtt;
    }
    // Port lib (registry + instance)
    {
        m_lua.new_usertype<Port>(
            "Port",
            sol::no_constructor,
            sol::meta_function::garbage_collect, [](Port *) {
            },
            "info", &Port::info,
            "open", &Port::open,
            "close", &Port::close,
            "clear", &Port::clear,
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
        auto port = m_lua.create_table();
        auto portType = m_lua.create_table();
        portType["SerialPort"] = PortType::SerialPort;
        portType["TcpClient"] = PortType::TcpClient;
        portType["TcpServer"] = PortType::TcpServer;
        portType["SslClient"] = PortType::SslClient;
        portType["SslServer"] = PortType::SslServer;
        portType["WebSocketClient"] = PortType::WebSocketClient;
        portType["WebSocketServer"] = PortType::WebSocketServer;
        portType["UdpSocket"] = PortType::UdpSocket;
        portType["BluetoothLe"] = PortType::BluetoothLe;
        port["Type"] = portType;
        port.set_function("list", &Port::list);
        port.set_function("create", [this](const sol::table &config) { return Port::create(config, this); });
        port.set_function("get", [this](const std::string &portName) { return Port::get(portName, this); });
        port.set_function("remove", &Port::remove);
        m_lua["Port"] = port;
    }
    // Smtp lib (instance)
    {
        m_lua.new_usertype<Smtp>(
            "Smtp",
            sol::no_constructor,
            sol::meta_function::garbage_collect, [](Smtp *) {
            },
            "authLogin", &Smtp::authLogin,
            "ehlo", &Smtp::ehlo,
            "send", &Smtp::send,
            "quit", &Smtp::quit
        );
        auto smtp = m_lua.create_table();
        smtp.set_function("new", [this](const std::string &portName, const std::optional<int> timeout) {
            auto *obj = new Smtp(this);
            obj->init(portName, timeout);
            return obj;
        });
        m_lua["Smtp"] = smtp;
    }
    // String lib (static)
    {
        auto string = m_lua["string"].get_or_create<sol::table>();
        string.set_function("toBase64", &String::toBase64);
        string.set_function("fromBase64", &String::fromBase64);
        string.set_function("toHex", &String::toHex);
        string.set_function("fromHex", &String::fromHex);
        string.set_function("toJson", &String::toJson);
        string.set_function("fromJson", &String::fromJson);
        string.set_function("hash", &String::hash);
        string.set_function("encrypt", &String::encrypt);
        string.set_function("decrypt", &String::decrypt);
        m_lua["string"] = string;
    }
    // Thread lib
    {
        sol::table thread = m_lua.create_table();
        thread.new_usertype<Channel>(
            "Channel",
            sol::no_constructor,
            "write", &Channel::write,
            "read", [](Channel &channel, const sol::this_state ts, const std::optional<int> timeout) { return channel.read(ts, timeout); },
            "peek", [](Channel &channel, const sol::this_state ts, const std::optional<int> timeout) { return channel.read(ts, timeout, true); },
            "listen", [this](const std::shared_ptr<Channel> &channel, const sol::object &fn) { listen(channel, fn); },
            "used", &Channel::used,
            "clear", &Channel::clear,
            "close", &Channel::close
        );
        thread.new_usertype<Task>(
            "Task",
            sol::no_constructor,
            "done", &Task::done,
            "result", &Task::result
        );
        thread.new_usertype<Thread>(
            "Thread",
            sol::no_constructor,
            sol::base_classes, sol::bases<Task>(),
            "id", &Thread::id,
            "stop", &Thread::stop
        );
        thread.set_function("channel", [](const std::optional<int> capacity, const std::optional<bool> overwrite) {
            return std::make_shared<Channel>(capacity, overwrite);
        });
        thread.set_function("start", [this](const sol::object &fn, const sol::variadic_args &args) {
            return Thread::start(fn, args, m_luaSession.value("documentUrl").toUrl(), m_luaSession.value("mode").value<RunMode::Value>());
        });
        thread.set_function("sleep", &Thread::sleep);
        m_lua["thread"] = thread;
    }
    // UI lib
    {
        auto ui = m_lua.create_table();
        ui.new_usertype<UiQml>(
            "Qml",
            sol::no_constructor,
            "__close", [](const UiQml &qml, const sol::object &) { qml.close(); },
            "set", &UiQml::set,
            "close", &UiQml::close
        );
        ui.set_function("qml", &Ui::qml, m_ui);
        connect(m_ui, &Ui::callbackError, m_io, &IO::stdErr);
        m_lua["ui"] = ui;
    }
}

QJsonObject LuaInterpreter::start(const std::variant<QString, Closure> &entry) {
    lua_State *L = m_lua.lua_state();
    m_io->redirect(L);
    // load session
    m_lua["session"] = &m_luaSession;
    // set hook
    if (m_luaSession.value("mode").value<RunMode::Value>() == RunMode::Run) {
        // set run hook
        lua_sethook(L, &luaRunHook, LUA_MASKCOUNT, 100);
    } else {
        m_luaSession.insert("this", QVariant::fromValue(this));
        // set debug hook
        lua_sethook(L, &luaDebugHook, LUA_MASKCALL | LUA_MASKRET | LUA_MASKLINE, 0);
    }

    sol::protected_function_result result{};
    if (const auto *script = std::get_if<QString>(&entry)) {
        const auto chunkName = ("@" + m_luaSession.value("documentUrl").toUrl().toLocalFile()).toStdString();
        result = m_lua.safe_script(script->toStdString(), sol::script_pass_on_error, chunkName);
    } else {
        m_promise.start();
        const auto chunkName = ("=" + thread()->objectName()).toStdString();
        result = std::get<Closure>(entry).call(m_lua, chunkName);
    }
    const bool valid = result.valid();
    if (valid) wait();
    for (const auto &channel: m_listeners.keys()) channel->listen({});
    m_listeners.clear();
    emit m_ui->exit();
    if (!valid) {
        const sol::error err = result;
        m_io->stdErr(QString::fromStdString(err.what()).toUtf8() + '\n');
    }
    // remove terminate hook
    lua_sethook(L, nullptr, 0, 0);
    if (std::holds_alternative<Closure>(entry)) resultSet(result);
    return m_io->finish();
}

void LuaInterpreter::stop() {
    emit quitLoop();
    emit m_ui->exit();
}

QFuture<QVariant> LuaInterpreter::future() const {
    return m_promise.future();
}

void LuaInterpreter::inputWrite(const QByteArray &data) const {
    m_io->stdIn(data);
}

void LuaInterpreter::interpreterStateSet(const InterpreterState::Value state, const QUrl &cursorUrl, const int cursorLine) {
    m_luaSession["state"] = QVariant::fromValue(state);
    if (state == InterpreterState::StepOver || state == InterpreterState::StepOut) {
        m_luaSession["baseDepth"] = m_luaSession["currentDepth"].toInt();
    } else if (state == InterpreterState::RunToCursor) {
        m_luaSession["cursorUrl"] = cursorUrl;
        m_luaSession["cursorLine"] = cursorLine;
    }
    if (state != InterpreterState::Pause) emit quitLoop();
}

void LuaInterpreter::watchExpressionsSet(const QHash<QUrl, QVariantHash> &expressions) {
    m_luaSession.insert("expressions", QVariant::fromValue(expressions));
}

void LuaInterpreter::watchValuesRefresh() {
    m_watchValuesRefresh = true;
    emit refreshWatchValues();
}

// private
void LuaInterpreter::listen(const std::shared_ptr<Channel> &channel, const sol::object &fn) {
    if (fn.get_type() == sol::type::nil) {
        if (!m_listeners.remove(channel)) return;
        channel->listen({});
    } else {
        if (fn.get_type() != sol::type::function) throw sol::error("channel:listen expects a function or nil");
        const auto callback = fn.as<sol::protected_function>();
        channel->listen([this] { emit channelReady(); });
        m_listeners.insert(channel, callback);
    }
    emit channelReady();
}

void LuaInterpreter::wait() {
    auto *worker = QThread::currentThread();
    QEventLoop loop{};
    connect(m_ui, &Ui::close, &loop, &QEventLoop::quit);
    connect(m_ui, &Ui::exit, &loop, &QEventLoop::quit);
    connect(this, &LuaInterpreter::channelReady, &loop, &QEventLoop::quit, Qt::QueuedConnection);

    // only dispatch here, never from a nested debugger event loop
    bool pending = !m_listeners.isEmpty();
    while (!worker->isInterruptionRequested() && (!m_ui->empty() || !m_listeners.isEmpty())) {
        if (pending) loop.processEvents();
        else loop.exec();
        pending = false;
        for (const auto &channel: m_listeners.keys()) {
            if (worker->isInterruptionRequested()) return;
            if (!m_listeners.contains(channel)) continue;
            const auto message = channel->read();
            if (!message.isValid()) continue;
            if (message.isNull()) {
                channel->listen({});
                m_listeners.remove(channel);
                continue;
            }
            pending = true;
            const auto fn = m_listeners.value(channel);
            try {
                const auto result = fn(Closure::restore(fn.lua_state(), message));
                if (!result.valid()) throw result.get<sol::error>();
            } catch (const sol::error &err) {
                m_io->stdErr(QByteArray("channel:listen: ") + err.what() + '\n');
                if (m_listeners.remove(channel)) channel->listen({});
            }
        }
    }
}

void LuaInterpreter::resultSet(const sol::protected_function_result &result) {
    try {
        if (QThread::currentThread()->isInterruptionRequested()) throw sol::error("terminated");
        if (!result.valid()) throw result.get<sol::error>();
        if (result.return_count() > 1) throw sol::error("expected at most one return value");
        if (result.return_count() == 0) m_promise.addResult(QVariant{});
        else m_promise.addResult(Closure::snapshot(result.get<sol::object>(), "thread result"));
    } catch (...) {
        m_promise.setException(std::current_exception());
    }
    m_promise.finish();
}

void LuaInterpreter::callStackSet(lua_State *L, lua_Debug *ar) {
    sol::state_view lua(L);
    QVariantMap &session = *lua["session"].get<QVariantMap *>();
    auto *This = qvariant_cast<LuaInterpreter *>(session["this"]);
    QVariantList frames{};
    int level = 0;
    while (lua_getstack(L, level, ar)) {
        lua_getinfo(L, "nSl", ar);
        const QUrl documentUrl = ar->source[0] == '@' ? QUrl::fromLocalFile(QString::fromUtf8(ar->source + 1)) : QUrl{};
        frames.prepend(QVariantHash{
            {"kind", QString::fromUtf8(ar->what)},
            {"documentUrl", documentUrl},
            {"name", documentUrl.isEmpty() ? QString::fromUtf8(ar->short_src) : documentUrl.fileName()},
            {"line", ar->currentline > 0 ? ar->currentline - 1 : -1},
            {"functionName", QString::fromUtf8(ar->name ? ar->name : "")}
        });
        level++;
    }
    emit This->setCallStack(This->thread()->objectName(), frames);
}

QVariantHash LuaInterpreter::watchValueGet(const sol::object &object, const QString &expression, const QSet<QString> &open, const WatchSource::Value source) {
    const auto type = object.valid() ? static_cast<LuaType::Value>(object.get_type()) : LuaType::Nil;
    QVariantHash result{{"source", QVariant::fromValue(source)}, {"type", QVariant::fromValue(type)}, {"value", object.valid() ? uni_cast<QString>(object) : QStringLiteral("nil")}};
    if (type != LuaType::Table || expression.isEmpty() || !open.contains(expression)) return result;

    // only visit children of expanded tables
    QVariantMap children{};
    // get a reference to string.format
    const sol::function format = sol::state_view(object.lua_state())["string"]["format"];
    for (const auto &[key, value]: object.as<sol::table>()) {
        const auto keyType = key.get_type();
        // build the full expression
        QString literal{};
        if (keyType == sol::type::string || keyType == sol::type::number || keyType == sol::type::boolean) {
            const auto quoted = QByteArray::fromStdString(format.call<std::string>("%q", key));
            if (quoted.isValidUtf8()) literal = QString::fromUtf8(quoted);
            else {
                // preserve binary keys across the QString round trip
                const auto bytes = QByteArray::fromStdString(key.as<std::string>());
                literal = QString::fromLatin1("\"\\x" + bytes.toHex(':').replace(":", "\\x") + '"');
            }
        }
        const auto path = literal.isEmpty() ? QString{} : expression + "[" + literal + "]";
        // format the display name
        QString display;
        if (literal.isEmpty()) {
            display = QString("[%1:0x%2]").arg(uni_cast<QString>(key)).arg(reinterpret_cast<quintptr>(key.pointer()), 0, 16);
        } else if (keyType == sol::type::string) {
            display = QString::fromStdString(key.as<std::string>());
            if (display.isEmpty()) display = literal;
        } else {
            display = "[" + QString::fromStdString(format.call<std::string>("%s", key)) + "]";
        }
        auto child = watchValueGet(value, path, open);
        child.insert("display", display);
        child.insert("expression", path);
        children.insert(path.isEmpty() ? display : path, child);
    }
    result.insert("children", children);
    return result;
}

QVariantHash LuaInterpreter::watchValuesGet(lua_State *L, lua_Debug *ar, const QUrl &documentUrl) const {
    const auto expressions = m_luaSession.value("expressions").value<QHash<QUrl, QVariantHash>>().value(documentUrl);
    if (expressions.isEmpty()) return {};
    sol::state_view lua(L);
    QHash<QString, WatchSource::Value> sources{};
    // load globals
    sol::environment env(lua, sol::create);
    for (const auto &[key, value]: lua.globals()) {
        env[key] = value;
        if (key.get_type() == sol::type::string) sources.insert(QString::fromStdString(key.as<std::string>()), WatchSource::Global);
    }
    // load upvalues
    if (lua_getinfo(L, "f", ar)) {
        for (int i = 1; const char *name = lua_getupvalue(L, -1, i); ++i) {
            if (name[0] != '(') {
                env[name] = sol::object(L, -1);
                sources.insert(QString::fromUtf8(name), WatchSource::Upvalue);
            }
            lua_pop(L, 1);
        }
        lua_pop(L, 1);
    }
    // load locals
    for (int i = 1; const char *name = lua_getlocal(L, ar, i); ++i) {
        if (name[0] != '(') {
            env[name] = sol::object(L, -1);
            sources.insert(QString::fromUtf8(name), WatchSource::Local);
        }
        lua_pop(L, 1);
    }
    // evaluate expressions
    QVariantHash results{};
    for (const auto &[expression, expanded]: expressions.asKeyValueRange()) {
        sol::object object{};
        const auto result = lua.safe_script("return " + expression.toStdString(), env, sol::script_pass_on_error);
        if (result.valid()) object = result.get<sol::object>();
        const auto source = sources.value(expression.sliced(1, expression.size() - 2), WatchSource::Expression);
        results.insert(expression, watchValueGet(object, expression, expanded.value<QSet<QString>>(), source));
    }
    return results;
}

void LuaInterpreter::watchValueSet(lua_State *L, lua_Debug *ar, const QString &expression, const QString &value, const LuaType::Value type) const {
    // push new value
    bool valid = true;
    if (type == LuaType::Nil) {
        lua_pushnil(L);
    } else if (type == LuaType::Boolean) {
        valid = value == "true" || value == "false";
        if (valid) lua_pushboolean(L, value == "true");
    } else if (type == LuaType::Number) {
        const auto integer = value.toLongLong(&valid);
        if (valid) {
            lua_pushinteger(L, integer);
        } else {
            const auto number = value.toDouble(&valid);
            if (valid) lua_pushnumber(L, number);
        }
    } else if (type == LuaType::String) {
        const auto bytes = value.toUtf8();
        lua_pushlstring(L, bytes.constData(), bytes.size());
    } else {
        m_io->stdErr(QString("\x1b[33mHot update failed\x1b[39m for %1: unsupported value type\n").arg(expression).toUtf8());
        return;
    }
    if (!valid) {
        const auto expected = type == LuaType::Number ? "a number" : "a boolean";
        m_io->stdErr(QString("\x1b[33mHot update failed\x1b[39m for %1: expected %2, got %3\n").arg(expression, expected, QDebug::toString(value)).toUtf8());
        return;
    }
    // collect frame variables for Lua assignments
    sol::state_view lua(L);
    sol::environment env(lua, sol::create);
    int upvalue = 0;
    if (lua_getinfo(L, "f", ar)) {
        for (int i = 1; const char *name = lua_getupvalue(L, -1, i); ++i) {
            env[name] = sol::object(L, -1);
            if (expression == QString::fromUtf8(name)) upvalue = i;
            lua_pop(L, 1);
        }
        lua_pop(L, 1);
    }
    int local = 0;
    for (int i = 1; const char *name = lua_getlocal(L, ar, i); ++i) {
        env[name] = sol::object(L, -1);
        if (expression == QString::fromUtf8(name)) local = i;
        lua_pop(L, 1);
    }
    const auto display = type == LuaType::String ? QDebug::toString(value) : value;
    if (local) {
        lua_setlocal(L, ar, local);
        m_io->stdOut(QString("\x1b[32mHot updated\x1b[39m: local %1 = %2\n").arg(expression, display).toUtf8());
        return;
    }
    if (upvalue) {
        lua_getinfo(L, "f", ar);
        lua_insert(L, -2);
        lua_setupvalue(L, -2, upvalue);
        lua_pop(L, 1);
        m_io->stdOut(QString("\x1b[32mHot updated\x1b[39m: upvalue %1 = %2\n").arg(expression, display).toUtf8());
        return;
    }

    // assign the field with the typed value as the chunk argument
    sol::object newValue(L, -1);
    lua_pop(L, 1);
    env[sol::metatable_key] = lua.create_table_with(sol::meta_function::new_index, +[](lua_State *state) -> int {
        return luaL_error(state, "unknown watch variable '%s'", lua_tostring(state, 2));
    });
    const auto chunk = lua.load(expression.toStdString() + " = ...", "=watch");
    if (chunk.valid()) {
        sol::protected_function assign = chunk;
        sol::set_environment(env, assign);
        const auto result = assign(newValue);
        if (result.valid()) {
            m_io->stdOut(QString("\x1b[32mHot updated\x1b[39m: field %1 = %2\n").arg(expression, display).toUtf8());
            return;
        }
        const sol::error error = result;
        m_io->stdErr(QString("\x1b[33mHot update failed\x1b[39m for %1: %2\n").arg(expression, QString::fromUtf8(error.what())).toUtf8());
    } else {
        const sol::error error = chunk;
        m_io->stdErr(QString("\x1b[33mHot update failed\x1b[39m for %1: %2\n").arg(expression, QString::fromUtf8(error.what())).toUtf8());
    }
}

void LuaInterpreter::luaRunHook(lua_State *L, lua_Debug *ar) {
    // check if thread interruption is requested
    if (QThread::currentThread()->isInterruptionRequested()) {
        luaL_error(L, "terminated");
    }
}

void LuaInterpreter::luaDebugHook(lua_State *L, lua_Debug *ar) {
    // handle pause/terminate request
    QThread *thread = QThread::currentThread();
    thread->eventDispatcher()->processEvents(QEventLoop::AllEvents);

    sol::state_view lua(L);
    QVariantMap &session = *lua["session"].get<QVariantMap *>();
    auto *This = qvariant_cast<LuaInterpreter *>(session["this"]);
    if (ar->event == LUA_HOOKCALL) {
        session["currentDepth"] = session["currentDepth"].toInt() + 1;
    } else if (ar->event == LUA_HOOKRET) {
        session["currentDepth"] = session["currentDepth"].toInt() - 1;
    } else if (ar->event == LUA_HOOKLINE) {
        // get file info
        lua_getinfo(L, "Sl", ar);
        QUrl currentUrl;
        if (ar->source[0] == '@' && ar->source[1] != '\0') {
            currentUrl = QUrl::fromLocalFile(QString::fromUtf8(ar->source + 1));
        }
        const int currentLine = ar->currentline - 1;
        // debug state machine
        const auto state = session.value("state");
        if (state == InterpreterState::Resume) {
            const auto breakpoint = g_globalManager->breakpointModuleGet()->breakpointGet(currentUrl, currentLine);
            if (breakpoint.value("enabled").toBool()) {
                // conditional breakpoint
                {
                    QString condition = breakpoint.value("condition").toString();
                    if (condition.isEmpty()) {
                        This->interpreterStateSet(InterpreterState::Pause);
                    } else {
                        const int base = lua_gettop(L);
                        if (!condition.trimmed().startsWith("return ")) condition = "return " + condition;
                        // create env table
                        sol::environment env(lua, sol::create);
                        sol::table mt = lua.create_table();
                        mt[sol::meta_function::index] = lua.globals();
                        env[sol::metatable_key] = mt;
                        // load upvalues
                        if (lua_getinfo(L, "f", ar)) {
                            const char *name = nullptr;
                            int i = 1;
                            while ((name = lua_getupvalue(L, -1, i++)) != nullptr) {
                                if (name[0] != '(') env[name] = sol::object(L, -1);
                                lua_pop(L, 1);
                            }
                            lua_pop(L, 1);
                        }
                        // load locals
                        const char *name = nullptr;
                        int i = 1;
                        while ((name = lua_getlocal(L, ar, i++)) != nullptr) {
                            if (name[0] != '(') {
                                env[name] = sol::object(L, -1);
                            }
                            lua_pop(L, 1);
                        }
                        // judge condition
                        const sol::protected_function_result condition_result = lua.safe_script(
                            condition.toStdString(),
                            env,
                            sol::script_pass_on_error
                        );
                        if (condition_result.valid()) {
                            const sol::object result = condition_result;
                            if (result.as<bool>()) This->interpreterStateSet(InterpreterState::Pause);
                        } else {
                            const sol::error err = condition_result;
                            This->m_io->stdErr(QString::fromStdString(err.what()).toUtf8() + '\n');
                        }
                        lua_settop(L, base);
                    }
                }
                // TODO: log/count
            }
        } else if (state == InterpreterState::StepOver && session["currentDepth"].toInt() <= session["baseDepth"].toInt()) This->interpreterStateSet(InterpreterState::Pause);
        else if (state == InterpreterState::StepOut && session["currentDepth"].toInt() < session["baseDepth"].toInt()) This->interpreterStateSet(InterpreterState::Pause);
        else if (state == InterpreterState::StepInto) This->interpreterStateSet(InterpreterState::Pause);
        else if (state == InterpreterState::RunToCursor && session.value("cursorUrl").toUrl() == currentUrl && session.value("cursorLine").toInt() == currentLine)
            This->interpreterStateSet(InterpreterState::Pause);
        if (session.value("state") == InterpreterState::Pause) {
            This->m_watchValuesRefresh = false;
            QEventLoop loop{};
            lua_Debug frame{};
            lua_getstack(L, 0, &frame);
            connect(This, &LuaInterpreter::quitLoop, &loop, &QEventLoop::quit);
            connect(This, &LuaInterpreter::refreshWatchValues, &loop, [&] {
                This->m_watchValuesRefresh = false;
                emit This->setWatchValues(thread->objectName(), currentUrl, This->watchValuesGet(L, &frame, currentUrl));
            });
            connect(This, &LuaInterpreter::setWatchValue, &loop, [&](const QString &expression, const QString &value, const LuaType::Value type) {
                This->watchValueSet(L, &frame, expression, value, type);
                This->watchValuesRefresh();
            });
            callStackSet(L, ar);
            if (!thread->isInterruptionRequested()) loop.exec();
            emit This->setCallStack(thread->objectName(), {});
        } else if (This->m_watchValuesRefresh) {
            This->m_watchValuesRefresh = false;
            emit This->setWatchValues(thread->objectName(), currentUrl, This->watchValuesGet(L, ar, currentUrl));
        }
    }
    if (thread->isInterruptionRequested()) luaL_error(L, "terminated");
}
