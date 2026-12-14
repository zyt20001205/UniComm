#include "api/ui/qml.h"

#include <QQuickItem>
#include <QQuickWidget>
#include <QThread>
#include <sol/sol.hpp>

#include "api/ui/qmlBridge.h"
#include "api/ui/ui.h"
#include "core/globalManager.h"
#include "document/documentModule.h"
#include "document/page/documentPage.h"
#include "globals.h"

// public
void UiQml::open() {
    auto *worker = QThread::currentThread();
    auto *owner = static_cast<Ui *>(parent());
    QString exception{"failed to open QML page"};
    QMetaObject::invokeMethod(qApp, [this, worker, owner, names = m_handlers.keys()]() -> QString {
        if (worker->isInterruptionRequested()) return "terminated";

        auto *widget = new QQuickWidget();
        widget->setResizeMode(QQuickWidget::SizeRootObjectToView);
        connect(widget, &QObject::destroyed, this, [this] { m_handlers.clear(); });

        try {
            const auto *bridge = new UiQmlBridge(widget, names);
            connect(bridge, &UiQmlBridge::request, this, &UiQml::request);
            connect(this, &UiQml::response, bridge, &UiQmlBridge::response);
            widget->setSource(m_source);
            if (widget->status() == QQuickWidget::Error) throw std::runtime_error(widget->errors().first().toString().toStdString());
            if (!widget->rootObject()) throw std::runtime_error("QML page is not ready");
        } catch (const std::exception &error) {
            delete widget;
            return QString::fromUtf8(error.what());
        }

        QUrl url;
        url.setScheme("blank");
        url.setPath(QUuid::createUuid().toString(QUuid::WithoutBraces));
        auto *page = g_globalManager->documentModuleGet()->documentOpen(url);
        const auto title = widget->rootObject()->property("title").toString();
        page->setTitle(title.isEmpty() ? m_source.fileName() : title);
        page->setIcon(QIcon(":/icon/fileTypeLua.svg"));
        page->setWidget(widget);
        widget->setFocus(Qt::FocusReason::MouseFocusReason);
        connect(owner, &Ui::exit, page, &QWidget::close);
        connect(owner, &QObject::destroyed, page, &QWidget::close);
        connect(page, &QObject::destroyed, owner, &Ui::closed);
        m_page = page;
        return {};
    }, Qt::BlockingQueuedConnection, &exception);
    if (!exception.isEmpty()) throw sol::error(exception.toStdString());
    owner->opened();
}

void UiQml::close() const {
    QMetaObject::invokeMethod(qApp, [this] { if (m_page) m_page->close(); }, Qt::BlockingQueuedConnection);
}
