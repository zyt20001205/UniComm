#include "document/module/webNavigationWidget.h"

#include "core/globalManager.h"
#include "document/module/webviewWidget.h"

// public
WebNavigationWidget::WebNavigationWidget(QWidget *parent)
    : QQuickWidget(g_globalManager->engineGet(), parent) {
    setFixedHeight(40);
}

void WebNavigationWidget::frontendInit(WebviewWidget *webviewWidget) {
    setInitialProperties({{"webviewWidget", QVariant::fromValue(webviewWidget)}});
    setResizeMode(SizeRootObjectToView);
    setSource(QUrl("qrc:/qml/document/module/webNavigationWidget.qml"));
}
