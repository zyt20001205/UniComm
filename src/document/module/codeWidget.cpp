#include "document/module/codeWidget.h"

#include <QTimer>
#include <QVBoxLayout>
#include <QVector>
#include <SciLexer.h>
#include <utility>

#include "globals.h"
#include "analysis/nuspellModule.h"
#include "core/globalManager.h"
#include "debug/breakpointModule.h"
#include "debug/debugModule.h"
#include "debug/watchModule.h"
#include "document/module/scintilla/scintillaWidget.h"
#include "document/module/symbolWidget.h"
#include "mainWindow/mainWindow.h"
#include "runtime/threadpoolModule.h"
#include "service/lsp/lspManager.h"
#include "service/serviceModule.h"
#include "types/lspTypes.h"
#include "types/scintillaType.h"
#include "util/uniCast.h"

constexpr int breakpointMargin = 0;

// public
CodeWidget::CodeWidget(const QJsonObject &documentConfig, const QUrl &documentUrl, QWidget *parent)
    : EditorWidget(documentConfig, documentUrl, parent),
      m_symbolWidget(new SymbolWidget(this)),
      m_contentTimer(new QTimer(this)),
      m_dwellTimer(new QTimer(this)) {
    m_editorLayout->addWidget(m_symbolWidget);
    connect(m_symbolWidget, &SymbolWidget::setFocus, m_scintillaWidget, &ScintillaWidget::focusSet);
    connect(m_symbolWidget, &SymbolWidget::setIndex, m_scintillaWidget, &ScintillaWidget::indexSet);
    connect(m_symbolWidget, &SymbolWidget::fillIndicator, m_scintillaWidget, &ScintillaWidget::indicatorFill);

    connect(m_scintillaWidget, &ScintillaEdit::charAdded, this, &CodeWidget::charAdd);
    connect(m_scintillaWidget, &ScintillaEdit::modified, this, &CodeWidget::modified);
    connect(m_scintillaWidget, &ScintillaEdit::updateUi, this, [this](const Scintilla::Update updated) {
        if (Scintilla::FlagSet(updated, Scintilla::Update::Text)) m_contentTimer->start();
        if (Scintilla::FlagSet(updated, Scintilla::Update::Text | Scintilla::Update::VScroll | Scintilla::Update::HScroll)) hoverClear();
    });
    connect(m_scintillaWidget, &ScintillaEdit::notify, this, [this](const Scintilla::NotificationData *event) {
        if (event->nmhdr.code == Scintilla::Notification::MarginClick && event->margin == breakpointMargin)
            emit toggleBreakpoint(m_documentUrl, m_scintillaWidget->lineGet(event->position));
    });
    // 500ms debounce for content change
    m_contentTimer->setSingleShot(true);
    m_contentTimer->setInterval(500);
    connect(m_contentTimer, &QTimer::timeout, this, &CodeWidget::contentChange);
    // 1000ms debounce for dwell change
    m_dwellTimer->setSingleShot(true);
    m_dwellTimer->setInterval(1000);
    connect(m_dwellTimer, &QTimer::timeout, this, &CodeWidget::hoverRequest);
}

CodeWidget::~CodeWidget() {
    didCloseNotification();
}

void CodeWidget::frontendInit() {
    EditorWidget::frontendInit();
    m_symbolWidget->frontendInit();
    didOpenNotification();
    QTimer::singleShot(0, this, &CodeWidget::contentChange);
}

QString CodeWidget::documentSave() {
    auto error = EditorWidget::documentSave();
    if (!error.isEmpty()) return error;
    didSaveNotification();
    return {};
}

QVariant CodeWidget::actionGet(const DocumentAction::Value action) const {
    QString method;
    switch (action) {
        case DocumentAction::Completion:
            method = "textDocument/completion";
            break;
        case DocumentAction::Reformat:
            if (m_scintillaWidget->readonlyGet()) return false;
            method = m_scintillaWidget->copiable() ? "textDocument/rangeFormatting" : "textDocument/formatting";
            break;
        case DocumentAction::Comment: {
            if (m_scintillaWidget->readonlyGet()) return false;
            const auto *session = g_globalManager->serviceModuleGet()->lspManagerGet()->sessionGet(m_languageId, true);
            if (m_scintillaWidget->copiable()) return !session->blockCommentStart.isEmpty() && !session->blockCommentEnd.isEmpty();
            return !session->lineComment.isEmpty();
        }
        case DocumentAction::Rename:
            method = "textDocument/prepareRename";
            break;
        case DocumentAction::Definition:
            method = "textDocument/definition";
            break;
        case DocumentAction::References:
            method = "textDocument/references";
            break;
        case DocumentAction::Implementation:
            method = "textDocument/implementation";
            break;
        case DocumentAction::TypeDefinition:
            method = "textDocument/typeDefinition";
            break;
        case DocumentAction::Run:
        case DocumentAction::Debug:
            return m_languageId == "lua";
        case DocumentAction::Watch:
            return m_scintillaWidget->copiable();
        case DocumentAction::RunToCursor:
            return !g_globalManager->debugModuleGet()->currentThreadGet().isEmpty();
        case DocumentAction::ToggleBreakpoint:
            return true;
        default:
            return EditorWidget::actionGet(action);
    }
    const auto *session = g_globalManager->serviceModuleGet()->lspManagerGet()->sessionGet(m_languageId, true);
    if (action == DocumentAction::Rename && !session->supportedRequests.contains("textDocument/rename")) return false;
    return session->supportedRequests.contains(method);
}

