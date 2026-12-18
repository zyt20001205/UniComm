#include "document/documentModule.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QJSEngine>
#include <QMediaFormat>
#include <QMimeType>
#include <QQmlComponent>
#include <QQuickWidget>
#include <QSet>
#include <QSharedPointer>
#include <QTextStream>

#include "core/fileModule.h"
#include "core/globalManager.h"
#include "core/undoModule.h"
#include "document/assistant/codeAssistant.h"
#include "document/documentPage.h"
#include "document/module/codeWidget.h"
#include "document/module/conflictWidget.h"
#include "document/module/diffWidget.h"
#include "document/module/editorWidget.h"
#include "document/module/imageWidget.h"
#include "document/module/mediaWidget.h"
#include "document/module/pdfWidget.h"
#include "document/module/scintilla/scintillaWidget.h"
#include "document/module/webWidget.h"
#include "mainWindow/toastModule.h"
#include "service/git/gitService.h"
#include "service/lsp/lspManager.h"
#include "service/serviceModule.h"
#include "types/scintillaType.h"
#include "util/uniCast.h"

// public
DocumentModule::DocumentModule(QWidget *parent)
    : QObject(parent),
      m_config(g_workspaceConfig["documentConfig"].toObject()),
      m_watcher(new QFileSystemWatcher(this)),
      m_welcomePage(new KDDockWidgets::QtWidgets::DockWidget("welcome")),
      m_codeAssistant(new CodeAssistant(parent)) {
    connect(m_watcher, &QFileSystemWatcher::fileChanged, this, &DocumentModule::documentReload);
    qApp->installEventFilter(m_codeAssistant);
    connect(m_codeAssistant, &CodeAssistant::setIndex, this, &DocumentModule::indexSet);
    connect(m_codeAssistant, &CodeAssistant::setText, this, &DocumentModule::textSet);
    connect(m_codeAssistant, &CodeAssistant::insertSnippet, this, &DocumentModule::snippetInsert);
    connect(m_codeAssistant, &CodeAssistant::addMarker, this, &DocumentModule::markerAdd);
    connect(m_codeAssistant, &CodeAssistant::insertIndicator, this, &DocumentModule::indicatorFill);
    connect(m_codeAssistant, &CodeAssistant::recordNavigation, this, &DocumentModule::navigationRecord);
    connect(m_codeAssistant, &CodeAssistant::requestCompletionResolve, this, &DocumentModule::completionResolveRequest);
}

DocumentModule::~DocumentModule() {
    const auto timestamp = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    qDebug() << QString("[%1] Document module destructed").arg(timestamp);
}

void DocumentModule::frontendInit() {
    QQmlComponent component(g_globalManager->engineGet(), QUrl("qrc:/qml/document/documentModule.qml"));
    m_root = component.createWithInitialProperties({{"documentModule", QVariant::fromValue(this)}});
    if (m_root) m_root->setParent(this);
    else
        qWarning().noquote() << component.errorString();

    auto *welcome = new QQuickWidget(g_globalManager->engineGet(), nullptr);
    welcome->setResizeMode(QQuickWidget::SizeRootObjectToView);
    welcome->setSource(QUrl("qrc:/qml/document/welcome.qml"));
    m_welcomePage->setWidget(welcome);

    m_codeAssistant->frontendInit();
    m_codeAssistant->fontSet(m_config["fontFamily"].toString(), m_config["fontSize"].toDouble());
}

void DocumentModule::layoutRestore() {
    const auto documents = m_config["documents"].toObject();
    for (auto &&[url, document]: m_documents.asKeyValueRange()) {
        if (!document.page || !document.handler) continue;
        const auto state = documents.value(url.toString()).toObject();
        if (state.isEmpty()) continue;
        const auto selection = state["selection"].toObject();
        const auto start = selection["start"].toObject();
        const auto end = selection["end"].toObject();
        document.selection.start = {start["line"].toInt(), start["character"].toInt()};
        document.selection.end = {end["line"].toInt(), end["character"].toInt()};
        document.firstVisibleLine = state["firstVisibleLine"].toInt();
        document.foldedLines.clear();
        for (const auto &line: state["foldedLines"].toArray()) document.foldedLines.append(line.toInt());
        document.stateRestore();
    }

    const QUrl focusedUrl(m_config["documentFocused"].toString());
    if (pageGet(focusedUrl)) documentOpen(focusedUrl);
}

void DocumentModule::documentConfigSave() {
    QJsonObject documents{};
    for (auto &&[url, document]: m_documents.asKeyValueRange()) {
        if (!document.page) continue;
        (void) documentSave(url);
        if (!document.handler) continue;
        document.stateSave();
        const auto &[start, end] = document.selection;
        QJsonArray foldedLines{};
        for (const int line: document.foldedLines) foldedLines.append(line);
        documents.insert(url.toString(), QJsonObject{
            {"selection", QJsonObject{
                {"start", QJsonObject{{"line", start.line}, {"character", start.character}}},
                {"end", QJsonObject{{"line", end.line}, {"character", end.character}}}
            }},
            {"firstVisibleLine", document.firstVisibleLine},
            {"foldedLines", foldedLines}
        });
    }
    m_config["documents"] = documents;
    m_config["documentFocused"] = m_focusedUrl.toString();
    g_workspaceConfig["documentConfig"] = m_config;
}

void DocumentModule::scriptFontReload(const QJsonObject &fontConfigScript) const {
    // const auto scriptFont = QFont(fontConfigScript["fontFamily"].toString(), fontConfigScript["fontSize"].toInt());
    // for (const auto &document: m_documents) {
    //     if (auto *editor = qobject_cast<EditorWidget *>(document.widget)) editor->setFont(scriptFont);
    // }
}

void DocumentModule::scriptFontSave(const QJsonObject &fontConfigScript) {
    m_config["fontFamily"] = fontConfigScript["fontFamily"].toString();
    m_config["fontSize"] = fontConfigScript["fontSize"].toDouble();
}

// public: directory
QJsonArray DocumentModule::directoryList(const QUrl &directoryUrl) const {
    QJsonArray entries{};
    const QDir directory(directoryUrl.toLocalFile());
    const auto fileInfos = directory.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden, QDir::DirsFirst | QDir::Name);
    for (const auto &fileInfo: fileInfos) {
        entries.append(QJsonObject{
            {"name", fileInfo.fileName()},
            {"url", QUrl::fromLocalFile(fileInfo.absoluteFilePath()).toString()},
            {"type", fileInfo.isDir() ? "directory" : "document"}
        });
    }
    return entries;
}

QString DocumentModule::directoryCreate(const QUrl &directoryUrl, const QString &undoGroupId) {
    if (!directoryUrl.isLocalFile()) return tr("Directory create failed: URL is not local.");

    const QString directoryPath = directoryUrl.toLocalFile();
    if (QFileInfo::exists(directoryPath)) return tr("Directory create failed: path already exists.");

    const auto trashUrl = QSharedPointer<QUrl>::create();
    const auto text = tr("Directory Create (%1)").arg(QFileInfo(directoryPath).fileName());
    const auto redo = [this, directoryUrl, trashUrl] {
        if (trashUrl->isEmpty()) return _directoryCreate(directoryUrl);
        return _directoryRestore(directoryUrl, *trashUrl);
    };
    const auto undo = [this, directoryUrl, trashUrl] { return _directoryDelete(directoryUrl, *trashUrl); };
    if (!undoGroupId.isEmpty()) return g_globalManager->undoModuleGet()->push(text, redo, undo, undoGroupId);
    return g_globalManager->undoModuleGet()->push(
        text, redo, undo, [](const QString &error) { g_globalManager->toastModuleGet()->show(ToastLevel::Error, tr("Directory"), error); });
}

QString DocumentModule::directoryRename(const QUrl &sourceUrl, const QUrl &targetUrl, const QString &undoGroupId) {
    if (!sourceUrl.isLocalFile() || !targetUrl.isLocalFile()) return tr("Directory rename failed: URL is not local.");

    const QString sourcePath = sourceUrl.toLocalFile();
    const QString targetPath = targetUrl.toLocalFile();
    const QFileInfo directoryInfo(sourcePath);
    if (!directoryInfo.isDir()) return tr("Directory rename failed: directory does not exist.");
    if (sourcePath == targetPath) return {};
    if (!undoGroupId.isEmpty()) {
        const auto error = _transactionCheck(undoGroupId, sourceUrl, true);
        if (!error.isEmpty()) return error;
    }

    const auto text = tr("Directory Rename (%1->%2)").arg(QFileInfo(sourcePath).fileName(), QFileInfo(targetPath).fileName());
    const auto redo = [this, sourceUrl, targetUrl] { return _directoryRename(sourceUrl, targetUrl); };
    const auto undo = [this, sourceUrl, targetUrl] { return _directoryRename(targetUrl, sourceUrl); };
    const auto error = undoGroupId.isEmpty()
                           ? g_globalManager->undoModuleGet()->push(text, redo, undo, [](const QString &message) {
                               g_globalManager->toastModuleGet()->show(ToastLevel::Error, tr("Directory"), message);
                           })
                           : g_globalManager->undoModuleGet()->push(text, redo, undo, undoGroupId);
    if (error.isEmpty() && !undoGroupId.isEmpty()) _transactionRename(undoGroupId, sourceUrl, targetUrl, true);
    return error;
}

