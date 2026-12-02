#include "mainWindow/kddw/dockStack.h"

#include <QPainter>

#include "core/globalManager.h"
#include "globals.h"

DockStack::DockStack(KDDockWidgets::Core::Stack *controller, QWidget *parent)
    : Stack(controller, parent) {
}

void DockStack::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.fillRect(QWidget::rect(), QColor(g_globalManager->themeGet()["general"].toObject()["back"].toString()));
}
