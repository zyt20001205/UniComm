#include "document/module/editorWidget.h"

#include <QFileInfo>
#include <QFile>
#include <QMouseEvent>
#include <QSaveFile>
#include <QSplitter>
#include <QTimer>
#include <QUuid>
#include <QVBoxLayout>
#include <SciLexer.h>

#include "globals.h"
#include "core/fileModule.h"
#include "core/globalManager.h"
#include "document/documentModule.h"
#include "document/module/scintilla/lexerKeywords.h"
#include "document/module/scintilla/scintillaWidget.h"
#include "document/module/searchWidget.h"
#include "document/module/webviewWidget.h"
#include "mainWindow/toastModule.h"
#include "service/lsp/lspManager.h"
#include "service/serviceModule.h"
#include "types/scintillaType.h"
#include "util/uniCast.h"

// public
EditorWidget::EditorWidget(const QJsonObject &documentConfig, const QUrl &documentUrl, QWidget *parent)
    : DocumentWidget(documentUrl, parent),
      m_languageId(LspManager::languageIdGet(documentUrl)),
      m_editorLayout(new QVBoxLayout()),
      m_scintillaWidget(new ScintillaWidget(this)),
      m_searchWidget(new SearchWidget(this)),
      m_selectionTimer(new QTimer(this)),
      m_config(documentConfig) {
    if (m_languageId == "markdown" || m_languageId == "html") previewInit();
    else setLayout(m_editorLayout);
    m_editorLayout->setContentsMargins(0, 0, 0, 0);
    m_editorLayout->setSpacing(0);
    m_editorLayout->addWidget(m_searchWidget);
    m_editorLayout->addWidget(m_scintillaWidget);

    if (!documentUrl.isEmpty()) {
        documentOpen();
        m_scintillaWidget->viewport()->installEventFilter(this);
        connect(m_scintillaWidget, &ScintillaEdit::modifyAttemptReadOnly, this, [this] {
            QMetaObject::invokeMethod(g_globalManager->fileModuleGet()->dialogGet(), "permissionShow", m_documentUrl);
        });
    }
    connect(g_globalManager->documentModuleGet(), &DocumentModule::fontChanged, this, &EditorWidget::fontSet);
    connect(g_globalManager->documentModuleGet(), &DocumentModule::indentChanged, this, &EditorWidget::indentSet);
    connect(m_scintillaWidget, &ScintillaEdit::savePointChanged, this, &EditorWidget::changeSavepoint);
    connect(m_scintillaWidget, &ScintillaEdit::updateUi, this, [this](const Scintilla::Update updated) {
        if (Scintilla::FlagSet(updated, Scintilla::Update::Selection | Scintilla::Update::Text)) m_selectionTimer->start();
    });
    connect(m_scintillaWidget, &ScintillaEdit::focusChanged, this, [this](const bool focused) {
        if (focused) m_selectionTimer->start();
    });
    m_scintillaWidget->installEventFilter(this);
    // 100ms debounce for selection change
    m_selectionTimer->setSingleShot(true);
    m_selectionTimer->setInterval(100);
    connect(m_selectionTimer, &QTimer::timeout, this, &EditorWidget::selectionChange);
}

EditorWidget::~EditorWidget() {
    m_searchWidget->setSource(QUrl());
}

void EditorWidget::frontendInit() {
    m_searchWidget->frontendInit(m_scintillaWidget);
    indicatorInit();
    marginInit();
    markerInit();
    styleInit();
    m_scintillaWidget->lineHeightSet(m_config["font"].toObject()["lineHeight"].toDouble());
    indentSet(m_config["indent"].toObject());
}

void EditorWidget::fontSet(const QJsonObject &font) {
    m_config["font"] = font;
    m_scintillaWidget->fontSet(font["family"].toString(), font["size"].toDouble());
    m_scintillaWidget->lineHeightSet(font["lineHeight"].toDouble());
}

void EditorWidget::indentSet(const QJsonObject &indent) {
    m_config["indent"] = indent;
    m_scintillaWidget->useTabsSet(indent["useTabs"].toBool());
    m_scintillaWidget->tabWidthSet(indent["tabWidth"].toInt());
    m_scintillaWidget->indentWidthSet(indent["indentWidth"].toInt());
}

void EditorWidget::languageSet(const QString &languageId) {
    m_languageId = languageId;
    m_scintillaWidget->lexerClear();
    m_scintillaWidget->styleClear();
    styleInit();
}

