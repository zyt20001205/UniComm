#include "core/shortcutModule.h"

#include <utility>

#include "globals.h"

// public
ShortcutModule::ShortcutModule(QObject *parent)
    : QObject(parent),
      m_config(g_workspaceConfig["shortcutConfig"].toObject()) {}

QJsonObject ShortcutModule::defaultGet() {
    return {
        {"workspace", QJsonObject{
            {"openFile", "Ctrl+P"},
            {"openWorkspace", "Ctrl+O"},
            {"saveWorkspace", "Ctrl+S"},
            {"saveWorkspaceAs", "Ctrl+Shift+S"},
            {"maximize", "F11"},
            {"debug", "Ctrl+Alt+F12"}
        }},
        {"edit", QJsonObject{
            {"duplicate", "Ctrl+D"},
            {"search", "Ctrl+F"},
            {"replace", "Ctrl+R"},
            {"searchWorkspace", "Ctrl+Shift+F"}
        }},
        {"navigate", QJsonObject{
            {"goto", "Ctrl+G"},
            {"prev", "Alt+Left"},
            {"next", "Alt+Right"},
            {"definition", "F12"},
            {"references", "Shift+F12"},
            {"implementation", "Ctrl+F12"},
            {"typeDefinition", "Ctrl+Shift+F12"}
        }},
        {"code", QJsonObject{
            {"completion", "Ctrl+Space"},
            {"reformat", "Ctrl+Alt+L"},
            {"comment", "Ctrl+/"},
            {"rename", "F2"},
            {"expand", "Ctrl+Num++"},
            {"expandRecursively", "Ctrl+Alt+Num++"},
            {"expandAll", "Ctrl+Shift+Num++"},
            {"collapse", "Ctrl+Num+-"},
            {"collapseRecursively", "Ctrl+Alt+Num+-"},
            {"collapseAll", "Ctrl+Shift+Num+-"}
        }}
    };
}

QVariantHash ShortcutModule::conflictGet(const QVariantHash &config) {
    QHash<QString, QVariantList> bindings;
    for (const auto &[group, value]: config.asKeyValueRange()) {
        const auto actions = value.toMap();
        for (const auto &[key, sequence]: actions.asKeyValueRange()) {
            const auto shortcut = sequence.toString();
            if (shortcut.isEmpty()) continue;
            bindings[shortcut].append(QVariantHash{{"group", group}, {"key", key}});
        }
    }

    QHash<QString, QVariantHash> conflicts;
    for (const auto &actions: std::as_const(bindings)) {
        if (actions.size() < 2) continue;
        for (qsizetype i = 0; i < actions.size(); ++i) {
            auto others = actions;
            const auto action = others.takeAt(i).toHash();
            conflicts[action.value("group").toString()].insert(action.value("key").toString(), others);
        }
    }
    return QVariantHash(conflicts.cbegin(), conflicts.cend());
}

void ShortcutModule::shortcutConfigSave() const {
    g_workspaceConfig["shortcutConfig"] = m_config;
}