void CodeWidget::actionSet(const DocumentAction::Value action) {
    switch (action) {
        case DocumentAction::Completion:
            completionRequest();
            break;
        case DocumentAction::Reformat:
            formattingRequest();
            break;
        case DocumentAction::Comment:
            commentToggle();
            break;
        case DocumentAction::Rename:
            prepareRenameRequest();
            break;
        case DocumentAction::Definition:
            definitionRequest();
            break;
        case DocumentAction::References:
            referencesRequest();
            break;
        case DocumentAction::Implementation:
            implementationRequest();
            break;
        case DocumentAction::TypeDefinition:
            typeDefinitionRequest();
            break;
        case DocumentAction::Run:
            g_globalManager->threadpoolModuleGet()->threadStart(RunMode::Run, m_documentUrl);
            break;
        case DocumentAction::Debug:
            g_globalManager->threadpoolModuleGet()->threadStart(RunMode::Debug, m_documentUrl);
            break;
        case DocumentAction::Watch:
            QMetaObject::invokeMethod(g_globalManager->watchModuleGet()->dialogGet(), "expressionShow",
                                      m_documentUrl, m_scintillaWidget->textGetSelected());
            break;
        case DocumentAction::RunToCursor:
            g_globalManager->threadpoolModuleGet()->interpreterStateSet(
                g_globalManager->debugModuleGet()->currentThreadGet(), InterpreterState::RunToCursor,
                m_documentUrl, m_scintillaWidget->lineGet(m_scintillaWidget->positionGet()));
            break;
        case DocumentAction::ToggleBreakpoint:
            emit toggleBreakpoint(m_documentUrl, m_scintillaWidget->lineGet(m_scintillaWidget->positionGet()));
            break;
        default:
            EditorWidget::actionSet(action);
    }
}

// public: lsp
void CodeWidget::diagnosticsNotification(const QJsonArray &diagnostics) {
    m_diagnostic = diagnostics;
    // clear
    m_scintillaWidget->indicatorClear(ScintillaIndicator::Password);
    m_scintillaWidget->indicatorClear(ScintillaIndicator::Error);
    m_scintillaWidget->indicatorClear(ScintillaIndicator::Warning);
    m_scintillaWidget->indicatorClear(ScintillaIndicator::Info);
    m_scintillaWidget->indicatorClear(ScintillaIndicator::Hint);
    // publish
    for (const auto &value: diagnostics) {
        const QJsonObject diagnostic = value.toObject();
        // placeholder operation
        int severity{};
        if (diagnostic["message"].toString().contains("__PLACEHOLDER__PASSWORD__")) {
            severity = 0;
        } else {
            severity = diagnostic["severity"].toInt();
        }
        const QJsonObject range = diagnostic["range"].toObject();
        const QJsonObject start = range["start"].toObject();
        const QJsonObject end = range["end"].toObject();
        ScintillaIndicator::Value type{};
        switch (severity) {
            case 0: type = ScintillaIndicator::Password;
                break;
            case 1: type = ScintillaIndicator::Error;
                break;
            case 2: type = ScintillaIndicator::Warning;
                break;
            case 3: type = ScintillaIndicator::Info;
                break;
            case 4: type = ScintillaIndicator::Hint;
                break;
            default: continue;
        }
        m_scintillaWidget->indicatorFill(type, {
            {start["line"].toInt(), start["character"].toInt()},
            {end["line"].toInt(), end["character"].toInt()}
        });
    }
}

void CodeWidget::documentSymbolResponse(const QJsonArray &result) const {
    m_symbolWidget->documentSymbolSet(result);
}

void CodeWidget::hoverResponse(const Utf16IndexRange &range) {
    if (!m_hover || range.start >= range.end) return;
    m_hover = m_scintillaWidget->cast<Scintilla::Position>(range);
}

void CodeWidget::textEditsApply(const QJsonArray &edits) const {
    QList<Utf16TextEdit> changes;
    changes.reserve(edits.size());
    for (const auto &value: edits) {
        const auto edit = value.toObject();
        const auto start = edit["range"]["start"];
        const auto end = edit["range"]["end"];
        const Utf16IndexRange range{
            {start["line"].toInt(-1), start["character"].toInt(-1)},
            {end["line"].toInt(-1), end["character"].toInt(-1)}
        };
        if (!edit["newText"].isString() || range.start.line < 0 || range.start.character < 0 ||
            range.end.line < 0 || range.end.character < 0) return;
        changes.append({range, edit["newText"].toString()});
    }
    m_scintillaWidget->textSet(changes);
}