QString DocumentModule::directoryDelete(const QUrl &directoryUrl, const QString &undoGroupId) {
    if (!directoryUrl.isLocalFile()) return tr("Directory delete failed: URL is not local.");

    const QString directoryPath = directoryUrl.toLocalFile();
    if (!QFileInfo(directoryPath).isDir()) return tr("Directory delete failed: directory does not exist.");

    if (!undoGroupId.isEmpty()) {
        const auto error = _transactionFlush(undoGroupId, directoryUrl, true);
        if (!error.isEmpty()) return error;
    }

    const auto trashUrl = QSharedPointer<QUrl>::create();
    const auto text = tr("Directory Delete (%1)").arg(QFileInfo(directoryPath).fileName());
    const auto redo = [this, directoryUrl, trashUrl] { return _directoryDelete(directoryUrl, *trashUrl); };
    const auto undo = [this, directoryUrl, trashUrl] { return _directoryRestore(directoryUrl, *trashUrl); };
    if (!undoGroupId.isEmpty()) return g_globalManager->undoModuleGet()->push(text, redo, undo, undoGroupId);
    return g_globalManager->undoModuleGet()->push(
        text, redo, undo, [](const QString &error) { g_globalManager->toastModuleGet()->show(ToastLevel::Error, tr("Directory"), error); });
}

// public: document
QString DocumentModule::documentCreate(const QUrl &documentUrl, const QString &undoGroupId) {
    if (!documentUrl.isLocalFile()) return tr("Document create failed: URL is not a local file.");

    const QString documentPath = documentUrl.toLocalFile();
    if (QFileInfo::exists(documentPath)) return tr("Document create failed: path already exists.");

    const auto trashUrl = QSharedPointer<QUrl>::create();
    const auto text = tr("Document Create (%1)").arg(documentUrl.fileName());
    const auto redo = [this, documentUrl, trashUrl] {
        if (trashUrl->isEmpty()) return _documentCreate(documentUrl);

        const auto error = _documentRestore(documentUrl, *trashUrl);
        if (error.isEmpty()) documentOpen(documentUrl);
        return error;
    };
    const auto undo = [this, documentUrl, trashUrl] { return _documentDelete(documentUrl, *trashUrl); };
    if (!undoGroupId.isEmpty()) return g_globalManager->undoModuleGet()->push(text, redo, undo, undoGroupId);
    return g_globalManager->undoModuleGet()->push(text, redo, undo, [](const QString &error) {
        g_globalManager->toastModuleGet()->show(ToastLevel::Error, tr("Document"), error);
    });
}

QString DocumentModule::documentRename(const QUrl &sourceUrl, const QUrl &targetUrl, const QString &undoGroupId) {
    if (!sourceUrl.isLocalFile() || !targetUrl.isLocalFile()) return tr("Document rename failed: URL is not a local file.");

    const QString sourcePath = sourceUrl.toLocalFile();
    const QString targetPath = targetUrl.toLocalFile();
    const QFileInfo documentInfo(sourcePath);
    if (!documentInfo.isFile()) return tr("Document rename failed: document does not exist.");
    if (sourcePath == targetPath) return {};
    if (!undoGroupId.isEmpty()) {
        const auto error = _transactionCheck(undoGroupId, sourceUrl, false);
        if (!error.isEmpty()) return error;
    }

    const auto text = tr("Document Rename (%1->%2)").arg(sourceUrl.fileName(), targetUrl.fileName());
    const auto redo = [this, sourceUrl, targetUrl] { return _documentRename(sourceUrl, targetUrl); };
    const auto undo = [this, sourceUrl, targetUrl] { return _documentRename(targetUrl, sourceUrl); };
    const auto error = undoGroupId.isEmpty()
                           ? g_globalManager->undoModuleGet()->push(text, redo, undo, [](const QString &message) {
                               g_globalManager->toastModuleGet()->show(ToastLevel::Error, tr("Document"), message);
                           })
                           : g_globalManager->undoModuleGet()->push(text, redo, undo, undoGroupId);
    if (error.isEmpty() && !undoGroupId.isEmpty()) _transactionRename(undoGroupId, sourceUrl, targetUrl, false);
    return error;
}

QString DocumentModule::documentDelete(const QUrl &documentUrl, const QString &undoGroupId) {
    if (!documentUrl.isLocalFile()) return tr("Document delete failed: URL is not a local file.");

    const QString documentPath = documentUrl.toLocalFile();
    if (!QFileInfo(documentPath).isFile()) return tr("Document delete failed: document does not exist.");

    if (!undoGroupId.isEmpty()) {
        const auto error = _transactionFlush(undoGroupId, documentUrl);
        if (!error.isEmpty()) return error;
    }

    const auto trashUrl = QSharedPointer<QUrl>::create();
    const auto text = tr("Document Delete (%1)").arg(documentUrl.fileName());
    const auto redo = [this, documentUrl, trashUrl] { return _documentDelete(documentUrl, *trashUrl); };
    const auto undo = [this, documentUrl, trashUrl] { return _documentRestore(documentUrl, *trashUrl); };
    if (!undoGroupId.isEmpty()) return g_globalManager->undoModuleGet()->push(text, redo, undo, undoGroupId);
    return g_globalManager->undoModuleGet()->push(text, redo, undo, [](const QString &error) {
        g_globalManager->toastModuleGet()->show(ToastLevel::Error, tr("Document"), error);
    });
}

DocumentWidget *DocumentModule::widgetConstruct(const QUrl &documentUrl) {
    DocumentWidget *widget{};
    const auto scheme = documentUrl.scheme().toLower();
    if (scheme == "http" || scheme == "https") {
        widget = new WebWidget(documentUrl);
    } else if (g_globalManager->serviceModuleGet()->gitServiceGet()->hasRepoGet()) {
        QProcess process{};
        process.setWorkingDirectory(g_workspaceUrl.toLocalFile());
        process.start("git", {"diff", "--name-only", "--diff-filter=U", "--", documentUrl.toLocalFile()});
        process.waitForFinished(300);
        if (process.exitCode() == 0 && !process.readAllStandardOutput().isEmpty()) {
            auto *conflictWidget = new ConflictWidget(m_config, documentUrl);
            connect(conflictWidget, &ConflictWidget::reloadDocument, this, &DocumentModule::documentReload);
            widget = conflictWidget;
        }
    }
    if (!widget) {
        const auto documentPath = documentUrl.toLocalFile();
        const QFileInfo documentInfo(documentPath);
        const auto suffix = documentInfo.suffix().toLower();
        static const auto mediaSuffixes = [] {
            QSet<QString> result;
            const auto formats = QMediaFormat().supportedFileFormats(QMediaFormat::Decode);
            for (const auto format: formats) {
                const auto extensions = QMediaFormat(format).mimeType().suffixes();
                for (const auto &suffix: extensions) result.insert(suffix.toLower());
            }
            return result;
        }();
        if (QImageReader::supportedImageFormats().contains(suffix)) widget = new ImageWidget(documentUrl);
        else if (g_globalManager->serviceModuleGet()->lspManagerGet()->sessionGet(documentUrl)) widget = new CodeWidget(m_config, documentUrl);
        else if (mediaSuffixes.contains(suffix)) widget = new MediaWidget(documentUrl);
        else if (suffix == "pdf") widget = new PdfWidget(documentUrl);
        else widget = new EditorWidget(m_config, documentUrl);
    }

    connect(widget, &DocumentWidget::appendLog, this, &DocumentModule::appendLog);
    connect(widget, &DocumentWidget::changeSelection, this, [this, documentUrl](const QVariantHash &selection) {
        if (pageGet(documentUrl)) selectionSet(selection);
    });
    auto *codeWidget = qobject_cast<CodeWidget *>(widget);
    if (codeWidget) {
        connect(codeWidget, &CodeWidget::toggleBreakpoint, this, &DocumentModule::toggleBreakpoint);
        connect(codeWidget, &CodeWidget::notificationJson, this, &DocumentModule::notificationJson);
        connect(codeWidget, &CodeWidget::requestCompletion, this, &DocumentModule::completionRequest);
        connect(codeWidget, &CodeWidget::requestDefinition, this, &DocumentModule::definitionRequest);
        connect(codeWidget, &CodeWidget::requestDiagnostic, this, &DocumentModule::diagnosticRequest);
        connect(codeWidget, &CodeWidget::requestDocumentColor, this, &DocumentModule::documentColorRequest);
        connect(codeWidget, &CodeWidget::requestDocumentHighlight, this, &DocumentModule::documentHighlightRequest);
        connect(codeWidget, &CodeWidget::requestDocumentSymbol, this, &DocumentModule::documentSymbolRequest);
        connect(codeWidget, &CodeWidget::requestFoldingRange, this, &DocumentModule::foldingRangeRequest);
        connect(codeWidget, &CodeWidget::requestFormatting, this, &DocumentModule::formattingRequest);
        connect(codeWidget, &CodeWidget::requestHover, this, &DocumentModule::hoverRequest);
        connect(codeWidget, &CodeWidget::requestImplementation, this, &DocumentModule::implementationRequest);
        connect(codeWidget, &CodeWidget::requestOnTypeFormatting, this, &DocumentModule::onTypeFormattingRequest);
        connect(codeWidget, &CodeWidget::requestPrepareRename, this, &DocumentModule::prepareRenameRequest);
        connect(codeWidget, &CodeWidget::requestReferences, this, &DocumentModule::referencesRequest);
        connect(codeWidget, &CodeWidget::requestSemanticTokens, this, &DocumentModule::semanticTokensRequest);
        connect(codeWidget, &CodeWidget::requestSignatureHelp, this, &DocumentModule::signatureHelpRequest);
        connect(codeWidget, &CodeWidget::requestTypeDefinition, this, &DocumentModule::typeDefinitionRequest);
        connect(codeWidget, &CodeWidget::showDiagnostic, m_codeAssistant, &CodeAssistant::diagnosticShow);
    }
    widget->frontendInit();
    if (codeWidget) codeWidget->diagnosticsNotification(m_diagnosticsHash.value(documentUrl));
    return widget;
}

