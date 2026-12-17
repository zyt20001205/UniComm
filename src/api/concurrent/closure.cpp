#include "api/concurrent/closure.h"

#include <cstddef>
#include <memory>
#include <sol/sol.hpp>
#include <sol/utility/is_integer.hpp>

#include "api/concurrent/channel.h"
#include "api/json.h"

Closure::Closure(const sol::object &fn, const sol::variadic_args &args, const std::string &label)
    : Closure(fn, label, 0) {
    for (const sol::object &arg: args) m_args.append(snapshot(arg, "argument " + std::to_string(m_args.size() + 1)));
}

Closure::Closure(const sol::object &fn, const std::string &label, const int depth) {
    if (fn.get_type() != sol::type::function) throw sol::error(label + " expects a Lua function");
    const auto function = fn.as<sol::protected_function>();
    auto *L = function.lua_state();
    const auto frame = sol::stack::push_pop(function);
    const int functionIndex = frame.index_of(function);
    if (lua_iscfunction(L, functionIndex)) throw sol::error(label + " cannot copy a C function");

    m_bytecode = function.dump();
    for (int slot = 1; const char *name = lua_getupvalue(L, functionIndex, slot); ++slot) {
        const auto value = sol::stack::pop<sol::object>(L);
        const sol::string_view captureName(name);
        if (captureName == "(no name)") throw sol::error(label + " cannot copy unnamed captures");
        if (captureName == "_ENV") {
            const auto globals = sol::state_view(L).globals();
            const auto globalFrame = sol::stack::push_pop(globals);
            const auto captureFrame = sol::stack::push_pop(value);
            if (!lua_rawequal(L, -1, -2)) throw sol::error(label + " cannot copy a custom environment");
            m_captures.append(QVariant::fromValue(Environment{}));
            continue;
        }
        m_captures.append(snapshot(value, name, depth));
    }
}

sol::protected_function Closure::load(sol::state_view lua, const std::string &chunkName) const {
    auto *L = lua.lua_state();
    if (!lua_checkstack(L, static_cast<int>(m_args.size()) + LUA_MINSTACK)) throw sol::error("not enough stack space to load closure");
    const auto loaded = lua.load_buffer(m_bytecode.data(), m_bytecode.size(), chunkName, sol::load_mode::binary);
    if (!loaded.valid()) throw loaded.get<sol::error>();

    // loading sets the first upvalue to globals even when it is not _ENV
    int slot = 0;
    for (const auto &value: m_captures) {
        if (get_if<Environment>(&value)) lua.globals().push(); // NOLINT
        else restore(lua, value).push(); // NOLINT
        lua_setupvalue(L, loaded.stack_index(), ++slot);
    }
    return loaded.get<sol::protected_function>();
}

sol::protected_function_result Closure::call(sol::state_view &lua, const std::string &chunkName) const {
    try {
        const auto fn = load(lua, chunkName);
        QList<sol::object> args{};
        args.reserve(m_args.size());
        for (const auto &arg: m_args) args.append(restore(lua, arg));
        return fn(sol::as_args(args));
    } catch (const sol::error &error) {
        auto *L = lua.lua_state();
        lua_pushstring(L, error.what());
        return {L, lua_gettop(L), 0, 1, sol::call_status::runtime};
    }
}

QVariant Closure::snapshot(const sol::object &value, const std::string &label, const int depth) {
    const auto type = value.get_type();
    if (type == sol::type::table || type == sol::type::function) {
        if (depth == MAX_DEPTH) throw sol::error(label + " contains cyclic or too deeply nested data");
        if (depth == 0 && !lua_checkstack(value.lua_state(), MAX_DEPTH * 2 + LUA_MINSTACK)) throw sol::error("not enough stack space to copy " + label);
    }
    switch (type) {
        case sol::type::nil:
            return {};
        case sol::type::lightuserdata:
            if (value.as<void *>() == Json::null()) return QVariant::fromValue(nullptr);
            break;
        case sol::type::boolean:
            return value.as<bool>();
        case sol::type::number:
            if (sol::utility::is_integer(value)) return value.as<lua_Integer>();
            return value.as<double>();
        case sol::type::string: {
            const auto bytes = value.as<std::string>();
            return QByteArray::fromStdString(bytes);
        }
        case sol::type::function:
            return QVariant::fromValue(Closure(value, label, depth + 1));
        case sol::type::table: {
            const auto table = value.as<sol::table>();
            if (table.get<sol::object>(sol::metatable_key).valid()) throw sol::error(label + " contains a table with a metatable");
            Table result{};
            for (const auto &[key, element]: table) {
                if (key.get_type() != sol::type::string && !sol::utility::is_integer(key)) throw sol::error(label + " must use string or integer table keys");
                result.emplaceBack(snapshot(key, label, depth + 1), snapshot(element, label, depth + 1));
            }
            return QVariant::fromValue(std::move(result));
        }
        case sol::type::userdata:
            if (value.is<std::shared_ptr<Channel> >()) return QVariant::fromValue(value.as<std::shared_ptr<Channel> >());
            break;
        default:
            break;
    }
    throw sol::error(label + " cannot copy Lua " + lua_typename(value.lua_state(), static_cast<int>(type)));
}

sol::object Closure::restore(sol::state_view lua, const QVariant &value) {
    if (!value.isValid()) return sol::make_object(lua, sol::nil);
    if (get_if<std::nullptr_t>(&value)) return sol::make_object(lua, Json::null());
    if (const auto *v = get_if<bool>(&value)) return sol::make_object(lua, *v);
    if (const auto *v = get_if<qint64>(&value)) return sol::make_object(lua, *v);
    if (const auto *v = get_if<double>(&value)) return sol::make_object(lua, *v);
    if (const auto *v = get_if<QByteArray>(&value)) return sol::make_object(lua, v->toStdString());
    if (const auto *fn = get_if<Closure>(&value)) return sol::make_object(lua, fn->load(lua, "=(closure)"));
    if (const auto *entries = get_if<Table>(&value)) {
        auto table = lua.create_table();
        for (const auto &[key, element]: *entries) table.raw_set(restore(lua, key), restore(lua, element));
        return sol::make_object(lua, table);
    }
    if (const auto *channel = get_if<std::shared_ptr<Channel> >(&value)) return sol::make_object(lua, *channel);
    throw sol::error("invalid thread snapshot");
}
