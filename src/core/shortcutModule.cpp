#include "core/shortcutModule.h"

#include "globals.h"

// public
ShortcutModule::ShortcutModule(QObject *parent)
    : QObject(parent),
      m_workspace(g_workspaceConfig["shortcutConfig"].toObject()["workspace"].toObject()) {}

void ShortcutModule::shortcutConfigSave() const {
    auto config = g_workspaceConfig["shortcutConfig"].toObject();
    config["workspace"] = m_workspace;
    g_workspaceConfig["shortcutConfig"] = config;
}
