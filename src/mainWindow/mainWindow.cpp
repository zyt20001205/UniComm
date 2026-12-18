#include "mainWindow/mainWindow.h"

#include <QCameraDevice>
#include <QCloseEvent>
#include <QComboBox>
#include <QCursor>
#include <QFileDialog>
#include <QGuiApplication>
#include <QMediaDevices>
#include <QQmlContext>
#include <QQmlEngine>
#include <QScreen>
#include <QShortcut>
#include <QStandardPaths>
#include <QStatusBar>
#include <QToolBar>
#include <kddockwidgets/LayoutSaver.h>
#include <kddockwidgets/core/DockRegistry.h>
#include <kddockwidgets/core/DockWidget.h>
#include <kddockwidgets/qtwidgets/views/DockWidget.h>
#include <kddockwidgets/qtwidgets/views/MainWindow.h>

#include "agent/agentModule.h"
#include "analysis/diagnosticsModule.h"
#include "analysis/nuspellModule.h"
#include "analysis/structureModule.h"
#include "core/configManager.h"
#include "core/explorerModule.h"
#include "core/fileModule.h"
#include "core/globalManager.h"
#include "core/logModule.h"
#include "core/undoModule.h"
#include "debug/breakpointModule.h"
#include "debug/debugModule.h"
#include "debug/watchModule.h"
#include "document/documentModule.h"

#include "mainWindow/menuModule.h"
#include "mainWindow/statusModule.h"
#include "mainWindow/toastModule.h"
#include "port/portModule.h"
#include "runtime/luaExporter.h"
#include "runtime/luaInterpreter.h"
#include "runtime/threadpoolModule.h"
#include "service/audio.h"
#include "service/git/gitCommitModule.h"
#include "service/git/gitModule.h"
#include "service/git/gitService.h"
#include "service/lsp/lspManager.h"
#include "service/network/networkService.h"
#include "service/serviceModule.h"
#include "terminal/terminalModule.h"

// public
MainWindow::MainWindow(QWidget *parent, const QString &uniqueName)
    : KDDockWidgets::QtWidgets::MainWindow(uniqueName, KDDockWidgets::MainWindowOption_None, parent) {
    // mainWindow ui init
    setAttribute(Qt::WA_DeleteOnClose);
    QWidget::setWindowTitle("UniComm");
    QWidget::setWindowIcon(QIcon(":/icon/icon.ico"));

    serviceInit();
    moduleInit();
    moduleConnect();
    shortcutInit();
    overlayInit();

    // logging
    const auto timestamp = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    qDebug() << QString("[%1] Main window created").arg(timestamp);

    // preload multimedia to avoid lagging on port selection
    QThread *worker = QThread::create([] {
        QMediaDevices::videoInputs();
    });
    worker->start();
    connect(worker, &QThread::finished, worker, &QObject::deleteLater);
}

MainWindow::~MainWindow() {
    // Destroy persistent docks before their services and log.
    delete m_agentModule;
    delete m_watchModule;
    delete m_debugModule;
    delete m_breakpointModule;
    delete m_diagnosticsModule;
    delete m_structureModule;
    delete m_explorerModule;
    delete m_gitCommitModule;
    delete m_gitModule;
    delete m_threadpoolModule;
    delete m_portModule;
    delete m_serviceModule;
    delete m_logModule;

    const auto timestamp = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    qDebug() << QString("[%1] Main window destructed").arg(timestamp);
}

void MainWindow::maximizeToggle() {
    if (isMaximized()) showNormal();
    else showMaximized();
}

void MainWindow::overlayFlagSet(const QVariant &transparent, const QVariant &focus) {
    if (transparent.isValid()) {
        const auto _transparent = transparent.toBool();
        if (m_overlay->flags().testFlag(Qt::WindowTransparentForInput) != _transparent) {
            m_overlay->setFlag(Qt::WindowTransparentForInput, _transparent);
        }
    }
    if (focus.isValid()) {
        const auto _focus = focus.toBool();
        if (!_focus && !isActiveWindow()) activateWindow();
        if (m_overlay->flags().testFlag(Qt::WindowDoesNotAcceptFocus) == _focus) {
            m_overlay->setFlag(Qt::WindowDoesNotAcceptFocus, !_focus);
        }
    }
    m_overlay->hide();
    m_overlay->show();
}

