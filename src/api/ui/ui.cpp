#include "api/ui/ui.h"

#include <sol/utility/is_integer.hpp>

#include "api/ui/qml.h"
#include "api/ui/web.h"
#include "runtime/luaInterpreter.h"

// public
Ui *Ui::bind(LuaInterpreter *interpreter) {
    auto &lua = interpreter->luaGet();
    auto *obj = new Ui(interpreter);
    auto ui = lua.create_table();
    ui.new_usertype<UiQml>(
        "Qml",
        sol::no_constructor,
        "__close", [](const UiQml &qml, const sol::object &) { qml.close(); },
        "close", &UiQml::close
    );
    ui.new_usertype<UiWeb>(
        "Web",
        sol::no_constructor,
        "__close", [](const UiWeb &web, const sol::object &) { web.close(); },
        "close", &UiWeb::close
    );
    ui.set_function("qml", &Ui::qml, obj);
    ui.set_function("web", &Ui::web, obj);
    lua["ui"] = ui;
    return obj;
}

Ui::Ui(QObject *parent)
    : QObject(parent) {
}

UiQml *Ui::qml(const std::string &path, const sol::table &handlers) {
    auto *page = new UiQml(path, handlers, this);
    page->open();
    return page;
}

UiWeb *Ui::web(const std::string &path, const sol::table &handlers, const std::optional<sol::table> &options) {
    WebOptions _options{};
    if (options) {
        const auto _lan = options.value().get<sol::object>("lan");
        const auto _port = options.value().get<sol::object>("port");
        if (_lan.valid()) {
            if (_lan.get_type() != sol::type::boolean) throw sol::error("lan must be a boolean");
            _options.lan = _lan.as<bool>();
        }
        if (_port.valid()) {
            if (!sol::utility::is_integer(_port)) throw sol::error("port must be an integer");
            const auto port = _port.as<lua_Integer>();
            if (port < 0 || port > 65535) throw sol::error("port must be between 0 and 65535");
            _options.port = static_cast<quint16>(port);
        }
    }
    auto *page = new UiWeb(path, handlers, this);
    page->open(_options);
    return page;
}

void Ui::opened() {
    ++m_windowCount;
}

void Ui::closed() {
    if (--m_windowCount == 0) emit close();
}
