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

std::string Json::encode(const sol::object &value) {
    if (!value.valid()) throw sol::error("cannot encode nil; use json.null");
    return QJsonValue::fromVariant(uni_cast<QVariant>(value)).toJson(QJsonValue::JsonFormat::Compact).toStdString();
}

sol::object Json::decode(const sol::this_state ts, const std::string &str) {
    QJsonParseError error{};
    const auto value = QJsonValue::fromJson(QByteArrayView(str), &error);
    if (error.error != QJsonParseError::NoError) throw sol::error(QString("invalid JSON at offset %1: %2").arg(error.offset).arg(error.errorString()).toStdString());
    return uni_cast<sol::object>(ts, value.toVariant());
}
