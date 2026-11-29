#include "service/git/gitPushWindow.h"

#include "core/globalManager.h"
#include "mainWindow/mainWindow.h"

// public
GitPushWindow::GitPushWindow()
    : QQuickView(g_globalManager->engineGet(), nullptr) {}

void GitPushWindow::propertySet() {
    setTitle(tr("Git Push"));
    setTransientParent(g_globalManager->mainWindowGet()->windowHandle());
    setResizeMode(SizeRootObjectToView);
    resize(1080, 720);
    setSource(QUrl("qrc:/qml/service/git/gitPushWindow.qml"));
}
