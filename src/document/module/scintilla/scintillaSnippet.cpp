// Snippet grammar: https://code.visualstudio.com/docs/editing/userdefinedsnippets#_grammar

#include "document/module/scintilla/scintillaWidget.h"

#include <algorithm>
#include <QMap>

// public: snippet
bool ScintillaWidget::snippetActive() const {
    return !m_snippet.stops.isEmpty();
}

void ScintillaWidget::snippetInsert(const Utf16TextEdit &snippetEdit, const QList<Utf16TextEdit> &additionalEdits) {
    if (readonlyGet()) return;
    snippetCancel();
    const auto &[range, text] = snippetEdit;
    auto source = text;
    if (text.contains('\n') || text.contains('\r')) {
        const auto prefix = textGet({{range.start.line, 0}, range.start});
        qsizetype length = 0;
        while (length < prefix.size() && (prefix.at(length) == ' ' || prefix.at(length) == '\t')) ++length;
        const auto indent = prefix.left(length);
        const QString tab = useTabsGet() ? QStringLiteral("\t") : QString(indentWidthGet(), ' ');
        source.clear();
        bool leading = true;
        for (qsizetype i = 0; i < text.size(); ++i) {
            const auto ch = text.at(i);
            if (leading && ch == '\t') {
                source += tab;
                continue;
            }
            source += ch;
            if (ch == '\n' || ch == '\r') {
                if (ch == '\r' && i + 1 < text.size() && text.at(i + 1) == '\n') source += text.at(++i);
                source += indent;
                leading = true;
            } else if (ch != ' ') leading = false;
        }
    }
    Snippet snippet{};
    const auto replacement = snippetParse(source, snippet);
    auto mainRange = editRangeGet(range);
    if (mainRange.start > mainRange.end) std::swap(mainRange.start, mainRange.end);
    auto start = mainRange.start;
    QList<PositionTextEdit> changes;
    changes.reserve(additionalEdits.size() + 1);
    for (const auto &edit: additionalEdits) {
        const auto extra = editRangeGet(edit.range);
        const bool before = extra.end <= mainRange.start;
        const bool after = extra.start >= mainRange.end && extra.start != mainRange.start;
        const auto overlaps = [extra](const PositionTextEdit &other) {
            return extra.start == other.range.start || (extra.start < other.range.end && extra.end > other.range.start);
        };
        if ((!before && !after) || cast<Utf16Index>(extra) != edit.range || std::ranges::any_of(changes, overlaps)) {
            changes.clear();
            start = mainRange.start;
            break;
        }
        if (before) start += edit.text.toUtf8().size() - (extra.end - extra.start);
        changes.append({extra, edit.text});
    }
    // An import at the start of the word must precede the snippet in the final text.
    changes.append({mainRange, replacement});
    textSet(changes);

    for (auto &stop : snippet.stops) {
        for (auto &stopRange : stop.ranges) {
            stopRange.start += start;
            stopRange.end += start;
        }
    }
    selectionSet(snippet.stops.first().ranges);
    if (snippet.stops.size() == 1) return;
    m_snippet = std::move(snippet);
    snippetHighlight();
}

bool ScintillaWidget::snippetNext() {
    if (!snippetActive()) return false;
    m_snippet.index = (m_snippet.index + 1) % m_snippet.stops.size();
    selectionSet(m_snippet.stops.at(m_snippet.index).ranges);
    snippetHighlight();
    return true;
}

bool ScintillaWidget::snippetPrev() {
    if (!snippetActive()) return false;
    const auto count = m_snippet.stops.size();
    m_snippet.index = (m_snippet.index + count - 1) % count;
    selectionSet(m_snippet.stops.at(m_snippet.index).ranges);
    snippetHighlight();
    return true;
}

void ScintillaWidget::snippetCancel() {
    if (!snippetActive()) return;
    m_snippet = {};
    snippetHighlight();
    if (send(SCI_GETSELECTIONS) > 1) send(SCI_SETSELECTION, positionGet(), send(SCI_GETANCHOR)); // NOLINT
}

