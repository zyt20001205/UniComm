#ifndef UNICOMM_DOCUMENTMODULE_H
#define UNICOMM_DOCUMENTMODULE_H

#include <QFuture>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QSharedPointer>
#include <QtQmlIntegration/qqmlintegration.h>
#include <kddockwidgets/qtwidgets/views/DockWidget.h>

#include "document/module/documentWidget.h"
#include "types/logTypes.h"
#include "types/scintillaType.h"

class QFileSystemWatcher;

class CodeAssistant;
class DocumentPage;
class ScintillaWidget;

class DocumentModule : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("DocumentModule is created by C++.")
    Q_MOC_INCLUDE("document/documentPage.h")
    Q_PROPERTY(QUrl focusedUrl READ focusedUrlGet NOTIFY focusedUrlChanged)
    Q_PROPERTY(QVariantHash selection READ selectionGet NOTIFY selectionChanged)
    Q_PROPERTY(ScintillaCodePage::Value codePage READ codePageGet NOTIFY focusedUrlChanged)
    Q_PROPERTY(ScintillaEolMode::Value eolMode READ eolModeGet NOTIFY eolModeChanged)
    Q_PROPERTY(bool useTabs READ useTabsGet NOTIFY focusedUrlChanged)
    Q_PROPERTY(int indentWidth READ indentWidthGet NOTIFY focusedUrlChanged)
    Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY historyChanged)
    Q_PROPERTY(bool canGoForward READ canGoForward NOTIFY historyChanged)