DocumentPage *DocumentModule::pageConstruct(const QUrl &documentUrl) {
    const auto document = m_documents.value(documentUrl);
    if (document.page) return document.page;
    auto *page = new DocumentPage(document.widget ? document.widget : widgetConstruct(documentUrl));

    // path disambiguation
    if (documentUrl.isLocalFile()) {
        bool conflict = false;
        for (const auto &[url, other]: m_documents.asKeyValueRange()) {
            if (other.page && url.isLocalFile() && url.fileName() == documentUrl.fileName()) {
                conflict = true;
                other.page->pathDisambiguation();
            }
        }
        if (conflict) page->pathDisambiguation();
        m_watcher->addPath(documentUrl.toLocalFile());
    }
    documentRegister(page);
    return page;
}

QWidget *DocumentModule::documentPreview(const QUrl &documentUrl) {
    auto &document = m_documents[documentUrl];
    if (!document.widget) {
        document.widgetSet(widgetConstruct(documentUrl));
        return document.widget;
    }
    if (!document.handler) return nullptr;
    auto *preview = new ScintillaWidget;
    document.handler->documentShare(preview);
    return preview;
}

void DocumentModule::documentRelease(QWidget *preview) {
    if (const auto *widget = qobject_cast<DocumentWidget *>(preview)) {
        const auto url = widget->documentUrl();
        if (pageGet(url)) return;
        if (widget->documentModified()) {
            documentOpen(url);
            return;
        }
        m_documents.remove(url);
    }
    delete preview;
}

// pageConstruct() [calls documentRegister()] -> documentDock()
DocumentPage *DocumentModule::documentOpen(const QUrl &documentUrl) {
    auto *page = pageGet(documentUrl);
    if (!page) {
        if (documentUrl.scheme() == "diff") return nullptr;
        page = pageConstruct(documentUrl);
        documentDock(page);
        emit appendLog(LogType::Info, "document opened", QString("<a href='%1'>%2</a>").arg(documentUrl.toString(), documentUrl.toString()));

        if (const auto *handler = handlerGet(documentUrl); handler && !m_transactions.isEmpty()) {
            const auto text = handler->textGet();
            for (const auto &transaction: m_transactions) {
                if (!transaction->documents.contains(documentUrl)) {
                    transaction->documents.insert(documentUrl, DocumentTextState{.before = text, .after = text, .dirty = handler->modifyGet()});
                }
            }
        }
    }
    page->raise();
    page->setFocus(Qt::FocusReason::MouseFocusReason);
    return page;
}

// Diff uses a temporary URL and is not restored from disk.
void DocumentModule::diffOpen(const QString &leftTitle, const QByteArray &leftContent, const QString &rightTitle, const QByteArray &rightContent) {
    for (int column = 0; column < 2; ++column) {
        if (QTextStream(column == 0 ? leftContent : rightContent).read(8192).contains(QChar::Null)) {
            g_globalManager->toastModuleGet()->show(ToastLevel::Warning, tr("Compare"), tr("%1 contains binary data.").arg(column == 0 ? leftTitle : rightTitle));
            return;
        }
    }
    auto *page = new DocumentPage(new DiffWidget(m_config, leftTitle, leftContent, rightTitle, rightContent));
    documentRegister(page);
    documentDock(page);
    page->raise();
    page->setFocus(Qt::FocusReason::MouseFocusReason);
}

void DocumentModule::documentGoto() const {
    const auto *handler = handlerGet(m_focusedUrl);
    if (handler == nullptr) return;
    QMetaObject::invokeMethod(m_root, "gotoShow", m_focusedUrl, handler->indexGet());
}

QString DocumentModule::documentSave(const QUrl &documentUrl) const {
    auto *widget = widgetGet(documentUrl);
    if (!widget) return tr("Document save failed: document is not open.");

    const auto documentPath = documentUrl.toLocalFile();
    const bool watched = m_watcher->files().contains(documentPath);
    if (watched) m_watcher->removePath(documentPath);

    const bool modified = widget->documentModified();
    const auto error = widget->documentSave();
    if (watched) m_watcher->addPath(documentPath);
    if (modified && error.isEmpty()) emit documentSaved(documentUrl);
    return error;
}

void DocumentModule::documentClose(const QUrl &documentUrl, const bool save) const {
    auto *documentPage = pageGet(documentUrl);
    if (save) {
        const auto error = documentSave(documentUrl);
        if (!error.isEmpty()) {
            g_globalManager->toastModuleGet()->show(ToastLevel::Error, tr("Document save failed"), error);
            return;
        }
    }
    documentPage->closeApprove();
}

void DocumentModule::documentReload(const QString &documentPath) {
    const auto documentUrl = QUrl::fromLocalFile(documentPath);
    auto document = m_documents.find(documentUrl);
    if (document == m_documents.end() || !document->page) return;
    auto *page = document->page;
    if (!QFileInfo::exists(documentPath)) return page->closeApprove();

    const bool focused = page->isFocused();
    document->stateSave();

    // Destroy the old editor before frontendInit() sends didOpen for the same URL.
    document->widgetSet(nullptr);
    page->widgetSet(nullptr);
    document->widgetSet(widgetConstruct(documentUrl));
    page->widgetSet(document->widget);
    if (focused) documentFocus(page, true);
    document->stateRestore();
    if (!m_watcher->files().contains(documentPath)) m_watcher->addPath(documentPath);
}

void DocumentModule::iconUpdate(const QUrl &documentUrl) const {
    if (auto *page = pageGet(documentUrl)) page->iconUpdate();
}

void DocumentModule::contextMenuShow() const {
    QMetaObject::invokeMethod(m_root, "contextMenuShow");
}

QVariantHash DocumentModule::menuLoad(const QString &name) const {
    if (const auto *codeWidget = widgetGet<CodeWidget>(m_focusedUrl)) return codeWidget->menuLoad(name);
    return {};
}

void DocumentModule::menuCall(const QString &name) const {
    // TODO: text page
    if (const auto *codeWidget = widgetGet<CodeWidget>(m_focusedUrl)) codeWidget->menuCall(name);
}

ScintillaCodePage::Value DocumentModule::codePageGet() const {
    if (const auto *handler = handlerGet(m_focusedUrl)) return handler->codePageGet();
    return ScintillaCodePage::None;
}

ScintillaEolMode::Value DocumentModule::eolModeGet() const {
    if (const auto *handler = handlerGet(m_focusedUrl)) return handler->eolModeGet();
    return ScintillaEolMode::None;
}

void DocumentModule::eolModeSet(const QUrl &documentUrl, const ScintillaEolMode::Value eolMode) {
    if (const auto *handler = handlerGet(documentUrl)) {
        const bool changed = documentUrl == m_focusedUrl && handler->eolModeGet() != eolMode;
        handler->eolModeSet(eolMode);
        if (changed) emit eolModeChanged();
    }
}

bool DocumentModule::eolViewGet(const QUrl &documentUrl) const {
    if (const auto *handler = handlerGet(documentUrl)) return handler->eolViewGet();
    return {};
}

void DocumentModule::eolViewSet(const QUrl &documentUrl, const bool status) const {
    if (const auto *handler = handlerGet(documentUrl)) handler->eolViewSet(status);
}

bool DocumentModule::useTabsGet() const {
    if (const auto *handler = handlerGet(m_focusedUrl)) return handler->useTabsGet();
    return false;
}

int DocumentModule::indentWidthGet() const {
    if (const auto *handler = handlerGet(m_focusedUrl)) return handler->indentWidthGet();
    return 0;
}

// public: document
void DocumentModule::foldCurrent(const QUrl &documentUrl, const ScintillaFoldAction::Value action) const {
    if (const auto *handler = handlerGet(documentUrl)) handler->foldCurrent(action);
}

void DocumentModule::foldRecursively(const QUrl &documentUrl, const ScintillaFoldAction::Value action) const {
    if (const auto *handler = handlerGet(documentUrl)) handler->foldRecursively(action);
}

void DocumentModule::foldAll(const QUrl &documentUrl, const ScintillaFoldAction::Value action) const {
    if (const auto *handler = handlerGet(documentUrl)) handler->foldAll(action);
}

void DocumentModule::navigationPrev() {
    if (!canGoBack()) return;
    const auto entry = m_navigationHistory.at(--m_navigationIndex);
    indexSet(entry.documentUrl, entry.index);
    emit historyChanged();
}

void DocumentModule::navigationNext() {
    if (!canGoForward()) return;
    const auto entry = m_navigationHistory.at(++m_navigationIndex);
    indexSet(entry.documentUrl, entry.index);
    emit historyChanged();
}

void DocumentModule::focusSet(const QUrl &documentUrl, const bool status) {
    if (!pageGet(documentUrl)) documentOpen(documentUrl);
    if (const auto *handler = handlerGet(documentUrl)) handler->focusSet(status);
}

void DocumentModule::indexSet(const QUrl &documentUrl, const Utf16Index &index) {
    if (!pageGet(documentUrl) || documentUrl != m_focusedUrl) documentOpen(documentUrl);
    if (const auto *handler = handlerGet(documentUrl)) handler->indexSet(index);
}

void DocumentModule::transactionBegin(const QString &undoGroupId) {
    auto transaction = QSharedPointer<DocumentTransaction>::create();
    for (const auto &[url, document]: m_documents.asKeyValueRange()) {
        if (!document.page || !document.handler) continue;
        const auto text = document.handler->textGet();
        transaction->documents.insert(url, DocumentTextState{
                                          .before = text,
                                          .after = text,
                                          .dirty = document.handler->modifyGet()
                                      });
    }
    m_transactions.insert(undoGroupId, transaction);
}