void MainWindow::quit() {
    g_terminating = true;
    workspaceSave();

    QMetaObject::invokeMethod(m_quitDialog, "open");
    constexpr float total = 2;
    int current = 0;
    // quit modules
    current++;
    m_quitDialog->setProperty("primaryLog", tr("Waiting for threadpool module..."));
    m_quitDialog->setProperty("primaryProgress", static_cast<float>(current) / total);
    m_threadpoolModule->quit();
    current++;
    m_quitDialog->setProperty("primaryLog", tr("Waiting for language servers..."));
    m_quitDialog->setProperty("primaryProgress", static_cast<float>(current) / total);
    m_serviceModule->lspManagerGet()->shutdown();

    terminate();
}

void MainWindow::terminate() {
    g_terminating = true;
    // let the calling qml handler return before unloading its objects.
    QTimer::singleShot(0, this, [this] {
        KDDockWidgets::DockRegistry::self()->clear();

        QList<QPointer<QQuickWidget> > widgets;
        for (auto *widget: QApplication::allWidgets()) {
            if (auto *quickWidget = qobject_cast<QQuickWidget *>(widget)) widgets.append(QPointer(quickWidget));
        }
        QList<QPointer<QQuickView> > views;
        for (auto *window: QGuiApplication::allWindows()) {
            if (auto *view = qobject_cast<QQuickView *>(window); view && view != m_overlay) views.append(QPointer(view));
        }

        // unload consumers before the overlay that provides shared menus and tooltips.
        for (const auto &widget: widgets) {
            if (widget) widget->setSource(QUrl());
        }
        for (const auto &view: views) {
            if (!view) continue;
            view->hide();
            if (view) view->setSource(QUrl());
        }
        m_overlay->hide();
        m_overlay->setSource(QUrl());

        close();
    });
}

void MainWindow::themeSet(const int theme) {
    workspaceSave();
    // write to main config
    g_mainConfig["theme"] = theme;
    const auto jsonDoc = QJsonDocument(g_mainConfig);
    auto mainConfig = QFile(QDir::current().filePath("config.json"));
    if (!mainConfig.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) return;
    const auto jsonData = jsonDoc.toJson(QJsonDocument::Indented);
    mainConfig.write(jsonData);
    mainConfig.close();
    // restart main process
    QProcess::startDetached(QCoreApplication::applicationFilePath());
    terminate();
}

void MainWindow::tooltipSet(const QString &text) const {
    if (!text.isEmpty()) tooltipPositionSet(QCursor::pos());
    m_tooltip->setProperty("text", text);
}

void MainWindow::tooltipPositionSet(const QPointF &globalPosition) const {
    m_tooltip->setProperty("position", globalPosition);
}

void MainWindow::dockFloatingSet(const QString &uniqueName, bool floating) {
    auto *dock = KDDockWidgets::DockRegistry::self()->dockByName(uniqueName);
    if (!dock || !dock->isOpen() || dock->isFloating() == floating) return;
    if (floating && dock->isPersistentCentralDockWidget()) return;
    if (!floating && (!dock->hasPreviousDockedLocation() || dock->options().testFlag(KDDockWidgets::DockWidgetOption_NotDockable))) return;
    dock->setFloating(floating);
}

void MainWindow::workspaceOpen() {
    // ask for new workspace location
    const auto workspaceDir = QFileDialog::getExistingDirectory(
        this,
        tr("Open Workspace"),
        QStandardPaths::writableLocation(QStandardPaths::DesktopLocation),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks
    );
    if (workspaceDir.isEmpty()) return;
    const auto workspaceUrl = QUrl::fromLocalFile(workspaceDir);
    if (g_workspaceUrl == workspaceUrl) {
        qDebug() << "same as prev workspace";
        return;
    }
    workspaceSave();
    // write to main config
    g_mainConfig["workspace"] = workspaceUrl.toString();
    const auto jsonDoc = QJsonDocument(g_mainConfig);
    auto mainConfig = QFile(QDir::current().filePath("config.json"));
    if (!mainConfig.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) return;
    const auto jsonData = jsonDoc.toJson(QJsonDocument::Indented);
    mainConfig.write(jsonData);
    mainConfig.close();
    // restart main process
    QProcess::startDetached(QCoreApplication::applicationFilePath());
    terminate();
}

