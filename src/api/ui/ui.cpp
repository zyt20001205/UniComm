#include "api/ui/ui.h"

#include "api/ui/qml.h"

// public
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
