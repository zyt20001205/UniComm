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
            {"debug", "F12"}
        }},
        {"navigation", QJsonObject{
            {"prev", "Alt+Left"},
            {"next", "Alt+Right"}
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