QString DocumentModule::transactionCommit(const QString &undoGroupId) {
    const auto error = _transactionFlush(undoGroupId);
    m_transactions.remove(undoGroupId);
    return error;
}

int DocumentModule::lineCountGet(const QUrl &documentUrl) const {
    if (const auto *handler = handlerGet(documentUrl)) return handler->lineCountGet();
    return FileModule::lineCountGet(documentUrl);
}

QString DocumentModule::linesGet(const QUrl &documentUrl, const int startLine, const int lineCount) const {
    if (const auto *handler = handlerGet(documentUrl)) return handler->linesGet(startLine, lineCount);
    return FileModule::linesGet(documentUrl, startLine, lineCount);
}

QString DocumentModule::linesSet(const QUrl &documentUrl, const QStringList &texts, const QList<int> &startLines, const QList<int> &lineCounts,
                                 const QString &undoGroupId) {
    if (texts.size() != startLines.size() || texts.size() != lineCounts.size()) return tr("Line set failed: edit lists have different sizes.");
    if (texts.isEmpty()) return {};

    if (!pageGet(documentUrl)) documentOpen(documentUrl);
    auto *handler = handlerGet(documentUrl);
    if (handler == nullptr) return tr("Line set failed: document is not editable text.");

    auto transaction = m_transactions.value(undoGroupId);
    if (transaction.isNull()) {
        transaction = QSharedPointer<DocumentTransaction>::create();
        m_transactions.insert(undoGroupId, transaction);
    }

    auto state = transaction->documents.find(documentUrl);
    if (state == transaction->documents.end()) {
        state = transaction->documents.insert(documentUrl, DocumentTextState{
                                                  .before = handler->textGet(),
                                                  .after = handler->textGet(),
                                                  .dirty = handler->modifyGet()
                                              });
    } else if (handler->textGet() != state->after) {
        const auto error = tr("Line set failed: document content has changed outside the undo group.");
        g_globalManager->undoModuleGet()->undoGroupInvalidate(undoGroupId, error);
        return error;
    }

    if (state->dirty) {
        const auto error = documentSave(documentUrl);
        if (!error.isEmpty()) return error;
        state->dirty = false;
    }

    const auto lineCount = [](QString text) {
        text.replace("\r\n", "\n");
        text.replace('\r', '\n');
        if (text.isEmpty()) return 0;
        return static_cast<int>(text.count('\n')) + (text.endsWith('\n') ? 0 : 1);
    };
    int additions{};
    int deletions{};
    for (qsizetype index = 0; index < texts.size(); ++index) {
        additions += lineCount(texts.at(index));
        deletions += lineCount(handler->linesGet(startLines.at(index), lineCounts.at(index)));
    }

    const auto error = _linesSet(documentUrl, texts, startLines, lineCounts);
    if (!error.isEmpty()) return error;

    const auto saveError = documentSave(documentUrl);
    if (!saveError.isEmpty()) {
        handler->textSet({FullRange, state->after});
        handler->savepointSet();
        return saveError;
    }

    state->after = handler->textGet();
    auto &diff = transaction->diffs[documentUrl];
    diff.additions += additions;
    diff.deletions += deletions;

    QVariantMap fileDiffs{};
    int totalAdditions{};
    int totalDeletions{};
    for (auto document = transaction->diffs.cbegin(); document != transaction->diffs.cend(); ++document) {
        fileDiffs.insert(document.key().toString(), QVariantHash{
                             {"path", QDir(g_workspaceUrl.toLocalFile()).relativeFilePath(document.key().toLocalFile())},
                             {"additions", document->additions},
                             {"deletions", document->deletions}
                         });
        totalAdditions += document->additions;
        totalDeletions += document->deletions;
    }
    emit updateDiff(undoGroupId, fileDiffs, totalAdditions, totalDeletions);
    return {};
}

QString DocumentModule::textGet(const QUrl &documentUrl, const Utf16IndexRange &range) const {
    if (const auto *handler = handlerGet(documentUrl)) return handler->textGet(range);
    if (const auto *pdfWidget = widgetGet<PdfWidget>(documentUrl)) return pdfWidget->textGet(range.start.line);
    return FileModule::textGet(documentUrl, range);
}

void DocumentModule::textSet(const QUrl &documentUrl, const Utf16TextEdit &edit) {
    if (!pageGet(documentUrl)) documentOpen(documentUrl);
    if (const auto *handler = handlerGet(documentUrl)) handler->textSet(edit);
}

void DocumentModule::indicatorFill(const QUrl &documentUrl, const ScintillaIndicator::Value type, const Utf16IndexRange &range, const int time) {
    if (!pageGet(documentUrl)) documentOpen(documentUrl);
    if (const auto *handler = handlerGet(documentUrl)) handler->indicatorFill(type, range, time);
}

void DocumentModule::indicatorClear(const QUrl &documentUrl, const ScintillaIndicator::Value type, const Utf16IndexRange &range) const {
    if (!pageGet(documentUrl)) return;
    if (const auto *handler = handlerGet(documentUrl)) handler->indicatorClear(type, range);
}

void DocumentModule::markerAdd(const QUrl &documentUrl, const ScintillaMarker::Value type, const int line, const int time) {
    if (!pageGet(documentUrl)) documentOpen(documentUrl);
    if (const auto *handler = handlerGet(documentUrl)) handler->markerAdd(type, line, time);
}

void DocumentModule::markerDelete(const QUrl &documentUrl, const ScintillaMarker::Value type, const int line) const {
    if (!pageGet(documentUrl)) return;
    if (const auto *handler = handlerGet(documentUrl)) handler->markerDelete(type, line);
}

void DocumentModule::eolAnnotationClear(const QUrl &documentUrl) const {
    if (const auto *handler = handlerGet(documentUrl)) handler->eolAnnotationClear();
}

void DocumentModule::eolAnnotationSet(const QUrl &documentUrl, const int line, const QString &text) const {
    if (const auto *handler = handlerGet(documentUrl)) handler->eolAnnotationSet(line, text);
}

QJsonArray DocumentModule::diagnosticsGet(const QUrl &documentUrl) const {
    return m_diagnosticsHash.value(documentUrl);
}

// public: lsp
void DocumentModule::diagnosticsNotification(const QUrl &documentUrl, const QJsonArray &diagnostics) {
    m_diagnosticsHash.insert(documentUrl, diagnostics);
    if (auto *codeWidget = widgetGet<CodeWidget>(documentUrl)) codeWidget->diagnosticsNotification(diagnostics);
    emit notificationDiagnostics(documentUrl, diagnostics);
}

void DocumentModule::codeActionRequest(const QUrl &documentUrl, const Utf16IndexRange &range) {
    QJsonArray diagnosticArray{};
    for (const auto &value: m_diagnosticsHash.value(documentUrl)) {
        const QJsonObject diagnostic = value.toObject();
        const QJsonObject diagnosticRange = diagnostic["range"].toObject();
        const QJsonObject start = diagnosticRange["start"].toObject();
        const QJsonObject end = diagnosticRange["end"].toObject();
        if (range.start == Utf16Index{start["line"].toInt(), start["character"].toInt()} &&
            range.end == Utf16Index{end["line"].toInt(), end["character"].toInt()}) {
            diagnosticArray.append(diagnostic);
        }
    }
    const QJsonObject codeActionParams{
        {
            "textDocument", QJsonObject{
                {"uri", documentUrl.toString()}
            }
        },
        {
            "range", QJsonObject{
                {
                    "start", QJsonObject{
                        {"line", range.start.line},
                        {"character", range.start.character}
                    }
                },
                {
                    "end", QJsonObject{
                        {"line", range.end.line},
                        {"character", range.end.character}
                    }
                }
            }
        },
        {
            "context", QJsonObject{
                {"diagnostics", diagnosticArray}
            }
        }
    };
    auto *widget = widgetGet(documentUrl);
    if (!widget) return;

    auto future = emit requestJson(documentUrl, "textDocument/codeAction", codeActionParams);
    future.then(widget, [this, documentUrl](const QJsonObject &response) {
        if (response.contains("error")) return;
        codeActionResponse(documentUrl, response);
    });
}

void DocumentModule::codeActionResponse(const QUrl &documentUrl, const QJsonObject &response) {
    emit responseCodeAction(documentUrl, response["result"].toArray());
}

void DocumentModule::completionRequest(const QUrl &documentUrl, const Utf16Index &index) {
    const QJsonObject completionParams{
        {
            "textDocument", QJsonObject{
                {"uri", documentUrl.toString()}
            }
        },
        {
            "position", QJsonObject{
                {"line", index.line},
                {"character", index.character}
            }
        }
    };
    auto *widget = widgetGet(documentUrl);
    if (!widget) return;

    auto future = emit requestJson(documentUrl, "textDocument/completion", completionParams);
    future.then(widget, [this, documentUrl](const QJsonObject &response) {
        if (response.contains("error")) return;
        completionResponse(documentUrl, response);
    });
}

void DocumentModule::completionResponse(const QUrl &documentUrl, const QJsonObject &response) const {
    const auto result = response["result"];
    const auto items = result.isObject() ? result["items"].toArray() : result.toArray();
    if (const auto *scintilla = handlerGet(documentUrl)) {
        if (scintilla->snippetActive()) return;
        const auto wordRange = scintilla->wordIndexGet();
        const auto index = scintilla->indexGet();
        const auto prefix = scintilla->textGet({wordRange.start, index});
        const auto height = scintilla->lineHeightGet();
        auto position = scintilla->cast<GlobalPoint>(wordRange.start).value;
        position.ry() += height;
        // call completion show
        m_codeAssistant->completionShow(documentUrl, position, wordRange, prefix, items);
    }
}

