#include "document/module/scintilla/scintillaWidget.h"

// public: search
void ScintillaWidget::searchFlagsSet(const bool matchCase, const bool wholeWord, const bool wordStart, const bool regExp) const {
    auto flags = SCFIND_NONE;
    if (matchCase) flags |= SCFIND_MATCHCASE;
    if (wholeWord) flags |= SCFIND_WHOLEWORD;
    if (wordStart) flags |= SCFIND_WORDSTART;
    if (regExp) flags |= SCFIND_REGEXP;
    send(SCI_SETSEARCHFLAGS, flags); // NOLINT
}

ScintillaWidget::PositionRange ScintillaWidget::targetGet() const {
    return PositionRange{
        send(SCI_GETTARGETSTART),
        send(SCI_GETTARGETEND)
    };
}

void ScintillaWidget::targetSet(const PositionRange &range) const {
    send(SCI_SETTARGETRANGE, range.start, range.end); // NOLINT
}

Scintilla::Position ScintillaWidget::targetSearch(const QString &text) const {
    const auto utf8 = text.toUtf8();
    return send(SCI_SEARCHINTARGET, utf8.size(), reinterpret_cast<uptr_t>(utf8.constData())); // NOLINT
}
