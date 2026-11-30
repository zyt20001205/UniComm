#include "agent/module/hookModule.h"

#include <QFileInfo>
#include <QJsonArray>

#include "globals.h"
#include "core/globalManager.h"
#include "mainWindow/toastModule.h"
#include "runtime/threadpoolModule.h"
#include "util/uniCast.h"

// public
HookModule::HookModule(const QJsonArray &config, QObject *parent)
    : QObject(parent),
      m_config(config) {
}

QVariantList HookModule::hooksGet() const {
    const QStringList names{
        tr("Turn started"),
        tr("Permission requested"),
        tr("User input requested"),
        tr("Turn finished")
    };
    const QStringList descriptions{
        tr("Run scripts after an agent turn starts."),
        tr("Run scripts when an agent requests permission."),
        tr("Run scripts when an agent asks the user for input."),
        tr("Run scripts after an agent turn finishes.")
    };
    QVariantList hooks;
    for (int event = 0; event < names.size(); ++event) {
        hooks.append(QVariantHash{
            {"name", names.at(event)},
            {"description", descriptions.at(event)},
            {"enabled", m_config.at(event).toObject().value("enabled").toBool()},
            {"scripts", scriptsGet(event)}
        });
    }
    return hooks;
}

const QJsonArray &HookModule::configGet() const {
    return m_config;
}

void HookModule::hookEnabledSet(const int event, const bool enabled) {
    auto hook = m_config[event].toObject();
    hook["enabled"] = enabled;
    m_config[event] = hook;
    emit hooksChanged();
}

void HookModule::hookScriptInsert(const int event, const QUrl &documentUrl) {
    auto hook = m_config[event].toObject();
    auto scripts = hook["scripts"].toArray();
    if (scripts.contains(documentUrl.toString())) return;
    scripts.append(documentUrl.toString());
    hook["enabled"] = true;
    hook["scripts"] = scripts;
    m_config[event] = hook;
    emit hooksChanged();
}

void HookModule::hookScriptRemove(const int event, const QUrl &documentUrl) {
    auto hook = m_config[event].toObject();
    auto scripts = hook["scripts"].toArray();
    for (qsizetype index = 0; index < scripts.size(); ++index) {
        if (scripts.at(index).toString() != documentUrl.toString()) continue;
        scripts.removeAt(index);
        break;
    }
    hook["scripts"] = scripts;
    m_config[event] = hook;
    emit hooksChanged();
}

void HookModule::hookRun(const int event) const {
    const auto hook = m_config[event].toObject();
    if (!hook["enabled"].toBool()) return;
    for (const auto &value: hook["scripts"].toArray()) {
        const QUrl documentUrl(value.toString());
        if (!QFileInfo(documentUrl.toLocalFile()).isFile()) {
            g_globalManager->toastModuleGet()->show(ToastLevel::Warning, tr("Hook"), tr("Hook script does not exist: %1").arg(documentUrl.toLocalFile()));
            continue;
        }
        g_globalManager->threadpoolModuleGet()->threadStart(documentUrl, RunMode::Run);
    }
}

// private
QVariantList HookModule::scriptsGet(const int event) const {
    QVariantList scripts{};
    for (const auto &value: m_config[event].toObject()["scripts"].toArray()) {
        const QUrl documentUrl(value.toString());
        scripts.append(QVariantMap{
            {"documentUrl", documentUrl},
            {"fileName", documentUrl.fileName()},
            {"decoration", uni_cast<QFileIcon>(documentUrl).value}
        });
    }
    return scripts;
}