public:
    explicit DocumentModule(QWidget *parent = nullptr);

    ~DocumentModule() override;

    void frontendInit();

    void layoutRestore();

    [[nodiscard]] QUrl focusedUrlGet() const {
        return pageGet(m_focusedUrl) ? m_focusedUrl : QUrl{};
    }

    [[nodiscard]] QVariantHash selectionGet() const {
        return m_selection;
    }

    [[nodiscard]] KDDockWidgets::QtWidgets::DockWidget *welcomePage() const {
        return m_welcomePage;
    }

    void documentConfigSave();

    void scriptFontReload(const QJsonObject &fontConfigScript) const;

    void scriptFontSave(const QJsonObject &fontConfigScript);

    [[nodiscard]] DocumentWidget *widgetConstruct(const QUrl &documentUrl);

    [[nodiscard]] DocumentPage *pageConstruct(const QUrl &documentUrl);

    [[nodiscard]] QWidget *documentPreview(const QUrl &documentUrl);

    void documentRelease(QWidget *preview);

    Q_INVOKABLE DocumentPage *documentOpen(const QUrl &documentUrl);

    void diffOpen(const QString &leftTitle, const QByteArray &leftContent, const QString &rightTitle, const QByteArray &rightContent);

    Q_INVOKABLE void documentGoto() const;

    [[nodiscard]] QJsonArray directoryList(const QUrl &directoryUrl) const;

    Q_INVOKABLE [[nodiscard]] QString directoryCreate(const QUrl &directoryUrl, const QString &undoGroupId = {});

    Q_INVOKABLE [[nodiscard]] QString directoryRename(const QUrl &sourceUrl, const QUrl &targetUrl, const QString &undoGroupId = {});

    Q_INVOKABLE [[nodiscard]] QString directoryDelete(const QUrl &directoryUrl, const QString &undoGroupId = {});

    Q_INVOKABLE [[nodiscard]] QString documentCreate(const QUrl &documentUrl, const QString &undoGroupId = {});

    Q_INVOKABLE [[nodiscard]] QString documentRename(const QUrl &sourceUrl, const QUrl &targetUrl, const QString &undoGroupId = {});

    Q_INVOKABLE [[nodiscard]] QString documentDelete(const QUrl &documentUrl, const QString &undoGroupId = {});

    Q_INVOKABLE [[nodiscard]] QString documentSave(const QUrl &documentUrl) const;

    Q_INVOKABLE void documentClose(const QUrl &documentUrl, bool save) const;

    void documentReload(const QString &documentPath);

    void iconUpdate(const QUrl &documentUrl) const;

    void contextMenuShow() const;

    Q_INVOKABLE [[nodiscard]] QVariantHash menuLoad(const QString &name) const;

    Q_INVOKABLE void menuCall(const QString &name) const;

    [[nodiscard]] ScintillaCodePage::Value codePageGet() const;

    [[nodiscard]] ScintillaEolMode::Value eolModeGet() const;

    Q_INVOKABLE void eolModeSet(const QUrl &documentUrl, ScintillaEolMode::Value eolMode);

    Q_INVOKABLE [[nodiscard]] bool eolViewGet(const QUrl &documentUrl) const;

    Q_INVOKABLE void eolViewSet(const QUrl &documentUrl, bool status) const;

    [[nodiscard]] bool useTabsGet() const;

    [[nodiscard]] int indentWidthGet() const;

    Q_INVOKABLE void foldCurrent(const QUrl &documentUrl, ScintillaFoldAction::Value action) const;

    Q_INVOKABLE void foldRecursively(const QUrl &documentUrl, ScintillaFoldAction::Value action) const;

    Q_INVOKABLE void foldAll(const QUrl &documentUrl, ScintillaFoldAction::Value action) const;

    [[nodiscard]] bool canGoBack() const {
        return m_navigationIndex > 0;
    }

    [[nodiscard]] bool canGoForward() const {
        return m_navigationIndex + 1 < m_navigationHistory.size();
    }

    Q_INVOKABLE void navigationPrev();

    Q_INVOKABLE void navigationNext();

    void focusSet(const QUrl &documentUrl, bool status);

    Q_INVOKABLE void indexSet(const QUrl &documentUrl, const Utf16Index &index);

    void transactionBegin(const QString &undoGroupId);

    [[nodiscard]] QString transactionCommit(const QString &undoGroupId);

    [[nodiscard]] int lineCountGet(const QUrl &documentUrl) const;

    [[nodiscard]] QString linesGet(const QUrl &documentUrl, int startLine, int lineCount) const;

    [[nodiscard]] QString linesSet(const QUrl &documentUrl, const QStringList &texts, const QList<int> &startLines, const QList<int> &lineCounts,
                                   const QString &undoGroupId = {});

    [[nodiscard]] QString textGet(const QUrl &documentUrl, const Utf16IndexRange &range = FullRange) const;

    void textSet(const QUrl &documentUrl, const Utf16TextEdit &edit);

    void indicatorFill(const QUrl &documentUrl, ScintillaIndicator::Value type, const Utf16IndexRange &range, int time = -1);

    void indicatorClear(const QUrl &documentUrl, ScintillaIndicator::Value type, const Utf16IndexRange &range = FullRange) const;

    void markerAdd(const QUrl &documentUrl, ScintillaMarker::Value type, int line, int time = -1);

    void markerDelete(const QUrl &documentUrl, ScintillaMarker::Value type, int line = -1) const;

    void eolAnnotationClear(const QUrl &documentUrl) const;

    void eolAnnotationSet(const QUrl &documentUrl, int line, const QString &text) const;

    [[nodiscard]] QJsonArray diagnosticsGet(const QUrl &documentUrl) const;

    void diagnosticsNotification(const QUrl &documentUrl, const QJsonArray &diagnostics);

    void codeActionRequest(const QUrl &documentUrl, const Utf16IndexRange &range);

    void codeActionResponse(const QUrl &documentUrl, const QJsonObject &response);

    Q_INVOKABLE void completionRequest(const QUrl &documentUrl, const Utf16Index &index);

    void completionResponse(const QUrl &documentUrl, const QJsonObject &response) const;

    [[nodiscard]] QFuture<QJsonObject> completionResolveRequest(const QUrl &documentUrl, const QJsonObject &item);

    Q_INVOKABLE void definitionRequest(const QUrl &documentUrl, const Utf16Index &index);

    void definitionResponse(const QUrl &documentUrl, const QJsonObject &response) const;

    void diagnosticRequest(const QUrl &documentUrl);

    void diagnosticResponse(const QUrl &documentUrl, const QJsonObject &response);

    [[nodiscard]] QFuture<QJsonObject> documentColorRequest(const QUrl &documentUrl);

    [[nodiscard]] QFuture<QJsonObject> documentHighlightRequest(const QUrl &documentUrl, const Utf16Index &index);

    void documentSymbolRequest(const QUrl &documentUrl);

    void documentSymbolResponse(const QUrl &documentUrl, const QJsonObject &response);

    [[nodiscard]] QFuture<QJsonObject> foldingRangeRequest(const QUrl &documentUrl);

    Q_INVOKABLE void formattingRequest(const QUrl &documentUrl);

    void formattingResponse(const QUrl &documentUrl, const QJsonObject &response) const;

    void hoverRequest(const QUrl &documentUrl, const Utf16Index &index);

    void hoverResponse(const QUrl &documentUrl, const QJsonObject &response) const;

    Q_INVOKABLE void implementationRequest(const QUrl &documentUrl, const Utf16Index &index);

    void implementationResponse(const QUrl &documentUrl, const QJsonObject &response) const;

    void onTypeFormattingRequest(const QUrl &documentUrl, const Utf16Index &index, QChar ch);

    void onTypeFormattingResponse(const QUrl &documentUrl, const QJsonObject &response) const;

    Q_INVOKABLE void prepareRenameRequest(const QUrl &documentUrl, const Utf16Index &index);

    void prepareRenameResponse(const QUrl &documentUrl, const Utf16Index &index, const QJsonObject &response) const;

    Q_INVOKABLE void rangeFormattingRequest(const QUrl &documentUrl, const Utf16IndexRange &range);

    void rangeFormattingResponse(const QUrl &documentUrl, const QJsonObject &response) const;

    Q_INVOKABLE void referencesRequest(const QUrl &documentUrl, const Utf16Index &index);

    void referencesResponse(const QUrl &documentUrl, const QJsonObject &response) const;

    Q_INVOKABLE void renameRequest(const QUrl &documentUrl, const Utf16Index &index, const QString &newName);

    void renameResponse(const QUrl &documentUrl, const QJsonObject &response);

    [[nodiscard]] QFuture<QJsonObject> semanticTokensRequest(const QUrl &documentUrl);

    void signatureHelpRequest(const QUrl &documentUrl, const Utf16Index &index);

    void signatureHelpResponse(const QUrl &documentUrl, const QJsonObject &response) const;

    Q_INVOKABLE void typeDefinitionRequest(const QUrl &documentUrl, const Utf16Index &index);

    void typeDefinitionResponse(const QUrl &documentUrl, const QJsonObject &response) const;

