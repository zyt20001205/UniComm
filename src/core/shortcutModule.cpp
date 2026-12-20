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
        {"edit", QJsonObject{
            {"duplicate", "Ctrl+D"},
            {"search", "Ctrl+F"},
            {"replace", "Ctrl+R"},
            {"searchWorkspace", "Ctrl+Shift+F"}
        }},
        {"navigate", QJsonObject{
            {"goto", "Ctrl+G"},
            {"prev", "Ctrl+Alt+Left"},
            {"next", "Ctrl+Alt+Right"},
            {"definition", "Ctrl+B"},
            {"references", "Alt+F7"},
            {"implementation", "Ctrl+Alt+B"},
            {"typeDefinition", "Ctrl+Shift+B"}
        }},
        {"code", QJsonObject{
            {"completion", "Ctrl+Space"},
            {"reformat", "Ctrl+Alt+L"},
            {"comment", "Ctrl+/"},
            {"rename", "Shift+F6"},
            {"expand", "Ctrl+Num++"},
            {"expandRecursively", "Ctrl+Alt+Num++"},
            {"expandAll", "Ctrl+Shift+Num++"},
            {"collapse", "Ctrl+Num+-"},
            {"collapseRecursively", "Ctrl+Alt+Num+-"},
            {"collapseAll", "Ctrl+Shift+Num+-"}
        }},
        {"exec", QJsonObject{
            {"run", "Shift+F10"},
            {"debug", "Shift+F9"},
            {"terminate", "Ctrl+F2"},
            {"resume", "F9"},
            {"pause", "F6"},
            {"stepOver", "F8"},
            {"stepInto", "F7"},
            {"stepOut", "Shift+F8"},
            {"runToCursor", "Alt+F9"},
            {"toggleBreakpoint", "Ctrl+F8"}
        }}
    };
}

QVariantHash ShortcutModule::conflictGet(const QVariantHash &config) {
    QHash<QString, QVariantList> bindings;
    const auto addReserved = [&bindings](const QString &key, const QKeySequence::StandardKey action) {
        const auto sequences = QKeySequence::keyBindings(action);
        for (const auto &sequence: sequences) {
            bindings[sequence.toString(QKeySequence::PortableText)].append(QVariantHash{{"group", "reserved"}, {"key", key}});
        }
    };
    addReserved("undo", QKeySequence::Undo);
    addReserved("redo", QKeySequence::Redo);
    addReserved("cut", QKeySequence::Cut);
    addReserved("copy", QKeySequence::Copy);
    addReserved("paste", QKeySequence::Paste);
    addReserved("selectAll", QKeySequence::SelectAll);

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
            const auto group = action.value("group").toString();
            if (group == "reserved") continue;
            conflicts[group].insert(action.value("key").toString(), others);
        }
    }
    return QVariantHash(conflicts.cbegin(), conflicts.cend());
}

void ShortcutModule::shortcutConfigSave() const {
    g_workspaceConfig["shortcutConfig"] = m_config;
}
