#include "document/module/scintilla/scintillaWidget.h"

// public: eol
bool ScintillaWidget::eolViewGet() const {
    return send(SCI_GETVIEWEOL);
}

void ScintillaWidget::eolViewSet(const bool status) const {
    send(SCI_SETVIEWEOL, status); // NOLINT
}

// public: focus
void ScintillaWidget::focusSet(const bool status) const {
    send(SCI_SETFOCUS, status); // NOLINT
}

// public: fold
void ScintillaWidget::foldDefine(const QVariantHash &session) const {
    const auto end = session.cend();
    if (const auto it = session.constFind("automatic"); it != end) send(SCI_SETAUTOMATICFOLD, it->toInt()); // NOLINT
    // if (const auto it = session.constFind("flags"); it != end) send(SCI_SETFOLDFLAGS, it->toInt()); // NOLINT
    if (const auto it = session.constFind("displayTextStyle"); it != end) send(SCI_FOLDDISPLAYTEXTSETSTYLE, it->toInt()); // NOLINT
    if (const auto it = session.constFind("defaultDisplayText"); it != end) send(SCI_SETDEFAULTFOLDDISPLAYTEXT, 0, reinterpret_cast<sptr_t>(it->toString().toUtf8().constData())); // NOLINT
    if (const auto it = session.constFind("marginColour"); it != end) send(SCI_SETFOLDMARGINCOLOUR, true, colorGet(it->toString())); // NOLINT
    if (const auto it = session.constFind("marginHiColour"); it != end) send(SCI_SETFOLDMARGINHICOLOUR, true, colorGet(it->toString())); // NOLINT
}

void ScintillaWidget::foldLevelSet(const int line, const int level) const {
    send(SCI_SETFOLDLEVEL, line, level); // NOLINT
}

void ScintillaWidget::foldCurrent(const ScintillaFoldAction::Value action) const {
    if (const int line = foldHeaderGet(); line >= 0) send(SCI_FOLDLINE, line, action); // NOLINT
}

void ScintillaWidget::foldRecursively(const ScintillaFoldAction::Value action) const {
    if (const int line = foldHeaderGet(); line >= 0) send(SCI_FOLDCHILDREN, line, action); // NOLINT
}

void ScintillaWidget::foldAll(const ScintillaFoldAction::Value action) const {
    send(SCI_FOLDALL, action | SC_FOLDACTION_CONTRACT_EVERY_LEVEL); // NOLINT
}

// public: line height
int ScintillaWidget::lineHeightGet() const {
    return static_cast<int>(send(SCI_TEXTHEIGHT, 0));
}

// private: fold
int ScintillaWidget::foldHeaderGet() const {
    const int line = lineGet(positionGet());
    if (send(SCI_GETFOLDLEVEL, line) & SC_FOLDLEVELHEADERFLAG) return line;
    return static_cast<int>(send(SCI_GETFOLDPARENT, line));
}
