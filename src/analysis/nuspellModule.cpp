#include "analysis/nuspellModule.h"

#include <QCoreApplication>
#include <QDir>
#include <algorithm>
#include <nuspell/finder.hxx>

// public
NuspellModule::NuspellModule(QObject *parent)
    : QObject(parent) {
    const auto dir = QDir(QCoreApplication::applicationDirPath()).filesystemPath() / "dict";
    std::vector<std::filesystem::path> paths;
    nuspell::search_dirs_for_dicts({dir}, paths);
    m_dicts.reserve(paths.size());
    for (const auto &path : paths) m_dicts.emplace_back().load_aff_dic(path);
}

QList<Utf16IndexRange> NuspellModule::check(const QString &text) const {
    if (m_dicts.empty()) return {};
    QList<Utf16IndexRange> typos{};
    int line = 0;
    qsizetype lineStart = 0;
    qsizetype tokenEnd = 0;
    for (qsizetype i = 0; i < text.size();) {
        const auto start = i++;
        const auto ch = text[start];
        if (ch == '\r' || ch == '\n') {
            if (ch == '\r' && i < text.size() && text[i] == '\n') ++i;
            ++line;
            lineStart = i;
            continue;
        }
        // Skip long encoded data before camelCase splitting.
        if (start >= tokenEnd) {
            tokenEnd = start;
            while (tokenEnd < text.size()) {
                const auto c = text[tokenEnd];
                if (c.unicode() > 0x7f || (!c.isLetterOrNumber() && c != '+' && c != '/')) break;
                ++tokenEnd;
            }
            if (tokenEnd - start >= 64) {
                i = tokenEnd;
                continue;
            }
        }
        if (ch.isUpper()) {
            while (i < text.size() && text[i].isUpper()) {
                // In HTTPServer, the S belongs to Server.
                if (i + 1 < text.size() && text[i + 1].isLower()) break;
                ++i;
            }
            if (i - start >= 2) continue;
        } else if (!ch.isLower()) {
            continue;
        }
        while (i < text.size() && text[i].isLower()) ++i;
        const auto word = QStringView{text}.sliced(start, i - start).toUtf8();
        if (std::ranges::any_of(m_dicts, [&word](const auto &dict) { return dict.spell(word); })) continue;
        typos.append(Utf16IndexRange{
            {line, static_cast<int>(start - lineStart)},
            {line, static_cast<int>(i - lineStart)}
        });
    }
    return typos;
}

QStringList NuspellModule::suggest(const QString &word, const int limit) const {
    if (word.isEmpty() || limit <= 0) return {};
    QStringList suggestions{};
    const auto text = word.toStdString();
    for (const auto &dict : m_dicts) {
        std::vector<std::string> candidates;
        dict.suggest(text, candidates);
        for (const auto &candidate : candidates) {
            suggestions.append(QString::fromStdString(candidate));
            if (suggestions.size() == limit) return suggestions;
        }
    }
    return suggestions;
}
