#include "document/module/scintilla/scintillaWidget.h"

#include <algorithm>

// public: line
void ScintillaWidget::lineDuplicate() const {
    send(SCI_LINEDUPLICATE); // NOLINT
}

int ScintillaWidget::lineGet(const Scintilla::Position position) const {
    return static_cast<int>(send(SCI_LINEFROMPOSITION, position));
}

QString ScintillaWidget::linesGet(const int startLine, const int lineCount) const {
    const auto endLine = lineCount == -1 ? lineCountGet() - 1 : startLine + lineCount - 1;
    auto text = textGet({{startLine, 0}, {endLine, -1}});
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

        const auto end = endLine < editorLineCount ? Utf16Index{endLine, 0} : Utf16Index{editorLineCount - 1, -1};
        textSet({{{startLine, 0}, end}, replacement});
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
    send(SCI_SETSCROLLWIDTH, 1); // NOLINT
}

QString ScintillaWidget::textGet(const Utf16IndexRange &range) const {
    const Scintilla::Position documentLength = lengthGet();
    Scintilla::Position start{};
    Scintilla::Position end = documentLength;
    if (range.start.line != -1) {
        const auto lineCount = lineCountGet();
        if (range.start.line < 0 || range.start.line >= lineCount || range.end.line < range.start.line) return {};
        start = positionGet(range.start);
        end = positionGet({qMin(range.end.line, lineCount - 1), range.end.character});
    }
    if (start < 0 || end > documentLength || end < start) return {};
    const Scintilla::Position length = end - start;
    QByteArray buffer(length + 1, Qt::Uninitialized);
    Sci_TextRangeFull textRange{.chrg = {.cpMin = start, .cpMax = end}, .lpstrText = buffer.data()};
    send(SCI_GETTEXTRANGEFULL, 0, reinterpret_cast<sptr_t>(&textRange));
    return QString::fromUtf8(buffer.constData(), length);
}

void ScintillaWidget::textSet(const Utf16TextEdit &edit) const {
    auto range = editRangeGet(edit.range);
    if (range.start > range.end) std::swap(range.start, range.end);
    targetSet(range);
    targetReplace(edit.text);
}

void ScintillaWidget::textSet(const QList<Utf16TextEdit> &edits) const {
    if (edits.isEmpty()) return;
    QList<PositionTextEdit> changes;
    changes.reserve(edits.size());
    for (const auto &edit: edits) changes.append({editRangeGet(edit.range), edit.text});
    textSet(changes);
}

// private: text
PositionRange ScintillaWidget::editRangeGet(const Utf16IndexRange &range) const {
    if (range.start.line == -1) return {0, lengthGet()};
    return {
        positionGet(range.start),
        positionGet(range.end)
    };
}

void ScintillaWidget::textSet(QList<PositionTextEdit> &changes) const {
    // Applying the stable order backwards preserves the order of inserts at the same position.
    std::ranges::stable_sort(changes, {}, [](const PositionTextEdit &edit) { return edit.range.start; });
    undoBegin();
    for (auto it = changes.crbegin(); it != changes.crend(); ++it) {
        targetSet(it->range);
        targetReplace(it->text);
    }
    undoEnd();
}
