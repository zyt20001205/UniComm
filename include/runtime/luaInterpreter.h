#ifndef UNICOMM_LUAINTERPRETER_H
#define UNICOMM_LUAINTERPRETER_H

#include <QUrl>
#include <optional>
#include <sol/state.hpp>

#include "api/concurrent/task.h"
#include "types/runtimeTypes.h"

class QEventLoop;
class QJsonObject;
class IO;
class LuaDebugger;

class LuaInterpreter final : public QObject {
    Q_OBJECT

public:
    explicit LuaInterpreter(const QVariantMap &luaSession, bool resident, QObject *parent = nullptr);

    [[nodiscard]] sol::state &luaGet() { return m_lua; }

    [[nodiscard]] const QVariantMap &sessionGet() const { return m_luaSession; }

    [[nodiscard]] bool resident() const { return m_resident; }

    [[nodiscard]] LuaDebugger *debuggerGet() const { return m_debugger; }

    [[nodiscard]] IO *ioGet() const { return m_io; }

    [[nodiscard]] QJsonObject start(std::optional<Job> &job);

    void exec() const;

    void quit() const;

    void invoke(Job job);

    void stop();

    void inputWrite(const QByteArray &data) const;

signals:
    void writeTerminal(const QString &id, const QByteArray &data);

    void exit();

private:
    [[nodiscard]] sol::protected_function_result taskRun(const Job &job);

    static void resultSet(QPromise<QVariant> &promise, const sol::protected_function_result &result);

    static void luaRunHook(lua_State *L, lua_Debug *ar);

    sol::state m_lua{};
    QVariantMap m_luaSession{};
    const bool m_resident;
    QEventLoop *m_loop{};
    LuaDebugger *m_debugger{};
    IO *m_io{};
};

#endif //UNICOMM_LUAINTERPRETER_H
