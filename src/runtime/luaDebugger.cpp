#include "runtime/luaDebugger.h"

#include <QThread>
#include <sol/sol.hpp>
#include <utility>

#include "globals.h"
#include "api/io.h"
#include "core/globalManager.h"
#include "debug/breakpointModule.h"
#include "util/uniCast.h"

// public
LuaDebugger::LuaDebugger(IO *io, QObject *parent)
    : QObject(parent),
      m_io(io) {
}

void LuaDebugger::attach(lua_State *L) {
    *static_cast<LuaDebugger **>(lua_getextraspace(L)) = this;
    lua_sethook(L, &hook, LUA_MASKCALL | LUA_MASKRET | LUA_MASKLINE, 0);
}

void LuaDebugger::wake() {
    const QMutexLocker locker(&m_debugMutex);
    m_debugCondition.wakeOne();
}

void LuaDebugger::stateSet(const InterpreterState::Value state, const QUrl &cursorUrl, const int cursorLine) {
    const QMutexLocker locker(&m_debugMutex);
    m_state = state;
    if (state == InterpreterState::StepOver || state == InterpreterState::StepOut) m_baseDepth = m_currentDepth;
    if (state == InterpreterState::RunToCursor) {
        m_cursorUrl = cursorUrl;
        m_cursorLine = cursorLine;
    }
    m_debugCondition.wakeOne();
}

void LuaDebugger::watchExpressionsSet(const QHash<QUrl, QVariantHash> &expressions) {
    const QMutexLocker locker(&m_debugMutex);
    m_expressions = expressions;
}

void LuaDebugger::watchValuesRefresh() {
    const QMutexLocker locker(&m_debugMutex);
    m_watchValuesRefresh = true;
    m_debugCondition.wakeOne();
}

void LuaDebugger::watchValueSet(const QString &expression, const QString &value, const LuaType::Value type) {
    const QMutexLocker locker(&m_debugMutex);
    if (m_state != InterpreterState::Pause) return;
    m_watchEdits.append(WatchEdit{.expression = expression, .value = value, .type = type});
    m_watchValuesRefresh = true;
    m_debugCondition.wakeOne();
}

// private
void LuaDebugger::hook(lua_State *L, lua_Debug *ar) {
    auto *debugger = *static_cast<LuaDebugger **>(lua_getextraspace(L));
    if (ar->event == LUA_HOOKLINE) {
        debugger->line(L, ar);
    } else if (ar->event == LUA_HOOKCALL || ar->event == LUA_HOOKRET) {
        const QMutexLocker locker(&debugger->m_debugMutex);
        debugger->m_currentDepth += ar->event == LUA_HOOKCALL ? 1 : -1;
    }
    if (QThread::currentThread()->isInterruptionRequested()) luaL_error(L, "terminated");
}

void LuaDebugger::line(lua_State *L, lua_Debug *ar) {
    lua_getinfo(L, "Sl", ar);
    const auto documentUrl = ar->source[0] == '@' ? QUrl::fromLocalFile(QString::fromUtf8(ar->source + 1)) : QUrl{};
    const int currentLine = ar->currentline - 1;
    auto *worker = QThread::currentThread();

    bool checkBreakpoint{};
    {
        const QMutexLocker locker(&m_debugMutex);
        if (m_state == InterpreterState::Resume) checkBreakpoint = true;
        else if (m_state == InterpreterState::StepOver && m_currentDepth <= m_baseDepth) m_state = InterpreterState::Pause;
        else if (m_state == InterpreterState::StepOut && m_currentDepth < m_baseDepth) m_state = InterpreterState::Pause;
        else if (m_state == InterpreterState::StepInto) m_state = InterpreterState::Pause;
        else if (m_state == InterpreterState::RunToCursor && m_cursorUrl == documentUrl && m_cursorLine == currentLine) m_state = InterpreterState::Pause;
    }

    const bool hit = checkBreakpoint && breakpointHit(L, ar, documentUrl, currentLine);
    bool paused;
    {
        const QMutexLocker locker(&m_debugMutex);
        if (hit && m_state == InterpreterState::Resume) m_state = InterpreterState::Pause;
        paused = m_state == InterpreterState::Pause;
        if (!paused && !m_watchValuesRefresh) return;
    }
    if (paused) callStackSet(L);

    // only the interpreter thread may read or modify the current Lua frame
    while (true) {
        QList<WatchEdit> edits{};
        QVariantHash expressions{};
        {
            const QMutexLocker locker(&m_debugMutex);
            if (worker->isInterruptionRequested()) break;
            if (!m_watchValuesRefresh) {
                if (m_state != InterpreterState::Pause) break;
                m_debugCondition.wait(&m_debugMutex);
                continue;
            }
            m_watchValuesRefresh = false;
            edits = std::exchange(m_watchEdits, {});
            expressions = m_expressions.value(documentUrl);
        }
        for (const auto &edit: edits) watchValueApply(L, ar, edit);
        emit setWatchValues(worker->objectName(), documentUrl, watchValuesGet(L, ar, expressions));
        if (!paused) return;
    }
    if (paused) emit setCallStack(worker->objectName(), {});
}

