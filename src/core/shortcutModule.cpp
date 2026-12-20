#include "core/shortcutModule.h"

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
            {"saveWorkspaceAs", "Ctrl+Shift+S"}
        }}
    };
}

void ShortcutModule::shortcutConfigSave() const {
    g_workspaceConfig["shortcutConfig"] = m_config;
}
