#include "document/module/editorWidget.h"

#include <QFileInfo>
#include <QFile>
#include <QSaveFile>
#include <QShortcut>
#include <QTimer>
#include <QVBoxLayout>
#include <SciLexer.h>

#include "globals.h"
#include "core/globalManager.h"
#include "document/module/scintilla/scintillaWidget.h"
#include "document/module/searchWidget.h"
#include "mainWindow/toastModule.h"
#include "types/scintillaEnums.h"

// public
EditorWidget::EditorWidget(const QJsonObject &documentConfig, const QUrl &documentUrl, QWidget *parent)
    : QWidget(parent),
      m_documentUrl(documentUrl),
      m_scintillaWidget(new ScintillaWidget(this)),
      m_config(documentConfig),
      m_searchWidget(new SearchWidget(this)),
      m_selectionTimer(new QTimer(this)),
      m_contentTimer(new QTimer(this)),
      m_pair{
          {'"', '"'},
          {'\'', '\''},
          {'(', ')'},
          {'[', ']'},
          {'{', '}'}
      } {
    auto *layout = new QVBoxLayout(this); // NOLINT
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_searchWidget);
    layout->addWidget(m_scintillaWidget);

    if (!documentUrl.isEmpty()) {
        documentOpen();
        connect(m_scintillaWidget, &ScintillaEdit::modifyAttemptReadOnly, this, &EditorWidget::permissionSet);
    }
    connect(m_scintillaWidget, &ScintillaEdit::savePointChanged, this, &EditorWidget::changeSavepoint);
    connect(m_scintillaWidget, &ScintillaEdit::updateUi, this, [this](const Scintilla::Update updated) {
        if (Scintilla::FlagSet(updated, Scintilla::Update::Selection | Scintilla::Update::Text)) m_selectionTimer->start();
        if (Scintilla::FlagSet(updated, Scintilla::Update::Text)) m_contentTimer->start();
    });
    connect(m_scintillaWidget, &ScintillaEdit::focusChanged, this, [this](const bool focused) {
        if (focused) m_selectionTimer->start();
    });
    connect(m_searchWidget, &SearchWidget::setSearchFlags, m_scintillaWidget, &ScintillaWidget::searchFlagsSet);
    connect(m_searchWidget, &SearchWidget::requestSearch, this, &EditorWidget::searchRequest);
    connect(m_searchWidget, &SearchWidget::prevSearch, this, &EditorWidget::searchPrev);
    connect(m_searchWidget, &SearchWidget::nextSearch, this, &EditorWidget::searchNext);
    connect(m_searchWidget, &SearchWidget::replaceText, this, &EditorWidget::textReplace);
    connect(m_searchWidget, &SearchWidget::replaceAll, this, &EditorWidget::allReplace);
    m_scintillaWidget->installEventFilter(this);
    // 100ms debounce for selection change
    m_selectionTimer->setSingleShot(true);
    m_selectionTimer->setInterval(100);
    connect(m_selectionTimer, &QTimer::timeout, this, &EditorWidget::selectionChange);
    // 500ms debounce for content change
    m_contentTimer->setSingleShot(true);
    m_contentTimer->setInterval(500);
    connect(m_contentTimer, &QTimer::timeout, this, &EditorWidget::contentChange);
}

void EditorWidget::propertySet() {
    m_searchWidget->propertySet();
    shortcutInit();
    miscInit();
    indicatorInit();
    marginInit();
    markerInit();
    styleInit();
    lexerInit();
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

bool EditorWidget::eventFilter(QObject *watched, QEvent *event) {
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
            case Qt::Key_QuoteDbl:
                return symbolPair('"');
            case Qt::Key_Apostrophe:
                return symbolPair('\'');
            case Qt::Key_ParenLeft:
                return symbolPair('(');
            case Qt::Key_BracketLeft:
                return symbolPair('[');
            case Qt::Key_BraceLeft:
                return symbolPair('{');
            case Qt::Key_Escape:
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
void EditorWidget::shortcutInit() {
    auto shortcutDuplicate = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_D), this); // NOLINT
    shortcutDuplicate->setContext(Qt::WidgetWithChildrenShortcut);
    connect(shortcutDuplicate, &QShortcut::activated, m_scintillaWidget, &ScintillaWidget::lineDuplicate);
    auto shortcutGoto = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_G), this); // NOLINT
    shortcutGoto->setContext(Qt::WidgetWithChildrenShortcut);
    connect(shortcutGoto, &QShortcut::activated, this, &EditorWidget::gotoDocument);
    auto shortcutSearch = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_F), this); // NOLINT
    shortcutSearch->setContext(Qt::WidgetWithChildrenShortcut);
    connect(shortcutSearch, &QShortcut::activated, this, &EditorWidget::searchShow);
    auto shortcutReplace = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_R), this); // NOLINT
    shortcutReplace->setContext(Qt::WidgetWithChildrenShortcut);
    connect(shortcutReplace, &QShortcut::activated, this, &EditorWidget::replaceShow);
}