QFuture<QJsonObject> DocumentModule::completionResolveRequest(const QUrl &documentUrl, const QJsonObject &item) {
    return emit requestJson(documentUrl, "completionItem/resolve", item);
}

void DocumentModule::definitionRequest(const QUrl &documentUrl, const Utf16Index &index) {
    const QJsonObject definitionParams{
        {
            "textDocument", QJsonObject{
                {"uri", documentUrl.toString()}
            }
        },
        {
            "position", QJsonObject{
                {"line", index.line},
                {"character", index.character}
            }
        }
    };
    auto *widget = widgetGet(documentUrl);
    if (!widget) return;

    auto future = emit requestJson(documentUrl, "textDocument/definition", definitionParams);
    future.then(widget, [this, documentUrl](const QJsonObject &response) {
        if (response.contains("error")) return;
        definitionResponse(documentUrl, response);
    });
}

void DocumentModule::definitionResponse(const QUrl &documentUrl, const QJsonObject &response) const {
    if (!response["result"].isArray()) return;
    const auto definitions = response["result"].toArray();
    if (const auto *scintilla = handlerGet(documentUrl)) {
        const auto wordRange = scintilla->wordIndexGet();
        auto position = scintilla->cast<GlobalPoint>(wordRange.start).value;
        position.ry() += scintilla->lineHeightGet();
        // call navigation show
        m_codeAssistant->navigationShow(position, definitions, true);
    }
}

void DocumentModule::diagnosticRequest(const QUrl &documentUrl) {
    const QJsonObject diagnosticParams{
        {"textDocument", QJsonObject{{"uri", documentUrl.toString()}}}
    };
    auto *widget = widgetGet(documentUrl);
    if (!widget) return;

    auto future = emit requestJson(documentUrl, "textDocument/diagnostic", diagnosticParams);
    future.then(widget, [this, documentUrl](const QJsonObject &response) {
        if (response.contains("error")) return;
        diagnosticResponse(documentUrl, response);
    });
}

void DocumentModule::diagnosticResponse(const QUrl &documentUrl, const QJsonObject &response) {
    const auto result = response["result"].toObject();
    if (result["kind"].toString() == "full") diagnosticsNotification(documentUrl, result["items"].toArray());
}

QFuture<QJsonObject> DocumentModule::documentColorRequest(const QUrl &documentUrl) {
    const QJsonObject documentColorParams{
        {"textDocument", QJsonObject{{"uri", documentUrl.toString()}}}
    };
    return emit requestJson(documentUrl, "textDocument/documentColor", documentColorParams);
}

QFuture<QJsonObject> DocumentModule::documentHighlightRequest(const QUrl &documentUrl, const Utf16Index &index) {
    const QJsonObject documentHighlightParams{
        {
            "textDocument", QJsonObject{
                {"uri", documentUrl.toString()}
            }
        },
        {
            "position", QJsonObject{
                {"line", index.line},
                {"character", index.character}
            }
        }
    };
    return emit requestJson(documentUrl, "textDocument/documentHighlight", documentHighlightParams);
}

void DocumentModule::documentSymbolRequest(const QUrl &documentUrl) {
    const QJsonObject documentSymbolParams{
        {
            "textDocument", QJsonObject{
                {"uri", documentUrl.toString()}
            }
        }
    };
    auto *widget = widgetGet(documentUrl);
    if (!widget) return;

    auto future = emit requestJson(documentUrl, "textDocument/documentSymbol", documentSymbolParams);
    future.then(widget, [this, documentUrl](const QJsonObject &response) {
        if (response.contains("error")) return;
        documentSymbolResponse(documentUrl, response);
    });
}

void DocumentModule::documentSymbolResponse(const QUrl &documentUrl, const QJsonObject &response) {
    const auto result = response["result"].toArray();
    if (const auto *codeWidget = widgetGet<CodeWidget>(documentUrl)) codeWidget->documentSymbolResponse(result);
    emit responseDocumentSymbol(documentUrl, result);
}

QFuture<QJsonObject> DocumentModule::foldingRangeRequest(const QUrl &documentUrl) {
    const QJsonObject foldingRangeParams{
        {
            "textDocument", QJsonObject{
                {"uri", documentUrl.toString()}
            }
        }
    };
    return emit requestJson(documentUrl, "textDocument/foldingRange", foldingRangeParams);
}

void DocumentModule::formattingRequest(const QUrl &documentUrl) {
    const QJsonObject formattingParams{
        {
            "textDocument", QJsonObject{
                {"uri", documentUrl.toString()}
            }
        },
        {
            "options", QJsonObject{
                {"tabSize", 4},
                {"insertSpaces", true},
                {"trimTrailingWhitespace", true},
                {"insertFinalNewline", true}
            }
        }
    };
    auto *widget = widgetGet(documentUrl);
    if (!widget) return;

    auto future = emit requestJson(documentUrl, "textDocument/formatting", formattingParams);
    future.then(widget, [this, documentUrl](const QJsonObject &response) {
        if (response.contains("error")) return;
        formattingResponse(documentUrl, response);
    });
}

void DocumentModule::formattingResponse(const QUrl &documentUrl, const QJsonObject &response) const {
    const auto edits = response["result"].toArray();
    if (edits.isEmpty()) g_globalManager->toastModuleGet()->show(ToastLevel::Info, tr("Format"), tr("File is already formatted."));
    else if (const auto *codeWidget = widgetGet<CodeWidget>(documentUrl)) codeWidget->textEditsApply(edits);
}

void DocumentModule::hoverRequest(const QUrl &documentUrl, const Utf16Index &index) {
    const QJsonObject hoverParams{
        {
            "textDocument", QJsonObject{
                {"uri", documentUrl.toString()}
            }
        },
        {
            "position", QJsonObject{
                {"line", index.line},
                {"character", index.character}
            }
        }
    };
    auto *widget = widgetGet(documentUrl);
    if (!widget) return;

    auto future = emit requestJson(documentUrl, "textDocument/hover", hoverParams);
    future.then(widget, [this, documentUrl](const QJsonObject &response) {
        if (response.contains("error")) return;
        hoverResponse(documentUrl, response);
    });
}

void DocumentModule::hoverResponse(const QUrl &documentUrl, const QJsonObject &response) const {
    m_codeAssistant->hoverShow(documentUrl, response["result"]["contents"]);
}

void DocumentModule::implementationRequest(const QUrl &documentUrl, const Utf16Index &index) {
    const QJsonObject implementationParams{
        {
            "textDocument", QJsonObject{
                {"uri", documentUrl.toString()}
            }
        },
        {
            "position", QJsonObject{
                {"line", index.line},
                {"character", index.character}
            }
        }
    };
    auto *widget = widgetGet(documentUrl);
    if (!widget) return;

    auto future = emit requestJson(documentUrl, "textDocument/implementation", implementationParams);
    future.then(widget, [this, documentUrl](const QJsonObject &response) {
        if (response.contains("error")) return;
        implementationResponse(documentUrl, response);
    });
}

void DocumentModule::implementationResponse(const QUrl &documentUrl, const QJsonObject &response) const {
    if (!response["result"].isArray()) return;
    const auto implementations = response["result"].toArray();
    if (const auto *scintilla = handlerGet(documentUrl)) {
        const auto wordRange = scintilla->wordIndexGet();
        auto position = scintilla->cast<GlobalPoint>(wordRange.start).value;
        position.ry() += scintilla->lineHeightGet();
        // call navigation show
        m_codeAssistant->navigationShow(position, implementations, false);
    }
}

void DocumentModule::onTypeFormattingRequest(const QUrl &documentUrl, const Utf16Index &index, const QChar ch) {
    const QJsonObject onTypeFormattingParams{
        {
            "textDocument", QJsonObject{
                {"uri", documentUrl.toString()}
            }
        },
        {
            "position", QJsonObject{
                {"line", index.line},
                {"character", index.character}
            }
        },
        {"ch", QString(ch)},
        {
            "options", QJsonObject{
                {"tabSize", 4},
                {"insertSpaces", true},
                {"trimTrailingWhitespace", true},
                {"insertFinalNewline", true}
            }
        }
    };
    auto *widget = widgetGet(documentUrl);
    if (!widget) return;

    auto future = emit requestJson(documentUrl, "textDocument/onTypeFormatting", onTypeFormattingParams);
    future.then(widget, [this, documentUrl](const QJsonObject &response) {
        if (response.contains("error")) return;
        onTypeFormattingResponse(documentUrl, response);
    });
}

void DocumentModule::onTypeFormattingResponse(const QUrl &documentUrl, const QJsonObject &response) const {
    if (!response["result"].isArray()) return;
    const auto edits = response["result"].toArray();
    const auto *codeWidget = widgetGet<CodeWidget>(documentUrl);
    if (codeWidget && !codeWidget->handler()->snippetActive()) codeWidget->textEditsApply(edits);
}

void DocumentModule::prepareRenameRequest(const QUrl &documentUrl, const Utf16Index &index) {
    const QJsonObject prepareRenameParams{
        {
            "textDocument", QJsonObject{
                {"uri", documentUrl.toString()}
            }
        },
        {
            "position", QJsonObject{
                {"line", index.line},
                {"character", index.character}
            }
        }
    };
    auto *widget = widgetGet(documentUrl);
    if (!widget) return;

    auto future = emit requestJson(documentUrl, "textDocument/prepareRename", prepareRenameParams);
    future.then(widget, [this, documentUrl, index](const QJsonObject &response) {
        if (response.contains("error")) return;
        prepareRenameResponse(documentUrl, index, response);
    });
}

