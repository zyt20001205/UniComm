#include "document/page/webPage.h"

#include <QIcon>

#include "document/module/webviewWidget.h"

// public
WebPage::WebPage(const QJsonObject &documentConfig, const QUrl &documentUrl)
    : DocumentPage(documentUrl),
      m_webviewWidget(new WebviewWidget()) {
    setTitle(documentUrl.host());
    setIcon(QIcon(":/icon/fileTypeHttp.svg"));
    connect(m_webviewWidget, &WebviewWidget::controllerCreated, this, [this] { m_webviewWidget->navigate(m_documentUrl); });
    setWidget(m_webviewWidget);
}

void WebPage::propertySet() {
}
