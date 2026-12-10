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