void DocumentModule::prepareRenameResponse(const QUrl &documentUrl, const Utf16Index &index, const QJsonObject &response) const {
    if (!response["result"].isObject()) return;
    QMetaObject::invokeMethod(m_root, "renameShow", documentUrl, index, response["result"]["placeholder"].toString());
}

void DocumentModule::rangeFormattingRequest(const QUrl &documentUrl, const Utf16IndexRange &range) {
    const QJsonObject rangeFormattingParams{
        {
            "textDocument", QJsonObject{
                {"uri", documentUrl.toString()}
            }
        },
        {
            "range", QJsonObject{
                {
                    "start", QJsonObject{
                        {"line", range.start.line},
                        {"character", range.start.character}
                    }
                },
                {
                    "end", QJsonObject{
                        {"line", range.end.line},
                        {"character", range.end.character}
                    }
                }
            }
        },
        {
            "options", QJsonObject{
                {"tabSize", 4},
                {"insertSpaces", true},
                {"trimTrailingWhitespace", true},
                {"insertFinalNewline", true}
            }
        }
    };
    auto *widget = widgetGet(documentUrl);
    if (!widget) return;

    auto future = emit requestJson(documentUrl, "textDocument/rangeFormatting", rangeFormattingParams);
    future.then(widget, [this, documentUrl](const QJsonObject &response) {
        if (response.contains("error")) return;
        rangeFormattingResponse(documentUrl, response);
    });
}

void DocumentModule::rangeFormattingResponse(const QUrl &documentUrl, const QJsonObject &response) const {
    if (!response["result"].isArray()) return;
    const auto edits = response["result"].toArray();
    if (const auto *codeWidget = widgetGet<CodeWidget>(documentUrl)) codeWidget->textEditsApply(edits);
}

void DocumentModule::referencesRequest(const QUrl &documentUrl, const Utf16Index &index) {
    const QJsonObject referencesParams{
        {
            "textDocument", QJsonObject{
                {"uri", documentUrl.toString()}
            }
        },
        {
            "position", QJsonObject{
                {"line", index.line},
                {"character", index.character}
            }
        },
        {
            "context", QJsonObject{
                {"includeDeclaration", false}
            }
        }
    };
    auto *widget = widgetGet(documentUrl);
    if (!widget) return;

    auto future = emit requestJson(documentUrl, "textDocument/references", referencesParams);
    future.then(widget, [this, documentUrl](const QJsonObject &response) {
        if (response.contains("error")) return;
        referencesResponse(documentUrl, response);
    });
}

void DocumentModule::referencesResponse(const QUrl &documentUrl, const QJsonObject &response) const {
    if (!response["result"].isArray()) return;
    const auto references = response["result"].toArray();
    if (const auto *scintilla = handlerGet(documentUrl)) {
        const auto wordRange = scintilla->wordIndexGet();
        auto position = scintilla->cast<GlobalPoint>(wordRange.start).value;
        position.ry() += scintilla->lineHeightGet();
        // call navigation show
        m_codeAssistant->navigationShow(position, references, false);
    }
}

void DocumentModule::renameRequest(const QUrl &documentUrl, const Utf16Index &index, const QString &newName) {
    const QJsonObject renameParams{
        {
            "textDocument", QJsonObject{
                {"uri", documentUrl.toString()}
            }
        },
        {
            "position", QJsonObject{
                {"line", index.line},
                {"character", index.character}
            }
        },
        {"newName", newName}
    };
    auto *widget = widgetGet(documentUrl);
    if (!widget) return;

    auto future = emit requestJson(documentUrl, "textDocument/rename", renameParams);
    future.then(widget, [this, documentUrl](const QJsonObject &response) {
        if (response.contains("error")) return;
        renameResponse(documentUrl, response);
    });
}

void DocumentModule::renameResponse(const QUrl &documentUrl, const QJsonObject &response) {
    if (!response["result"].isObject()) return;
    const auto workspaceEdit = response["result"].toObject();
    // TODO: document changes not supported yet
    for (const auto &value: workspaceEdit["documentChanges"].toArray()) {
        const auto change = value.toObject();
        if (change.contains("kind")) {
            qDebug() << "lsp rename: unsupported file operation";
            return;
        }
    }

    QSet<QUrl> documentUrls{};
    const auto changes = workspaceEdit["changes"].toObject();
    for (auto change = changes.constBegin(); change != changes.constEnd(); ++change) {
        documentUrls.insert(uni_cast<QUrl>(LspUri(change.key())));
    }

    if (documentUrls.isEmpty()) {
        qDebug() << "lsp rename: no changes";
    } else if (documentUrls.size() == 1) {
        if (const auto *codeWidget = widgetGet<CodeWidget>(documentUrl)) codeWidget->textEditsApply(changes.constBegin().value().toArray());
    } else {
        const auto undoGroupId = g_globalManager->undoModuleGet()->undoGroupBegin();
        for (auto change = changes.constBegin(); change != changes.constEnd(); ++change) {
            documentOpen(uni_cast<QUrl>(LspUri(change.key())));
        }
        transactionBegin(undoGroupId);

        const auto transaction = m_transactions.value(undoGroupId);
        for (auto change = changes.constBegin(); change != changes.constEnd(); ++change) {
            const auto targetUrl = uni_cast<QUrl>(LspUri(change.key()));
            const auto *codeWidget = widgetGet<CodeWidget>(targetUrl);
            codeWidget->textEditsApply(change.value().toArray());
            transaction->documents[targetUrl].after = handlerGet(targetUrl)->textGet();
        }

        const auto transactionError = transactionCommit(undoGroupId);
        if (!transactionError.isEmpty()) g_globalManager->toastModuleGet()->show(ToastLevel::Error, tr("Rename"), transactionError);
        const auto commitError = g_globalManager->undoModuleGet()->undoGroupCommit(
            undoGroupId,
            tr("LSP Rename"),
            [](const QString &error) { g_globalManager->toastModuleGet()->show(ToastLevel::Error, tr("Rename"), error); });
        if (!commitError.isEmpty()) g_globalManager->toastModuleGet()->show(ToastLevel::Error, tr("Rename"), commitError);
        g_globalManager->undoModuleGet()->undoGroupRelease(undoGroupId);
    }
}

QFuture<QJsonObject> DocumentModule::semanticTokensRequest(const QUrl &documentUrl) {
    const QJsonObject semanticTokensParams{
        {
            "textDocument", QJsonObject{
                {"uri", documentUrl.toString()}
            }
        }
    };
    return emit requestJson(documentUrl, "textDocument/semanticTokens/full", semanticTokensParams);
}

void DocumentModule::signatureHelpRequest(const QUrl &documentUrl, const Utf16Index &index) {
    const QJsonObject signatureHelpParams{
        {
            "textDocument", QJsonObject{
                {"uri", documentUrl.toString()}
            }
        },
        {
            "position", QJsonObject{
                {"line", index.line},
                {"character", index.character}
            }
        }
    };
    auto *widget = widgetGet(documentUrl);
    if (!widget) return;

    auto future = emit requestJson(documentUrl, "textDocument/signatureHelp", signatureHelpParams);
    future.then(widget, [this, documentUrl](const QJsonObject &response) {
        if (response.contains("error")) return;
        signatureHelpResponse(documentUrl, response);
    });
}

void DocumentModule::signatureHelpResponse(const QUrl &documentUrl, const QJsonObject &response) const {
    if (!response["result"].isObject()) return;
    if (const auto *scintilla = handlerGet(documentUrl)) {
        if (scintilla->snippetActive()) return;
        auto index = scintilla->wordIndexGet().start;
        --index.character;
        const auto position = scintilla->cast<GlobalPoint>(index).value;
        // call signature show
        m_codeAssistant->signatureShow(position, response["result"].toObject());
    }
}

void DocumentModule::typeDefinitionRequest(const QUrl &documentUrl, const Utf16Index &index) {
    const QJsonObject typeDefinitionParams{
        {
            "textDocument", QJsonObject{
                {"uri", documentUrl.toString()}
            }
        },
        {
            "position", QJsonObject{
                {"line", index.line},
                {"character", index.character}
            }
        }
    };
    auto *widget = widgetGet(documentUrl);
    if (!widget) return;

    auto future = emit requestJson(documentUrl, "textDocument/typeDefinition", typeDefinitionParams);
    future.then(widget, [this, documentUrl](const QJsonObject &response) {
        if (response.contains("error")) return;
        typeDefinitionResponse(documentUrl, response);
    });
}

void DocumentModule::typeDefinitionResponse(const QUrl &documentUrl, const QJsonObject &response) const {
    if (!response["result"].isArray()) return;
    const auto typeDefinitions = response["result"].toArray();
    if (const auto *scintilla = handlerGet(documentUrl)) {
        const auto wordRange = scintilla->wordIndexGet();
        auto position = scintilla->cast<GlobalPoint>(wordRange.start).value;
        position.ry() += scintilla->lineHeightGet();
        // call navigation show
        m_codeAssistant->navigationShow(position, typeDefinitions, false);
    }
}

// private
void DocumentModule::Document::widgetSet(DocumentWidget *documentWidget) {
    widget = documentWidget;
    if (const auto *editor = qobject_cast<EditorWidget *>(widget)) handler = editor->handler();
    else if (const auto *conflict = qobject_cast<ConflictWidget *>(widget)) handler = conflict->handler();
    else handler = nullptr;
}

void DocumentModule::Document::stateSave() {
    if (!handler) return;
    selection = handler->selectionGet();
    firstVisibleLine = handler->firstVisibleLineGet();
    foldedLines = handler->foldedLinesGet();
}

