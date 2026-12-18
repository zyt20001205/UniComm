#include "document/module/scintilla/scintillaWidget.h"

// public: selection
QVariantHash ScintillaWidget::selectionInfoGet() const {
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
    return {
        {"line", index.line},
        {"character", index.character},
        {"range", QVariant::fromValue(Utf16IndexRange{startIndex, endIndex})},
        {"startPosition", static_cast<int>(startPosition)},
        {"lines", endIndex.line - startIndex.line},
        {"characters", characters}
    };
}

Utf16IndexRange ScintillaWidget::selectionGet() const {
    return cast<Utf16Index>(PositionRange{send(SCI_GETANCHOR), positionGet()});
}

void ScintillaWidget::selectionSet(const Utf16IndexRange &range) const {
    const Scintilla::Position anchor = positionGet(range.start);
    const Scintilla::Position caret = positionGet(range.end);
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
