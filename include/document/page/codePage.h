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

    void frontendInit() const override;

    [[nodiscard]] QVariantHash menuLoad(const QString &name) const;

    void menuCall(const QString &name) const;

    // public: lsp
    void diagnosticsNotification(const QJsonArray &diagnostics) const;

    void documentSymbolResponse(const QJsonArray &result) const;

    void textEditsApply(const QJsonArray &edits) const;

signals:
    void showContextMenu();

    void toggleBreakpoint(const QUrl &documentUrl, int line);

    void notificationJson(const QString &method, const QJsonObject &params);

    void requestCompletion(const QUrl &documentUrl, const Utf16Index &index);

    void requestDefinition(const QUrl &documentUrl, const Utf16Index &index);

    void requestDiagnostic(const QUrl &documentUrl);

    QFuture<QJsonObject> requestDocumentColor(const QUrl &documentUrl);

    QFuture<QJsonObject> requestDocumentHighlight(const QUrl &documentUrl, const Utf16Index &index);

    void requestDocumentSymbol(const QUrl &documentUrl);

    QFuture<QJsonObject> requestFoldingRange(const QUrl &documentUrl);

    void requestFormatting(const QUrl &documentUrl);

    void requestHover(const QUrl &documentUrl, const Utf16Index &index);

    void requestImplementation(const QUrl &documentUrl, const Utf16Index &index);

    void requestOnTypeFormatting(const QUrl &documentUrl, const Utf16Index &index, QChar ch);

    void requestPrepareRename(const QUrl &documentUrl, const Utf16Index &index);

    void requestReferences(const QUrl &documentUrl, const Utf16Index &index);

    QFuture<QJsonObject> requestSemanticTokens(const QUrl &documentUrl);

    void requestSignatureHelp(const QUrl &documentUrl, const Utf16Index &index);

    void requestTypeDefinition(const QUrl &documentUrl, const Utf16Index &index);

    void showDiagnostic(const QUrl &documentUrl, const QPoint &position, const QString &message);

private:
    CodeWidget *const m_codeWidget;
    SymbolWidget *m_symbolWidget{};
};

#endif //UNICOMM_CODEPAGE_H