void MainWindow::workspaceSave(const QUrl &configUrl) {
    m_agentModule->agentConfigSave();
    m_breakpointModule->breakpointConfigSave();
    m_documentModule->documentConfigSave();
    m_logModule->logConfigSave();
    m_portModule->portConfigSave();
    m_terminalModule->terminalConfigSave();
    m_watchModule->watchConfigSave();
    layoutSave();
    m_configManager->workspaceConfigSave(configUrl);

    emit m_serviceModule->gitServiceGet()->indexChanged();
}

void MainWindow::quitTrack(const float secondaryProgress, const QString &secondaryLog) const {
    m_quitDialog->setProperty("secondaryProgress", secondaryProgress);
    m_quitDialog->setProperty("secondaryLog", secondaryLog);
}

// protected
void MainWindow::closeEvent(QCloseEvent *event) {
    if (g_terminating) {
        event->accept();
    } else {
        event->ignore();
        QMetaObject::invokeMethod(m_closeDialog, "open");
    }
}

// private
void MainWindow::serviceInit() {
    // logging
    QString timestamp = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    qDebug() << QString("[%1] %2").arg(timestamp, "initializing module");

    m_configManager = new ConfigManager(this);
    m_mainConfig = g_workspaceConfig["mainConfig"].toObject();
    g_globalManager->mainWindowSet(this);
    m_serviceModule = new ServiceModule();
    g_globalManager->serviceModuleSet(m_serviceModule);
    g_globalManager->networkAccessManagerSet(m_serviceModule->networkServiceGet()->managerGet());
    g_globalManager->audioServiceSet(new AudioService(this));
}

void MainWindow::moduleInit() {
    m_breakpointModule = new BreakpointModule();
    g_globalManager->breakpointModuleSet(m_breakpointModule);
    m_debugModule = new DebugModule();
    g_globalManager->debugModuleSet(m_debugModule);
    m_diagnosticsModule = new DiagnosticsModule();
    g_globalManager->diagnosticsModuleSet(m_diagnosticsModule);
    m_documentModule = new DocumentModule(this);
    g_globalManager->documentModuleSet(m_documentModule);
    m_explorerModule = new ExplorerModule();
    g_globalManager->explorerModuleSet(m_explorerModule);
    m_fileModule = new FileModule(this);
    g_globalManager->fileModuleSet(m_fileModule);
    m_gitCommitModule = new GitCommitModule();
    g_globalManager->gitCommitModuleSet(m_gitCommitModule);
    m_gitModule = new GitModule();
    g_globalManager->gitModuleSet(m_gitModule);
    m_agentModule = new AgentModule();
    g_globalManager->agentModuleSet(m_agentModule);
    m_logModule = new LogModule();
    g_globalManager->logModuleSet(m_logModule);
    m_menuModule = new MenuModule(this);
    m_nuspellModule = new NuspellModule(this);
    g_globalManager->nuspellModuleSet(m_nuspellModule);
    m_portModule = new PortModule();
    g_globalManager->portModuleSet(m_portModule);
    m_statusModule = new StatusModule(this);
    m_structureModule = new StructureModule();
    g_globalManager->structureModuleSet(m_structureModule);
    m_terminalModule = new TerminalModule(this);
    g_globalManager->terminalModuleSet(m_terminalModule);
    m_threadpoolModule = new ThreadpoolModule();
    g_globalManager->threadpoolModuleSet(m_threadpoolModule);
    m_undoModule = new UndoModule(this);
    g_globalManager->undoModuleSet(m_undoModule);
    m_watchModule = new WatchModule();
    g_globalManager->watchModuleSet(m_watchModule);
}

