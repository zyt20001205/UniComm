#ifndef UNICOMM_CODEPAGE_H
#define UNICOMM_CODEPAGE_H

#include "textPage.h"
#include "document/module/codeWidget.h"

class SymbolWidget;

class CodePage final : public TextPage {
    Q_OBJECT

public:
    explicit CodePage(const QJsonObject &documentConfig = QJsonObject(), const QUrl &documentUrl = QUrl());

    ~CodePage() override = default;

    void propertySet() const override;

    [[nodiscard]] QVariantHash menuLoad(const QString &name) const;

    void menuCall(const QString &name) const;

    // public: lsp
    void diagnosticsNotification(const QJsonArray &diagnostics) const;

    void documentColorResponse(const QJsonArray &result) const;

    void documentHighlightResponse(const QJsonArray &result) const;

    void documentSymbolResponse(const QJsonArray &result) const;

    void foldingRangeResponse(const QJsonArray &result) const;

    void formattingResponse(const QString &newText) const;

    void onTypeFormattingResponse(const QJsonObject &newText) const;

    void rangeFormattingResponse(const QString &newText) const;

    void renameResponse(const QJsonArray &changes) const;

    void semanticTokensResponse(const QJsonArray &data) const;

signals:
    void showContextMenu();

    void toggleBreakpoint(const QUrl &documentUrl, int line);

    void requestCompletion(const QUrl &documentUrl, int line, int character);

    void requestDefinition(const QUrl &documentUrl, int line, int character);

    void requestDocumentColor(const QUrl &documentUrl);

    void requestDocumentHighlight(const QUrl &documentUrl, int line, int character);

    void requestDocumentSymbol(const QUrl &documentUrl);

    void requestFoldingRange(const QUrl &documentUrl);

    void requestFormatting(const QUrl &documentUrl);

    void requestHover(const QUrl &documentUrl, int line, int character);

    void requestImplementation(const QUrl &documentUrl, int line, int character);

    void requestOnTypeFormatting(const QUrl &documentUrl, int line, int character, QChar ch);

    void requestPrepareRename(const QUrl &documentUrl, int line, int character);

    void requestReferences(const QUrl &documentUrl, int line, int character);

    void requestSemanticTokens(const QUrl &documentUrl);

    void requestSignatureHelp(const QUrl &documentUrl, int line, int character);

    void requestTypeDefinition(const QUrl &documentUrl, int line, int character);

    void notificationJson(const QString &method, const QJsonObject &params);

    void showDiagnostic(const QVariantHash &diagnosticSession, const QString &message);

private:
    CodeWidget *const m_codeWidget;
    SymbolWidget *m_symbolWidget{};
};

#endif //UNICOMM_CODEPAGE_H