bool CodeWidget::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_scintillaWidget && event->type() == QEvent::KeyPress) m_dwellTimer->stop();
    if (watched == m_scintillaWidget->viewport()) {
        if (event->type() == QEvent::MouseButtonPress) {
            m_dwellTimer->stop();
            const auto *mouseEvent = static_cast<QMouseEvent *>(event);
            const auto modifiers = mouseEvent->modifiers();
            if (mouseEvent->button() == Qt::LeftButton && modifiers == Qt::ControlModifier) {
                const auto localPos = mouseEvent->pos();
                if (localPos.x() < m_scintillaWidget->marginWidthGet()) return false;
                const auto position = m_scintillaWidget->charPositionFromPointClose(localPos.x(), localPos.y());
                if (position >= 0 && m_scintillaWidget->wordEndPosition(position, true) > position) {
                    m_scintillaWidget->positionSet(position);
                    const auto index = m_scintillaWidget->cast<Utf16Index>(position);
                    navigationShow({emit requestDefinition(m_documentUrl, index), emit requestReferences(m_documentUrl, index)});
                }
                return false;
            }
        } else if (event->type() == QEvent::MouseMove) {
            const auto *mouseEvent = static_cast<QMouseEvent *>(event);
            const bool ctrl = mouseEvent->modifiers() == Qt::ControlModifier;
            if (m_hover || ctrl) {
                const auto localPos = mouseEvent->pos();
                const auto position = m_scintillaWidget->charPositionFromPointClose(localPos.x(), localPos.y());
                if (m_hover && (position < m_hover->start || position >= m_hover->end)) hoverClear();
                if (ctrl) {
                    m_dwellTimer->stop();
                    navigationToggle(position);
                    return true;
                }
            }
            if (!m_hover) m_dwellTimer->start();
            navigationToggle();
            return false;
        } else if (event->type() == QEvent::Leave || event->type() == QEvent::Hide) {
            hoverClear();
        }
    }
    return EditorWidget::eventFilter(watched, event);
}

// protected
void CodeWidget::selectionChange() {
    EditorWidget::selectionChange();
    const auto *session = g_globalManager->serviceModuleGet()->lspManagerGet()->sessionGet(m_languageId);
    if (session) m_scintillaWidget->braceHighlight(session->braces);
    if (m_scintillaWidget->selectionEmpty()) {
        documentHighlightRequest();
        m_symbolWidget->documentSymbolShow(selectionIndexGet());
    }
}

void CodeWidget::charAdd(const int ch) {
    m_contentTimer->start();
    m_dwellTimer->stop();
    selectionChange();
    if (m_scintillaWidget->snippetActive()) return;
    const QChar character(ch);
    const auto *session = g_globalManager->serviceModuleGet()->lspManagerGet()->sessionGet(m_languageId);
    if (!session) return;
    const bool completion = character.isLetter() || session->completionTrigger.contains(character);
    const bool signatureHelp = session->signatureHelpTrigger.contains(character);
    const bool formatting = session->formattingTrigger.contains(character);
    if (!completion && !signatureHelp && !formatting) return;
    didChangeNotification();
    if (completion) completionRequest();
    if (signatureHelp) signatureHelpRequest();
    if (formatting) onTypeFormattingRequest(character);
}

void CodeWidget::indicatorInit() const {
    const auto general = g_globalManager->themeGet()["general"].toObject();
    EditorWidget::indicatorInit();
    m_scintillaWidget->indicatorDefine(
        ScintillaIndicator::Typo,
        QVariantHash{
            {"style", INDIC_SQUIGGLE},
            {"fore", general["successFore3"].toString()},
            {"alpha", 255},
            {"outlineAlpha", 255},
            {"under", false}
        });
    m_scintillaWidget->indicatorDefine(
        ScintillaIndicator::Hint,
        QVariantHash{
            {"style", INDIC_SQUIGGLE},
            {"fore", general["brandBack"].toString()},
            {"alpha", 255},
            {"outlineAlpha", 255},
            {"under", false}
        });
    m_scintillaWidget->indicatorDefine(
        ScintillaIndicator::Info,
        QVariantHash{
            {"style", INDIC_SQUIGGLE},
            {"fore", general["warningFore3"].toString()},
            {"alpha", 255},
            {"outlineAlpha", 255},
            {"under", false}
        });
    m_scintillaWidget->indicatorDefine(
        ScintillaIndicator::Warning,
        QVariantHash{
            {"style", INDIC_SQUIGGLE},
            {"fore", general["warningFore3"].toString()},
            {"strokeWidth", 2},
            {"alpha", 255},
            {"outlineAlpha", 255},
            {"under", false},
            {"stripe", true}
        });
    m_scintillaWidget->indicatorDefine(
        ScintillaIndicator::Error,
        QVariantHash{
            {"style", INDIC_SQUIGGLE},
            {"fore", general["dangerFore3"].toString()},
            {"strokeWidth", 2},
            {"alpha", 255},
            {"outlineAlpha", 255},
            {"under", false},
            {"stripe", true}
        });
    m_scintillaWidget->indicatorDefine(
        ScintillaIndicator::Password,
        QVariantHash{
            {"style", INDIC_STRAIGHTBOX},
            {"fore", general["back"].toString()},
            {"alpha", 255},
            {"outlineAlpha", 255},
            {"under", false},
            {"hoverStyle", INDIC_HIDDEN}
        });
    m_scintillaWidget->indicatorDefine(
        ScintillaIndicator::Highlight,
        QVariantHash{
            {"style", INDIC_STRAIGHTBOX},
            {"fore", general["stroke"].toString()},
            {"alpha", 255},
            {"outlineAlpha", 255},
            {"under", true},
            {"stripe", true}
        });
    m_scintillaWidget->indicatorDefine(
        ScintillaIndicator::Read,
        QVariantHash{
            {"style", INDIC_POINT},
            {"fore", general["successFore3"].toString()},
            {"alpha", 255},
            {"outlineAlpha", 255},
            {"under", false}
        });
    m_scintillaWidget->indicatorDefine(
        ScintillaIndicator::Write,
        QVariantHash{
            {"style", INDIC_POINT_TOP},
            {"fore", general["warningFore3"].toString()},
            {"alpha", 255},
            {"outlineAlpha", 255},
            {"under", false}
        });
    m_scintillaWidget->indicatorDefine(
        ScintillaIndicator::Hyperlink,
        QVariantHash{
            {"style", INDIC_TEXTFORE},
            {"fore", general["brandLink"].toString()},
            {"alpha", 255},
            {"outlineAlpha", 255},
            {"under", false}
        });
}

