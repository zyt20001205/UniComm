#include "mainWindow/statusModule.h"

#include <QDir>
#include <utility>

#include "globals.h"
#include "core/globalManager.h"

// public
StatusModule::StatusModule(QWidget *parent)
    : QQuickWidget(g_globalManager->engineGet(), parent) {
}

StatusModule::~StatusModule() {
    const auto timestamp = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    qDebug() << QString("[%1] Status module destructed").arg(timestamp);
}

void StatusModule::frontendInit() {
    setInitialProperties({{"statusModule", QVariant::fromValue(this)}, {"workspaceName", g_workspaceUrl.fileName()}});
    setResizeMode(SizeRootObjectToView);
    setSource(QUrl("qrc:/qml/mainWindow/statusModule.qml"));
}

QVariantList StatusModule::tasksGet() const {
    QVariantList tasks{};
    tasks.reserve(m_tasks.size());
    for (const auto &task: m_tasks) {
        tasks.append(QVariantHash{
            {"taskId", task.taskId},
            {"message", task.message},
            {"percentage", task.percentage},
            {"abortable", static_cast<bool>(task.abort)},
            {"triggerable", static_cast<bool>(task.trigger)}
        });
    }
    return tasks;
}

QStringList StatusModule::documentPathGet(const QUrl &documentUrl) const {
    if (!documentUrl.isLocalFile()) return {};
    return QDir(g_workspaceUrl.toLocalFile()).relativeFilePath(documentUrl.toLocalFile()).split('/');
}

int StatusModule::backgroundAppend(BackgroundTask task) {
    const int taskId = m_taskId++;
    task.taskId = taskId;
    m_tasks.append(std::move(task));
    emit tasksChanged();
    return taskId;
}

void StatusModule::backgroundRemove(const int taskId) {
    const auto index = taskIndexGet(taskId);
    if (index < 0) return;
    m_tasks.removeAt(index);
    emit tasksChanged();
}

void StatusModule::backgroundRefresh(const int taskId, const QString &message, const int percentage) {
    const auto index = taskIndexGet(taskId);
    if (index < 0) return;
    auto &task = m_tasks[index];
    if (task.message == message && task.percentage == percentage) return;
    task.message = message;
    task.percentage = percentage;
    emit tasksChanged();
}

void StatusModule::backgroundAbort(const int taskId) const {
    const auto index = taskIndexGet(taskId);
    if (index < 0) return;
    const auto callback = m_tasks.at(index).abort;
    if (callback) callback();
}

void StatusModule::backgroundTrigger(const int taskId) const {
    const auto index = taskIndexGet(taskId);
    if (index < 0) return;
    const auto callback = m_tasks.at(index).trigger;
    if (callback) callback();
}

// private
qsizetype StatusModule::taskIndexGet(const int taskId) const {
    for (qsizetype i = 0; i < m_tasks.size(); ++i)
        if (m_tasks.at(i).taskId == taskId) return i;
    return -1;
}