signals:
    void documentSaved(const QUrl &documentUrl) const;

    void focusedUrlChanged();

    void selectionChanged();

    void eolModeChanged();

    void historyChanged();

    void appendLog(LogType::Value type, const QString &prefix, const QString &message);

    void updateDiff(const QString &undoGroupId, const QVariantMap &fileDiffs, int additions, int deletions);

    void toggleBreakpoint(const QUrl &documentUrl, int line);

    void notificationJson(const QString &method, const QJsonObject &params);

    void notificationDiagnostics(const QUrl &documentUrl, const QJsonArray &diagnostics);

    QFuture<QJsonObject> requestJson(const QUrl &documentUrl, const QString &method, const QJsonObject &params);

    void responseCodeAction(const QUrl &documentUrl, const QJsonArray &result);

    void responseDocumentSymbol(const QUrl &documentUrl, const QJsonArray &symbols);

private:
    struct Document {
        DocumentWidget *widget{};
        DocumentPage *page{};
        ScintillaWidget *handler{};
        Utf16IndexRange selection{};
        int firstVisibleLine{};
        QList<int> foldedLines{};

        void widgetSet(DocumentWidget *documentWidget);

        void stateSave();

        void stateRestore() const;
    };

    struct NavigationEntry {
        QUrl documentUrl{};
        Utf16Index index{};
    };

    struct DocumentTextState {
        QString before{};
        QString after{};
        bool dirty{};
    };

    struct DocumentDiffState {
        int additions{};
        int deletions{};
    };

    struct DocumentTransaction {
        QHash<QUrl, DocumentTextState> documents{};
        QHash<QUrl, DocumentDiffState> diffs{};
    };

    QString _directoryCreate(const QUrl &directoryUrl);

    QString _directoryRename(const QUrl &sourceUrl, const QUrl &targetUrl);

    QString _directoryDelete(const QUrl &directoryUrl, QUrl &trashUrl);

    QString _directoryRestore(const QUrl &directoryUrl, const QUrl &trashUrl);

    QString _documentCreate(const QUrl &documentUrl);

    QString _documentRename(const QUrl &sourceUrl, const QUrl &targetUrl);

    QString _documentDelete(const QUrl &documentUrl, QUrl &trashUrl);

    QString _documentRestore(const QUrl &documentUrl, const QUrl &trashUrl);

    QString _linesSet(const QUrl &documentUrl, const QStringList &texts, const QList<int> &startLines, const QList<int> &lineCounts) const;

    QString _transactionRedo(const QSharedPointer<const DocumentTransaction> &transaction);

    QString _transactionUndo(const QSharedPointer<const DocumentTransaction> &transaction);

    QString _transactionFlush(const QString &undoGroupId, const QUrl &documentUrl = {}, bool recursive = false);

    QString _transactionCheck(const QString &undoGroupId, const QUrl &documentUrl, bool recursive) const;

    void _transactionRename(const QString &undoGroupId, const QUrl &sourceUrl, const QUrl &targetUrl, bool recursive);

    [[nodiscard]] DocumentWidget *widgetGet(const QUrl &documentUrl) const;

    template<typename T>
    [[nodiscard]] T *widgetGet(const QUrl &documentUrl) const {
        return qobject_cast<T *>(widgetGet(documentUrl));
    }

    [[nodiscard]] DocumentPage *pageGet(const QUrl &documentUrl) const;

    [[nodiscard]] ScintillaWidget *handlerGet(const QUrl &documentUrl) const;

    void documentRegister(DocumentPage *page);

    void documentDock(DocumentPage *page) const;

    void documentFocus(DocumentPage *documentPage, bool status);

    void focusedUrlSet(const QUrl &documentUrl);

    void selectionSet(const QVariantHash &selection);

    void documentClose(const QUrl &documentUrl);

    void snippetInsert(const QUrl &documentUrl, const Utf16TextEdit &snippetEdit, const QList<Utf16TextEdit> &additionalEdits) const;

    void navigationRecord(const QUrl &documentUrl, const Utf16Index &index);

    void didCreateFilesNotification(const QUrl &documentUrl);

    void didRenameFilesNotification(const QUrl &oldUrl, const QUrl &newUrl);

    void didDeleteFilesNotification(const QUrl &documentUrl);

    QObject *m_root{};
    QJsonObject m_config{};
    QUrl m_focusedUrl{};
    QVariantHash m_selection{};
    QFileSystemWatcher *m_watcher{};
    KDDockWidgets::QtWidgets::DockWidget *m_welcomePage{};
    CodeAssistant *m_codeAssistant{};
    QHash<QUrl, Document> m_documents{};
    QHash<QString, QSharedPointer<DocumentTransaction> > m_transactions{};
    QHash<QUrl, QJsonArray> m_diagnosticsHash{};
    QList<NavigationEntry> m_navigationHistory{};
    qsizetype m_navigationIndex{-1};
};

#endif //UNICOMM_DOCUMENTMODULE_H