void CodeWidget::marginInit() const {
    const auto general = g_globalManager->themeGet()["general"].toObject();
    m_scintillaWidget->marginDefine(
        breakpointMargin,
        QVariantHash{
            {"type", ScintillaMargin::Breakpoint},
            {"width", 32},
            {"sensitive", true},
            {"fore", general["dangerFore2"].toString()},
            {"fill", general["dangerBack2"].toString()},
            {"back", general["back"].toString()}
        });
    m_scintillaWidget->marginDefine(
        1,
        QVariantHash{
            {"type", ScintillaMargin::Color},
            {"width", 16},
            {"mask", static_cast<int>(~SC_MASK_FOLDERS & ~SC_MASK_HISTORY)},
            {"fore", general["stroke"].toString()},
            {"back", general["back"].toString()}
        });
    m_scintillaWidget->marginDefine(
        2,
        QVariantHash{
            {"type", ScintillaMargin::Symbol},
            {"width", 16},
            {"mask", static_cast<int>(SC_MASK_FOLDERS)},
            {"sensitive", true},
            {"back", general["back"].toString()}
        });
    m_scintillaWidget->marginDefine(
        3,
        QVariantHash{
            {"type", ScintillaMargin::Symbol},
            {"width", 4},
            {"mask", SC_MASK_HISTORY},
            {"back", general["back"].toString()}
        });
}

void CodeWidget::markerInit() const {
    const auto general = g_globalManager->themeGet()["general"].toObject();
    EditorWidget::markerInit();
    m_scintillaWidget->markerDefine(
        ScintillaMarker::Debug,
        QVariantHash{
            {"symbol", SC_MARK_ARROW},
            {"fore", general["warningFore2"].toString()},
            {"back", general["warningFore2"].toString()}
        });
    m_scintillaWidget->markerDefine(
        ScintillaMarker::DebugLine,
        QVariantHash{
            {"symbol", SC_MARK_BACKGROUND},
            {"back", general["stroke"].toString()}
        });
    m_scintillaWidget->markerDefine(
        ScintillaMarker::Hint,
        QVariantHash{
            {"symbol", SC_MARK_BACKGROUND},
            {"back", general["stroke"].toString()}
        });
}