// private:
// TODO: Review AI-generated code.
QString ScintillaWidget::snippetParse(const QString &text, Snippet &snippet) {
    struct Part {
        int index{-1};
        QByteArray text{};
    };

    const auto source = text.toUtf8();
    qsizetype pos{};
    QMap<int, QList<Part>> defaults{};
    QMap<int, QStringList> choices{};
    const auto peek = [&] { return pos < source.size() ? source.at(pos) : '\0'; };

    // Keep unresolved variables and transforms intact, including nested format expressions.
    const auto skipExpression = [&] {
        int depth = 1;
        while (pos < source.size() && depth) {
            const char ch = source.at(pos++);
            if (ch == '\\' && pos < source.size()) ++pos;
            else if (ch == '{') ++depth;
            else if (ch == '}') --depth;
        }
    };

    const auto parseChoices = [&] {
        QStringList items{};
        QByteArray item{};
        while (pos < source.size()) {
            const char ch = source.at(pos++);
            if (ch == '\\' && (peek() == ',' || peek() == '|' || peek() == '\\')) {
                item += source.at(pos++);
            } else if (ch == ',' || ch == '|') {
                items.append(QString::fromUtf8(item));
                item.clear();
                if (ch == '|') break;
            } else {
                item += ch;
            }
        }
        return items;
    };

    const auto parse = [&](const auto &self, const bool nested) -> QList<Part> {
        QList<Part> parts{};
        QByteArray literal{};
        while (pos < source.size() && !(nested && peek() == '}')) {
            const auto begin = pos;
            const char ch = source.at(pos++);
            if (ch == '\\' && (peek() == '$' || peek() == '}' || peek() == '\\')) {
                literal += source.at(pos++);
                continue;
            }
            if (ch != '$') {
                literal += ch;
                continue;
            }

            const bool braced = peek() == '{';
            if (braced) ++pos;
            const auto number = pos;
            while (peek() >= '0' && peek() <= '9') ++pos;
            if (pos == number || (braced && peek() == '/')) {
                if (braced) skipExpression();
                literal += source.sliced(begin, pos - begin);
                continue;
            }

            const int index = source.sliced(number, pos - number).toInt();
            if (braced) {
                if (peek() == ':') {
                    ++pos;
                    defaults.insert(index, self(self, true));
                } else if (peek() == '|') {
                    ++pos;
                    const auto items = parseChoices();
                    if (peek() == '}' && !items.isEmpty()) {
                        choices.insert(index, items);
                        defaults.insert(index, {Part{.text = items.first().toUtf8()}});
                    }
                }
                if (peek() != '}') {
                    skipExpression();
                    literal += source.sliced(begin, pos - begin);
                    continue;
                }
                ++pos;
            }

            if (!literal.isEmpty()) {
                parts.append(Part{.text = literal});
                literal.clear();
            }
            parts.append(Part{.index = index});
        }
        if (!literal.isEmpty()) parts.append(Part{.text = literal});
        return parts;
    };

    // Resolve defaults after parsing so a mirror may precede its definition.
    QMap<int, Snippet::Stop> stops{};
    QByteArray utf8{};
    QSet<int> expanding{};
    const auto expand = [&](const auto &self, const QList<Part> &parts) -> void {
        for (const auto &part : parts) {
            if (part.index == -1) {
                utf8 += part.text;
                continue;
            }
            if (expanding.contains(part.index)) continue;
            const Scintilla::Position start = utf8.size();
            expanding.insert(part.index);
            self(self, defaults.value(part.index));
            expanding.remove(part.index);
            auto &stop = stops[part.index];
            if (stop.ranges.isEmpty()) stop.choices = choices.take(part.index);
            stop.ranges.append({.start = start, .end = utf8.size()});
        }
    };
    const auto parts = parse(parse, false);
    expand(expand, parts);

    // $0 is always last, implicitly at the end if omitted.
    auto finalStop = stops.take(0);
    if (finalStop.ranges.isEmpty()) finalStop.ranges.append({.start = utf8.size(), .end = utf8.size()});
    snippet.stops = stops.values();
    snippet.stops.append(finalStop);
    return QString::fromUtf8(utf8);
}

void ScintillaWidget::snippetHighlight() const {
    indicatorClear(ScintillaIndicator::Placeholder);
    indicatorClear(ScintillaIndicator::PlaceholderCurrent);
    for (qsizetype i = 0; i < m_snippet.stops.size(); ++i) {
        for (const auto &range : m_snippet.stops.at(i).ranges) {
            indicatorFillRange(ScintillaIndicator::Placeholder, range);
            if (i == m_snippet.index) indicatorFillRange(ScintillaIndicator::PlaceholderCurrent, range);
        }
    }
}

void ScintillaWidget::snippetUpdate(const Scintilla::Update updated) {
    if (!snippetActive() || !Scintilla::FlagSet(updated, Scintilla::Update::Selection)) return;
    const auto &ranges = m_snippet.stops.at(m_snippet.index).ranges;
    if (send(SCI_GETSELECTIONS) != ranges.size()) return snippetCancel();
    for (qsizetype i = 0; i < ranges.size(); ++i) {
        const auto &range = ranges.at(i);
        if (send(SCI_GETSELECTIONNSTART, i) < range.start || send(SCI_GETSELECTIONNEND, i) > range.end) return snippetCancel();
    }
}

// TODO: Review AI-generated code.
void ScintillaWidget::snippetModified(const Scintilla::ModificationFlags type, const Scintilla::Position position, const Scintilla::Position length) {
    if (!snippetActive()) return;
    if (!Scintilla::FlagSet(type, Scintilla::ModificationFlags::InsertText | Scintilla::ModificationFlags::DeleteText)) return;
    if (Scintilla::FlagSet(type, Scintilla::ModificationFlags::Undo | Scintilla::ModificationFlags::Redo)) return snippetCancel();

    // Scintilla reports each mirror edit separately, in document byte positions.
    const bool inserted = Scintilla::FlagSet(type, Scintilla::ModificationFlags::InsertText);
    const auto end = inserted ? position : position + length;
    auto &stops = m_snippet.stops;
    PositionRange *active = nullptr;
    for (auto &range : stops[m_snippet.index].ranges) {
        if (position < range.start || end > range.end) continue;
        if (active) return snippetCancel();
        active = &range;
    }
    if (!active) return snippetCancel();

    const auto delta = inserted ? length : -length;
    for (qsizetype i = 0; i < stops.size(); ++i) {
        for (auto &range : stops[i].ranges) {
            if (&range == active) continue;
            if (range.start < active->end) {
                if (range.end <= active->start) continue;
                return snippetCancel(); // Overlapping placeholders.
            }
            // Coincident empty stops ($1$2$0) follow Tab order.
            if (range.end == active->start && i < m_snippet.index) continue;
            range.start += delta;
            range.end += delta;
        }
    }
    active->end += delta;
    snippetHighlight();
}