QString EditorWidget::documentSave() {
    if (!m_scintillaWidget->modifyGet()) return {};

    const auto documentPath = m_documentUrl.toLocalFile();
    QSaveFile documentFile(documentPath);
    if (!documentFile.open(QIODevice::WriteOnly)) {
        const auto error = tr("Document save failed: %1").arg(documentFile.errorString());
        emit appendLog(LogType::Error, "document save failed", error);
        return error;
    }

    QTextStream documentTextStream(&documentFile);
    documentTextStream << m_scintillaWidget->textGet();
    documentTextStream.flush();
    if (documentTextStream.status() != QTextStream::Ok) {
        documentFile.cancelWriting();
        const auto error = tr("Document save failed: unable to write the complete document.");
        emit appendLog(LogType::Error, "document save failed", error);
        return error;
    }
    if (!documentFile.commit()) {
        const auto error = tr("Document save failed: %1").arg(documentFile.errorString());
        emit appendLog(LogType::Error, "document save failed", error);
        return error;
    }

    m_scintillaWidget->savepointSet();
    emit appendLog(LogType::Info, "document saved", QString("<a href='%1'>%2</a>").arg(m_documentUrl.toString(), m_documentUrl.toString()));
    return {};
}

bool EditorWidget::documentModified() const {
    return m_scintillaWidget->modifyGet();
}

QVariant EditorWidget::actionGet(const DocumentAction::Value action) const {
    switch (action) {
        case DocumentAction::Cut:
            return !m_scintillaWidget->readonlyGet() && m_scintillaWidget->copiable();
        case DocumentAction::Copy:
            return m_scintillaWidget->copiable();
        case DocumentAction::Paste:
            return m_scintillaWidget->pastable();
        case DocumentAction::Duplicate:
            return !m_scintillaWidget->readonlyGet();
        case DocumentAction::Search:
            return true;
        case DocumentAction::Replace:
            return !m_scintillaWidget->readonlyGet();
        case DocumentAction::Expand:
        case DocumentAction::ExpandRecursively:
        case DocumentAction::ExpandAll:
        case DocumentAction::Collapse:
        case DocumentAction::CollapseRecursively:
        case DocumentAction::CollapseAll:
            return true;
        default:
            return DocumentWidget::actionGet(action);
    }
}

void EditorWidget::actionSet(const DocumentAction::Value action) {
    switch (action) {
        case DocumentAction::Cut:
            m_scintillaWidget->cut();
            break;
        case DocumentAction::Copy:
            m_scintillaWidget->copy();
            break;
        case DocumentAction::Paste:
            m_scintillaWidget->paste();
            break;
        case DocumentAction::Duplicate:
            m_scintillaWidget->lineDuplicate();
            break;
        case DocumentAction::Search:
            m_searchWidget->search();
            break;
        case DocumentAction::Replace:
            m_searchWidget->replace();
            break;
        case DocumentAction::Expand:
            m_scintillaWidget->foldCurrent(ScintillaFoldAction::Expand);
            break;
        case DocumentAction::ExpandRecursively:
            m_scintillaWidget->foldRecursively(ScintillaFoldAction::Expand);
            break;
        case DocumentAction::ExpandAll:
            m_scintillaWidget->foldAll(ScintillaFoldAction::Expand);
            break;
        case DocumentAction::Collapse:
            m_scintillaWidget->foldCurrent(ScintillaFoldAction::Contract);
            break;
        case DocumentAction::CollapseRecursively:
            m_scintillaWidget->foldRecursively(ScintillaFoldAction::Contract);
            break;
        case DocumentAction::CollapseAll:
            m_scintillaWidget->foldAll(ScintillaFoldAction::Contract);
            break;
        default:
            DocumentWidget::actionSet(action);
    }
}