void MainWindow::moduleConnect() {
    connect(this, &MainWindow::appendLog, m_logModule, &LogModule::logAppend);

    connect(m_configManager, &ConfigManager::appendLog, m_logModule, &LogModule::logAppend);

    auto *lspManager = m_serviceModule->lspManagerGet();
    connect(lspManager, &LspManager::notificationDiagnostics, m_documentModule, &DocumentModule::diagnosticsNotification);

    connect(m_breakpointModule, &BreakpointModule::setIndex, m_documentModule, &DocumentModule::indexSet);
    connect(m_breakpointModule, &BreakpointModule::addMarker, m_documentModule, &DocumentModule::markerAdd);
    connect(m_breakpointModule, &BreakpointModule::deleteMarker, m_documentModule, &DocumentModule::markerDelete);

    connect(m_debugModule, &DebugModule::openDocument, m_documentModule, &DocumentModule::documentOpen);
    connect(m_debugModule, &DebugModule::setIndex, m_documentModule, &DocumentModule::indexSet);
    connect(m_debugModule, &DebugModule::addMarker, m_documentModule, &DocumentModule::markerAdd);
    connect(m_debugModule, &DebugModule::deleteMarker, m_documentModule, &DocumentModule::markerDelete);
    connect(m_debugModule, &DebugModule::clearEolAnnotation, m_documentModule, &DocumentModule::eolAnnotationClear);
    connect(m_debugModule, &DebugModule::setEolAnnotation, m_documentModule, &DocumentModule::eolAnnotationSet);
    connect(m_debugModule, &DebugModule::setThreadStatus, m_threadpoolModule, &ThreadpoolModule::threadStatusSet);
    connect(m_debugModule, &DebugModule::callStackChanged, m_watchModule, &WatchModule::watchValuesReload);

    connect(m_diagnosticsModule, &DiagnosticsModule::setIndex, m_documentModule, &DocumentModule::indexSet);
    connect(m_diagnosticsModule, &DiagnosticsModule::fillIndicator, m_documentModule, &DocumentModule::indicatorFill);

    connect(m_documentModule, &DocumentModule::appendLog, m_logModule, &LogModule::logAppend);
    connect(m_documentModule, &DocumentModule::documentSaved, this, &LuaExporter::declarations);
    connect(m_documentModule, &DocumentModule::updateDiff, m_agentModule, &AgentModule::diffUpdate);
    connect(m_documentModule, &DocumentModule::openWorkspace, this, &MainWindow::workspaceOpen);
    connect(m_documentModule, &DocumentModule::showPermissionDialog, m_fileModule, &FileModule::showPermissionDialog);
    connect(m_documentModule, &DocumentModule::toggleBreakpoint, m_breakpointModule, &BreakpointModule::breakpointToggle);
    connect(m_documentModule, &DocumentModule::notificationJson, lspManager, &LspManager::jsonNotification);
    connect(m_documentModule, &DocumentModule::notificationDiagnostics, m_diagnosticsModule, &DiagnosticsModule::diagnosticsNotification);
    connect(m_documentModule, &DocumentModule::requestJson, lspManager, &LspManager::jsonRequest);
    connect(m_documentModule, &DocumentModule::responseDocumentSymbol, m_structureModule, &StructureModule::documentSymbolResponse);

    connect(m_explorerModule, &ExplorerModule::appendLog, m_logModule, &LogModule::logAppend);

    connect(m_fileModule, &FileModule::setPermission, m_documentModule, &DocumentModule::permissionSet);
    connect(m_fileModule, &FileModule::appendBackground, m_statusModule, &StatusModule::backgroundAppend);
    connect(m_fileModule, &FileModule::removeBackground, m_statusModule, &StatusModule::backgroundRemove);
    connect(m_fileModule, &FileModule::refreshBackground, m_statusModule, &StatusModule::backgroundRefresh);

    connect(m_gitModule, &GitModule::openDocument, m_documentModule, &DocumentModule::documentOpen);
    connect(m_gitModule, &GitModule::appendBackground, m_statusModule, &StatusModule::backgroundAppend);
    connect(m_gitModule, &GitModule::removeBackground, m_statusModule, &StatusModule::backgroundRemove);
    connect(m_gitModule, &GitModule::refreshBackground, m_statusModule, &StatusModule::backgroundRefresh);

    connect(m_portModule, &PortModule::appendLog, m_logModule, &LogModule::logAppend);

    connect(m_structureModule, &StructureModule::setFocus, m_documentModule, &DocumentModule::focusSet);
    connect(m_structureModule, &StructureModule::setIndex, m_documentModule, &DocumentModule::indexSet);
    connect(m_structureModule, &StructureModule::addMarker, m_documentModule, &DocumentModule::markerAdd);

    connect(m_threadpoolModule, &ThreadpoolModule::trackQuit, this, &MainWindow::quitTrack);
    connect(m_threadpoolModule, &ThreadpoolModule::setCallStack, m_debugModule, &DebugModule::callStackSet);
    connect(m_threadpoolModule, &ThreadpoolModule::openTerminal, m_terminalModule, &TerminalModule::terminalOpen);
    connect(m_threadpoolModule, &ThreadpoolModule::recycleTerminal, m_terminalModule, &TerminalModule::terminalRecycle);
    connect(m_threadpoolModule, &ThreadpoolModule::closeTerminal, m_terminalModule, &TerminalModule::terminalClose);
    connect(m_threadpoolModule, &ThreadpoolModule::writeTerminal, m_terminalModule, &TerminalModule::terminalWrite);

    connect(m_undoModule, &UndoModule::updateChange, m_agentModule, &AgentModule::changeUpdate);
}