void EditorWidget::selectionChange() {
    m_selection = m_scintillaWidget->selectionGet();
    emit changeSelection(m_selection);
}

void EditorWidget::contentChange() {
    emit changeContent();
}

bool EditorWidget::symbolPair(const QChar ch) {
    // handle backspace
    if (ch == '\b') {
        const auto line = m_selection["line"];
        const auto character = m_selection["character"];
        if (character > 0) {
            const auto prevChar = m_scintillaWidget->textGet(line, character - 1, line, character)[0];
            const auto nextChar = m_scintillaWidget->textGet(line, character, line, character + 1);
            if (m_pair.contains(prevChar) && !nextChar.isEmpty() && m_pair[prevChar] == nextChar) {
                m_scintillaWidget->textSet("", line, character - 1, line, character + 1);
                return true;
            }
        }
        return false;
    }
    // handle pair
    if (m_scintillaWidget->selectionEmpty()) {
        m_scintillaWidget->textSetSelected(QString(ch) + m_pair[ch]);
        const auto position = m_scintillaWidget->positionGet();
        m_scintillaWidget->positionSet(position - 1);
    }
    // handle surround
    else {
        m_scintillaWidget->textSetSelected(ch + m_scintillaWidget->textGetSelected() + m_pair[ch]);
    }
    return true;
}

void EditorWidget::miscInit() const {
    const auto general = g_globalManager->themeGet()["general"].toObject();
    // annotation
    m_scintillaWidget->send(SCI_ANNOTATIONSETVISIBLE, ANNOTATION_STANDARD); // NOLINT
    m_scintillaWidget->send(SCI_EOLANNOTATIONSETVISIBLE, EOLANNOTATION_STANDARD); // NOLINT
    // folding
    m_scintillaWidget->foldDefine(
        QVariantHash{
            {"automatic", SC_AUTOMATICFOLD_SHOW | SC_AUTOMATICFOLD_CLICK | SC_AUTOMATICFOLD_CHANGE},
            {"displayTextStyle", SC_FOLDDISPLAYTEXT_STANDARD},
            {"defaultDisplayText", "..."},
            {"marginColour", general["back"].toString()},
            {"marginHiColour", general["back"].toString()}
        });
    // scrollbar
    m_scintillaWidget->send(SCI_SETSCROLLWIDTH, 1); // NOLINT
    m_scintillaWidget->send(SCI_SETSCROLLWIDTHTRACKING, true); // NOLINT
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
    m_scintillaWidget->send(SCI_SETSELECTIONLAYER, SC_LAYER_UNDER_TEXT); // NOLINT
    m_scintillaWidget->send(SCI_SETCARETLINELAYER, SC_LAYER_UNDER_TEXT); // NOLINT
    // tab
    m_scintillaWidget->useTabsSet(false);
    m_scintillaWidget->indentWidthSet(4);
    m_scintillaWidget->tabIndentsSet(true);
    m_scintillaWidget->backspaceUnindentsSet(true);
    m_scintillaWidget->send(SCI_SETINDENTATIONGUIDES, SC_IV_LOOKBOTH); // NOLINT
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
            {"under", true}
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
}

