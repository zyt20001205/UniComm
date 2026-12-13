#include "runtime/luaInterpreter.h"

#include <QEventLoop>
#include <QThread>
#include <sol/sol.hpp>
#include <utility>

#include "api/concurrent/channel.h"
#include "api/concurrent/task.h"
#include "api/concurrent/thread.h"
#include "api/ftp.h"
#include "api/http.h"
#include "api/imap.h"
#include "api/io.h"
#include "api/key.h"
#include "api/modbusAscii.h"
#include "api/modbusRtu.h"
#include "api/modbusTcp.h"
#include "api/mouse.h"
#include "api/mqtt.h"
#include "api/port.h"
#include "api/smtp.h"
#include "api/string.h"
#include "api/ui/ui.h"
#include "runtime/luaDebugger.h"

// public
LuaInterpreter::LuaInterpreter(const QVariantMap &luaSession, QObject *parent)
    : QObject(parent),
      m_luaSession(luaSession) {
    m_lua.open_libraries();
    // add workspace to search path
    sol::table package = m_lua["package"];
    const std::string currentPath = package["path"];
    const QString workspacePath = QString("%1/?.lua;%1/?/init.lua").arg(m_luaSession["workspaceUrl"].toUrl().toLocalFile());
    const QString newPath = QString("%1;%2").arg(QString::fromStdString(currentPath), workspacePath);
    package["path"] = newPath.toStdString();

    Channel::bind(this);
    Ftp::bind(this);
    Http::bind(this);
    Imap::bind(this);
    m_io = IO::bind(this);
    Key::bind(this);
    ModbusAscii::bind(this);
    ModbusRtu::bind(this);
    ModbusTcp::bind(this);
    Mouse::bind(this);
    Mqtt::bind(this);
    Port::bind(this);
    Smtp::bind(this);
    String::bind(this);
    Task::bind(this);
    Thread::bind(this);
    m_ui = Ui::bind(this);
    if (m_luaSession.value("mode").value<RunMode::Value>() == RunMode::Debug) m_debugger = new LuaDebugger(m_io, this);

    connect(m_io, &IO::writeTerminal, this, &LuaInterpreter::writeTerminal, Qt::DirectConnection);
    connect(m_ui, &Ui::callbackError, m_io, &IO::stdErr);
}

QJsonObject LuaInterpreter::start(std::optional<Job> &job) {
    lua_State *L = m_lua.lua_state();
    m_io->redirect(L);
    // load session
    m_lua["session"] = &m_luaSession;
    if (m_debugger) m_debugger->attach(L);
    else lua_sethook(L, &luaRunHook, LUA_MASKCOUNT, 100);

    const bool resident = !job.has_value();
    sol::protected_function_result result{};
    if (!resident) result = taskRun(job.value());
    const bool valid = resident || result.valid();
    if (valid) wait(resident);
    for (const auto &channel: m_listeners.keys()) channel->listen({});
    m_listeners.clear();
    emit m_ui->exit();
    if (!valid) {
        const sol::error err = result;
        m_io->stdErr(QString::fromStdString(err.what()).toUtf8() + '\n');
    }
    // remove terminate hook
    lua_sethook(L, nullptr, 0, 0);
    const auto output = m_io->finish();
    if (!resident) {
        auto &[entry, promise] = job.value();
        if (std::holds_alternative<Closure>(entry)) {
            resultSet(promise, result);
        } else {
            promise.addResult(output);
            promise.finish();
        }
    }
    return output;
}

void LuaInterpreter::invoke(Job job) {
    QMetaObject::invokeMethod(this, [this, job = std::move(job)]() mutable {
        if (QThread::currentThread()->isInterruptionRequested()) return;
        resultSet(job.promise, taskRun(job));
    }, Qt::QueuedConnection);
}

void LuaInterpreter::stop() {
    thread()->requestInterruption();
    if (m_debugger) m_debugger->wake();
    QMetaObject::invokeMethod(m_ui, &Ui::exit, Qt::QueuedConnection);
}

void LuaInterpreter::inputWrite(const QByteArray &data) const {
    m_io->stdIn(data);
}

void LuaInterpreter::listen(const std::shared_ptr<Channel> &channel, const sol::object &fn) {
    if (fn.get_type() == sol::type::nil) {
        if (!m_listeners.remove(channel)) return;
        channel->listen({});
    } else {
        if (fn.get_type() != sol::type::function) throw sol::error("channel:listen expects a function or nil");
        const auto callback = fn.as<sol::protected_function>();
        channel->listen([this] { emit workReady(); });
        m_listeners.insert(channel, callback);
    }
    emit workReady();
}

// private
void LuaInterpreter::wait(const bool resident) {
    const auto *worker = QThread::currentThread();
    QEventLoop loop{};
    connect(m_ui, &Ui::close, &loop, &QEventLoop::quit);
    connect(m_ui, &Ui::exit, &loop, &QEventLoop::quit);
    connect(this, &LuaInterpreter::workReady, &loop, &QEventLoop::quit, Qt::QueuedConnection);

    bool pending = !m_listeners.isEmpty();
    while (!worker->isInterruptionRequested() && (resident || !m_ui->empty() || !m_listeners.isEmpty())) {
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

sol::protected_function_result LuaInterpreter::taskRun(const Job &job) {
    if (const auto *script = std::get_if<QString>(&job.entry)) {
        const auto path = m_luaSession.value("documentUrl").toUrl().toLocalFile();
        const auto chunkName = (path.isEmpty() ? "=" + thread()->objectName() : "@" + path).toStdString();
        return m_lua.safe_script(script->toStdString(), sol::script_pass_on_error, chunkName);
    }
    const auto chunkName = ("=" + thread()->objectName()).toStdString();
    return std::get<Closure>(job.entry).call(m_lua, chunkName);
}

void LuaInterpreter::resultSet(QPromise<QVariant> &promise, const sol::protected_function_result &result) {
    try {
        if (QThread::currentThread()->isInterruptionRequested()) throw sol::error("terminated");
        if (!result.valid()) throw result.get<sol::error>();
        if (result.return_count() > 1) throw sol::error("expected at most one return value");
        if (result.return_count() == 0) promise.addResult(QVariant{});
        else promise.addResult(Closure::snapshot(result.get<sol::object>(), "thread result"));
    } catch (...) {
        promise.setException(std::current_exception());
    }
    promise.finish();
}

void LuaInterpreter::luaRunHook(lua_State *L, lua_Debug *ar) {
    // check if thread interruption is requested
    if (QThread::currentThread()->isInterruptionRequested()) {
        luaL_error(L, "terminated");
    }
}