bool EditorWidget::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_scintillaWidget->viewport() && event->type() == QEvent::MouseButtonPress) {
        const auto *mouseEvent = static_cast<QMouseEvent *>(event);
        if (mouseEvent->button() != Qt::RightButton || mouseEvent->pos().x() < m_scintillaWidget->marginWidthGet()) return false;
        const auto *module = g_globalManager->documentModuleGet();
        if (module->focusedUrlGet() != m_documentUrl) return false;
        if (!m_scintillaWidget->copiable()) {
            const auto position = m_scintillaWidget->cast<Scintilla::Position>(ViewportPoint{mouseEvent->pos()});
            m_scintillaWidget->positionSet(position);
        }
        module->contextMenuShow();
        return true;
    }
    if (watched == m_scintillaWidget && event->type() == QEvent::ShortcutOverride) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->matches(QKeySequence::Undo)) {
            event->accept();
            if (!m_scintillaWidget->undoable()) {
                g_globalManager->toastModuleGet()->show(ToastLevel::Info, tr("Undo"), tr("Nothing to undo."));
            }
            return true;
        }
        if (keyEvent->matches(QKeySequence::Redo)) {
            event->accept();
            if (!m_scintillaWidget->redoable()) {
                g_globalManager->toastModuleGet()->show(ToastLevel::Info, tr("Redo"), tr("Nothing to redo."));
            }
            return true;
        }
    }
    if (watched == m_scintillaWidget && event->type() == QEvent::KeyPress) {
        const auto *keyEvent = static_cast<QKeyEvent *>(event);
        switch (keyEvent->key()) {
            case Qt::Key_Tab:
            case Qt::Key_Backtab:
                if (keyEvent->modifiers() & ~Qt::ShiftModifier) return false;
                if (keyEvent->key() == Qt::Key_Backtab || keyEvent->modifiers() == Qt::ShiftModifier) return m_scintillaWidget->snippetPrev();
                return m_scintillaWidget->snippetNext();
            case Qt::Key_QuoteDbl:
            case Qt::Key_Apostrophe:
            case Qt::Key_ParenLeft:
            case Qt::Key_ParenRight:
            case Qt::Key_BracketLeft:
            case Qt::Key_BracketRight:
            case Qt::Key_BraceLeft:
            case Qt::Key_BraceRight:
                return keyEvent->text().size() == 1 && symbolPair(keyEvent->text().front());
            case Qt::Key_Escape:
                if (m_scintillaWidget->snippetActive()) {
                    m_scintillaWidget->snippetCancel();
                    return true;
                }
                if (m_searchWidget->isVisible()) m_searchWidget->hide();
                return false;
            case Qt::Key_Backspace:
                if (m_scintillaWidget->selectionEmpty() && !m_scintillaWidget->atLineEnd()) {
                    return symbolPair('\b');
                }
                return false;
            default: return false;
        }
    }
    return QWidget::eventFilter(watched, event);
}

// protected
void EditorWidget::selectionChange() {
    m_selection = m_scintillaWidget->selectionInfoGet();
    emit changeSelection(m_selection);
}

bool EditorWidget::symbolPair(const QChar ch) {
    if (m_scintillaWidget->snippetActive() && m_scintillaWidget->selections() > 1) return false;
    const auto *session = g_globalManager->serviceModuleGet()->lspManagerGet()->sessionGet(m_languageId, true);
    // handle backspace
    if (ch == '\b') return m_scintillaWidget->pairDelete(session->closingPairs);

    const bool empty = m_scintillaWidget->selectionEmpty();
    // handle skip
    if (empty && !session->closingPairs.key(ch).isNull() && m_scintillaWidget->pairSkip(ch)) return true;

    const auto &pairs = empty ? session->closingPairs : session->surroundingPairs;
    const auto it = pairs.constFind(ch);
    if (it == pairs.cend()) return false;

    // handle close
    if (empty) m_scintillaWidget->pairClose(ch, it.value());
        // handle surround
    else m_scintillaWidget->pairSurround(ch, it.value());
    charAdd(ch.unicode());
    return true;
}

void EditorWidget::indicatorInit() const {
    const auto general = g_globalManager->themeGet()["general"].toObject();
    m_scintillaWidget->indicatorDefine(
        ScintillaIndicator::Result,
        QVariantHash{
            {"style", INDIC_STRAIGHTBOX},
            {"fore", general["brandBack"].toString()},
            {"alpha", 128},
            {"outlineAlpha", 128},
            {"under", true},
            {"stripe", true}
        });
    m_scintillaWidget->indicatorDefine(
        ScintillaIndicator::Current,
        QVariantHash{
            {"style", INDIC_STRAIGHTBOX},
            {"fore", general["fore"].toString()},
            {"strokeWidth", 2},
            {"alpha", 0},
            {"outlineAlpha", 255},
            {"under", false}
        });
    m_scintillaWidget->indicatorDefine(
        ScintillaIndicator::Placeholder,
        QVariantHash{
            {"style", INDIC_STRAIGHTBOX},
            {"fore", general["brandBack"].toString()},
            {"alpha", 128},
            {"outlineAlpha", 128},
            {"under", true}
        });
    m_scintillaWidget->indicatorDefine(
        ScintillaIndicator::PlaceholderCurrent,
        QVariantHash{
            {"style", INDIC_STRAIGHTBOX},
            {"fore", general["fore"].toString()},
            {"strokeWidth", 2},
            {"alpha", 0},
            {"outlineAlpha", 255},
            {"under", false}
        });
}

