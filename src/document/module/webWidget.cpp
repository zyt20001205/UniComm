#include "document/module/webWidget.h"

#include <QIcon>
#include <QVBoxLayout>

#include "document/module/webNavigationWidget.h"
#include "document/module/webviewWidget.h"

// public
WebWidget::WebWidget(const QUrl &documentUrl, QWidget *parent)
    : DocumentWidget(documentUrl, parent),
      m_webviewWidget(new WebviewWidget(this)),
      m_webNavigationWidget(new WebNavigationWidget(this)) {
    setWindowTitle(documentUrl.host());
    setWindowIcon(QIcon(":/icon/fileTypeHttp.svg"));
    connect(m_webviewWidget, &WebviewWidget::controllerCreated, this, [this] { m_webviewWidget->navigate(m_documentUrl); });

    auto *layout = new QVBoxLayout(this); // NOLINT
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_webNavigationWidget);
    layout->addWidget(m_webviewWidget);
}

void WebWidget::frontendInit() {
    m_webNavigationWidget->frontendInit(m_webviewWidget);
}
