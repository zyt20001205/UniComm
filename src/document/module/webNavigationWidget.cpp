#include "document/module/webNavigationWidget.h"

#include "core/globalManager.h"

// public
WebNavigationWidget::WebNavigationWidget(QWidget *parent)
    : QQuickWidget(g_globalManager->engineGet(), parent) {
    setFixedHeight(40);
}

void WebNavigationWidget::propertySet(const QUrl &documentUrl) {
    setInitialProperties({{"documentUrl", documentUrl}});
    setResizeMode(SizeRootObjectToView);
    setSource(QUrl("qrc:/qml/document/module/webNavigationWidget.qml"));
}
