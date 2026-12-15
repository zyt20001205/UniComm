#include "api/ui/web.h"

#include <sol/sol.hpp>

#include "api/ui/ui.h"
#include "api/ui/webBridge.h"
#include "core/globalManager.h"
#include "document/documentModule.h"
#include "document/module/webviewWidget.h"
#include "document/page/webPage.h"
#include "globals.h"

// public
void UiWeb::open(const WebOptions &options) {
    auto *worker = QThread::currentThread();
    auto *owner = static_cast<Ui *>(parent());
    QString exception{"failed to open web page"};
    QMetaObject::invokeMethod(qApp, [this, worker, owner, names = m_handlers.keys(), options]() -> QString {
        if (worker->isInterruptionRequested()) return "terminated";

        UiWebBridge *bridge;
        try {
            bridge = new UiWebBridge(m_source, names, options);
            connect(bridge, &UiWebBridge::request, this, &UiWeb::request);
            connect(this, &UiWeb::response, bridge, &UiWebBridge::response);
        } catch (const std::exception &error) {
            return QString::fromUtf8(error.what());
        }

        auto *page = qobject_cast<WebPage *>(g_globalManager->documentModuleGet()->documentOpen(bridge->url()));
        bridge->setParent(page);
        if (options.lan) emit stdOut("LAN: " + bridge->url().toEncoded() + '\n');
        connect(page->handler(), &WebviewWidget::documentTitleChanged, page, [page](const QString &title) { page->setTitle(title); });
        connect(page->handler(), &WebviewWidget::stdOut, this, &UiWeb::stdOut);
        connect(page->handler(), &WebviewWidget::stdErr, this, &UiWeb::stdErr);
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
