#include "api/ui/ui.h"

#include <sol/utility/is_integer.hpp>
#include <sol/variadic_args.hpp>

#include "api/io.h"
#include "api/ui/web.h"
#include "runtime/luaInterpreter.h"

// public
void Ui::bind(LuaInterpreter *interpreter) {
    auto &lua = interpreter->luaGet();
    auto *obj = new Ui(interpreter);
    auto ui = lua.create_table();
    ui.new_usertype<UiWeb>(
        "Web",
        sol::no_constructor,
        "__close", [](const UiWeb &web, const sol::object &) { web.close(); },
        "close", &UiWeb::close,
        "notify", &UiWeb::notify
    );
    ui.set_function("web", &Ui::web, obj);
    lua["ui"] = ui;
}

Ui::Ui(LuaInterpreter *interpreter)
    : QObject(interpreter) {
    connect(this, &Ui::stdOut, interpreter->ioGet(), &IO::stdOut);
    connect(this, &Ui::stdErr, interpreter->ioGet(), &IO::stdErr);
    connect(interpreter, &LuaInterpreter::exit, this, &Ui::exit);
    if (!interpreter->resident()) connect(this, &Ui::close, interpreter, &LuaInterpreter::quit);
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