void DocumentModule::Document::stateRestore() const {
    if (!handler) return;
    handler->selectionSet(selection);
    handler->foldedLinesSet(foldedLines);
    handler->firstVisibleLineSet(firstVisibleLine);

    if (foldedLines.isEmpty()) return;
    if (auto *code = qobject_cast<CodeWidget *>(widget)) {
        connect(code, &CodeWidget::responseFoldingRange, handler, [editor = handler, lines = foldedLines, first = firstVisibleLine] {
            editor->foldedLinesSet(lines);
            editor->firstVisibleLineSet(first);
        }, Qt::SingleShotConnection);
    }
}

QString DocumentModule::_directoryCreate(const QUrl &directoryUrl) {
    if (!QDir().mkpath(directoryUrl.toLocalFile())) return tr("Directory create failed: unable to create directory.");

    didCreateFilesNotification(directoryUrl);
    emit appendLog(LogType::Info, "directory created at", QString("<a href='%1'>%2</a>").arg(directoryUrl.toString(), directoryUrl.toString()));
    return {};
}

QString DocumentModule::_directoryRename(const QUrl &sourceUrl, const QUrl &targetUrl) {
    const QDir source(sourceUrl.toLocalFile());
    for (const auto &[url, document]: m_documents.asKeyValueRange()) {
        if (!document.widget->documentModified()) continue;
        const auto path = source.relativeFilePath(url.toLocalFile());
        if (path != ".." && !path.startsWith("../") && !QDir::isAbsolutePath(path))
            return tr("Save changes to %1 before moving or renaming it.").arg(url.fileName());
    }
    QFile directory(sourceUrl.toLocalFile());
    if (!directory.rename(targetUrl.toLocalFile())) return tr("Directory rename failed: %1").arg(directory.errorString());

    didRenameFilesNotification(sourceUrl, targetUrl);
    emit appendLog(LogType::Info, "directory renamed to", QString("<a href='%1'>%2</a>").arg(targetUrl.toString(), targetUrl.toString()));
    return {};
}

QString DocumentModule::_directoryDelete(const QUrl &directoryUrl, QUrl &trashUrl) {
    QString trashPath;
    if (!QFile::moveToTrash(directoryUrl.toLocalFile(), &trashPath)) return tr("Directory delete failed: unable to move directory to trash.");

    trashUrl = QUrl::fromLocalFile(trashPath);
    didDeleteFilesNotification(directoryUrl);
    emit appendLog(LogType::Info, "directory deleted", QString("<a href='%1'>%2</a>").arg(trashUrl.toString(), trashUrl.toString()));
    return {};
}

QString DocumentModule::_directoryRestore(const QUrl &directoryUrl, const QUrl &trashUrl) {
    if (!trashUrl.isLocalFile()) return tr("Directory restore failed: trash path is unavailable.");
    if (QFileInfo::exists(directoryUrl.toLocalFile())) return tr("Directory restore failed: path already exists.");

    QFile directory(trashUrl.toLocalFile());
    if (!directory.rename(directoryUrl.toLocalFile())) return tr("Directory restore failed: %1").arg(directory.errorString());

    didCreateFilesNotification(directoryUrl);
    emit appendLog(LogType::Info, "directory restored to", QString("<a href='%1'>%2</a>").arg(directoryUrl.toString(), directoryUrl.toString()));
    return {};
}

QString DocumentModule::_documentCreate(const QUrl &documentUrl) {
    QFile document(documentUrl.toLocalFile());
    if (!document.open(QIODevice::WriteOnly)) return tr("Document create failed: %1").arg(document.errorString());
    document.close();

    didCreateFilesNotification(documentUrl);
    documentOpen(documentUrl);
    emit appendLog(LogType::Info, "document created at", QString("<a href='%1'>%2</a>").arg(documentUrl.toString(), documentUrl.toString()));
    return {};
}

QString DocumentModule::_documentRename(const QUrl &sourceUrl, const QUrl &targetUrl) {
    const QFileInfo source(sourceUrl.toLocalFile());
    for (const auto &[url, document]: m_documents.asKeyValueRange()) {
        if (document.widget->documentModified() && QFileInfo(url.toLocalFile()) == source)
            return tr("Save changes to %1 before moving or renaming it.").arg(url.fileName());
    }
    QFile document(sourceUrl.toLocalFile());
    if (!document.rename(targetUrl.toLocalFile())) return tr("Document rename failed: %1").arg(document.errorString());

    didRenameFilesNotification(sourceUrl, targetUrl);
    emit appendLog(LogType::Info, "document renamed to", QString("<a href='%1'>%2</a>").arg(targetUrl.toString(), targetUrl.toString()));
    return {};
}

QString DocumentModule::_documentDelete(const QUrl &documentUrl, QUrl &trashUrl) {
    QString trashPath;
    if (!QFile::moveToTrash(documentUrl.toLocalFile(), &trashPath)) return tr("Document delete failed: unable to move document to trash.");

    trashUrl = QUrl::fromLocalFile(trashPath);
    didDeleteFilesNotification(documentUrl);
    emit appendLog(LogType::Info, "document deleted", QString("<a href='%1'>%2</a>").arg(trashUrl.toString(), trashUrl.toString()));
    return {};
}

QString DocumentModule::_documentRestore(const QUrl &documentUrl, const QUrl &trashUrl) {
    if (!trashUrl.isLocalFile()) return tr("Document restore failed: trash path is unavailable.");
    if (QFileInfo::exists(documentUrl.toLocalFile())) return tr("Document restore failed: path already exists.");

    QFile document(trashUrl.toLocalFile());
    if (!document.rename(documentUrl.toLocalFile())) return tr("Document restore failed: %1").arg(document.errorString());

    didCreateFilesNotification(documentUrl);
    emit appendLog(LogType::Info, "document restored to", QString("<a href='%1'>%2</a>").arg(documentUrl.toString(), documentUrl.toString()));
    return {};
}

QString DocumentModule::_linesSet(const QUrl &documentUrl, const QStringList &texts, const QList<int> &startLines, const QList<int> &lineCounts) const {
    auto *handler = handlerGet(documentUrl);
    if (handler == nullptr) return tr("Line set failed: document is not editable text.");
    handler->linesSet(texts, startLines, lineCounts);
    return {};
}

QString DocumentModule::_transactionRedo(const QSharedPointer<const DocumentTransaction> &transaction) {
    QHash<QUrl, ScintillaWidget *> handlers{};
    bool atBefore = true;
    bool atAfter = true;
    for (auto document = transaction->documents.cbegin(); document != transaction->documents.cend(); ++document) {
        if (!pageGet(document.key())) documentOpen(document.key());
        auto *handler = handlerGet(document.key());
        if (handler == nullptr) return tr("Document redo failed: document is not editable text.");

        handlers.insert(document.key(), handler);
        const auto current = handler->textGet();
        atBefore = atBefore && current == document->before;
        atAfter = atAfter && current == document->after;
    }
    if (atAfter) return {};
    if (!atBefore) return tr("Document redo failed: document content has changed.");

    for (auto document = transaction->documents.cbegin(); document != transaction->documents.cend(); ++document) {
        handlers.value(document.key())->textSet({FullRange, document->after});
        const auto error = documentSave(document.key());
        if (!error.isEmpty()) return error;
    }
    return {};
}

QString DocumentModule::_transactionUndo(const QSharedPointer<const DocumentTransaction> &transaction) {
    QHash<QUrl, ScintillaWidget *> handlers{};
    bool atBefore = true;
    bool atAfter = true;
    for (auto document = transaction->documents.cbegin(); document != transaction->documents.cend(); ++document) {
        if (!pageGet(document.key())) documentOpen(document.key());
        auto *handler = handlerGet(document.key());
        if (handler == nullptr) return tr("Document undo failed: document is not editable text.");

        handlers.insert(document.key(), handler);
        const auto current = handler->textGet();
        atBefore = atBefore && current == document->before;
        atAfter = atAfter && current == document->after;
    }
    if (atBefore) return {};
    if (!atAfter) return tr("Document undo failed: document content has changed.");

    for (auto document = transaction->documents.cbegin(); document != transaction->documents.cend(); ++document) {
        handlers.value(document.key())->textSet({FullRange, document->before});
        const auto error = documentSave(document.key());
        if (!error.isEmpty()) return error;
    }
    return {};
}

QString DocumentModule::_transactionFlush(const QString &undoGroupId, const QUrl &documentUrl, const bool recursive) {
    const auto transaction = m_transactions.value(undoGroupId);
    if (transaction.isNull()) return {};

    if (!documentUrl.isEmpty()) {
        const auto error = _transactionCheck(undoGroupId, documentUrl, recursive);
        if (!error.isEmpty()) return error;
    }

    const auto matches = [&documentUrl, recursive](const QUrl &url) {
        if (documentUrl.isEmpty()) return true;
        if (url == documentUrl) return true;
        if (!recursive) return false;

        const auto relativePath = QDir(documentUrl.toLocalFile()).relativeFilePath(url.toLocalFile());
        return relativePath != QStringLiteral("..") && !relativePath.startsWith(QStringLiteral("../")) && !relativePath.startsWith(QStringLiteral("..\\")) &&
               !QDir::isAbsolutePath(relativePath);
    };

    auto frozen = QSharedPointer<DocumentTransaction>::create();
    for (auto document = transaction->documents.begin(); document != transaction->documents.end();) {
        if (!matches(document.key())) {
            ++document;
            continue;
        }
        if (document->before != document->after) frozen->documents.insert(document.key(), document.value());
        document = transaction->documents.erase(document);
    }
    if (frozen->documents.isEmpty()) return {};

    const QSharedPointer<const DocumentTransaction> transactionData = frozen;
    auto error = g_globalManager->undoModuleGet()->push(
        tr("Document Edit"),
        [this, transactionData] { return _transactionRedo(transactionData); },
        [this, transactionData] { return _transactionUndo(transactionData); },
        undoGroupId);
    if (error.isEmpty()) return {};

    for (auto document = frozen->documents.cbegin(); document != frozen->documents.cend(); ++document) {
        transaction->documents.insert(document.key(), document.value());
    }
    g_globalManager->undoModuleGet()->undoGroupInvalidate(undoGroupId, error);
    return error;
}

