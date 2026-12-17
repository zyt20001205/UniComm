#include "mainWindow/kddw/dockTabBar.h"

#include <QContextMenuEvent>
#include <QHelpEvent>
#include <QMouseEvent>
#include <QStyleOptionTab>
#include <QUrl>
#include <kddockwidgets/core/DockWidget.h>
#include <kddockwidgets/core/TabBar.h>

#include "core/globalManager.h"
#include "globals.h"
#include "mainWindow/mainWindow.h"

DockTabBar::DockTabBar(KDDockWidgets::Core::TabBar *controller, QWidget *parent)
    : TabBar(controller, parent) {
    setExpanding(false);
    setElideMode(Qt::ElideRight);
    setUsesScrollButtons(true);
    View::setMouseTracking(true);
}

void DockTabBar::insertDockWidget(int index, KDDockWidgets::Core::DockWidget *dock, const QIcon &icon, const QString &title) {
    TabBar::insertDockWidget(index, dock, icon, title);
    // Qt appends the tab when the requested insertion index is out of range.
    const int tabIndex = index >= 0 && index < count() ? index : count() - 1;
    const auto closeSide = static_cast<ButtonPosition>(style()->styleHint(QStyle::SH_TabBar_CloseButtonPosition, nullptr, this));
    if (auto *closeButton = tabButton(tabIndex, closeSide)) closeButton->setToolTip({});

    const QUrl url(dock->uniqueName());
    if (url.isLocalFile() || url.scheme() == QStringLiteral("http") || url.scheme() == QStringLiteral("https")) {
        setTabToolTip(tabIndex, url.toDisplayString());
    }
}

bool DockTabBar::event(QEvent *event) {
    if (g_terminating) return TabBar::event(event);
    const auto type = event->type();
    // KDDW floats tabs on any double-click. Leave middle-button releases to Qt.
    if (type == QEvent::MouseButtonDblClick && static_cast<QMouseEvent *>(event)->button() != Qt::LeftButton) {
        event->accept();
        return true;
    }
    if (type == QEvent::ContextMenu) {
        const auto *menuEvent = static_cast<QContextMenuEvent *>(event);
        const int index = tabAt(menuEvent->pos());
        if (index < 0) return TabBar::event(event);
        if (const auto *dock = tabBar()->dockWidgetAt(index)) {
            auto *window = g_globalManager->mainWindowGet();
            window->tooltipSet({});
            m_index = -1;
            emit window->dockTabMenuRequested(dock->uniqueName(), menuEvent->globalPos(), dock->isInMainWindow(),
                                              dock->isFloating(), dock->hasPreviousDockedLocation() &&
                                              !dock->options().testFlag(KDDockWidgets::DockWidgetOption_NotDockable),
                                              !dock->isPersistentCentralDockWidget());
            event->accept();
            return true;
        }
    }
    if (type == QEvent::ToolTip) {
        const int index = tabAt(static_cast<QHelpEvent *>(event)->pos());
        if (index >= 0) {
            const auto tip = tabToolTip(index);
            g_globalManager->mainWindowGet()->tooltipSet(tip.isEmpty() ? tabText(index) : tip);
        } else if (m_index >= 0) {
            g_globalManager->mainWindowGet()->tooltipSet({});
        }
        m_index = index;
        event->accept();
        return true;
    }
    if (m_index >= 0) {
        bool hideTip = type == QEvent::Leave || type == QEvent::Hide || type == QEvent::MouseButtonPress;
        if (type == QEvent::MouseMove) {
            const auto *mouse = static_cast<QMouseEvent *>(event);
            hideTip = tabAt(mouse->position().toPoint()) != m_index;
            if (!hideTip) g_globalManager->mainWindowGet()->tooltipPositionSet(mouse->globalPosition());
        }
        if (hideTip) {
            g_globalManager->mainWindowGet()->tooltipSet({});
            m_index = -1;
        }
    }
    return TabBar::event(event);
}

QSize DockTabBar::tabSizeHint(const int index) const {
    auto size = TabBar::tabSizeHint(index);
    size.setWidth(qMin(size.width(), 240));
    return size;
}

void DockTabBar::initStyleOption(QStyleOptionTab *option, const int index) const {
    TabBar::initStyleOption(option, index);
    if (!(option->state & QStyle::State_Selected)) return;

    auto selectedFont = font();
    selectedFont.setWeight(QFont::DemiBold);
    option->fontMetrics = QFontMetrics(selectedFont, this);
    const auto textRect = style()->subElementRect(QStyle::SE_TabBarTabText, option, this);
    option->text = option->fontMetrics.elidedText(tabText(index), elideMode(), textRect.width(), Qt::TextShowMnemonic);
}
