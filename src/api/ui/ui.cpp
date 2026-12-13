#include "api/ui/ui.h"

#include "api/ui/qml.h"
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
        "set", &UiQml::set,
        "close", &UiQml::close
    );
    ui.set_function("qml", &Ui::qml, obj);
    lua["ui"] = ui;
    return obj;
}

Ui::Ui(QObject *parent)
    : QObject(parent) {
}

UiQml *Ui::qml(const std::optional<std::string> &title, const std::string &path, const sol::table &handlers) {
    auto *page = new UiQml(title, path, handlers, this);
    page->open();
    return page;
}

void Ui::opened() {
    ++m_windowCount;
}

void Ui::closed() {
    if (--m_windowCount == 0) emit close();
}
