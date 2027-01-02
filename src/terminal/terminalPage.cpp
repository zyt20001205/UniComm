#include "terminal/terminalPage.h"

#include <QApplication>
#include <QCloseEvent>
#include <QClipboard>
#include <QDir>
#include <QFileIconProvider>
#include <QFileInfo>
#include <QQuickWidget>
#include <QQuickWindow>

#include "globals.h"
#include "core/globalManager.h"
#include "mainWindow/mainWindow.h"
#include "terminal/module/conptyWidget.h"
#include "terminal/module/terminalItem.h"

// public
TerminalPage::TerminalPage(const QString &uniqueName, const QVariantHash &session, const QJsonObject &config, const TerminalBackend::Value backend)
    : DockWidget(uniqueName),
      m_config(config),
      m_session(session),
      m_widget(new QQuickWidget(g_globalManager->engineGet(), nullptr)),
      m_conptyWidget(backend == TerminalBackend::Process ? new ConptyWidget(this) : nullptr) {
    setWidget(m_widget);
    m_widget->installEventFilter(this);

    // set icon
    const auto program = m_session["program"].toUrl();
    if (program.isLocalFile()) {
        const QFileIconProvider provider;
        setIcon(provider.icon(QFileInfo(program.toLocalFile())));
    }
}

TerminalPage::~TerminalPage() {
    stop();
    m_widget->setSource(QUrl());
}

void TerminalPage::frontendInit() {
    m_widget->setInitialProperties({{"terminalPage", QVariant::fromValue(this)}});
    m_widget->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_widget->setSource(QUrl("qrc:/qml/terminal/terminalPage.qml"));
    m_terminalItem = qobject_cast<TerminalItem *>(m_widget->rootObject());
    if (!m_terminalItem) return;

    const auto general = g_globalManager->themeGet()["general"].toObject();
    QPalette colors;
    colors.setColor(QPalette::Text, QColor(general["fore"].toString()));
    colors.setColor(QPalette::Base, QColor(general["back"].toString()));
    colors.setColor(QPalette::HighlightedText, QColor(general["foreSelected"].toString()));
    colors.setColor(QPalette::Highlight, QColor(general["backSelected"].toString()));
    m_terminalItem->colorsSet(colors);
    connect(m_terminalItem, &TerminalItem::ringBell, this, &QApplication::beep);
    connect(m_terminalItem, &TerminalItem::setTitle, this, &TerminalPage::titleSet);
    connect(m_terminalItem, &TerminalItem::setToolTip, g_globalManager->mainWindowGet(), &MainWindow::tooltipSet);
    connect(m_terminalItem, &TerminalItem::setClipboard, this, [](const QString &text, bool primary) {
        auto *clipboard = QApplication::clipboard();
        if (primary && !clipboard->supportsSelection()) return;
        clipboard->setText(text, primary ? QClipboard::Selection : QClipboard::Clipboard);
    });

    QFont font(m_config["fontFamily"].toString(), m_config["fontSize"].toInt());
    font.setFixedPitch(true);
    font.setStyleHint(QFont::Monospace, QFont::ForceOutline);
    m_terminalItem->fontSet(font);

    if (m_conptyWidget) {
        m_terminalItem->conptySet(true);
        connect(m_terminalItem, &TerminalItem::resize, m_conptyWidget, &ConptyWidget::resize);
        connect(m_terminalItem, &TerminalItem::outputWrite, m_conptyWidget, &ConptyWidget::inputWrite);
        connect(m_conptyWidget, &ConptyWidget::outputWrite, m_terminalItem, &TerminalItem::inputWrite);
        connect(m_conptyWidget, &ConptyWidget::quit, this, &TerminalPage::close);
        // Start with the grid size of the first rendered frame.
        connect(m_widget->quickWindow(), &QQuickWindow::afterRendering, this, &TerminalPage::start,
                static_cast<Qt::ConnectionType>(Qt::QueuedConnection | Qt::SingleShotConnection));
    } else {
        m_terminalItem->inputWrite("\x1b[20h");
        connect(m_terminalItem, &TerminalItem::outputWrite, this, &TerminalPage::readTerminal);
    }
}

void TerminalPage::write(const QByteArray &data) const {
    if (m_terminalItem) m_terminalItem->inputWrite(data);
}

void TerminalPage::threadFinished() {
    m_recyclable = true;
    if (m_closeApproved) close();
    else QMetaObject::invokeMethod(m_terminalItem, "dialogClose");
}

void TerminalPage::closeApprove() {
    m_closeApproved = true;
    emit terminateThread();
}

bool TerminalPage::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_widget) {
        if (event->type() == QEvent::Show) {
            QTimer::singleShot(0, this, [this] {
                m_widget->setFocus(Qt::OtherFocusReason);
                if (m_terminalItem) m_terminalItem->forceActiveFocus(Qt::OtherFocusReason);
            });
        } else if (event->type() == QEvent::KeyPress) {
            auto *keyEvent = static_cast<QKeyEvent *>(event);
            if (keyEvent->key() == Qt::Key_Tab || keyEvent->key() == Qt::Key_Backtab) {
                if (m_terminalItem) m_terminalItem->keyPressEvent(keyEvent);
                return true;
            }
        }
    }
    return DockWidget::eventFilter(watched, event);
}

// protected
void TerminalPage::closeEvent(QCloseEvent *event) {
    if (!g_terminating && !m_conptyWidget && !m_recyclable) {
        event->ignore();
        if (!m_closeApproved) QMetaObject::invokeMethod(m_terminalItem, "dialogOpen", title());
        return;
    }
    stop();
    deleteLater();
    event->accept();
}

// private
void TerminalPage::start() {
    if (!m_conptyWidget || !m_terminalItem) return;
    const auto workingDirectory = m_session["workingDirectory"].toUrl();

    const bool started = m_conptyWidget->start(
        m_session["program"].toUrl(),
        m_session["arguments"].toString(),
        workingDirectory.isEmpty() ? g_workspaceUrl : workingDirectory,
        m_session["environment"].toString(),
        m_terminalItem->grid().height(),
        m_terminalItem->grid().width()
    );
    if (!started) close();
}

void TerminalPage::stop() {
    if (!m_conptyWidget) return;
    m_conptyWidget->setParent(qApp);
    connect(m_conptyWidget, &ConptyWidget::stopped, m_conptyWidget, &QObject::deleteLater);
    m_conptyWidget->stop();
    m_conptyWidget = nullptr;
}

void TerminalPage::titleSet(const QString &title) {
    auto displayTitle = title.trimmed();
    const auto fileinfo = QFileInfo(QDir::fromNativeSeparators(displayTitle));
    if (fileinfo.isAbsolute() && !fileinfo.fileName().isEmpty()) displayTitle = fileinfo.fileName();
    setTitle(displayTitle);
}
