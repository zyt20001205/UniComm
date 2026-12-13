#ifndef UNICOMM_LUAINTERPRETER_H
#define UNICOMM_LUAINTERPRETER_H

#include <QUrl>
#include <memory>
#include <optional>
#include <sol/protected_function.hpp>
#include <sol/state.hpp>

#include "api/concurrent/task.h"
#include "types/runtimeTypes.h"

class Channel;
class QJsonObject;
class IO;
class LuaDebugger;
class Ui;

class LuaInterpreter final : public QObject {
    Q_OBJECT

public:
    explicit LuaInterpreter(const QVariantMap &luaSession, QObject *parent = nullptr);

    [[nodiscard]] sol::state &luaGet() { return m_lua; }

    [[nodiscard]] const QVariantMap &sessionGet() const { return m_luaSession; }

    [[nodiscard]] LuaDebugger *debuggerGet() const { return m_debugger; }

    [[nodiscard]] QJsonObject start(std::optional<Job> &job);

    void invoke(Job job);

    void stop();

    void inputWrite(const QByteArray &data) const;

    void listen(const std::shared_ptr<Channel> &channel, const sol::object &fn);

signals:
    void writeTerminal(const QString &id, const QByteArray &data);

    void workReady();

private:
    void wait(bool resident);

    [[nodiscard]] sol::protected_function_result taskRun(const Job &job);

    static void resultSet(QPromise<QVariant> &promise, const sol::protected_function_result &result);

    static void luaRunHook(lua_State *L, lua_Debug *ar);

    sol::state m_lua{};
    QHash<std::shared_ptr<Channel>, sol::protected_function> m_listeners{};
    QVariantMap m_luaSession{};
    LuaDebugger *m_debugger{};
    IO *m_io{};
    Ui *m_ui{};
};

#endif //UNICOMM_LUAINTERPRETER_H
