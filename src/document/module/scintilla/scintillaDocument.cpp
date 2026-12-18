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

    // The document shares style indices, but each view owns its style definitions.
    for (int type = 0; type <= STYLE_MAX; ++type) {
        target->styleSetFont(type, styleFont(type).constData());
        target->styleSetSizeFractional(type, styleSizeFractional(type));
        target->styleSetWeight(type, styleWeight(type));
        target->styleSetStretch(type, styleStretch(type));
        target->styleSetItalic(type, styleItalic(type));
        target->styleSetUnderline(type, styleUnderline(type));
        target->styleSetFore(type, styleFore(type));
        target->styleSetBack(type, styleBack(type));
        target->styleSetEOLFilled(type, styleEOLFilled(type));
        target->styleSetCharacterSet(type, styleCharacterSet(type));
        target->styleSetCase(type, styleCase(type));
        target->styleSetVisible(type, styleVisible(type));
        target->styleSetChangeable(type, styleChangeable(type));
        target->styleSetHotSpot(type, styleHotSpot(type));
        target->styleSetCheckMonospaced(type, styleCheckMonospaced(type));
        target->styleSetInvisibleRepresentation(type, styleInvisibleRepresentation(type).constData());
    }
    target->setZoom(zoom());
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
