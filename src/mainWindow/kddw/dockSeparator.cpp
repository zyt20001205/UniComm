#include "mainWindow/kddw/dockSeparator.h"

#include <QPainter>

#include "core/globalManager.h"
#include "globals.h"

DockSeparator::DockSeparator(KDDockWidgets::Core::Separator *controller, KDDockWidgets::Core::View *parent)
    : Separator(controller, parent) {
}

void DockSeparator::paintEvent(QPaintEvent *) {
    const auto general = g_globalManager->themeGet()["general"].toObject();
    QPainter p(this);
    p.fillRect(QWidget::rect(), QColor(general["back"].toString()));

    auto line = QWidget::rect();
    if (line.width() > line.height()) {
        line.setHeight(1);
        line.moveTop((height() - line.height()) / 2);
    } else {
        line.setWidth(1);
        line.moveLeft((width() - line.width()) / 2);
    }
    p.fillRect(line, QColor(general["stroke"].toString()));
}
