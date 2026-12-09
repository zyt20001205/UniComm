#include "document/module/scintilla/scintillaWidget.h"

// public
ScintillaWidget::ScintillaWidget(QWidget *parent)
    : ScintillaEdit(parent) {
    setContextMenuPolicy(Qt::NoContextMenu);
    setFrameStyle(NoFrame);
}

// public: line
void ScintillaWidget::lineDuplicate() const {
    send(SCI_LINEDUPLICATE); // NOLINT
}

int ScintillaWidget::lineGet(const Scintilla::Position position) const {
    return static_cast<int>(send(SCI_LINEFROMPOSITION, position));
}

QString ScintillaWidget::linesGet(const int startLine, const int lineCount) const {
    const auto endLine = lineCount == -1 ? lineCountGet() - 1 : startLine + lineCount - 1;
    auto text = textGet(startLine, 0, endLine, -1);
    text.replace("\r\n", "\n");
    text.replace('\r', '\n');
    return text;
}

void ScintillaWidget::linesSet(const QStringList &texts, const QList<int> &startLines, const QList<int> &lineCounts) const {
    const auto eolMode = eolModeGet();
    undoBegin();
    for (qsizetype index = 0; index < texts.size(); ++index) {
        const auto startLine = startLines.at(index);
        const auto lineCount = lineCounts.at(index);
        const auto editorLineCount = lineCountGet();
        if (startLine >= editorLineCount) continue;

        const auto endLine = lineCount == -1 ? editorLineCount : qMin(startLine + lineCount, editorLineCount);
        auto replacement = texts.at(index);
        if (!replacement.isEmpty() && endLine < editorLineCount && !replacement.endsWith('\n') && !replacement.endsWith('\r')) replacement.append('\n');

        if (endLine < editorLineCount) textSet(replacement, startLine, 0, endLine, 0);
        else textSet(replacement, startLine, 0, editorLineCount - 1, -1);
    }
    eolModeSet(eolMode);
    undoEnd();
}

// public: selection
QHash<QString, int> ScintillaWidget::selectionGet() const {
    const auto index = indexGet();
    const Scintilla::Position startPosition{send(SCI_GETSELECTIONSTART)};
    const Scintilla::Position endPosition{send(SCI_GETSELECTIONEND)};
    const int characters = static_cast<int>(send(SCI_COUNTCHARACTERS, startPosition, endPosition));
    const auto startIndex = cast<Utf16Index>(startPosition);
    const auto endIndex = cast<Utf16Index>(endPosition);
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

// public: text
void ScintillaWidget::textAppend(const QString &text) const {
    const auto ba = text.toUtf8();
    send(SCI_APPENDTEXT, ba.size(), reinterpret_cast<sptr_t>(ba.constData()));
}

void ScintillaWidget::textClear() const {
    send(SCI_CLEARALL); // NOLINT
}

QString ScintillaWidget::textGet(const int startLine, const int startCharacter, const int endLine, const int endCharacter) const {
    Scintilla::Position startPosition{};
    Scintilla::Position endPosition{};
    Scintilla::Position length{};
    if (startLine == -1) {
        endPosition = lengthGet();
        length = lengthGet();
    } else {
        const auto lineCount = lineCountGet();
        if (startLine < 0 || startLine >= lineCount || endLine < startLine) return {};
        startPosition = positionGet(startLine, startCharacter);
        endPosition = positionGet(qMin(endLine, lineCount - 1), endCharacter);
        length = endPosition - startPosition;
    }
    if (length < 0 || length > static_cast<int>(lengthGet())) return {};
    QByteArray buffer(static_cast<int>(length + 1), '\0');
    Sci_TextRange tr = {{static_cast<int>(startPosition), static_cast<int>(endPosition)}, buffer.data()};
    send(SCI_GETTEXTRANGE, 0, reinterpret_cast<sptr_t>(&tr));
    buffer.chop(1); // Remove extra NUL
    return QString::fromUtf8(buffer.constData(), static_cast<int>(length));
}

QString ScintillaWidget::textGetSelected() const {
    const int length = static_cast<int>(send(SCI_GETSELTEXT, 0, NULL));
    QByteArray buffer(length + 1, '\0');
    send(SCI_GETSELTEXT, 0, reinterpret_cast<sptr_t>(buffer.data()));
    buffer.chop(1); // Remove extra NUL
    return QString::fromUtf8(buffer.constData(), length);
}

void ScintillaWidget::textSet(const QString &text, const int startLine, const int startCharacter, const int endLine, const int endCharacter) const {
    if (startLine == -1) {
        send(SCI_SETTEXT, 0, reinterpret_cast<sptr_t>(text.toUtf8().constData())); // NOLINT
    } else {
        selectionSet(startLine, startCharacter, endLine, endCharacter);
        textSetSelected(text);
    }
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
