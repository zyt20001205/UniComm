#include "api/json.h"

#include "runtime/luaInterpreter.h"
#include "util/uniCast.h"

// public
void Json::bind(LuaInterpreter *interpreter) {
    auto &lua = interpreter->luaGet();
    auto json = lua.create_table();
    json["null"] = null();
    json.set_function("encode", &Json::encode);
    json.set_function("decode", &Json::decode);
    lua["json"] = json;
}

sol::lightuserdata_value Json::null() {
    static char marker{};
    return sol::lightuserdata_value(&marker);
}

std::string Json::encode(const sol::table &value) {
    const auto json = QJsonDocument::fromVariant(uni_cast<QVariant>(sol::object(value))).toJson(QJsonDocument::Compact);
    return {json.constData(), static_cast<std::string::size_type>(json.size())};
}

sol::table Json::decode(const sol::this_state ts, const std::string &str) {
    QJsonParseError error{};
    const auto document = QJsonDocument::fromJson(QByteArray::fromStdString(str), &error);
    if (error.error != QJsonParseError::NoError) throw sol::error(QString("invalid JSON at offset %1: %2").arg(error.offset).arg(error.errorString()).toStdString());
    return uni_cast<sol::object>(ts, document.toVariant()).as<sol::table>();
}
