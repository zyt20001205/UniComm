#include "document/module/scintilla/scintillaWidget.h"

// public: pair
void ScintillaWidget::pairClose(const QChar open, const QChar close) const {
    textSetSelected(QString(open) + close);
    positionSet(send(SCI_POSITIONBEFORE, positionGet()));
}

bool ScintillaWidget::pairDelete(const QHash<QChar, QChar> &pairs) const {
    const auto position = positionGet();
    const Scintilla::Position start = send(SCI_POSITIONBEFORE, position);
    const Scintilla::Position end = send(SCI_POSITIONAFTER, position);
    if (start == position || end == position) return false;

    const auto length = end - start;
    const auto text = QString::fromUtf8(reinterpret_cast<const char *>(send(SCI_GETRANGEPOINTER, start, length)), length);
    if (text.size() != 2) return false;
    const auto it = pairs.constFind(text.front());
    if (it == pairs.cend() || it.value() != text.back()) return false;

    send(SCI_DELETERANGE, start, length); // NOLINT
    return true;
}

bool ScintillaWidget::pairSkip(const QChar ch) const {
    const auto position = positionGet();
    const Scintilla::Position end = send(SCI_POSITIONAFTER, position);
    if (end == position) return false;

    const auto length = end - position;
    const auto text = QString::fromUtf8(reinterpret_cast<const char *>(send(SCI_GETRANGEPOINTER, position, length)), length);
    if (text != ch) return false;
    positionSet(end);
    return true;
}

void ScintillaWidget::pairSurround(const QChar open, const QChar close) const {
    const Scintilla::Position anchor = send(SCI_GETANCHOR);
    const auto caret = positionGet();
    const auto start = qMin(anchor, caret);
    const auto end = qMax(anchor, caret);

    undoBegin();
    targetSet({.start = end, .end = end});
    targetReplace(QString(close));
    targetSet({.start = start, .end = start});
    targetReplace(QString(open));
    undoEnd();

    const auto offset = targetGet().end - start;
    send(SCI_SETSEL, anchor + offset, caret + offset); // NOLINT
}