QString DocumentModule::_transactionCheck(const QString &undoGroupId, const QUrl &documentUrl, const bool recursive) const {
    const auto transaction = m_transactions.value(undoGroupId);
    if (transaction.isNull()) return {};

    const auto matches = [&documentUrl, recursive](const QUrl &url) {
        if (url == documentUrl) return true;
        if (!recursive) return false;

        const auto relativePath = QDir(documentUrl.toLocalFile()).relativeFilePath(url.toLocalFile());
        return relativePath != QStringLiteral("..") && !relativePath.startsWith(QStringLiteral("../")) && !relativePath.startsWith(QStringLiteral("..\\")) &&
               !QDir::isAbsolutePath(relativePath);
    };
    for (auto document = transaction->documents.cbegin(); document != transaction->documents.cend(); ++document) {
        if (!matches(document.key())) continue;
        const auto *handler = handlerGet(document.key());
        if (handler != nullptr && handler->textGet() == document->after) continue;

        const auto error = tr("Document operation failed: document content has changed outside the undo group.");
        g_globalManager->undoModuleGet()->undoGroupInvalidate(undoGroupId, error);
        return error;
    }
    return {};
}

void DocumentModule::_transactionRename(const QString &undoGroupId, const QUrl &sourceUrl, const QUrl &targetUrl, const bool recursive) {
    const auto transaction = m_transactions.value(undoGroupId);
    if (transaction.isNull()) return;

    const auto target = [&sourceUrl, &targetUrl, recursive](const QUrl &url) {
        if (url == sourceUrl) return targetUrl;
        if (!recursive) return QUrl{};

        const auto relativePath = QDir(sourceUrl.toLocalFile()).relativeFilePath(url.toLocalFile());
        if (relativePath == QStringLiteral("..") || relativePath.startsWith(QStringLiteral("../")) || relativePath.startsWith(QStringLiteral("..\\")) ||
            QDir::isAbsolutePath(relativePath))
            return QUrl{};
        return QUrl::fromLocalFile(QDir(targetUrl.toLocalFile()).filePath(relativePath));
    };

    QHash<QUrl, DocumentTextState> renamedDocuments{};
    for (auto document = transaction->documents.begin(); document != transaction->documents.end();) {
        const auto targetUrl = target(document.key());
        if (targetUrl.isEmpty()) {
            ++document;
            continue;
        }
        renamedDocuments.insert(targetUrl, document.value());
        document = transaction->documents.erase(document);
    }
    for (auto document = renamedDocuments.cbegin(); document != renamedDocuments.cend(); ++document) {
        transaction->documents.insert(document.key(), document.value());
    }

    QHash<QUrl, DocumentDiffState> renamedDiffs{};
    for (auto diff = transaction->diffs.begin(); diff != transaction->diffs.end();) {
        const auto targetUrl = target(diff.key());
        if (targetUrl.isEmpty()) {
            ++diff;
            continue;
        }
        renamedDiffs.insert(targetUrl, diff.value());
        diff = transaction->diffs.erase(diff);
    }
    for (auto diff = renamedDiffs.cbegin(); diff != renamedDiffs.cend(); ++diff) {
        auto &targetDiff = transaction->diffs[diff.key()];
        targetDiff.additions += diff->additions;
        targetDiff.deletions += diff->deletions;
    }

    QVariantMap fileDiffs{};
    int totalAdditions{};
    int totalDeletions{};
    for (auto diff = transaction->diffs.cbegin(); diff != transaction->diffs.cend(); ++diff) {
        fileDiffs.insert(diff.key().toString(), QVariantHash{
                             {"path", QDir(g_workspaceUrl.toLocalFile()).relativeFilePath(diff.key().toLocalFile())},
                             {"additions", diff->additions},
                             {"deletions", diff->deletions}
                         });
        totalAdditions += diff->additions;
        totalDeletions += diff->deletions;
    }
    emit updateDiff(undoGroupId, fileDiffs, totalAdditions, totalDeletions);
}

DocumentWidget *DocumentModule::widgetGet(const QUrl &documentUrl) const {
    return m_documents.value(documentUrl).widget;
}

DocumentPage *DocumentModule::pageGet(const QUrl &documentUrl) const {
    return m_documents.value(documentUrl).page;
}

ScintillaWidget *DocumentModule::handlerGet(const QUrl &documentUrl) const {
    return m_documents.value(documentUrl).handler;
}

void DocumentModule::documentRegister(DocumentPage *documentPage) {
    QJSEngine::setObjectOwnership(documentPage, QJSEngine::CppOwnership);
    auto &document = m_documents[documentPage->documentUrl()];
    document.page = documentPage;
    document.widgetSet(documentPage->widgetGet());
    connect(documentPage, &DocumentPage::isFocusedChanged, this, [this, documentPage](const bool status) { documentFocus(documentPage, status); });
    connect(documentPage, &DocumentPage::closeRequest, this, [this](const QUrl &url) {
        QMetaObject::invokeMethod(m_root, "saveShow", url, url.fileName());
    });
    connect(documentPage, &DocumentPage::closeDocument, this, qOverload<const QUrl &>(&DocumentModule::documentClose));
}

void DocumentModule::documentDock(DocumentPage *page) const {
    if (m_focusedUrl.isEmpty()) {
        m_welcomePage->open();
        m_welcomePage->addDockWidgetAsTab(page);
        m_welcomePage->close();
    } else {
        pageGet(m_focusedUrl)->addDockWidgetAsTab(page);
    }
}

void DocumentModule::documentFocus(DocumentPage *documentPage, const bool status) {
    if (status && pageGet(documentPage->documentUrl())) focusedUrlSet(documentPage->documentUrl());
    auto *handler = handlerGet(documentPage->documentUrl());
    if (handler == nullptr) return;
    if (status) {
        handler->focusSet(true);
    } else if (widgetGet<CodeWidget>(documentPage->documentUrl())) {
        handler->indicatorClear(ScintillaIndicator::Highlight);
        handler->indicatorClear(ScintillaIndicator::Read);
        handler->indicatorClear(ScintillaIndicator::Write);
    }
}

void DocumentModule::focusedUrlSet(const QUrl &documentUrl) {
    if (m_focusedUrl == documentUrl) return;
    m_focusedUrl = documentUrl;
    const auto *handler = handlerGet(documentUrl);
    selectionSet(handler ? handler->selectionInfoGet() : QVariantHash{});
    emit focusedUrlChanged();
    emit eolModeChanged();
}

void DocumentModule::selectionSet(const QVariantHash &selection) {
    if (m_selection == selection) return;
    m_selection = selection;
    emit selectionChanged();
}

void DocumentModule::documentClose(const QUrl &documentUrl) {
    if (documentUrl.isLocalFile()) m_watcher->removePath(documentUrl.toLocalFile());
    m_documents.remove(documentUrl);
    if (g_terminating) return;
    if (!pageGet(m_focusedUrl)) {
        auto next = m_documents.cbegin();
        while (next != m_documents.cend() && !next->page) ++next;
        focusedUrlSet(next == m_documents.cend() ? QUrl{} : next.key());
        if (m_focusedUrl.isEmpty()) m_welcomePage->open();
    }
    emit appendLog(LogType::Info, "document closed", QString("<a href='%1'>%2</a>").arg(documentUrl.toString(), documentUrl.toString()));
}

void DocumentModule::snippetInsert(const QUrl &documentUrl, const Utf16TextEdit &snippetEdit, const QList<Utf16TextEdit> &additionalEdits) const {
    if (auto *handler = handlerGet(documentUrl)) handler->snippetInsert(snippetEdit, additionalEdits);
}

void DocumentModule::navigationRecord(const QUrl &documentUrl, const Utf16Index &index) {
    const auto *handler = documentUrl.isEmpty() ? handlerGet(m_focusedUrl) : nullptr;
    if (documentUrl.isEmpty() && !handler) return;
    if (canGoForward()) m_navigationHistory.resize(m_navigationIndex + 1);
    if (handler) m_navigationHistory.append({m_focusedUrl, handler->indexGet()});
    else m_navigationHistory.append({documentUrl, index});
    ++m_navigationIndex;
    emit historyChanged();
}

void DocumentModule::didCreateFilesNotification(const QUrl &documentUrl) {
    const QJsonObject params{
        {
            "files", QJsonArray{
                QJsonObject{
                    {"uri", documentUrl.toString()}
                }
            }
        }
    };
    emit notificationJson("workspace/didCreateFiles", params);
}

void DocumentModule::didRenameFilesNotification(const QUrl &oldUrl, const QUrl &newUrl) {
    const QJsonObject params{
        {
            "files", QJsonArray{
                QJsonObject{
                    {"oldUri", oldUrl.toString()},
                    {"newUri", newUrl.toString()}
                }
            }
        }
    };
    emit notificationJson("workspace/didRenameFiles", params);
}

void DocumentModule::didDeleteFilesNotification(const QUrl &documentUrl) {
    const QJsonObject params{
        {
            "files", QJsonArray{
                QJsonObject{
                    {"uri", documentUrl.toString()}
                }
            }
        }
    };
    emit notificationJson("workspace/didDeleteFiles", params);
}
