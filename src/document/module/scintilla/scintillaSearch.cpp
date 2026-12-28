#include "document/module/scintilla/scintillaWidget.h"

// public: search
int ScintillaWidget::matchIndexGet() const {
    return m_matches.isEmpty() ? 0 : m_matchIndex + 1;
}

int ScintillaWidget::matchCountGet() const {
    return static_cast<int>(m_matches.size());
}

void ScintillaWidget::searchPrev() {
    if (m_matches.isEmpty()) return;
    searchSelect(m_matchIndex == 0 ? matchCountGet() - 1 : m_matchIndex - 1);
}

void ScintillaWidget::searchNext() {
    if (m_matches.isEmpty()) return;
    searchSelect((m_matchIndex + 1) % matchCountGet());
}

void ScintillaWidget::replace(const QString &text) {
    if (m_matches.isEmpty() || readonlyGet()) return;
    const auto range = m_matches.at(m_matchIndex);
    positionSet(range.start);
    targetSet(range);
    targetReplace(text);
    search();
}

void ScintillaWidget::replaceAll(const QString &text) {
    if (m_matches.isEmpty() || readonlyGet()) return;
    undoBegin();
    for (auto it = m_matches.crbegin(); it != m_matches.crend(); ++it) {
        targetSet(*it);
        targetReplace(text);
    }
    undoEnd();
    search();
}

PositionRange ScintillaWidget::targetGet() const {
    return PositionRange{.start = send(SCI_GETTARGETSTART), .end = send(SCI_GETTARGETEND)};
}

void ScintillaWidget::targetSet(const PositionRange &range) const {
    send(SCI_SETTARGETRANGE, range.start, range.end); // NOLINT
}

void ScintillaWidget::targetReplace(const QString &text) const {
    const auto utf8 = text.toUtf8();
    send(SCI_REPLACETARGETMINIMAL, utf8.size(), reinterpret_cast<sptr_t>(utf8.constData()));
}

Scintilla::Position ScintillaWidget::targetSearch(const QString &text) const {
    const auto utf8 = text.toUtf8();
    return send(SCI_SEARCHINTARGET, utf8.size(), reinterpret_cast<uptr_t>(utf8.constData())); // NOLINT
}

// private: search
void ScintillaWidget::search() {
    m_matches.clear();
    indicatorClear(ScintillaIndicator::Result);

    int current = 0;
    if (!m_pattern.isEmpty()) {
        auto flags = SCFIND_NONE;
        if (m_matchCase) flags |= SCFIND_MATCHCASE;
        if (m_wholeWord) flags |= SCFIND_WHOLEWORD;
        if (m_wordStart) flags |= SCFIND_WORDSTART;
        if (m_regExp) flags |= SCFIND_REGEXP;
        send(SCI_SETSEARCHFLAGS, flags); // NOLINT

        const auto start = selectionStart();
        const auto length = lengthGet();
        targetSet({0, length});
        send(SCI_SETINDICATORCURRENT, ScintillaIndicator::Result); // NOLINT
        while (targetSearch(m_pattern) != -1) {
            const auto range = targetGet();
            m_matches.append(range);
            if (range.start < start) ++current;
            if (range.start == range.end) {
                // A zero-width regex match must advance by a character, not a byte.
                if (range.end == length) break;
                targetSet({send(SCI_POSITIONAFTER, range.end), length});
            } else {
                send(SCI_INDICATORFILLRANGE, range.start, range.end - range.start); // NOLINT
                targetSet({range.end, length});
            }
        }
    }
    searchSelect(qMin(current, matchCountGet() - 1));
}

void ScintillaWidget::searchSelect(const int index) {
    indicatorClear(ScintillaIndicator::Current);
    m_matchIndex = index;
    if (!m_matches.isEmpty()) {
        const auto &range = m_matches.at(index);
        positionSet(range.start);
        indicatorFill(ScintillaIndicator::Current, cast<Utf16Index>(range));
    }
    emit matchesChanged();
}