void EditorWidget::marginInit() const {
    m_scintillaWidget->marginDefine(
        0,
        QVariantHash{
            {"type", ScintillaMargin::Number},
            {"width", 32}
        });
    m_scintillaWidget->marginDefine(
        1,
        QVariantHash{
            {"type", ScintillaMargin::Symbol},
            {"width", 16},
            {"mask", static_cast<int>(SC_MASK_FOLDERS)},
            {"sensitive", true},
            {"back", g_globalManager->themeGet()["general"].toObject()["back"].toString()}
        });
    m_scintillaWidget->marginDefine(
        2,
        QVariantHash{
            {"type", ScintillaMargin::Symbol},
            {"width", 4},
            {"mask", SC_MASK_HISTORY},
        });
}

void EditorWidget::markerInit() const {
    const auto general = g_globalManager->themeGet()["general"].toObject();
    m_scintillaWidget->markerDefine(
        ScintillaMarker::FolderEnd,
        QVariantHash{
            {"symbol", SC_MARK_BOXPLUSCONNECTED},
            {"fore", general["back"].toString()},
            {"back", general["stroke"].toString()},
            {"backSelected", general["brandStroke"].toString()}
        });
    m_scintillaWidget->markerDefine(
        ScintillaMarker::FolderOpenMid,
        QVariantHash{
            {"symbol", SC_MARK_BOXMINUSCONNECTED},
            {"fore", general["back"].toString()},
            {"back", general["stroke"].toString()},
            {"backSelected", general["brandStroke"].toString()}
        });
    m_scintillaWidget->markerDefine(
        ScintillaMarker::FolderMidTail,
        QVariantHash{
            {"symbol", SC_MARK_TCORNER},
            {"fore", general["back"].toString()},
            {"back", general["stroke"].toString()},
            {"backSelected", general["brandStroke"].toString()}
        });
    m_scintillaWidget->markerDefine(
        ScintillaMarker::FolderTail,
        QVariantHash{
            {"symbol", SC_MARK_LCORNER},
            {"fore", general["back"].toString()},
            {"back", general["stroke"].toString()},
            {"backSelected", general["brandStroke"].toString()}
        });
    m_scintillaWidget->markerDefine(
        ScintillaMarker::FolderSub,
        QVariantHash{
            {"symbol", SC_MARK_VLINE},
            {"fore", general["back"].toString()},
            {"back", general["stroke"].toString()},
            {"backSelected", general["brandStroke"].toString()}
        });
    m_scintillaWidget->markerDefine(
        ScintillaMarker::Folder,
        QVariantHash{
            {"symbol", SC_MARK_BOXPLUS},
            {"fore", general["back"].toString()},
            {"back", general["stroke"].toString()},
            {"backSelected", general["brandStroke"].toString()}
        });
    m_scintillaWidget->markerDefine(
        ScintillaMarker::FolderOpen,
        QVariantHash{
            {"symbol", SC_MARK_BOXMINUS},
            {"fore", general["back"].toString()},
            {"back", general["stroke"].toString()},
            {"backSelected", general["brandStroke"].toString()}
        });
    m_scintillaWidget->markerEnableHighlight(true);
}

