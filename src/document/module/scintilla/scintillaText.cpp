#include "document/module/scintilla/scintillaWidget.h"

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

// public: text
void ScintillaWidget::textAppend(const QString &text) const {
    const auto utf8 = text.toUtf8();
    send(SCI_APPENDTEXT, utf8.size(), reinterpret_cast<sptr_t>(utf8.constData()));
}

void ScintillaWidget::textClear() const {
    send(SCI_CLEARALL); // NOLINT
}

QString ScintillaWidget::textGet(const int startLine, const int startCharacter, const int endLine, const int endCharacter) const {
    const Scintilla::Position documentLength = lengthGet();
    Scintilla::Position start{};
    Scintilla::Position end = documentLength;
    if (startLine != -1) {
        const auto lineCount = lineCountGet();
        if (startLine < 0 || startLine >= lineCount || endLine < startLine) return {};
        start = positionGet(startLine, startCharacter);
        end = positionGet(qMin(endLine, lineCount - 1), endCharacter);
    }
    if (start < 0 || end > documentLength || end < start) return {};
    const Scintilla::Position length = end - start;
    QByteArray buffer(length + 1, Qt::Uninitialized);
    Sci_TextRangeFull range{.chrg = {.cpMin = start, .cpMax = end}, .lpstrText = buffer.data()};
    send(SCI_GETTEXTRANGEFULL, 0, reinterpret_cast<sptr_t>(&range));
    return QString::fromUtf8(buffer.constData(), length);
}

void ScintillaWidget::textSet(const QString &text, const int startLine, const int startCharacter, const int endLine, const int endCharacter) const {
    if (startLine == -1) {
        targetSet({.start = 0, .end = lengthGet()});
    } else {
        const auto start = positionGet(startLine, startCharacter);
        const auto end = positionGet(endLine, endCharacter);
        targetSet({.start = qMin(start, end), .end = qMax(start, end)});
    }
    targetReplace(text);
}
