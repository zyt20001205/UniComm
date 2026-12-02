#include "mainWindow/kddw/dockViewFactory.h"

#include <QUrl>

#include "core/globalManager.h"
#include "document/documentModule.h"
#include "document/page/documentPage.h"
#include "globals.h"
#include "mainWindow/kddw/dockSeparator.h"
#include "mainWindow/kddw/dockStack.h"
#include "mainWindow/kddw/dockTabBar.h"
#include "terminal/terminalModule.h"
#include "terminal/terminalPage.h"

KDDockWidgets::Core::DockWidget *dockWidgetFactory(const QString &uniqueName) {
    const QUrl url(uniqueName);
    // file
    if (url.isLocalFile()) {
        if (auto *page = g_globalManager->documentModuleGet()->documentConstruct(url)) return page->dockWidget();
    }
    // terminal
    if (url.scheme() == QStringLiteral("terminal")) {
        if (auto *page = g_globalManager->terminalModuleGet()->terminalConstruct(url)) return page->dockWidget();
    }
    return nullptr;
}

KDDockWidgets::Core::View *DockViewFactory::createStack(KDDockWidgets::Core::Stack *controller, KDDockWidgets::Core::View *parent) const {
    return new DockStack(controller, KDDockWidgets::QtCommon::View_qt::asQWidget(parent));
}

KDDockWidgets::Core::View *DockViewFactory::createTabBar(KDDockWidgets::Core::TabBar *controller, KDDockWidgets::Core::View *parent) const {
    return new DockTabBar(controller, KDDockWidgets::QtCommon::View_qt::asQWidget(parent));
}

KDDockWidgets::Core::View *DockViewFactory::createSeparator(KDDockWidgets::Core::Separator *controller, KDDockWidgets::Core::View *parent) const {
    return new DockSeparator(controller, parent);
}

// QString DockViewFactory::classicIndicatorsPath() const {
// }
