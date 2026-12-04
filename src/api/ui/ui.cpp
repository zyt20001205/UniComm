#include "api/ui/ui.h"

#include <QEventLoop>
#include <QThread>

#include "api/ui/qml.h"

// public
Ui::Ui(QObject *parent)
    : QObject(parent) {
}

UiQml *Ui::qml(const sol::optional<std::string> &title, const std::string &path, const sol::table &handlers) {
    auto *page = new UiQml(title, path, handlers, this);
    page->open();
    return page;
}

void Ui::windowOpened() {
    ++m_windowCount;
}

void Ui::windowDestroyed() {
    if (--m_windowCount == 0) emit close();
}

void Ui::wait() const {
    if (m_windowCount == 0 || QThread::currentThread()->isInterruptionRequested()) return;
    QEventLoop loop{};
    connect(this, &Ui::close, &loop, &QEventLoop::quit);
    loop.exec();
}
