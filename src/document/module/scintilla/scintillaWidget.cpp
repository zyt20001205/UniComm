#include "document/module/scintilla/scintillaWidget.h"

// public
ScintillaWidget::ScintillaWidget(QWidget *parent)
    : ScintillaEdit(parent) {
    setContextMenuPolicy(Qt::NoContextMenu);
    setFrameStyle(NoFrame);
    // annotation
    send(SCI_ANNOTATIONSETVISIBLE, ANNOTATION_STANDARD); // NOLINT
    send(SCI_EOLANNOTATIONSETVISIBLE, EOLANNOTATION_STANDARD); // NOLINT
    // indentation
    useTabsSet(false);
    tabWidthSet(4);
    indentWidthSet(4);
    tabIndentsSet(true);
    backspaceUnindentsSet(true);
    send(SCI_SETINDENTATIONGUIDES, SC_IV_LOOKBOTH); // NOLINT
    // layer
    send(SCI_SETSELECTIONLAYER, SC_LAYER_UNDER_TEXT); // NOLINT
    send(SCI_SETCARETLINELAYER, SC_LAYER_UNDER_TEXT); // NOLINT
    // line height
    connect(this, &ScintillaEditBase::zoom, this, [this] {
        lineHeightSet(m_documentStyle.lineHeight);
    });
    // scrollbar
    scrollBarInit();
    send(SCI_SETSCROLLWIDTH, 1); // NOLINT
    send(SCI_SETSCROLLWIDTHTRACKING, true); // NOLINT
    // search
    connect(this, &ScintillaWidget::searchChanged, this, &ScintillaWidget::search);
    // selection
    send(SCI_SETADDITIONALSELECTIONTYPING, true); // NOLINT
    send(SCI_SETMULTIPASTE, SC_MULTIPASTE_EACH); // NOLINT
    // shortcut
    constexpr int ctrl = SCMOD_CTRL << 16;
    clearCmdKey(ctrl | 'D');
    clearCmdKey(ctrl | '/');
    clearCmdKey(ctrl | SCK_ADD);
    clearCmdKey(ctrl | SCK_SUBTRACT);
    // snippet
    connect(this, &ScintillaEdit::focusChanged, this, [this](const bool focused) {
        if (!focused) snippetCancel();
    });
    connect(this, &ScintillaEdit::updateUi, this, &ScintillaWidget::snippetUpdate);
    connect(this, &ScintillaEdit::modified, this, &ScintillaWidget::snippetModified);
}