bool LuaDebugger::breakpointHit(lua_State *L, lua_Debug *ar, const QUrl &documentUrl, const int line) const {
    const auto breakpoint = g_globalManager->breakpointModuleGet()->breakpointGet(documentUrl, line);
    if (!breakpoint.value("enabled").toBool()) return false;
    auto condition = breakpoint.value("condition").toString();
    if (condition.isEmpty()) return true;
    if (!condition.trimmed().startsWith("return ")) condition = "return " + condition;

    sol::state_view lua(L);
    sol::environment env(lua, sol::create, lua.globals());
    // load upvalues
    if (lua_getinfo(L, "f", ar)) {
        for (int i = 1; const char *name = lua_getupvalue(L, -1, i); ++i) {
            if (name[0] != '(') env[name] = sol::object(L, -1);
            lua_pop(L, 1);
        }
        lua_pop(L, 1);
    }
    // load locals
    for (int i = 1; const char *name = lua_getlocal(L, ar, i); ++i) {
        if (name[0] != '(') env[name] = sol::object(L, -1);
        lua_pop(L, 1);
    }
    const auto result = lua.safe_script(condition.toStdString(), env, sol::script_pass_on_error);
    if (!result.valid()) {
        const sol::error error = result;
        m_io->stdErr(QString::fromStdString(error.what()).toUtf8() + '\n');
        return false;
    }
    const sol::object value = result;
    return value.as<bool>();
}

void LuaDebugger::callStackSet(lua_State *L) {
    lua_Debug frame{};
    QVariantList frames{};
    int level = 0;
    while (lua_getstack(L, level, &frame)) {
        lua_getinfo(L, "nSl", &frame);
        const QUrl documentUrl = frame.source[0] == '@' ? QUrl::fromLocalFile(QString::fromUtf8(frame.source + 1)) : QUrl{};
        frames.prepend(QVariantHash{
            {"kind", QString::fromUtf8(frame.what)},
            {"documentUrl", documentUrl},
            {"name", documentUrl.isEmpty() ? QString::fromUtf8(frame.short_src) : documentUrl.fileName()},
            {"line", frame.currentline > 0 ? frame.currentline - 1 : -1},
            {"functionName", QString::fromUtf8(frame.name ? frame.name : "")}
        });
        level++;
    }
    emit setCallStack(thread()->objectName(), frames);
}

QVariantHash LuaDebugger::watchValueGet(const sol::object &object, const QString &expression, const QSet<QString> &open, const WatchSource::Value source) {
    const auto type = object.valid() ? static_cast<LuaType::Value>(object.get_type()) : LuaType::Nil;
    QVariantHash result{
        {"source", QVariant::fromValue(source)}, {"type", QVariant::fromValue(type)}, {"value", object.valid() ? uni_cast<QString>(object) : QStringLiteral("nil")}
    };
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

QVariantHash LuaDebugger::watchValuesGet(lua_State *L, lua_Debug *ar, const QVariantHash &expressions) {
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
        results.insert(expression, watchValueGet(object, expression, expanded.value<QSet<QString> >(), source));
    }
    return results;
}

void LuaDebugger::watchValueApply(lua_State *L, lua_Debug *ar, const WatchEdit &edit) const {
    const auto &[expression, value, type] = edit;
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