void CodeWidget::styleInit() const {
    EditorWidget::styleInit();
    const auto lspTheme = g_globalManager->themeGet()["lsp"].toObject()["semantics"].toObject();
    m_scintillaWidget->styleDefine(ScintillaStyle::Namespace, lspTheme["namespace"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::Type, lspTheme["type"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::Class, lspTheme["class"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::Enum, lspTheme["enum"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::Interface, lspTheme["interface"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::Struct, lspTheme["struct"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::TypeParameter, lspTheme["typeParameter"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::Parameter, lspTheme["parameter"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::Variable, lspTheme["variable"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::Property, lspTheme["property"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::EnumMember, lspTheme["enumMember"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::Event, lspTheme["event"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::FunctionCall, lspTheme["functionCall"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::FunctionDeclaration, lspTheme["functionDeclaration"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::Method, lspTheme["method"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::Macro, lspTheme["macro"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::Keyword, lspTheme["keyword"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::Modifier, lspTheme["modifier"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::Comment, lspTheme["comment"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::String, lspTheme["string"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::Number, lspTheme["number"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::Regexp, lspTheme["regexp"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::Operator, lspTheme["operator"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::Decorator, lspTheme["decorator"].toObject().toVariantHash());
    m_scintillaWidget->styleDefine(ScintillaStyle::Label, lspTheme["label"].toObject().toVariantHash());
}

// private: slot
void CodeWidget::contentChange() {
    // status refresh
    breakpointLoad();
    // lsp request
    didChangeNotification();
    diagnosticRequest();
    documentColorRequest();
    documentHighlightRequest();
    documentSymbolRequest();
    foldingRangeRequest();
    semanticTokensRequest();
    // nuspell check
    spellCheck();
}

void CodeWidget::modified(const Scintilla::ModificationFlags type, const Scintilla::Position position, const Scintilla::Position length,
                          Scintilla::Position, const QByteArray &text) {
    if (!Scintilla::FlagSet(type, Scintilla::ModificationFlags::InsertText | Scintilla::ModificationFlags::BeforeDelete)) return;
    const auto *session = g_globalManager->serviceModuleGet()->lspManagerGet()->sessionGet(m_languageId, true);
    if (session->syncKind != LspTextDocumentSyncKind::Incremental) return;

    // Resolve the deleted range while both endpoints still exist.
    const bool inserted = Scintilla::FlagSet(type, Scintilla::ModificationFlags::InsertText);
    const auto start = m_scintillaWidget->cast<Utf16Index>(position);
    const auto end = inserted ? start : m_scintillaWidget->cast<Utf16Index>(position + length);
    m_changes.append(QJsonObject{
        {
            "range", QJsonObject{
                {"start", QJsonObject{{"line", start.line}, {"character", start.character}}},
                {"end", QJsonObject{{"line", end.line}, {"character", end.character}}}
            }
        },
        {"text", inserted ? QString::fromUtf8(text) : QString{}}
    });
}

void CodeWidget::hoverClear() {
    m_dwellTimer->stop();
    if (!m_hover) return;
    m_hover.reset();
    emit hideDwell(m_documentUrl);
}

// private: file
void CodeWidget::breakpointLoad() const {
    m_scintillaWidget->markerDelete(ScintillaMarker::BreakpointEnabled);
    m_scintillaWidget->markerDelete(ScintillaMarker::BreakpointDisabled);
    const auto rows = g_globalManager->breakpointModuleGet()->breakpointsGet();
    for (const auto &row: rows) {
        const auto breakpoint = row.toHash();
        if (breakpoint.value("documentUrl").toUrl() != m_documentUrl) continue;
        const bool enabled = breakpoint.value("enabled").toBool();
        m_scintillaWidget->markerAdd(enabled ? ScintillaMarker::BreakpointEnabled : ScintillaMarker::BreakpointDisabled, breakpoint.value("line").toInt());
    }
}

// private: lsp
void CodeWidget::didOpenNotification() {
    // did open notification to lsp service
    m_changes = {};
    const QJsonObject didOpenParams{
        {
            "textDocument", QJsonObject{
                {"uri", m_documentUrl.toString()},
                {"languageId", m_languageId},
                {"version", m_version++},
                {"text", m_scintillaWidget->textGet()}
            }
        }
    };
    emit notificationJson("textDocument/didOpen", didOpenParams);
}

void CodeWidget::didChangeNotification() {
    // did change notification to lsp service
    const auto *session = g_globalManager->serviceModuleGet()->lspManagerGet()->sessionGet(m_languageId, true);
    QJsonArray changes;
    switch (session->syncKind) {
        case LspTextDocumentSyncKind::None:
            return;
        case LspTextDocumentSyncKind::Full:
            changes.append(QJsonObject{{"text", m_scintillaWidget->textGet()}});
            break;
        case LspTextDocumentSyncKind::Incremental:
            if (m_changes.isEmpty()) return;
            changes = std::exchange(m_changes, QJsonArray{});
            break;
    }
    const QJsonObject didChangeParams{
        {
            "textDocument", QJsonObject{
                {"uri", m_documentUrl.toString()},
                {"version", m_version++}
            }
        },
        {"contentChanges", changes}
    };
    emit notificationJson("textDocument/didChange", didChangeParams);
}

void CodeWidget::didSaveNotification() {
    // did save notification to lsp service
    didChangeNotification();
    const QJsonObject didSaveParams{
        {
            "textDocument", QJsonObject{
                {"uri", m_documentUrl.toString()}
            }
        }
    };
    emit notificationJson("textDocument/didSave", didSaveParams);
}

void CodeWidget::didCloseNotification() {
    // did close notification to lsp service
    const QJsonObject didCloseParams{
        {
            "textDocument", QJsonObject{
                {"uri", m_documentUrl.toString()}
            }
        }
    };
    emit notificationJson("textDocument/didClose", didCloseParams);
}

void CodeWidget::completionRequest() {
    emit requestCompletion(m_documentUrl, m_scintillaWidget->indexGet());
}

void CodeWidget::definitionRequest() {
    navigationShow({emit requestDefinition(m_documentUrl, m_scintillaWidget->indexGet())});
}

void CodeWidget::diagnosticRequest() {
    emit requestDiagnostic(m_documentUrl);
}

void CodeWidget::documentColorRequest() {
    auto future = emit requestDocumentColor(m_documentUrl);
    future.then(this, [this](const QJsonObject &response) {
        if (response.contains("error")) return;
        documentColorResponse(response);
    });
}

void CodeWidget::documentColorResponse(const QJsonObject &response) const {
    const auto result = response["result"].toArray();
    QList<MarginColor> colors;
    colors.reserve(result.size());
    for (const auto &value: result) {
        const auto item = value.toObject();
        const auto range = item["range"];
        const auto start = range["start"];
        const auto end = range["end"];
        const auto color = item["color"];
        colors.append(MarginColor{
            {
                {start["line"].toInt(), start["character"].toInt()},
                {end["line"].toInt(), end["character"].toInt()}
            },
            QColor::fromRgbF(color["red"].toDouble(), color["green"].toDouble(), color["blue"].toDouble(), color["alpha"].toDouble())
        });
    }
    m_scintillaWidget->marginColorSet(colors);
}

void CodeWidget::documentHighlightRequest() {
    auto future = emit requestDocumentHighlight(m_documentUrl, selectionIndexGet());
    future.then(this, [this](const QJsonObject &response) {
        if (response.contains("error")) return;
        documentHighlightResponse(response);
    });
}

void CodeWidget::documentHighlightResponse(const QJsonObject &response) const {
    const auto result = response["result"].toArray();
    // clear previous highlight
    m_scintillaWidget->indicatorClear(ScintillaIndicator::Highlight);
    m_scintillaWidget->indicatorClear(ScintillaIndicator::Read);
    m_scintillaWidget->indicatorClear(ScintillaIndicator::Write);
    // highlight
    for (const auto &highlight: result) {
        const QJsonObject highlightObject = highlight.toObject();
        const int kind = highlightObject["kind"].toInt();
        const auto start = highlightObject["range"]["start"];
        const auto end = highlightObject["range"]["end"];
        const Utf16IndexRange range{
            {start["line"].toInt(), start["character"].toInt()},
            {end["line"].toInt(), end["character"].toInt()}
        };
        m_scintillaWidget->indicatorFill(ScintillaIndicator::Highlight, range);
        if (kind == 2) m_scintillaWidget->indicatorFill(ScintillaIndicator::Read, range);
        else if (kind == 3) m_scintillaWidget->indicatorFill(ScintillaIndicator::Write, range);
    }
}

void CodeWidget::documentSymbolRequest() {
    emit requestDocumentSymbol(m_documentUrl);
}

void CodeWidget::foldingRangeRequest() {
    auto future = emit requestFoldingRange(m_documentUrl);
    future.then(this, [this](const QJsonObject &response) {
        if (response.contains("error")) return;
        foldingRangeResponse(response);
    });
}

void CodeWidget::foldingRangeResponse(const QJsonObject &response) const {
    if (!response["result"].isArray()) return;
    const auto result = response["result"].toArray();
    const int lineCount = m_scintillaWidget->lineCountGet();
    QVector<int> deltaDepth(lineCount, 0);
    for (const auto &value: result) {
        const auto range = value.toObject();
        const int start = range["startLine"].toInt(-1);
        const int end = range["endLine"].toInt(-1);
        if (start < 0 || start >= end || end >= lineCount) continue;
        ++deltaDepth[start];
        --deltaDepth[end];
    }

    int depth = 0;
    for (int line = 0; line < lineCount; ++line) {
        const int delta = deltaDepth[line];
        int level = SC_FOLDLEVELBASE + depth;
        if (delta > 0) level |= SC_FOLDLEVELHEADERFLAG;
        m_scintillaWidget->foldLevelSet(line, level);
        depth += delta;
    }
    emit responseFoldingRange();
}

void CodeWidget::formattingRequest() {
    if (m_scintillaWidget->copiable()) {
        auto range = m_scintillaWidget->selectionGet();
        if (range.start > range.end) std::swap(range.start, range.end);
        emit requestRangeFormatting(m_documentUrl, range);
    } else {
        emit requestFormatting(m_documentUrl);
    }
}

void CodeWidget::hoverRequest() {
    const auto *viewport = m_scintillaWidget->viewport();
    if (!viewport->underMouse()) return;
    const auto point = viewport->mapFromGlobal(QCursor::pos());
    if (point.x() < m_scintillaWidget->marginWidthGet()) return;
    const auto position = m_scintillaWidget->charPositionFromPointClose(point.x(), point.y());
    if (position < 0) return;
    const auto index = m_scintillaWidget->cast<Utf16Index>(position);
    m_hover = PositionRange{position, m_scintillaWidget->positionAfter(position)};
    // show diagnostic if exists
    QString diagnosticText = "<table width='100%'>";
    for (const auto &value: m_diagnostic) {
        const QJsonObject diagnostic = value.toObject();
        const auto start = diagnostic["range"]["start"];
        const auto end = diagnostic["range"]["end"];
        const Utf16IndexRange range{
            {start["line"].toInt(), start["character"].toInt()},
            {end["line"].toInt(), end["character"].toInt()}
        };
        if (index < range.start || index >= range.end) continue;
        m_hover = m_scintillaWidget->cast<Scintilla::Position>(range);
        const int severity = diagnostic["severity"].toInt();
        QString severityString{};
        switch (severity) {
            case 1: {
                severityString = "Error";
            }
            break;
            case 2: {
                severityString = "Warning";
            }
            break;
            case 3: {
                severityString = "Info";
            }
            break;
            case 4: {
                severityString = "Hint";
            }
            break;
            default: break;
        }
        const QString message = diagnostic["message"].toString();
        // qDebug() << message << parsed;
        const QString customUrl = QString("unicomm://code.action/%1/%2/%3/%4").arg(
            QString::number(range.start.line), QString::number(range.start.character), QString::number(range.end.line), QString::number(range.end.character));
        auto html = uni_cast<QHtmlFragment>(message).value;
        if (html.startsWith("<p>") && html.endsWith("</p>\n")) {
            html = html.mid(3, html.size() - 8);
        }
        diagnosticText += QString("<tr><td><b>%1</b>: %2</td><td align='right'><a href='%3'>Code Action</a></td></tr>").arg(severityString, html, customUrl);
    }
    // show typo if exists
    for (const auto &range: std::as_const(m_typos)) {
        if (index < range.start || index >= range.end) continue;
        m_hover = m_scintillaWidget->cast<Scintilla::Position>(range);
        const QString word = m_scintillaWidget->textGet(range);
        const QString customUrl = QString("unicomm://spell.suggestion/%1/%2/%3/%4").arg(
            QString::number(range.start.line), QString::number(range.start.character), QString::number(range.end.line), QString::number(range.end.character));
        diagnosticText += QString("<tr><td><b>Typo</b>: In word <code>%1</code></td><td align='right'><a href=\"%2\">Show Suggestions</a></td></tr>").arg(
            word.toHtmlEscaped(), customUrl.toHtmlEscaped());
    }
    // call diagnostic show
    if (diagnosticText == "<table width='100%'>") diagnosticText.clear();
    else diagnosticText += "</table>";
    emit showDiagnostic(m_documentUrl, QCursor::pos(), diagnosticText);
    emit requestHover(m_documentUrl, index);
}

void CodeWidget::implementationRequest() {
    navigationShow({emit requestImplementation(m_documentUrl, m_scintillaWidget->indexGet())});
}

void CodeWidget::prepareRenameRequest() {
    emit requestPrepareRename(m_documentUrl, m_scintillaWidget->indexGet());
}

void CodeWidget::referencesRequest() {
    navigationShow({emit requestReferences(m_documentUrl, m_scintillaWidget->indexGet())});
}

void CodeWidget::onTypeFormattingRequest(const QChar ch) {
    emit requestOnTypeFormatting(m_documentUrl, selectionIndexGet(), ch);
}

void CodeWidget::semanticTokensRequest() {
    auto future = emit requestSemanticTokens(m_documentUrl);
    future.then(this, [this](const QJsonObject &response) {
        if (response.contains("error")) return;
        semanticTokensResponse(response);
    });
}

void CodeWidget::semanticTokensResponse(const QJsonObject &response) const {
    const auto tokens = response["result"]["data"];
    if (!tokens.isArray()) return;
    const auto *session = g_globalManager->serviceModuleGet()->lspManagerGet()->sessionGet(m_languageId);
    if (!session) return;
    const auto data = session->semanticTokensMap(tokens.toArray());
    const bool hasLexer = m_scintillaWidget->send(SCI_GETLEXER) != SCLEX_CONTAINER;
    if (hasLexer) m_scintillaWidget->lexerColourise();
    else m_scintillaWidget->styleSet(ScintillaStyle::Unused);
    // publish
    Utf16Index index{};
    for (int i = 0; i < data.size(); i += 5) {
        const int deltaLine = data[i].toInt();
        const int deltaCharacter = data[i + 1].toInt();
        const int length = data[i + 2].toInt();
        const int tokenType = data[i + 3].toInt();
        const int tokenModifiers = data[i + 4].toInt();
        index.line += deltaLine;
        index.character = deltaLine > 0 ? deltaCharacter : index.character + deltaCharacter;
        int type;
        switch (tokenType) {
            case LspTokenType::Namespace:
                type = ScintillaStyle::Namespace;
                break;
            case LspTokenType::Type:
                type = ScintillaStyle::Type;
                break;
            case LspTokenType::Class:
                type = ScintillaStyle::Class;
                break;
            case LspTokenType::Enum:
                type = ScintillaStyle::Enum;
                break;
            case LspTokenType::Interface:
                type = ScintillaStyle::Interface;
                break;
            case LspTokenType::Struct:
                type = ScintillaStyle::Struct;
                break;
            case LspTokenType::TypeParameter:
                type = ScintillaStyle::TypeParameter;
                break;
            case LspTokenType::Parameter:
                type = ScintillaStyle::Parameter;
                break;
            case LspTokenType::Variable:
                type = ScintillaStyle::Variable;
                break;
            case LspTokenType::Property:
                type = ScintillaStyle::Property;
                break;
            case LspTokenType::EnumMember:
                type = ScintillaStyle::EnumMember;
                break;
            case LspTokenType::Event:
                type = ScintillaStyle::Event;
                break;
            case LspTokenType::Function:
                if (tokenModifiers & (LspTokenModifiers::Declaration | LspTokenModifiers::Global)) type = ScintillaStyle::FunctionDeclaration;
                else type = ScintillaStyle::FunctionCall;
                break;
            case LspTokenType::Method:
                type = ScintillaStyle::Method;
                break;
            case LspTokenType::Macro:
                type = ScintillaStyle::Macro;
                break;
            case LspTokenType::Keyword:
                type = ScintillaStyle::Keyword;
                break;
            case LspTokenType::Modifier:
                type = ScintillaStyle::Modifier;
                break;
            case LspTokenType::Comment:
                type = ScintillaStyle::Comment;
                break;
            case LspTokenType::String:
                type = ScintillaStyle::String;
                break;
            case LspTokenType::Number:
                type = ScintillaStyle::Number;
                break;
            case LspTokenType::Regexp:
                type = ScintillaStyle::Regexp;
                break;
            case LspTokenType::Operator:
                type = ScintillaStyle::Operator;
                break;
            case LspTokenType::Decorator:
                type = ScintillaStyle::Decorator;
                break;
            case LspTokenType::Label:
                type = ScintillaStyle::Label;
                break;
            default:
                if (tokenType >= 0)
                    qDebug() << "no semantic style for" << static_cast<LspTokenType::Value>(tokenType);
                continue;
        }
        m_scintillaWidget->styleSet(type, index, length);
    }
    // keep Lexilla from restyling the last token's line on repaint
    if (hasLexer) m_scintillaWidget->send(SCI_STARTSTYLING, m_scintillaWidget->lengthGet()); // NOLINT
}

void CodeWidget::signatureHelpRequest() {
    emit requestSignatureHelp(m_documentUrl, selectionIndexGet());
}

void CodeWidget::typeDefinitionRequest() {
    navigationShow({emit requestTypeDefinition(m_documentUrl, m_scintillaWidget->indexGet())});
}

// private: typo
void CodeWidget::spellCheck() {
    m_typos = g_globalManager->nuspellModuleGet()->check(m_scintillaWidget->textGet());
    m_scintillaWidget->indicatorClear(ScintillaIndicator::Typo);
    for (const auto &range: std::as_const(m_typos)) m_scintillaWidget->indicatorFill(ScintillaIndicator::Typo, range);
}

// private: misc
void CodeWidget::commentToggle() {
    const auto *session = g_globalManager->serviceModuleGet()->lspManagerGet()->sessionGet(m_languageId);
    if (!session) return;
    auto text = m_scintillaWidget->textGetSelected();
    if (text.isEmpty()) {
        const auto line = m_scintillaWidget->indexGet().line;
        const Utf16IndexRange range{{line, 0}, {line, -1}};
        text = m_scintillaWidget->textGet(range);
        const auto &prefix = session->lineComment;
        qsizetype offset = 0;
        while (offset < text.size() && text.at(offset).isSpace()) ++offset;
        if (QStringView{text}.sliced(offset).startsWith(prefix)) text.remove(offset, prefix.size());
        else text.insert(offset, prefix);
        m_scintillaWidget->textSet({range, text});
    } else {
        const auto &start = session->blockCommentStart;
        const auto &end = session->blockCommentEnd;
        if (text.startsWith(start) && text.endsWith(end)) text = text.mid(start.size(), text.size() - start.size() - end.size());
        else text = start + text + end;
        m_scintillaWidget->textSetSelected(text);
    }
    contentChange();
}

void CodeWidget::navigationShow(QList<QFuture<QJsonObject>> requests) {
    QtFuture::whenAll(requests.begin(), requests.end()).then(this, [this](const QList<QFuture<QJsonObject>> &finished) {
        QJsonArray navigations;
        for (const auto &future: finished) {
            if (future.isCanceled()) continue;
            const auto result = future.result()["result"].toArray();
            for (const auto &location: result) navigations.append(location);
        }
        const auto wordRange = m_scintillaWidget->wordIndexGet();
        auto position = m_scintillaWidget->cast<GlobalPoint>(wordRange.start).value;
        position.ry() += m_scintillaWidget->lineHeightGet();
        emit showNavigation(position, navigations);
    });
}

void CodeWidget::navigationToggle(const Scintilla::Position position) const {
    m_scintillaWidget->indicatorClear(ScintillaIndicator::Hyperlink);
    if (position >= 0 && m_scintillaWidget->wordEndPosition(position, true) > position) {
        m_scintillaWidget->indicatorFill(ScintillaIndicator::Hyperlink, m_scintillaWidget->wordIndexGet(position));
        g_globalManager->mainWindowGet()->tooltipSet(tr("Click to navigate"));
    } else {
        g_globalManager->mainWindowGet()->tooltipSet({});
    }
}
