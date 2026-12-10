#include "document/module/scintilla/scintillaWidget.h"

// public: selection
QHash<QString, int> ScintillaWidget::selectionGet() const {
    const auto position = positionGet();
    const Scintilla::Position startPosition{send(SCI_GETSELECTIONSTART)};
    const Scintilla::Position endPosition{send(SCI_GETSELECTIONEND)};
    const auto characters = static_cast<int>(send(SCI_COUNTCHARACTERS, startPosition, endPosition));
    const auto startIndex = cast<Utf16Index>(startPosition);
    const auto endIndex = startPosition == endPosition ? startIndex : cast<Utf16Index>(endPosition);
    Utf16Index index;
    if (position == startPosition) index = startIndex;
    else if (position == endPosition) index = endIndex;
    else index = cast<Utf16Index>(position);
    return QHash<QString, int>{
        {"line", index.line},
        {"character", index.character},
        {"startLine", startIndex.line},
        {"startCharacter", startIndex.character},
        {"startPosition", static_cast<int>(startPosition)},
        {"endLine", endIndex.line},
        {"endCharacter", endIndex.character},
        {"lines", endIndex.line - startIndex.line},
        {"characters", characters}
    };
}

void ScintillaWidget::selectionSet(const int startLine, const int startCharacter, const int endLine, const int endCharacter) const {
    const Scintilla::Position anchor = positionGet(startLine, startCharacter);
    const Scintilla::Position caret = positionGet(endLine, endCharacter);
    send(SCI_SETSEL, anchor, caret); // NOLINT
}

void ScintillaWidget::selectionSet(const QList<PositionRange> &ranges) const {
    if (ranges.isEmpty()) return;
    const auto &first = ranges.first();
    send(SCI_SETSEL, first.start, first.end); // NOLINT
    for (qsizetype index = 1; index < ranges.size(); ++index) {
        const auto &range = ranges.at(index);
        send(SCI_ADDSELECTION, range.end, range.start); // NOLINT
    }
    send(SCI_SETMAINSELECTION, 0); // NOLINT
}

QString ScintillaWidget::textGetSelected() const {
    const auto length = send(SCI_GETSELTEXT);
    QByteArray buffer(length + 1, '\0');
    send(SCI_GETSELTEXT, 0, reinterpret_cast<sptr_t>(buffer.data()));
    return QString::fromUtf8(buffer.constData(), length);
}

void ScintillaWidget::textSetSelected(const QString &text) const {
    send(SCI_REPLACESEL, 0, reinterpret_cast<sptr_t>(text.toUtf8().constData()));
}

// public: edit
bool ScintillaWidget::copiable() const {
    return !send(SCI_GETSELECTIONEMPTY);
}

bool ScintillaWidget::pastable() const {
    return send(SCI_CANPASTE);
}
