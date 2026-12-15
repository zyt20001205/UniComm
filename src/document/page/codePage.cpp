#include "document/page/codePage.h"

#include <QLayout>

#include "document/module/scintilla/scintillaWidget.h"
#include "document/module/symbolWidget.h"

// public
CodePage::CodePage(const QJsonObject &documentConfig, const QUrl &documentUrl)
    : TextPage(documentUrl, new CodeWidget(documentConfig, documentUrl)),
      m_codeWidget(static_cast<CodeWidget *>(m_editorWidget)),
      m_symbolWidget(new SymbolWidget(m_codeWidget)) {
    m_codeWidget->layout()->addWidget(m_symbolWidget);

    connect(m_codeWidget, &CodeWidget::showContextMenu, this, &CodePage::showContextMenu);
    connect(m_codeWidget, &CodeWidget::toggleBreakpoint, this, &CodePage::toggleBreakpoint);
    connect(m_codeWidget, &CodeWidget::notificationJson, this, &CodePage::notificationJson);
    connect(this, &DocumentPage::closeDocument, m_codeWidget, &CodeWidget::didCloseNotification);
    connect(m_codeWidget, &CodeWidget::requestCompletion, this, &CodePage::requestCompletion);
    connect(m_codeWidget, &CodeWidget::requestDefinition, this, &CodePage::requestDefinition);
    connect(m_codeWidget, &CodeWidget::requestDocumentColor, this, &CodePage::requestDocumentColor);
    connect(m_codeWidget, &CodeWidget::requestDocumentHighlight, this, &CodePage::requestDocumentHighlight);
    connect(m_codeWidget, &CodeWidget::requestDocumentSymbol, this, &CodePage::requestDocumentSymbol);
    connect(m_codeWidget, &CodeWidget::requestFoldingRange, this, &CodePage::requestFoldingRange);
    connect(m_codeWidget, &CodeWidget::requestFormatting, this, &CodePage::requestFormatting);
    connect(m_codeWidget, &CodeWidget::requestHover, this, &CodePage::requestHover);
    connect(m_codeWidget, &CodeWidget::requestImplementation, this, &CodePage::requestImplementation);
    connect(m_codeWidget, &CodeWidget::requestOnTypeFormatting, this, &CodePage::requestOnTypeFormatting);
    connect(m_codeWidget, &CodeWidget::requestPrepareRename, this, &CodePage::requestPrepareRename);
    connect(m_codeWidget, &CodeWidget::requestReferences, this, &CodePage::requestReferences);
    connect(m_codeWidget, &CodeWidget::requestSemanticTokens, this, &CodePage::requestSemanticTokens);
    connect(m_codeWidget, &CodeWidget::requestSignatureHelp, this, &CodePage::requestSignatureHelp);
    connect(m_codeWidget, &CodeWidget::requestTypeDefinition, this, &CodePage::requestTypeDefinition);
    connect(m_codeWidget, &CodeWidget::showDiagnostic, this, &CodePage::showDiagnostic);
    connect(m_codeWidget, &CodeWidget::showDocumentSymbol, m_symbolWidget, &SymbolWidget::documentSymbolShow);
    connect(m_symbolWidget, &SymbolWidget::setFocus, handler(), &ScintillaWidget::focusSet);
    connect(m_symbolWidget, &SymbolWidget::setIndex, handler(), &ScintillaWidget::indexSet);
    connect(m_symbolWidget, &SymbolWidget::fillIndicator, handler(), &ScintillaWidget::indicatorFill);
}

void CodePage::propertySet() const {
    TextPage::propertySet();
    m_symbolWidget->propertySet();
}

QVariantHash CodePage::menuLoad(const QString &name) const {
    return m_codeWidget->menuLoad(name);
}

void CodePage::menuCall(const QString &name) const {
    m_codeWidget->menuCall(name);
}

void CodePage::diagnosticsNotification(const QJsonArray &diagnostics) const {
    m_codeWidget->diagnosticsNotification(diagnostics);
}

void CodePage::documentColorResponse(const QJsonArray &result) const {
    m_codeWidget->documentColorResponse(result);
}

void CodePage::documentHighlightResponse(const QJsonArray &result) const {
    m_codeWidget->documentHighlightResponse(result);
}

void CodePage::documentSymbolResponse(const QJsonArray &result) const {
    if (!m_documentUrl.toString().endsWith(".lua")) return;
    m_symbolWidget->documentSymbolSet(result);
}

void CodePage::foldingRangeResponse(const QJsonArray &result) const {
    m_codeWidget->foldingRangeResponse(result);
}

void CodePage::formattingResponse(const QString &newText) const {
    m_codeWidget->formattingResponse(newText);
}

void CodePage::onTypeFormattingResponse(const QJsonObject &newText) const {
    m_codeWidget->onTypeFormattingResponse(newText);
}

void CodePage::rangeFormattingResponse(const QString &newText) const {
    m_codeWidget->rangeFormattingResponse(newText);
}

void CodePage::renameResponse(const QJsonArray &changes) const {
    m_codeWidget->renameResponse(changes);
}

void CodePage::semanticTokensResponse(const QJsonArray &data) const {
    m_codeWidget->semanticTokensResponse(data);
}
