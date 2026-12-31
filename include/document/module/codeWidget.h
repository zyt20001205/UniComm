#ifndef UNICOMM_CODEWIDGET_H
#define UNICOMM_CODEWIDGET_H

#include <QFuture>
#include <QJsonArray>
#include <optional>

#include "editorWidget.h"
#include "ScintillaTypes.h"
#include "types/documentTypes.h"

class SymbolWidget;

class CodeWidget final : public EditorWidget {
    Q_OBJECT

public:
    explicit CodeWidget(const QJsonObject &documentConfig, const QUrl &documentUrl, QWidget *parent = nullptr);

    ~CodeWidget() override;

    void frontendInit() override;

    [[nodiscard]] QString documentSave() override;

    [[nodiscard]] QVariant actionGet(DocumentAction::Value action) const override;

    void actionSet(DocumentAction::Value action) override;

    // public: lsp
    void diagnosticsNotification(const QJsonArray &diagnostics);

    void documentSymbolResponse(const QJsonArray &result) const;

    void hoverResponse(const Utf16IndexRange &range);

    void textEditsApply(const QJsonArray &edits) const;

    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void toggleBreakpoint(const QUrl &documentUrl, int line);

    void notificationJson(const QString &method, const QJsonObject &params);

    void requestCompletion(const QUrl &documentUrl, const Utf16Index &index);

    QFuture<QJsonObject> requestDefinition(const QUrl &documentUrl, const Utf16Index &index);

    void requestDiagnostic(const QUrl &documentUrl);

    QFuture<QJsonObject> requestDocumentColor(const QUrl &documentUrl);

    QFuture<QJsonObject> requestDocumentHighlight(const QUrl &documentUrl, const Utf16Index &index);

    void requestDocumentSymbol(const QUrl &documentUrl);

    QFuture<QJsonObject> requestFoldingRange(const QUrl &documentUrl);

    void requestFormatting(const QUrl &documentUrl);

    void requestHover(const QUrl &documentUrl, const Utf16Index &index);

    QFuture<QJsonObject> requestImplementation(const QUrl &documentUrl, const Utf16Index &index);

    void requestOnTypeFormatting(const QUrl &documentUrl, const Utf16Index &index, QChar ch);

    void requestPrepareRename(const QUrl &documentUrl, const Utf16Index &index);

    void requestRangeFormatting(const QUrl &documentUrl, const Utf16IndexRange &range);

    QFuture<QJsonObject> requestReferences(const QUrl &documentUrl, const Utf16Index &index);

    QFuture<QJsonObject> requestSemanticTokens(const QUrl &documentUrl);

    void requestSignatureHelp(const QUrl &documentUrl, const Utf16Index &index);

    QFuture<QJsonObject> requestTypeDefinition(const QUrl &documentUrl, const Utf16Index &index);

    void responseFoldingRange() const;

    void showDiagnostic(const QUrl &documentUrl, const QPoint &position, const QString &message);

    void hideDwell(const QUrl &documentUrl);

    void showNavigation(const QPoint &position, const QJsonArray &navigations);

protected:
    void selectionChange() override;

    void charAdd(int ch) override;

    void indicatorInit() const override;

    void marginInit() const override;

    void markerInit() const override;

    void styleInit() const override;

private:
    [[nodiscard]] Utf16Index selectionIndexGet() const {
        return {m_selection.value("line").toInt(), m_selection.value("character").toInt()};
    }

    void contentChange();

    void modified(Scintilla::ModificationFlags type, Scintilla::Position position, Scintilla::Position length, Scintilla::Position linesAdded, const QByteArray &text);

    void hoverClear();

    // private: file
    void breakpointLoad() const;

    // private: lsp
    void didOpenNotification();

    void didChangeNotification();

    void didSaveNotification();

    void didCloseNotification();

    void completionRequest();

    void definitionRequest();

    void diagnosticRequest();

    void documentColorRequest();

    void documentColorResponse(const QJsonObject &response) const;

    void documentHighlightRequest();

    void documentHighlightResponse(const QJsonObject &response) const;

    void documentSymbolRequest();

    void foldingRangeRequest();

    void foldingRangeResponse(const QJsonObject &response) const;

    void formattingRequest();

    void hoverRequest();

    void implementationRequest();

    void prepareRenameRequest();

    void referencesRequest();

    void onTypeFormattingRequest(QChar ch);

    void semanticTokensRequest();

    void semanticTokensResponse(const QJsonObject &response) const;

    void signatureHelpRequest();

    void typeDefinitionRequest();

    // private: typo
    void spellCheck();

    // private: misc
    void commentToggle();

    void navigationShow(QList<QFuture<QJsonObject> > requests);

    void navigationToggle(Scintilla::Position position = -1) const;

    SymbolWidget *m_symbolWidget{};
    QTimer *m_contentTimer{};
    QTimer *m_dwellTimer{};
    std::optional<PositionRange> m_hover;

    int m_version = 1;
    QJsonArray m_changes{};
    QJsonArray m_diagnostic{};
    QList<Utf16IndexRange> m_typos{};
};

#endif //UNICOMM_CODEWIDGET_H
