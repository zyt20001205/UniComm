// Snippet grammar: https://code.visualstudio.com/docs/editing/userdefinedsnippets#_grammar

#include "document/module/scintilla/scintillaWidget.h"

#include <QMap>

// public: snippet
void ScintillaWidget::snippetInsert(const QString &text) {
    if (readonlyGet()) return;
    snippetCancel();
    Snippet snippet{};
    const auto replacement = snippetParse(text, snippet);
    const Scintilla::Position start = send(SCI_GETSELECTIONSTART);
    textSetSelected(replacement);

    for (auto &stop : snippet.stops) {
        for (auto &range : stop.ranges) {
            range.start += start;
            range.end += start;
        }
    }
    const auto first = snippet.stops.first().ranges.first();
    send(SCI_SETSEL, first.start, first.end); // NOLINT
    if (snippet.stops.size() > 1) m_snippet = std::move(snippet);
}

bool ScintillaWidget::snippetNext() {
    if (m_snippet.stops.isEmpty()) return false;
    ++m_snippet.index;
    const auto range = m_snippet.stops.at(m_snippet.index).ranges.first();
    send(SCI_SETSEL, range.start, range.end); // NOLINT
    if (m_snippet.index == m_snippet.stops.size() - 1) snippetCancel();
    return true;
}

bool ScintillaWidget::snippetPrev() {
    if (m_snippet.stops.isEmpty()) return false;
    if (m_snippet.index > 0) --m_snippet.index;
    const auto range = m_snippet.stops.at(m_snippet.index).ranges.first();
    send(SCI_SETSEL, range.start, range.end); // NOLINT
    return true;
}

void ScintillaWidget::snippetCancel() {
    m_snippet = {};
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
