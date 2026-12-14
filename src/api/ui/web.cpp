#include "api/ui/web.h"

#include <sol/sol.hpp>

#include "api/ui/ui.h"
#include "api/ui/webBridge.h"
#include "core/globalManager.h"
#include "document/documentModule.h"
#include "document/page/documentPage.h"
#include "globals.h"

// public
void UiWeb::open() {
    auto *worker = QThread::currentThread();
    auto *owner = static_cast<Ui *>(parent());
    QString exception{"failed to open web page"};
    QMetaObject::invokeMethod(qApp, [this, worker, owner]() -> QString {
        if (worker->isInterruptionRequested()) return "terminated";

        UiWebBridge *bridge;
        try {
            bridge = new UiWebBridge(m_source);
        } catch (const std::exception &error) {
            return QString::fromUtf8(error.what());
        }

        auto *page = g_globalManager->documentModuleGet()->documentOpen(bridge->url());
        bridge->setParent(page);
        page->setTitle(m_title);
        connect(owner, &Ui::exit, page, &QWidget::close);
        connect(owner, &QObject::destroyed, page, &QWidget::close);
        connect(page, &QObject::destroyed, this, [this] { m_handlers.clear(); });
        connect(page, &QObject::destroyed, owner, &Ui::closed);
        m_page = page;
        return {};
    }, Qt::BlockingQueuedConnection, &exception);
    if (!exception.isEmpty()) throw sol::error(exception.toStdString());
    owner->opened();
}

void UiWeb::close() const {
    QMetaObject::invokeMethod(qApp, [this] { if (m_page) m_page->close(); }, Qt::BlockingQueuedConnection);
}