void EditorWidget::styleInit() const {
    const auto theme = g_globalManager->themeGet();
    const auto general = theme["general"].toObject();
    // folding
    m_scintillaWidget->foldDefine(
        QVariantHash{
            {"automatic", SC_AUTOMATICFOLD_SHOW | SC_AUTOMATICFOLD_CLICK | SC_AUTOMATICFOLD_CHANGE},
            {"displayTextStyle", SC_FOLDDISPLAYTEXT_STANDARD},
            {"defaultDisplayText", "..."},
            {"marginColour", general["back"].toString()},
            {"marginHiColour", general["back"].toString()}
        });
    // element
    const auto selectionBack = general["brandBack"].toString().insert(1, "80");
    const auto selectionInactiveBack = general["brandBack"].toString().insert(1, "40");
    m_scintillaWidget->elementDefine(
        QVariantHash{
            {"selectionBack", selectionBack},
            {"selectionAdditionalBack", selectionBack},
            {"selectionInactiveBack", selectionInactiveBack},
            {"selectionInactiveAdditionalBack", selectionInactiveBack},
            {"caret", general["fore"].toString()},
            {"caretAdditional", general["fore"].toString()},
            {"caretLineBack", general["backSelected"].toString().insert(1, "80")},
            {"whiteSpace", general["stroke"].toString()}
        });
    // style
    const auto font = m_config["font"].toObject();
    m_scintillaWidget->styleDefine(
        ScintillaStyle::Default,
        QVariantHash{
            {"font", font["family"].toString()},
            {"size", font["size"].toDouble()},
            {"fore", general["fore"].toString()},
            {"back", general["back"].toString()},
            {"checkMonospaced", true}
        });
    m_scintillaWidget->styleClearAll();
    m_scintillaWidget->styleDefine(
        ScintillaStyle::LineNumber,
        QVariantHash{
            {"fore", general["stroke"].toString()},
            {"back", general["back"].toString()}
        });
    m_scintillaWidget->styleDefine(
        ScintillaStyle::BraceLight,
        QVariantHash{
            {"fore", general["fore"].toString()},
            {"back", general["stroke"].toString()}
        });
    m_scintillaWidget->styleDefine(
        ScintillaStyle::BraceBad,
        QVariantHash{
            {"fore", general["dangerFore3"].toString()}
        });
    m_scintillaWidget->styleDefine(
        ScintillaStyle::IndentGuide,
        QVariantHash{
            {"fore", general["stroke"].toString()},
            {"back", general["back"].toString()}
        });
    m_scintillaWidget->styleDefine(
        ScintillaStyle::FoldDisplayText,
        QVariantHash{
            {"fore", general["fore"].toString()},
            {"back", general["backSelected"].toString()}
        });
    m_scintillaWidget->styleDefine(
        ScintillaStyle::Annotation,
        QVariantHash{
            {"fore", general["stroke"].toString()},
            {"back", general["back"].toString()}
        });
    m_scintillaWidget->styleDefine(
        ScintillaStyle::EolAnnotation,
        QVariantHash{
            {"fore", general["warningFore2"].toString()},
            {"italic", true}
        });
    // lexer
    const auto javascriptTheme = theme["javascript"].toObject();
    // css, scss and less
    if (m_languageId == "css" || m_languageId == "scss" || m_languageId == "less") {
        const auto cssTheme = theme["css"].toObject();
        m_scintillaWidget->lexerCreate("css");
        if (m_languageId == "scss") m_scintillaWidget->lexerPropertySet("lexer.css.scss.language", "1");
        if (m_languageId == "less") m_scintillaWidget->lexerPropertySet("lexer.css.less.language", "1");
        m_scintillaWidget->lexerKeywordsSet(CssKeywords);
        m_scintillaWidget->styleDefine(SCE_CSS_TAG, cssTheme["tag"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_CLASS, cssTheme["class"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_PSEUDOCLASS, cssTheme["pseudoClass"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_UNKNOWN_PSEUDOCLASS, cssTheme["unknownPseudoClass"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_OPERATOR, cssTheme["operator"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_IDENTIFIER, cssTheme["identifier"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_UNKNOWN_IDENTIFIER, cssTheme["unknownIdentifier"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_VALUE, cssTheme["value"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_COMMENT, cssTheme["comment"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_ID, cssTheme["id"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_IMPORTANT, cssTheme["important"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_DIRECTIVE, cssTheme["directive"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_DOUBLESTRING, cssTheme["doubleString"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_SINGLESTRING, cssTheme["singleString"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_IDENTIFIER2, cssTheme["identifier2"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_ATTRIBUTE, cssTheme["attribute"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_IDENTIFIER3, cssTheme["identifier3"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_PSEUDOELEMENT, cssTheme["pseudoElement"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_EXTENDED_IDENTIFIER, cssTheme["extendedIdentifier"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_EXTENDED_PSEUDOCLASS, cssTheme["extendedPseudoClass"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_EXTENDED_PSEUDOELEMENT, cssTheme["extendedPseudoElement"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_GROUP_RULE, cssTheme["groupRule"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_CSS_VARIABLE, cssTheme["variable"].toObject().toVariantHash());
    }
    // html
    else if (m_languageId == "html") {
        const auto htmlTheme = theme["html"].toObject();
        m_scintillaWidget->lexerCreate("hypertext");
        m_scintillaWidget->lexerPropertySet("lexer.html.allow.php", "0");
        m_scintillaWidget->lexerPropertySet("lexer.html.allow.asp", "0");
        m_scintillaWidget->lexerPropertySet("fold.html", "1");
        m_scintillaWidget->lexerKeywordsSet(HtmlKeywords);
        m_scintillaWidget->styleDefine(SCE_H_TAG, htmlTheme["tag"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_H_TAGUNKNOWN, htmlTheme["tagUnknown"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_H_ATTRIBUTE, htmlTheme["attribute"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_H_ATTRIBUTEUNKNOWN, htmlTheme["attributeUnknown"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_H_NUMBER, htmlTheme["number"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_H_DOUBLESTRING, htmlTheme["doubleString"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_H_SINGLESTRING, htmlTheme["singleString"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_H_OTHER, htmlTheme["other"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_H_COMMENT, htmlTheme["comment"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_H_ENTITY, htmlTheme["entity"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_H_TAGEND, htmlTheme["tagEnd"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_H_VALUE, htmlTheme["value"].toObject().toVariantHash());
        // embedded javascript
        m_scintillaWidget->styleDefine(SCE_HJ_COMMENT, javascriptTheme["blockComment"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_HJ_COMMENTLINE, javascriptTheme["lineComment"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_HJ_COMMENTDOC, javascriptTheme["docComment"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_HJ_NUMBER, javascriptTheme["number"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_HJ_WORD, javascriptTheme["word"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_HJ_KEYWORD, javascriptTheme["keyword"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_HJ_DOUBLESTRING, javascriptTheme["doubleString"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_HJ_SINGLESTRING, javascriptTheme["singleString"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_HJ_SYMBOLS, javascriptTheme["symbols"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_HJ_STRINGEOL, javascriptTheme["stringEOL"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_HJ_REGEX, javascriptTheme["regex"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_HJ_TEMPLATELITERAL, javascriptTheme["templateLiteral"].toObject().toVariantHash());
    }
    // javascript and typescript
    else if (m_languageId == "javascript" || m_languageId == "typescript") {
        m_scintillaWidget->lexerCreate("cpp");
        m_scintillaWidget->lexerPropertySet("lexer.cpp.allow.hashes", "1");
        m_scintillaWidget->lexerPropertySet("lexer.cpp.enable.preprocessor", "0");
        m_scintillaWidget->lexerPropertySet("lexer.cpp.backquoted.strings", "2");
        m_scintillaWidget->lexerPropertySet("lexer.cpp.continuation.only.in.strings", "1");
        m_scintillaWidget->lexerKeywordsSet(m_languageId == "typescript" ? TypescriptKeywords : JavascriptKeywords);
        m_scintillaWidget->styleDefine(SCE_C_COMMENT, javascriptTheme["blockComment"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_C_COMMENTLINE, javascriptTheme["lineComment"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_C_COMMENTDOC, javascriptTheme["docComment"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_C_NUMBER, javascriptTheme["number"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_C_WORD, javascriptTheme["keyword"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_C_STRING, javascriptTheme["doubleString"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_C_CHARACTER, javascriptTheme["singleString"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_C_OPERATOR, javascriptTheme["symbols"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_C_IDENTIFIER, javascriptTheme["word"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_C_STRINGEOL, javascriptTheme["stringEOL"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_C_REGEX, javascriptTheme["regex"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_C_COMMENTLINEDOC, javascriptTheme["docComment"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_C_COMMENTDOCKEYWORD, javascriptTheme["docCommentKeyword"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_C_COMMENTDOCKEYWORDERROR, javascriptTheme["docCommentKeywordError"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_C_STRINGRAW, javascriptTheme["templateLiteral"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_C_USERLITERAL, javascriptTheme["number"].toObject().toVariantHash());
    }
    // json
    else if (m_languageId == "json" || m_languageId == "jsonc" || m_languageId == "jsonld") {
        const auto jsonTheme = theme["json"].toObject();
        m_scintillaWidget->lexerCreate("json");
        m_scintillaWidget->lexerPropertySet("lexer.json.escape.sequence", "1");
        m_scintillaWidget->lexerPropertySet("lexer.json.allow.comments", "1");
        m_scintillaWidget->lexerKeywordsSet(JsonKeywords);
        m_scintillaWidget->styleDefine(SCE_JSON_NUMBER, jsonTheme["number"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_JSON_STRING, jsonTheme["string"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_JSON_STRINGEOL, jsonTheme["stringEOL"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_JSON_PROPERTYNAME, jsonTheme["propertyName"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_JSON_ESCAPESEQUENCE, jsonTheme["escapeSequence"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_JSON_LINECOMMENT, jsonTheme["lineComment"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_JSON_BLOCKCOMMENT, jsonTheme["blockComment"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_JSON_OPERATOR, jsonTheme["operator"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_JSON_URI, jsonTheme["uri"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_JSON_COMPACTIRI, jsonTheme["compactIri"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_JSON_KEYWORD, jsonTheme["keyword"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_JSON_LDKEYWORD, jsonTheme["ldKeyword"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_JSON_ERROR, jsonTheme["error"].toObject().toVariantHash());
    }
    // lua
    else if (m_languageId == "lua") {
        const auto luaTheme = theme["lua"].toObject();
        m_scintillaWidget->lexerCreate("lua");
        m_scintillaWidget->lexerKeywordsSet(LuaKeywords);
        m_scintillaWidget->styleDefine(SCE_LUA_COMMENT, luaTheme["comment"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_LUA_COMMENTLINE, luaTheme["commentLine"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_LUA_COMMENTDOC, luaTheme["commentDoc"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_LUA_NUMBER, luaTheme["number"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_LUA_WORD, luaTheme["keyword"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_LUA_STRING, luaTheme["string"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_LUA_CHARACTER, luaTheme["character"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_LUA_LITERALSTRING, luaTheme["literalString"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_LUA_PREPROCESSOR, luaTheme["preprocessor"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_LUA_OPERATOR, luaTheme["operator"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_LUA_IDENTIFIER, luaTheme["identifier"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_LUA_STRINGEOL, luaTheme["stringEOL"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_LUA_LABEL, luaTheme["label"].toObject().toVariantHash());
    }
    // markdown
    else if (m_languageId == "markdown") {
        const auto markdownTheme = theme["markdown"].toObject();
        m_scintillaWidget->lexerCreate("markdown");
        m_scintillaWidget->styleDefine(SCE_MARKDOWN_STRONG1, markdownTheme["strong1"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_MARKDOWN_STRONG2, markdownTheme["strong2"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_MARKDOWN_EM1, markdownTheme["em1"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_MARKDOWN_EM2, markdownTheme["em2"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_MARKDOWN_HEADER1, markdownTheme["header1"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_MARKDOWN_HEADER2, markdownTheme["header2"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_MARKDOWN_HEADER3, markdownTheme["header3"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_MARKDOWN_HEADER4, markdownTheme["header4"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_MARKDOWN_HEADER5, markdownTheme["header5"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_MARKDOWN_HEADER6, markdownTheme["header6"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_MARKDOWN_ULIST_ITEM, markdownTheme["ulistItem"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_MARKDOWN_OLIST_ITEM, markdownTheme["olistItem"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_MARKDOWN_BLOCKQUOTE, markdownTheme["blockquote"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_MARKDOWN_STRIKEOUT, markdownTheme["strikeout"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_MARKDOWN_HRULE, markdownTheme["hRule"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_MARKDOWN_LINK, markdownTheme["link"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_MARKDOWN_CODE, markdownTheme["code"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_MARKDOWN_CODE2, markdownTheme["code2"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_MARKDOWN_CODEBK, markdownTheme["codeBk"].toObject().toVariantHash());
    }
    // powershell
    else if (m_languageId == "powershell") {
        const auto powershellTheme = theme["powershell"].toObject();
        m_scintillaWidget->lexerCreate("powershell");
        m_scintillaWidget->lexerKeywordsSet(PowershellKeywords);
        m_scintillaWidget->styleDefine(SCE_POWERSHELL_COMMENT, powershellTheme["comment"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_POWERSHELL_STRING, powershellTheme["string"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_POWERSHELL_CHARACTER, powershellTheme["character"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_POWERSHELL_NUMBER, powershellTheme["number"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_POWERSHELL_VARIABLE, powershellTheme["variable"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_POWERSHELL_OPERATOR, powershellTheme["operator"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_POWERSHELL_IDENTIFIER, powershellTheme["identifier"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_POWERSHELL_KEYWORD, powershellTheme["keyword"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_POWERSHELL_CMDLET, powershellTheme["cmdlet"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_POWERSHELL_ALIAS, powershellTheme["alias"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_POWERSHELL_FUNCTION, powershellTheme["function"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_POWERSHELL_USER1, powershellTheme["user1"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_POWERSHELL_COMMENTSTREAM, powershellTheme["commentStream"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_POWERSHELL_HERE_STRING, powershellTheme["hereString"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_POWERSHELL_HERE_CHARACTER, powershellTheme["hereCharacter"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_POWERSHELL_COMMENTDOCKEYWORD, powershellTheme["commentDocKeyword"].toObject().toVariantHash());
    }
    // toml
    else if (m_languageId == "toml") {
        const auto tomlTheme = theme["toml"].toObject();
        m_scintillaWidget->lexerCreate("toml");
        m_scintillaWidget->lexerKeywordsSet(TomlKeywords);
        m_scintillaWidget->styleDefine(SCE_TOML_COMMENT, tomlTheme["comment"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_TOML_IDENTIFIER, tomlTheme["identifier"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_TOML_KEYWORD, tomlTheme["keyword"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_TOML_NUMBER, tomlTheme["number"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_TOML_TABLE, tomlTheme["table"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_TOML_KEY, tomlTheme["key"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_TOML_ERROR, tomlTheme["error"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_TOML_OPERATOR, tomlTheme["operator"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_TOML_STRING_SQ, tomlTheme["stringSQ"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_TOML_STRING_DQ, tomlTheme["stringDQ"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_TOML_TRIPLE_STRING_SQ, tomlTheme["tripleStringSQ"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_TOML_TRIPLE_STRING_DQ, tomlTheme["tripleStringDQ"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_TOML_ESCAPECHAR, tomlTheme["escapeChar"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_TOML_DATETIME, tomlTheme["datetime"].toObject().toVariantHash());
        m_scintillaWidget->styleDefine(SCE_TOML_STRINGEOL, tomlTheme["stringEOL"].toObject().toVariantHash());
    }
    else {
        return;
    }
    m_scintillaWidget->lexerPropertySet("fold", m_languageId == "lua" ? "0" : "1");
    m_scintillaWidget->lexerColourise();
}

// private
void EditorWidget::documentOpen() const {
    // text get
    const auto documentPath = m_documentUrl.toLocalFile();
    auto documentFile = QFile(documentPath);
    if (!documentFile.open(QIODevice::ReadOnly)) return;
    auto documentTextStream = QTextStream(&documentFile);
    const auto documentText = documentTextStream.readAll();
    documentFile.close();
    m_scintillaWidget->textSet({FullRange, documentText});
    // permission set
    const auto documentInfo = QFileInfo(documentPath);
    m_scintillaWidget->readonlySet(!documentInfo.isWritable());
    // history set
    m_scintillaWidget->undoClear();
    m_scintillaWidget->send(SCI_SETCHANGEHISTORY,SC_CHANGE_HISTORY_ENABLED | SC_CHANGE_HISTORY_MARKERS); // NOLINT
}

void EditorWidget::previewInit() {
    auto *layout = new QVBoxLayout(this); // NOLINT
    layout->setContentsMargins(0, 0, 0, 0);
    auto *splitter = new QSplitter(Qt::Horizontal, this);
    layout->addWidget(splitter);
    auto *editor = new QWidget();
    editor->setLayout(m_editorLayout);
    m_webviewWidget = new WebviewWidget();
    splitter->addWidget(editor);
    splitter->addWidget(m_webviewWidget);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({600, 600});

    const auto directory = m_documentUrl.adjusted(QUrl::RemoveFilename);
    if (m_languageId == "markdown") {
        connect(m_webviewWidget, &WebviewWidget::controllerCreated, this, &EditorWidget::templateLoad);
        connect(m_webviewWidget, &WebviewWidget::navigationCompleted, this, [this](bool success) {
            if (success) m_webviewWidget->postWebMessageAsString(uni_cast<QHtmlFragment>(m_scintillaWidget->textGet()));
        });
    } else {
        connect(m_webviewWidget, &WebviewWidget::controllerCreated, this, [this, directory] {
            const auto host = QUuid::createUuid().toString(QUuid::WithoutBraces) + ".example";
            m_webviewWidget->virtualHostSet(host, directory.toLocalFile());
            QUrl url("https://" + host);
            url.setPath("/" + m_documentUrl.fileName());
            m_webviewWidget->navigate(url);
        });
    }
    connect(g_globalManager->documentModuleGet(), &DocumentModule::documentSaved, this, [this, directory](const QUrl &url) {
        if (m_languageId == "markdown") {
            if (url == m_documentUrl) m_webviewWidget->postWebMessageAsString(uni_cast<QHtmlFragment>(m_scintillaWidget->textGet()));
        } else if (directory.isParentOf(url)) {
            m_webviewWidget->reload();
        }
    });
}

void EditorWidget::templateLoad() const {
    QFile file(":/html/markup.html");
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Cannot open markup template:" << file.errorString();
        return;
    }
    QString html = QString::fromUtf8(file.readAll());
    const auto theme = g_globalManager->themeGet();
    const auto colors = theme["general"].toObject();
    const bool light = theme["mode"].toInt() == Theme::Light;
    html.replace("@fore", colors["fore"].toString());
    html.replace("@back", colors["back"].toString());
    html.replace("@link", colors["brandLink"].toString());
    html.replace("@hover", colors["backHover"].toString());
    html.replace("@stroke", colors["stroke"].toString());
    html.replace("@selected", colors["backSelected"].toString());
    html.replace("@mermaidTheme", light ? "default" : "dark");
    html.replace("@highlightTheme", light ? "highlight-light.min.css" : "highlight-dark.min.css");
    m_webviewWidget->navigateToString(html);
}
