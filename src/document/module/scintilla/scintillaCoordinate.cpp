#include "document/module/scintilla/scintillaWidget.h"

// public: position
Scintilla::Position ScintillaWidget::positionGet(const int line, const int character) const {
    if (line == -1) return send(SCI_GETCURRENTPOS);
    if (character == -1) return send(SCI_GETLINEENDPOSITION, line);
    return cast<Scintilla::Position>(Utf16Index{line, character});
}

void ScintillaWidget::positionSet(const Scintilla::Position position) const {
    send(SCI_GOTOPOS, position); // NOLINT
}

Scintilla::Position ScintillaWidget::closePositionGet(const ViewportPoint &point) const {
    return send(SCI_POSITIONFROMPOINTCLOSE, point.value.x(), point.value.y());
}

ScintillaWidget::Utf16Index ScintillaWidget::indexGet() const {
    return cast<Utf16Index>(positionGet());
}

void ScintillaWidget::indexSet(const int line, const int character) const {
    positionSet(positionGet(line, character));
}

bool ScintillaWidget::atLineEnd() const {
    const auto position = positionGet();
    return position == positionGet(lineGet(position));
}

ScintillaWidget::Utf16IndexRange ScintillaWidget::wordIndexGet(Scintilla::Position position, const bool onlyWordCharacters) const {
    if (position == -1) position = positionGet();
    return cast<Utf16Index>(PositionRange{
        send(SCI_WORDSTARTPOSITION, position, onlyWordCharacters),
        send(SCI_WORDENDPOSITION, position, onlyWordCharacters)
    });
}

// private: coordinate
Scintilla::Position ScintillaWidget::positionFrom(const Utf8Index &index) const {
    const int line = qBound(0, index.line, lineCountGet() - 1);
    const Scintilla::Position lineStart = send(SCI_POSITIONFROMLINE, line);
    const Scintilla::Position lineEnd = send(SCI_GETLINEENDPOSITION, line);
    const Scintilla::Position offset = qBound(Scintilla::Position{}, static_cast<Scintilla::Position>(index.character), lineEnd - lineStart);
    return lineStart + offset;
}

Scintilla::Position ScintillaWidget::positionFrom(const Utf16Index &index) const {
    const int line = qBound(0, index.line, lineCountGet() - 1);
    const Scintilla::Position lineStart = send(SCI_POSITIONFROMLINE, line);
    const Scintilla::Position lineEnd = send(SCI_GETLINEENDPOSITION, line);
    const Scintilla::Position lineLength = send(SCI_COUNTCODEUNITS, lineStart, lineEnd);
    const Scintilla::Position offset = qBound(Scintilla::Position{}, static_cast<Scintilla::Position>(index.character), lineLength);
    return send(SCI_POSITIONRELATIVECODEUNITS, lineStart, offset);
}

Scintilla::Position ScintillaWidget::positionFrom(const Utf32Index &index) const {
    const int line = qBound(0, index.line, lineCountGet() - 1);
    const Scintilla::Position lineStart = send(SCI_POSITIONFROMLINE, line);
    const Scintilla::Position lineEnd = send(SCI_GETLINEENDPOSITION, line);
    const Scintilla::Position lineLength = send(SCI_COUNTCHARACTERS, lineStart, lineEnd);
    const Scintilla::Position offset = qBound(Scintilla::Position{}, static_cast<Scintilla::Position>(index.character), lineLength);
    return send(SCI_POSITIONRELATIVE, lineStart, offset);
}

Scintilla::Position ScintillaWidget::positionFrom(const ViewportPoint &point) const {
    return send(SCI_POSITIONFROMPOINT, point.value.x(), point.value.y());
}

ScintillaWidget::Utf8Index ScintillaWidget::utf8IndexFrom(const Scintilla::Position position) const {
    const Scintilla::Position boundedPosition = qBound(Scintilla::Position{}, position, lengthGet());
    const int line = static_cast<int>(send(SCI_LINEFROMPOSITION, boundedPosition));
    const Scintilla::Position lineStart = send(SCI_POSITIONFROMLINE, line);
    return Utf8Index{line, static_cast<int>(boundedPosition - lineStart)};
}

ScintillaWidget::Utf16Index ScintillaWidget::utf16IndexFrom(const Scintilla::Position position) const {
    const Scintilla::Position boundedPosition = qBound(Scintilla::Position{}, position, lengthGet());
    const int line = static_cast<int>(send(SCI_LINEFROMPOSITION, boundedPosition));
    const Scintilla::Position lineStart = send(SCI_POSITIONFROMLINE, line);
    const int character = static_cast<int>(send(SCI_COUNTCODEUNITS, lineStart, boundedPosition));
    return Utf16Index{line, character};
}

ScintillaWidget::Utf32Index ScintillaWidget::utf32IndexFrom(const Scintilla::Position position) const {
    const Scintilla::Position boundedPosition = qBound(Scintilla::Position{}, position, lengthGet());
    const int line = static_cast<int>(send(SCI_LINEFROMPOSITION, boundedPosition));
    const Scintilla::Position lineStart = send(SCI_POSITIONFROMLINE, line);
    const int character = static_cast<int>(send(SCI_COUNTCHARACTERS, lineStart, boundedPosition));
    return Utf32Index{line, character};
}

ScintillaWidget::ViewportPoint ScintillaWidget::viewportPointFrom(const Scintilla::Position position) const {
    const Scintilla::Position boundedPosition = qBound(Scintilla::Position{}, position, lengthGet());
    const int x = static_cast<int>(send(SCI_POINTXFROMPOSITION, 0, boundedPosition));
    const int y = static_cast<int>(send(SCI_POINTYFROMPOSITION, 0, boundedPosition));
    return ViewportPoint{QPoint{x, y}};
}
