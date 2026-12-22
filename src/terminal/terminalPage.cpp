#include "terminal/terminalPage.h"

#include <QApplication>
#include <QCloseEvent>
#include <QDir>
#include <QFileIconProvider>
#include <QFileInfo>
#include <QQuickWidget>
#include <QQuickWindow>
#include <QTimer>

#include "globals.h"
#include "core/globalManager.h"
#include "terminal/module/conptyWidget.h"
#include "terminal/module/terminalCore.h"
#include "terminal/module/terminalWidget.h"

// public
TerminalPage::TerminalPage(const QString &uniqueName, const QVariantHash &session, const QJsonObject &config, const TerminalBackend::Value backend)
    : DockWidget(uniqueName),
      m_config(config),
      m_session(session),
      m_widget(new QQuickWidget(g_globalManager->engineGet(), nullptr)),
      m_conptyWidget(backend == TerminalBackend::Process ? new ConptyWidget(this) : nullptr) {
    const auto general = g_globalManager->themeGet()["general"].toObject();
    m_terminalCore = new TerminalCore(m_rows, m_cols, QColor(general["fore"].toString()), QColor(general["back"].toString()), this);
    connect(m_terminalCore, &TerminalCore::ringBell, this, &QApplication::beep);
    connect(m_terminalCore, &TerminalCore::setClipboard, this, [](const QString &text, const QClipboard::Mode mode) {
        auto *clipboard = QApplication::clipboard();
        if (mode == QClipboard::Selection && !clipboard->supportsSelection()) return;
        clipboard->setText(text, mode);
    });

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
}

void TerminalPage::terminalWidgetSet(TerminalWidget *widget) {
    m_terminalWidget = widget;

    connect(m_terminalWidget, &TerminalWidget::keyPressed, m_terminalCore, &TerminalCore::keyPressed);
    connect(m_terminalWidget, &TerminalWidget::pasteText, m_terminalCore, &TerminalCore::textPaste);
    connect(m_terminalWidget, &TerminalWidget::mousePressed, m_terminalCore, &TerminalCore::mousePressed);
    connect(m_terminalWidget, &TerminalWidget::mouseReleased, m_terminalCore, &TerminalCore::mouseReleased);
    connect(m_terminalWidget, &TerminalWidget::mouseMoved, m_terminalCore, &TerminalCore::mouseMoved);
    connect(m_terminalWidget, &TerminalWidget::mouseWheeled, m_terminalCore, &TerminalCore::mouseWheeled);
    connect(m_terminalWidget, &TerminalWidget::mouseScrolled, m_terminalCore, &TerminalCore::mouseScrolled);
    connect(m_terminalWidget, &TerminalWidget::startSelection, m_terminalCore, &TerminalCore::selectionStart);
    connect(m_terminalWidget, &TerminalWidget::updateSelection, m_terminalCore, &TerminalCore::selectionUpdate);
    connect(m_terminalWidget, &TerminalWidget::selectWord, m_terminalCore, &TerminalCore::selectionWord);
    connect(m_terminalWidget, &TerminalWidget::getSelection, m_terminalCore, &TerminalCore::selectionGet);
    connect(m_terminalWidget, &TerminalWidget::getLink, m_terminalCore, &TerminalCore::linkGet);
    connect(m_terminalCore, &TerminalCore::setScreen, m_terminalWidget, &TerminalWidget::screenSet);
    connect(m_terminalCore, &TerminalCore::setScreenDamage, m_terminalWidget, &TerminalWidget::screenDamageSet);
    connect(m_terminalCore, &TerminalCore::setSelection, m_terminalWidget, &TerminalWidget::selectionSet);
    connect(m_terminalCore, &TerminalCore::setCursorPosition, m_terminalWidget, &TerminalWidget::cursorPositionSet);
    connect(m_terminalCore, &TerminalCore::setCursorVisible, m_terminalWidget, &TerminalWidget::cursorVisibleSet);
    connect(m_terminalCore, &TerminalCore::setCursorBlink, m_terminalWidget, &TerminalWidget::cursorBlinkSet);
    connect(m_terminalCore, &TerminalCore::setTitle, this, &TerminalPage::titleSet);
    connect(m_terminalCore, &TerminalCore::setCursorShape, m_terminalWidget, &TerminalWidget::cursorShapeSet);
    connect(m_terminalCore, &TerminalCore::setCursorMode, m_terminalWidget, &TerminalWidget::cursorModeSet);

    connect(m_terminalWidget, &TerminalWidget::resize, this, &TerminalPage::_resize);
    m_terminalCore->renderScreen();

    QFont font(m_config["fontFamily"].toString(), m_config["fontSize"].toInt());
    font.setFixedPitch(true);
    font.setStyleHint(QFont::Monospace, QFont::ForceOutline);
    m_terminalWidget->fontSet(font);

    if (m_conptyWidget) {
        connect(m_terminalCore, &TerminalCore::outputWrite, m_conptyWidget, &ConptyWidget::inputWrite);
        connect(m_conptyWidget, &ConptyWidget::outputWrite, m_terminalCore, &TerminalCore::inputWrite);
        connect(m_conptyWidget, &ConptyWidget::quit, this, &TerminalPage::close);
        // Start with the grid size of the first rendered frame.
        connect(m_widget->quickWindow(), &QQuickWindow::afterRendering, this, &TerminalPage::start,
                static_cast<Qt::ConnectionType>(Qt::QueuedConnection | Qt::SingleShotConnection));
    } else {
        m_terminalCore->inputWrite("\x1b[20h");
        connect(m_terminalCore, &TerminalCore::outputWrite, this, &TerminalPage::readTerminal);
    }
}

void TerminalPage::write(const QByteArray &data) const {
    m_terminalCore->inputWrite(data);
}

bool TerminalPage::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_widget) {
        if (event->type() == QEvent::Show) {
            QTimer::singleShot(0, this, [this] {
                m_widget->setFocus(Qt::OtherFocusReason);
                m_terminalWidget->forceActiveFocus(Qt::OtherFocusReason);
            });
        } else if (event->type() == QEvent::KeyPress) {
            const auto *keyEvent = static_cast<QKeyEvent *>(event);
            if (keyEvent->key() == Qt::Key_Tab || keyEvent->key() == Qt::Key_Backtab) {
                if (m_terminalCore) m_terminalCore->keyPressed(keyEvent->key(), keyEvent->modifiers(), "\t");
                return true;
            }
        }
    }
    return DockWidget::eventFilter(watched, event);
}

// protected
void TerminalPage::closeEvent(QCloseEvent *event) {
    stop();
    deleteLater();
    event->accept();
}

// private
void TerminalPage::start() {
    if (!m_conptyWidget || !m_terminalCore) return;
    const auto workingDirectory = m_session["workingDirectory"].toUrl();

    const bool started = m_conptyWidget->start(
        m_session["program"].toUrl(),
        m_session["arguments"].toString(),
        workingDirectory.isEmpty() ? g_workspaceUrl : workingDirectory,
        m_session["environment"].toString(),
        m_rows,
        m_cols
    );
    if (!started) close();
}

void TerminalPage::_resize(const int rows, const int cols) {
    if (m_rows == rows && m_cols == cols) return;
    m_rows = rows;
    m_cols = cols;
    if (m_terminalCore) m_terminalCore->resize(rows, cols);
    if (m_conptyWidget) m_conptyWidget->resize(rows, cols);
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
