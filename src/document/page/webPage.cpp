#include "document/page/webPage.h"

#include <QIcon>
#include <QVBoxLayout>

#include "document/module/webNavigationWidget.h"
#include "document/module/webviewWidget.h"

// public
WebPage::WebPage(const QJsonObject &documentConfig, const QUrl &documentUrl)
    : DocumentPage(documentUrl),
      m_webviewWidget(new WebviewWidget()),
      m_webNavigationWidget(new WebNavigationWidget()) {
    setTitle(documentUrl.host());
    setIcon(QIcon(":/icon/fileTypeHttp.svg"));
    connect(m_webviewWidget, &WebviewWidget::controllerCreated, this, [this] { m_webviewWidget->navigate(m_documentUrl); });

    auto *widget = new QWidget(); // NOLINT
    auto *layout = new QVBoxLayout(widget); // NOLINT
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_webNavigationWidget);
    layout->addWidget(m_webviewWidget);
    setWidget(widget);
}

void WebPage::frontendInit() const {
    m_webNavigationWidget->frontendInit(m_webviewWidget);
}
