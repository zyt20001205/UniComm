#ifndef UNICOMM_MAINWINDOW_H
#define UNICOMM_MAINWINDOW_H

#include <QJsonObject>
#include <QQuickView>
#include <QtQmlIntegration/qqmlintegration.h>
#include <kddockwidgets/qtwidgets/views/MainWindow.h>
#include <memory>

#include "types/logTypes.h"

class QShortcut;

class AudioService;
class ConfigManager;
class GlobalManager;

class AgentModule;
class BreakpointModule;
class DebugModule;
class DiagnosticsModule;
class DocumentModule;
class ExplorerModule;
class FileModule;
class GitCommitModule;
class GitModule;
class LogModule;
class MenuModule;
class NuspellModule;
class PortModule;
class ServiceModule;
class SettingModule;
class ShortcutModule;
class StatusModule;
class StructureModule;
class TerminalModule;
class ThreadpoolModule;
class ToastModule;
class UndoModule;
class WatchModule;

class MainWindow : public KDDockWidgets::QtWidgets::MainWindow {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("MainWindow is created by C++.")

public:
    explicit MainWindow(QWidget *parent = nullptr, const QString &uniqueName = QStringLiteral("MyMainWindow"));

    ~MainWindow() override;

    Q_INVOKABLE void maximizeToggle();

    Q_INVOKABLE void overlayFlagSet(const QVariant &transparent, const QVariant &focus);

    Q_INVOKABLE void quit();

    Q_INVOKABLE void terminate();

    Q_INVOKABLE void themeSet(int theme);

    void tooltipSet(const QString &text) const;

    void tooltipPositionSet(const QPointF &globalPosition) const;

    Q_INVOKABLE void dockFloatingSet(const QString &uniqueName, bool floating);

    Q_INVOKABLE void workspaceOpen();

    Q_INVOKABLE void workspaceSave(const QUrl &configUrl = QUrl());

    void quitTrack(float secondaryProgress, const QString &secondaryLog) const;

signals:
    void dockTabMenuRequested(const QString &uniqueName, QPoint globalPosition, bool docked, bool floating, bool canDock, bool canFloat);

    void appendLog(LogType::Value type, const QString &prefix, const QString &message);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void serviceInit();

    void moduleInit();

    void moduleConnect();

    void shortcutInit();

    void overlayInit();

    void overlayStatusChanged(QQuickView::Status status);

    void overlayUpdate() const;

    void frontendInit();

    void layoutInit();

    void layoutSave();

    void layoutRestore();

    QJsonObject m_mainConfig{};
    QQuickView *m_overlay{};
    QObject *m_closeDialog{};
    QObject *m_quitDialog{};
    QObject *m_tooltip{};

    ConfigManager *m_configManager{};

    AgentModule *m_agentModule{};
    BreakpointModule *m_breakpointModule{};
    DebugModule *m_debugModule{};
    DiagnosticsModule *m_diagnosticsModule{};
    DocumentModule *m_documentModule{};
    ExplorerModule *m_explorerModule{};
    FileModule *m_fileModule{};
    GitCommitModule *m_gitCommitModule{};
    GitModule *m_gitModule{};
    LogModule *m_logModule{};
    MenuModule *m_menuModule{};
    NuspellModule *m_nuspellModule{};
    PortModule *m_portModule{};
    ServiceModule *m_serviceModule{};
    SettingModule *m_settingModule{};
    ShortcutModule *m_shortcutModule{};
    StatusModule *m_statusModule{};
    StructureModule *m_structureModule{};
    TerminalModule *m_terminalModule{};
    ThreadpoolModule *m_threadpoolModule{};
    std::unique_ptr<ToastModule> m_toastModule{};
    UndoModule *m_undoModule{};
    WatchModule *m_watchModule{};
};

#endif //UNICOMM_MAINWINDOW_H
