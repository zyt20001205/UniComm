#include "document/module/scintilla/scintillaWidget.h"

// public: encoding
ScintillaCodePage::Value ScintillaWidget::codePageGet() const {
    return static_cast<ScintillaCodePage::Value>(send(SCI_GETCODEPAGE));
}

ScintillaEolMode::Value ScintillaWidget::eolModeGet() const {
    return static_cast<ScintillaEolMode::Value>(send(SCI_GETEOLMODE));
}

void ScintillaWidget::eolModeSet(const ScintillaEolMode::Value eolMode) const {
    send(SCI_SETEOLMODE, eolMode); // NOLINT
    send(SCI_CONVERTEOLS, eolMode); // NOLINT
}

// public: document
void ScintillaWidget::documentShare(ScintillaWidget *target) const {
    const auto document = docPointer();
    if (target->docPointer() != document) target->setDocPointer(document);

    // Apply the default before the lexer and semantic style overrides.
    target->styleDefine(ScintillaStyle::Default, m_documentStyle.styles.value(ScintillaStyle::Default));
    target->styleClearAll();
    for (const auto &[type, session]: m_documentStyle.styles.asKeyValueRange()) {
        if (type != ScintillaStyle::Default) target->styleDefine(type, session);
    }
    target->elementDefine(m_documentStyle.elements);
    target->foldDefine(m_documentStyle.fold);
    target->setMargins(marginCountGet());
    for (const auto &[col, session]: m_documentStyle.margins.asKeyValueRange()) target->marginDefine(col, session);
    for (const auto &[type, session]: m_documentStyle.markers.asKeyValueRange()) target->markerDefine(type, session);

    // Overlapping stripes are painted in registration order, not enum order.
    for (const auto &[type, session]: m_documentStyle.indicators.asKeyValueRange()) {
        if (!m_stripes.contains(type)) target->indicatorDefine(type, session);
    }
    for (const auto type: m_stripes) target->indicatorDefine(type, m_documentStyle.indicators.value(type));
    if (const auto history = changeHistory()) target->setChangeHistory(history);
    target->m_marginColors = m_marginColors;
    target->setZoom(zoom());
    target->lineHeightSet(m_documentStyle.lineHeight);
    connect(this, &ScintillaWidget::fontChanged, target, &ScintillaWidget::fontSet, Qt::UniqueConnection);
    connect(this, &ScintillaWidget::lineHeightChanged, target, &ScintillaWidget::lineHeightSet, Qt::UniqueConnection);
}

bool ScintillaWidget::modifyGet() const {
    return send(SCI_GETMODIFY);
}

bool ScintillaWidget::readonlyGet() const {
    return send(SCI_GETREADONLY);
}

void ScintillaWidget::readonlySet(const bool status) const {
    send(SCI_SETREADONLY, status); // NOLINT
}

void ScintillaWidget::savepointSet() const {
    send(SCI_SETSAVEPOINT); // NOLINT
}

Scintilla::Position ScintillaWidget::lengthGet() const {
    return send(SCI_GETLENGTH);
}

int ScintillaWidget::lineCountGet() const {
    return static_cast<int>(send(SCI_GETLINECOUNT));
}

// public: indentation
bool ScintillaWidget::useTabsGet() const {
    return send(SCI_GETUSETABS);
}

void ScintillaWidget::useTabsSet(const bool status) const {
    send(SCI_SETUSETABS, status); // NOLINT
}

int ScintillaWidget::tabWidthGet() const {
    return static_cast<int>(send(SCI_GETTABWIDTH));
}

void ScintillaWidget::tabWidthSet(const int width) const {
    send(SCI_SETTABWIDTH, width); // NOLINT
}

int ScintillaWidget::indentWidthGet() const {
    const auto width = static_cast<int>(send(SCI_GETINDENT));
    return width == 0 ? tabWidthGet() : width;
}

void ScintillaWidget::indentWidthSet(const int width) const {
    send(SCI_SETINDENT, width); // NOLINT
}

int ScintillaWidget::lineIndentGet(const int line) const {
    return static_cast<int>(send(SCI_GETLINEINDENTATION, line));
}

void ScintillaWidget::lineIndentSet(const int line, const int width) const {
    const int count = lineCountGet();
    if (line < -1 || line >= count || width < -1) return;
    const int first = line == -1 ? 0 : line;
    const int end = line == -1 ? count : line + 1;
    const bool useTabs = useTabsGet();
    const int tabWidth = tabWidthGet();

    undoBegin();
    for (int i = first; i < end; ++i) {
        const int current = lineIndentGet(i);
        const int target = width == -1 ? current : width;
        if (current == target) {
            if (!current) continue;
            const auto indent = textRange(send(SCI_POSITIONFROMLINE, i), lineIndentPosition(i));
            if (!useTabs && !indent.contains('\t')) continue;
            if (useTabs && !indent.contains(" \t") && indent.count(' ') < tabWidth) continue;
            // Scintilla skips equal widths, so clear only lines that need conversion.
            send(SCI_SETLINEINDENTATION, i, 0); // NOLINT
        }
        send(SCI_SETLINEINDENTATION, i, target); // NOLINT
    }
    undoEnd();
}

void ScintillaWidget::tabIndentsSet(const bool status) const {
    send(SCI_SETTABINDENTS, status); // NOLINT
}

void ScintillaWidget::backspaceUnindentsSet(const bool status) const {
    send(SCI_SETBACKSPACEUNINDENTS, status); // NOLINT
}

// public: undo
bool ScintillaWidget::undoable() const {
    return send(SCI_CANUNDO);
}

bool ScintillaWidget::redoable() const {
    return send(SCI_CANREDO);
}

void ScintillaWidget::undoBegin() const {
    send(SCI_BEGINUNDOACTION); // NOLINT
}

void ScintillaWidget::undoEnd() const {
    send(SCI_ENDUNDOACTION); // NOLINT
}

void ScintillaWidget::undoClear() const {
    send(SCI_EMPTYUNDOBUFFER); // NOLINT
}