void MainWindow::shortcutInit() {
    auto shortcutConfig = g_workspaceConfig["shortcutConfig"].toObject();
    const auto *undoShortcut = new QShortcut(QKeySequence("Ctrl+Z"), this); // NOLINT
    connect(undoShortcut, &QShortcut::activated, this, [this] {
        if (m_undoModule->canUndo()) {
            m_undoModule->undo();
        } else {
            m_toastModule->show(ToastLevel::Info, tr("Undo"), tr("Nothing to undo."));
        }
    });
    const auto *redoShortcut = new QShortcut(QKeySequence("Ctrl+Y"), this); // NOLINT
    connect(redoShortcut, &QShortcut::activated, this, [this] {
        if (m_undoModule->canRedo()) {
            m_undoModule->redo();
        } else {
            m_toastModule->show(ToastLevel::Info, tr("Redo"), tr("Nothing to redo."));
        }
    });
    // logging
    QString timestamp = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    qDebug() << QString("[%1] %2").arg(timestamp, "shortcut initialized");
}

// // setting menu
// {
//     auto *settingAction = new QAction(tr("Setting"), this); // NOLINT
//     toolBar->addAction(settingAction);
//     connect(settingAction, &QAction::triggered, this, [this] {
//         const QJsonObject logConfig = g_workspaceConfig["logConfig"].toObject();
//         const QJsonObject documentConfig = g_workspaceConfig["documentConfig"].toObject();
//         const QJsonObject settingConfig = {
//             {"fontFamilyLog", logConfig["fontFamily"].toString()},
//             {"fontSizeLog", logConfig["fontSize"].toInt()},
//             {"fontFamilyScript", documentConfig["fontFamily"].toString()},
//             {"fontSizeScript", documentConfig["fontSize"].toInt()},
//             {"indicatorErrorStyleScript", documentConfig["indicatorErrorStyle"].toInt()},
//             {"indicatorErrorColorScript", documentConfig["indicatorErrorColor"].toString()},
//             {"indicatorWarningStyleScript", documentConfig["indicatorWarningStyle"].toInt()},
//             {"indicatorWarningColorScript", documentConfig["indicatorWarningColor"].toString()},
//             {"indicatorInfoStyleScript", documentConfig["indicatorInfoStyle"].toInt()},
//             {"indicatorInfoColorScript", documentConfig["indicatorInfoColor"].toString()},
//             {"indicatorHintStyleScript", documentConfig["indicatorHintStyle"].toInt()},
//             {"indicatorHintColorScript", documentConfig["indicatorHintColor"].toString()},
//             {"indicatorHighlightStyleScript", documentConfig["indicatorHighlightStyle"].toInt()},
//             {"indicatorHighlightColorScript", documentConfig["indicatorHighlightColor"].toString()},
//             {"indicatorReadStyleScript", documentConfig["indicatorReadStyle"].toInt()},
//             {"indicatorReadColorScript", documentConfig["indicatorReadColor"].toString()},
//             {"indicatorWriteStyleScript", documentConfig["indicatorWriteStyle"].toInt()},
//             {"indicatorWriteColorScript", documentConfig["indicatorWriteColor"].toString()},
//             {"indicatorSearchStyleScript", documentConfig["indicatorSearchStyle"].toInt()},
//             {"indicatorSearchColorScript", documentConfig["indicatorSearchColor"].toString()},
//             {"indicatorSelectionStyleScript", documentConfig["indicatorSelectionStyle"].toInt()},
//             {"indicatorSelectionColorScript", documentConfig["indicatorSelectionColor"].toString()},
//             {"indicatorHyperlinkStyleScript", documentConfig["indicatorHyperlinkStyle"].toInt()},
//             {"indicatorHyperlinkColorScript", documentConfig["indicatorHyperlinkColor"].toString()},
//             {"markerBreakpointStyleScript", documentConfig["markerBreakpointStyle"].toInt()},
//             {"markerBreakpointBackgroundScript", documentConfig["markerBreakpointBackground"].toString()},
//             {"markerBreakpointForegroundScript", documentConfig["markerBreakpointForeground"].toString()},
//             {"markerDebugStyleScript", documentConfig["markerDebugStyle"].toInt()},
//             {"markerDebugBackgroundScript", documentConfig["markerDebugBackground"].toString()},
//             {"markerDebugForegroundScript", documentConfig["markerDebugForeground"].toString()}
//         };
//         m_settingModule->settingImport(settingConfig);
//         if (m_settingModule->exec() == QDialog::Accepted) {
//             workspaceSave();
//         }
//     });
// }
// // logging
// QString timestamp = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
// qDebug() << QString("[%1] %2").arg(timestamp, "menu initialized");