void EditorWidget::marginInit() const {
    m_scintillaWidget->marginDefine(
        0,
        QVariantHash{
            {"type", SC_MARGIN_NUMBER},
            {"width", 32}
        });
    m_scintillaWidget->marginDefine(
        1,
        QVariantHash{
            {"type", SC_MARGIN_SYMBOL},
            {"width", 16},
            {"mask", static_cast<int>(SC_MASK_FOLDERS)},
            {"sensitive", true},
            {"back", g_globalManager->themeGet()["general"].toObject()["back"].toString()}
        });
    m_scintillaWidget->marginDefine(
        2,
        QVariantHash{
            {"type", SC_MARGIN_SYMBOL},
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
    const auto general = g_globalManager->themeGet()["general"].toObject();
    m_scintillaWidget->styleDefine(
        CustomStyle::Default,
        QVariantHash{
            {"font", m_config["fontFamily"].toString()},
            {"size", m_config["fontSize"].toDouble()},
            {"fore", general["fore"].toString()},
            {"back", general["back"].toString()},
            {"checkMonospaced", true}
        });
    m_scintillaWidget->styleClearAll();
    m_scintillaWidget->styleDefine(
        CustomStyle::LineNumber,
        QVariantHash{
            {"fore", general["stroke"].toString()},
            {"back", general["back"].toString()}
        });
    m_scintillaWidget->styleDefine(
        CustomStyle::BraceLight,
        QVariantHash{
            {"fore", general["fore"].toString()},
            {"back", general["stroke"].toString()}
        });
    m_scintillaWidget->styleDefine(
        CustomStyle::BraceBad,
        QVariantHash{
            {"fore", general["dangerFore3"].toString()}
        });
    m_scintillaWidget->styleDefine(
        CustomStyle::IndentGuide,
        QVariantHash{
            {"fore", general["stroke"].toString()},
            {"back", general["back"].toString()}
        });
    m_scintillaWidget->styleDefine(
        CustomStyle::FoldDisplayText,
        QVariantHash{
            {"fore", general["fore"].toString()},
            {"back", general["backSelected"].toString()}
        });
    m_scintillaWidget->styleDefine(
        CustomStyle::Annotation,
        QVariantHash{
            {"fore", general["stroke"].toString()},
            {"back", general["back"].toString()}
        });
    m_scintillaWidget->styleDefine(
        CustomStyle::EolAnnotation,
        QVariantHash{
            {"fore", general["warningFore2"].toString()},
            {"italic", true}
        });
}

void EditorWidget::lexerInit() const {
    const QFileInfo documentInfo(m_documentUrl.toLocalFile());
    const auto suffix = documentInfo.suffix().toLower();
    // html
    if (suffix == "html" || suffix == "htm") {
        const auto htmlTheme = g_globalManager->themeGet()["html"].toObject();
        m_scintillaWidget->lexerCreate("hypertext");
        m_scintillaWidget->lexerPropertySet("lexer.html.allow.php", "0");
        m_scintillaWidget->lexerPropertySet("lexer.html.allow.asp", "0");
        m_scintillaWidget->lexerPropertySet("fold.html", "1");
        m_scintillaWidget->styleDefine(
            SCE_H_TAG,
            QVariantHash{
                {"fore", htmlTheme["tag"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_H_TAGUNKNOWN,
            QVariantHash{
                {"fore", htmlTheme["tagUnknown"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_H_ATTRIBUTE,
            QVariantHash{
                {"fore", htmlTheme["attribute"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_H_ATTRIBUTEUNKNOWN,
            QVariantHash{
                {"fore", htmlTheme["attributeUnknown"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_H_NUMBER,
            QVariantHash{
                {"fore", htmlTheme["number"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_H_DOUBLESTRING,
            QVariantHash{
                {"fore", htmlTheme["doubleString"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_H_SINGLESTRING,
            QVariantHash{
                {"fore", htmlTheme["singleString"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_H_OTHER,
            QVariantHash{
                {"fore", htmlTheme["other"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_H_COMMENT,
            QVariantHash{
                {"fore", htmlTheme["comment"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_H_ENTITY,
            QVariantHash{
                {"fore", htmlTheme["entity"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_H_TAGEND,
            QVariantHash{
                {"fore", htmlTheme["tagEnd"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_H_VALUE,
            QVariantHash{
                {"fore", htmlTheme["value"].toObject()["fore"].toString()}
            });
    }
    // json
    else if (suffix == "json" || suffix == "jsonc" || suffix == "jsonld") {
        const auto jsonTheme = g_globalManager->themeGet()["json"].toObject();
        m_scintillaWidget->lexerCreate("json");
        m_scintillaWidget->lexerPropertySet("lexer.json.escape.sequence", "1");
        m_scintillaWidget->lexerPropertySet("lexer.json.allow.comments", "1");
        m_scintillaWidget->lexerKeywordsSet(0, "true false null");
        m_scintillaWidget->lexerKeywordsSet(
            1,
            "@base @container @context @direction @graph @id "
            "@import @included @index @json @language @list "
            "@nest @none @prefix @propagate @protected @reverse "
            "@set @type @value @version @vocab");
        m_scintillaWidget->styleDefine(
            SCE_JSON_NUMBER,
            QVariantHash{
                {"fore", jsonTheme["number"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_JSON_STRING,
            QVariantHash{
                {"fore", jsonTheme["string"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_JSON_STRINGEOL,
            QVariantHash{
                {"fore", jsonTheme["stringEOL"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_JSON_PROPERTYNAME,
            QVariantHash{
                {"fore", jsonTheme["propertyName"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_JSON_ESCAPESEQUENCE,
            QVariantHash{
                {"fore", jsonTheme["escapeSequence"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_JSON_LINECOMMENT,
            QVariantHash{
                {"fore", jsonTheme["lineComment"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_JSON_BLOCKCOMMENT,
            QVariantHash{
                {"fore", jsonTheme["blockComment"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_JSON_OPERATOR,
            QVariantHash{
                {"fore", jsonTheme["operator"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_JSON_URI,
            QVariantHash{
                {"fore", jsonTheme["uri"].toObject()["fore"].toString()},
                {"underline", jsonTheme["uri"].toObject()["underline"].toBool()}
            });
        m_scintillaWidget->styleDefine(
            SCE_JSON_COMPACTIRI,
            QVariantHash{
                {"fore", jsonTheme["compactIri"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_JSON_KEYWORD,
            QVariantHash{
                {"fore", jsonTheme["keyword"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_JSON_LDKEYWORD,
            QVariantHash{
                {"fore", jsonTheme["ldKeyword"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_JSON_ERROR,
            QVariantHash{
                {"fore", jsonTheme["error"].toObject()["fore"].toString()}
            });
    }
    // markdown
    else if (suffix == "md" || suffix == "markdown") {
        const auto markdownTheme = g_globalManager->themeGet()["markdown"].toObject();
        m_scintillaWidget->lexerCreate("markdown");
        m_scintillaWidget->styleDefine(
            SCE_MARKDOWN_STRONG1,
            QVariantHash{
                {"fore", markdownTheme["strong1"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_MARKDOWN_STRONG2,
            QVariantHash{
                {"fore", markdownTheme["strong2"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_MARKDOWN_EM1,
            QVariantHash{
                {"fore", markdownTheme["em1"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_MARKDOWN_EM2,
            QVariantHash{
                {"fore", markdownTheme["em2"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_MARKDOWN_HEADER1,
            QVariantHash{
                {"fore", markdownTheme["header1"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_MARKDOWN_HEADER2,
            QVariantHash{
                {"fore", markdownTheme["header2"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_MARKDOWN_HEADER3,
            QVariantHash{
                {"fore", markdownTheme["header3"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_MARKDOWN_HEADER4,
            QVariantHash{
                {"fore", markdownTheme["header4"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_MARKDOWN_HEADER5,
            QVariantHash{
                {"fore", markdownTheme["header5"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_MARKDOWN_HEADER6,
            QVariantHash{
                {"fore", markdownTheme["header6"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_MARKDOWN_ULIST_ITEM,
            QVariantHash{
                {"fore", markdownTheme["ulistItem"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_MARKDOWN_OLIST_ITEM,
            QVariantHash{
                {"fore", markdownTheme["olistItem"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_MARKDOWN_BLOCKQUOTE,
            QVariantHash{
                {"fore", markdownTheme["blockquote"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_MARKDOWN_STRIKEOUT,
            QVariantHash{
                {"fore", markdownTheme["strikeout"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_MARKDOWN_HRULE,
            QVariantHash{
                {"fore", markdownTheme["hRule"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_MARKDOWN_LINK,
            QVariantHash{
                {"fore", markdownTheme["link"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_MARKDOWN_CODE,
            QVariantHash{
                {"fore", markdownTheme["code"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_MARKDOWN_CODE2,
            QVariantHash{
                {"fore", markdownTheme["code2"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_MARKDOWN_CODEBK,
            QVariantHash{
                {"fore", markdownTheme["codeBk"].toObject()["fore"].toString()}
            });
    }
    // powershell
    else if (suffix == "ps1" || suffix == "psm1" || suffix == "psd1") {
        const auto powershellTheme = g_globalManager->themeGet()["powershell"].toObject();
        m_scintillaWidget->lexerCreate("powershell");
        m_scintillaWidget->styleDefine(
            SCE_POWERSHELL_COMMENT,
            QVariantHash{
                {"fore", powershellTheme["comment"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_POWERSHELL_STRING,
            QVariantHash{
                {"fore", powershellTheme["string"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_POWERSHELL_CHARACTER,
            QVariantHash{
                {"fore", powershellTheme["character"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_POWERSHELL_NUMBER,
            QVariantHash{
                {"fore", powershellTheme["number"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_POWERSHELL_VARIABLE,
            QVariantHash{
                {"fore", powershellTheme["variable"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_POWERSHELL_OPERATOR,
            QVariantHash{
                {"fore", powershellTheme["operator"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_POWERSHELL_IDENTIFIER,
            QVariantHash{
                {"fore", powershellTheme["identifier"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_POWERSHELL_KEYWORD,
            QVariantHash{
                {"fore", powershellTheme["keyword"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_POWERSHELL_CMDLET,
            QVariantHash{
                {"fore", powershellTheme["cmdlet"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_POWERSHELL_ALIAS,
            QVariantHash{
                {"fore", powershellTheme["alias"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_POWERSHELL_FUNCTION,
            QVariantHash{
                {"fore", powershellTheme["function"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_POWERSHELL_USER1,
            QVariantHash{
                {"fore", powershellTheme["user1"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_POWERSHELL_COMMENTSTREAM,
            QVariantHash{
                {"fore", powershellTheme["commentStream"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_POWERSHELL_HERE_STRING,
            QVariantHash{
                {"fore", powershellTheme["hereString"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_POWERSHELL_HERE_CHARACTER,
            QVariantHash{
                {"fore", powershellTheme["hereCharacter"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_POWERSHELL_COMMENTDOCKEYWORD,
            QVariantHash{
                {"fore", powershellTheme["commentDocKeyword"].toObject()["fore"].toString()}
            });
    }
    // toml
    else if (suffix == "toml") {
        const auto tomlTheme = g_globalManager->themeGet()["toml"].toObject();
        m_scintillaWidget->lexerCreate("toml");
        m_scintillaWidget->styleDefine(
            SCE_TOML_COMMENT,
            QVariantHash{
                {"fore", tomlTheme["comment"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_TOML_IDENTIFIER,
            QVariantHash{
                {"fore", tomlTheme["identifier"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_TOML_KEYWORD,
            QVariantHash{
                {"fore", tomlTheme["keyword"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_TOML_NUMBER,
            QVariantHash{
                {"fore", tomlTheme["number"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_TOML_TABLE,
            QVariantHash{
                {"fore", tomlTheme["table"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_TOML_KEY,
            QVariantHash{
                {"fore", tomlTheme["key"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_TOML_ERROR,
            QVariantHash{
                {"fore", tomlTheme["error"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_TOML_OPERATOR,
            QVariantHash{
                {"fore", tomlTheme["operator"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_TOML_STRING_SQ,
            QVariantHash{
                {"fore", tomlTheme["stringSQ"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_TOML_STRING_DQ,
            QVariantHash{
                {"fore", tomlTheme["stringDQ"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_TOML_TRIPLE_STRING_SQ,
            QVariantHash{
                {"fore", tomlTheme["tripleStringSQ"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_TOML_TRIPLE_STRING_DQ,
            QVariantHash{
                {"fore", tomlTheme["tripleStringDQ"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_TOML_ESCAPECHAR,
            QVariantHash{
                {"fore", tomlTheme["escapeChar"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_TOML_DATETIME,
            QVariantHash{
                {"fore", tomlTheme["datetime"].toObject()["fore"].toString()}
            });
        m_scintillaWidget->styleDefine(
            SCE_TOML_STRINGEOL,
            QVariantHash{
                {"fore", tomlTheme["stringEOL"].toObject()["fore"].toString()}
            });
    }
    // more to go
    else {
        return;
    }
    m_scintillaWidget->lexerPropertySet("fold", "1");
    m_scintillaWidget->lexerColourise();
}

void EditorWidget::searchShow() const {
    m_searchWidget->searchShow(m_scintillaWidget->textGetSelected());
    m_searchWidget->show();
}

void EditorWidget::replaceShow() const {
    m_searchWidget->replaceShow(m_scintillaWidget->textGetSelected());
    m_searchWidget->show();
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
    m_scintillaWidget->textSet(documentText);
    // permission set
    const auto documentInfo = QFileInfo(documentPath);
    m_scintillaWidget->readonlySet(!documentInfo.isWritable());
    // history set
    m_scintillaWidget->undoClear();
    m_scintillaWidget->send(SCI_SETCHANGEHISTORY,SC_CHANGE_HISTORY_ENABLED | SC_CHANGE_HISTORY_MARKERS); // NOLINT
}

void EditorWidget::permissionSet() const {
    emit showPermissionDialog(m_documentUrl);
}

// private: search
void EditorWidget::searchRequest(const QString &text) {
    searchClear();
    if (!text.isEmpty()) {
        int current = 0;

        m_scintillaWidget->targetSetWhole();
        while (true) {
            if (m_scintillaWidget->targetSearch(text) == -1) break;
            const auto range = ScintillaWidget::PositionRange{
                m_scintillaWidget->targetGetStart(),
                m_scintillaWidget->targetGetEnd()
            };
            m_search.matches.append(range);
            const auto indexRange = m_scintillaWidget->cast<ScintillaWidget::Utf16Index>(range);
            m_scintillaWidget->indicatorFill(
                ScintillaIndicator::Result,
                indexRange.start.line,
                indexRange.start.character,
                indexRange.end.line,
                indexRange.end.character
            );
            if (m_selection["startPosition"] > range.start) current++;
            m_scintillaWidget->targetSetStart(range.end);
            m_scintillaWidget->targetSetEnd(m_scintillaWidget->lengthGet());
        }
        const auto total = static_cast<int>(m_search.matches.size());
        if (current == total && total > 0) current--;
        m_search.current = current;
    }
    searchResponse();
}

void EditorWidget::searchResponse() {
    const auto total = static_cast<int>(m_search.matches.size());
    if (total == 0) {
        m_searchWidget->searchEnable(false);
        m_searchWidget->replaceEnable(false);
        m_searchWidget->searchResponse("0/0");
        return;
    }
    m_searchWidget->searchEnable(true);
    m_searchWidget->replaceEnable(true);
    const auto current = m_search.current;
    m_searchWidget->searchResponse(QString("%1/%2").arg(QString::number(current + 1), QString::number(total)));
    const auto indexRange = m_scintillaWidget->cast<ScintillaWidget::Utf16Index>(m_search.matches[current]);
    m_scintillaWidget->indexSet(
        indexRange.start.line,
        indexRange.start.character
    );
    m_scintillaWidget->indicatorFill(
        ScintillaIndicator::Current,
        indexRange.start.line,
        indexRange.start.character,
        indexRange.end.line,
        indexRange.end.character
    );
}

void EditorWidget::searchPrev() {
    m_scintillaWidget->indicatorClear(ScintillaIndicator::Current);
    const auto total = static_cast<int>(m_search.matches.size());
    if (m_search.current != 0) m_search.current--;
    else m_search.current = total - 1;
    searchResponse();
}

void EditorWidget::searchNext() {
    m_scintillaWidget->indicatorClear(ScintillaIndicator::Current);
    const auto total = static_cast<int>(m_search.matches.size());
    if (m_search.current != total - 1) m_search.current++;
    else m_search.current = 0;
    searchResponse();
}

void EditorWidget::searchClear() {
    m_search = {};
    m_scintillaWidget->indicatorClear(ScintillaIndicator::Result);
    m_scintillaWidget->indicatorClear(ScintillaIndicator::Current);
}

void EditorWidget::textReplace(const QString &text) {
    const auto indexRange = m_scintillaWidget->cast<ScintillaWidget::Utf16Index>(m_search.matches[m_search.current]);
    m_scintillaWidget->indexSet(
        indexRange.start.line,
        indexRange.start.character
    );
    m_scintillaWidget->textSet(
        text,
        indexRange.start.line,
        indexRange.start.character,
        indexRange.end.line,
        indexRange.end.character
    );
    m_searchWidget->searchRequest();
}

void EditorWidget::allReplace(const QString &text) {
    m_scintillaWidget->undoBegin();
    for (int index = static_cast<int>(m_search.matches.size()) - 1; index >= 0; --index) {
        const auto indexRange = m_scintillaWidget->cast<ScintillaWidget::Utf16Index>(m_search.matches[index]);
        m_scintillaWidget->textSet(
            text,
            indexRange.start.line,
            indexRange.start.character,
            indexRange.end.line,
            indexRange.end.character
        );
    }
    m_scintillaWidget->undoEnd();
    m_searchWidget->searchRequest();
}
