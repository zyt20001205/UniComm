#ifndef UNICOMM_JSON_H
#define UNICOMM_JSON_H

#include <sol/types.hpp>
#include <string>

class LuaInterpreter;

class Json final {
public:
    static void bind(LuaInterpreter *interpreter);

    [[nodiscard]] static sol::lightuserdata_value null();

    [[nodiscard]] static std::string encode(const sol::object &value);

    [[nodiscard]] static sol::object decode(sol::this_state ts, const std::string &str);
};

#endif //UNICOMM_JSON_H
