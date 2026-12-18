#include "document/module/searchWidget.h"

#include <QQuickItem>
#include <QShortcut>

#include "core/globalManager.h"
#include "document/module/scintilla/scintillaWidget.h"

// public
SearchWidget::SearchWidget(QWidget *parent)
    : QQuickWidget(g_globalManager->engineGet(), parent) {
    hide();
}

void SearchWidget::frontendInit(ScintillaWidget *scintillaWidget) {
    setInitialProperties({{"scintillaWidget", QVariant::fromValue(scintillaWidget)}});
    setResizeMode(SizeRootObjectToView);
    setSource(QUrl("qrc:/qml/document/module/searchWidget.qml"));

    auto *escape = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    escape->setContext(Qt::WidgetWithChildrenShortcut);
    connect(escape, &QShortcut::activated, this, [this, scintillaWidget] {
        hide();
        scintillaWidget->QWidget::setFocus();
    });
}

void SearchWidget::search() {
    setFixedHeight(44);
    show();
    setFocus();
    QMetaObject::invokeMethod(rootObject(), "search");
}

void SearchWidget::replace() {
    setFixedHeight(80);
    show();
    setFocus();
    QMetaObject::invokeMethod(rootObject(), "replace");
}

// protected
void SearchWidget::hideEvent(QHideEvent *event) {
    if (isHidden()) QMetaObject::invokeMethod(rootObject(), "clear");
    QQuickWidget::hideEvent(event);
}
