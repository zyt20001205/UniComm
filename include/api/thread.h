#ifndef UNICOMM_THREAD_H
#define UNICOMM_THREAD_H

#include <QCborArray>
#include <QPointer>
#include <sol/bytecode.hpp>
#include <sol/forward.hpp>
#include <string>

#include "types/runtimeTypes.h"

class QUrl;
class LuaInterpreter;

class Task final {
public:
    Task(QString threadId, QPointer<LuaInterpreter> interpreter);

    [[nodiscard]] std::string id() const;

    void stop() const;

private:
    QString m_threadId{};
    QPointer<LuaInterpreter> m_interpreter{};
};

class Thread final {
public:
    [[nodiscard]] static Task start(const sol::object &fn, const QUrl &documentUrl, RunMode::Value mode);

    static void sleep(int ms);
};

class LuaClosure final {
public:
    explicit LuaClosure(const sol::object &fn);

    [[nodiscard]] sol::protected_function_result call(sol::state_view &lua, const std::string &chunkName) const;

private:
    [[nodiscard]] static QCborValue snapshot(const sol::object &value, const std::string &label, int depth = 0);

    [[nodiscard]] static sol::object restore(sol::state_view lua, const QCborValue &value);

    static constexpr int MAX_DEPTH = 100;
    sol::bytecode m_bytecode{};
    QCborArray m_captures{};
    int m_envSlot = 0;
};

#endif //UNICOMM_THREAD_H