void MainWindow::overlayInit() {
    m_overlay = new QQuickView(g_globalManager->engineGet(), nullptr);
    m_overlay->setResizeMode(QQuickView::SizeRootObjectToView);
    m_overlay->setColor(Qt::transparent);
    m_overlay->setFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::WindowTransparentForInput);
    m_overlay->setTransientParent(windowHandle());

    auto *owner = windowHandle();
    Q_ASSERT(owner);
    m_toastModule = std::make_unique<ToastModule>(m_overlay->engine(), *owner);
    g_globalManager->toastModuleSet(m_toastModule.get());

    m_overlay->setInitialProperties({{"mainWindow", QVariant::fromValue(this)}});
    connect(m_overlay, &QQuickView::statusChanged, this, &MainWindow::overlayStatusChanged);
    m_overlay->setSource(QUrl("qrc:/qml/mainWindow/mainWindow.qml"));
}

void MainWindow::overlayStatusChanged(const QQuickView::Status status) {
    if (status == QQuickView::Error) {
        qCritical() << m_overlay->errors();
        QMetaObject::invokeMethod(qApp, [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
        return;
    }
    if (status != QQuickView::Ready) return;

    frontendInit();
    layoutInit();
    layoutRestore();
}

void MainWindow::frontendInit() {
    auto *root = m_overlay->rootObject();
    const auto *context = qmlContext(root);
    auto *global = m_overlay->engine()->rootContext();
    m_tooltip = context->objectForName("mainWindowToolTip");
    m_closeDialog = context->objectForName("mainWindowCloseDialog");
    m_quitDialog = context->objectForName("mainWindowQuitDialog");

    global->setContextProperty("mainLinkMenu", context->objectForName("mainWindowLinkMenu"));
    global->setContextProperty("mainOverlay", root);
    global->setContextProperty("mainScreen", context->objectForName("mainScreen"));
    global->setContextProperty("mainTextView", context->objectForName("mainWindowTextView"));
    global->setContextProperty("mainTooltip", m_tooltip);

    m_agentModule->frontendInit();
    m_breakpointModule->frontendInit();
    m_debugModule->frontendInit();
    m_diagnosticsModule->frontendInit();
    m_documentModule->frontendInit();
    m_explorerModule->frontendInit();
    m_gitCommitModule->frontendInit();
    m_gitModule->frontendInit();
    m_logModule->frontendInit();
    m_menuModule->frontendInit();
    m_portModule->frontendInit();
    m_serviceModule->frontendInit();
    m_statusModule->frontendInit();
    m_structureModule->frontendInit();
    m_fileModule->frontendInit();
    m_terminalModule->frontendInit();
    m_threadpoolModule->frontendInit();
    m_watchModule->frontendInit();

    overlayUpdate();
    m_overlay->show();
    QTimer::singleShot(0, m_overlay, [this] { overlayUpdate(); });
    connect(windowHandle(), &QWindow::screenChanged, m_overlay, [this] { overlayUpdate(); });
    connect(windowHandle(), &QWindow::visibilityChanged, m_overlay, [this](const QWindow::Visibility visible) {
        if (visible == QWindow::Minimized || visible == QWindow::Hidden) m_overlay->hide();
        else m_overlay->show();
    });
}

void MainWindow::overlayUpdate() const {
    auto *screen = windowHandle()->screen();
    m_overlay->setScreen(screen);
    m_overlay->setGeometry(screen->virtualGeometry());
    const QRect mainGeometry(
        m_overlay->mapFromGlobal(screen->geometry().topLeft()),
        screen->geometry().size()
    );
    m_overlay->rootObject()->setProperty("mainGeometry", mainGeometry);
}

void MainWindow::layoutInit() {
    auto *toolBar = new QToolBar(); // NOLINT
    addToolBar(Qt::TopToolBarArea, toolBar);
    toolBar->addWidget(m_menuModule);
    toolBar->setMovable(false);

    auto *statusBar = this->statusBar();
    statusBar->addWidget(m_statusModule, 1);
}

void MainWindow::layoutSave() {
    m_gitModule->layoutSave();
    const KDDockWidgets::LayoutSaver layoutSaver{};
    const QByteArray layoutData = layoutSaver.serializeLayout();
    m_mainConfig["state"] = QString(layoutData.toBase64());
    g_workspaceConfig["mainConfig"] = m_mainConfig;
}

void MainWindow::layoutRestore() {
    bool restored = false;
    bool serviceRestored = false;
    if (!m_mainConfig["state"].toString().isEmpty()) {
        const QByteArray layoutData = QByteArray::fromBase64(m_mainConfig["state"].toString().toLatin1());
        KDDockWidgets::LayoutSaver layoutSaver;
        restored = layoutSaver.restoreLayout(layoutData);
        if (restored) {
            m_gitModule->layoutRestore();
            m_documentModule->layoutRestore();
        }
        serviceRestored = restored && layoutSaver.restoredDockWidgets().contains(m_serviceModule->dockWidget());
    }
    if (!restored) {
        showMaximized();

        auto *welcome = m_documentModule->welcomePage();
        addDockWidget(welcome, KDDockWidgets::Location_OnRight);
        addDockWidget(m_explorerModule, KDDockWidgets::Location_OnLeft, welcome, KDDockWidgets::InitialOption(KDDockWidgets::Size(360, 0)));
        m_explorerModule->addDockWidgetAsTab(m_gitCommitModule, KDDockWidgets::InitialVisibilityOption::PreserveCurrentTab);
        KDDockWidgets::InitialOption agentSize(KDDockWidgets::Size(360, 0));
        agentSize.neighbourSqueezeStrategy = KDDockWidgets::NeighbourSqueezeStrategy::ImmediateNeighboursFirst;
        addDockWidget(m_agentModule, KDDockWidgets::Location_OnRight, welcome, agentSize);

        addDockWidget(m_portModule, KDDockWidgets::Location_OnBottom, m_explorerModule, KDDockWidgets::InitialOption(KDDockWidgets::Size(0, 480)));
        m_portModule->addDockWidgetAsTab(m_structureModule, KDDockWidgets::InitialVisibilityOption::PreserveCurrentTab);

        addDockWidget(m_logModule, KDDockWidgets::Location_OnBottom, welcome, KDDockWidgets::InitialOption(KDDockWidgets::Size(0, 240)));
        m_logModule->addDockWidgetAsTab(m_gitModule, KDDockWidgets::InitialVisibilityOption::PreserveCurrentTab);
        m_logModule->addDockWidgetAsTab(m_diagnosticsModule, KDDockWidgets::InitialVisibilityOption::PreserveCurrentTab);
        m_logModule->addDockWidgetAsTab(m_threadpoolModule, KDDockWidgets::InitialVisibilityOption::StartHidden);
    }
    if (!serviceRestored && m_logModule->isOpen())
        m_logModule->addDockWidgetAsTab(m_serviceModule, KDDockWidgets::InitialVisibilityOption::StartHidden);
    // logging
    QString timestamp = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    qDebug() << QString("[%1] %2").arg(timestamp, "layout initialized");
}
