#ifndef UNICOMM_AGENTMODULE_H
#define UNICOMM_AGENTMODULE_H

#include <kddockwidgets/qtwidgets/views/DockWidget.h>
#include <QHash>
#include <QVariantList>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

#include "agent/runtime/runtimeModule.h"

Q_MOC_INCLUDE("agent/module/evalModule.h")

class QQuickView;
class QQuickWidget;

class ContextModule;
class EvalModule;
class EvalModel;
class HookModule;
class McpModule;
class ProviderModule;
class SqlModule;
class ToolsModule;

namespace Conversation {
    class Model;
}

class AgentModule : public KDDockWidgets::QtWidgets::DockWidget {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("AgentModule is created by C++.")
    Q_PROPERTY(AgentState::Value state READ stateGet NOTIFY changeState)
    Q_PROPERTY(int goalState READ goalStateGet NOTIFY changeGoal)
    Q_PROPERTY(EvalModel* eval READ evalGet CONSTANT)
    Q_PROPERTY(QVariantList hooks READ hooksGet NOTIFY hooksChanged)
    Q_PROPERTY(QVariantList servers READ serversGet NOTIFY serversChanged)
    Q_PROPERTY(QVariantList providers READ providersGet NOTIFY providersChanged)
    Q_PROPERTY(QVariantList conversations READ conversationsGet NOTIFY conversationsChanged)
    Q_PROPERTY(QString conversationId READ conversationIdGet NOTIFY conversationChanged)
    Q_PROPERTY(int strategy MEMBER m_strategy WRITE strategySet NOTIFY conversationChanged)
    Q_PROPERTY(AgentMode::Value mode MEMBER m_mode WRITE modeSet NOTIFY conversationChanged)
    Q_PROPERTY(QString modelName READ modelNameGet NOTIFY modelChanged)
    Q_PROPERTY(qint64 contextWindow READ contextWindowGet NOTIFY modelChanged)

public:
    struct AgentStrategy {
        enum {
            Solo,
            Team
        };
    };

    struct GoalState {
        enum {
            Idle,
            Running,
            Paused
        };
    };

    explicit AgentModule();

    ~AgentModule() override;

    void frontendInit();

    [[nodiscard]] EvalModel *evalGet() const;

    [[nodiscard]] QVariantList hooksGet() const;

    [[nodiscard]] QVariantList serversGet() const;

    [[nodiscard]] QVariantList providersGet() const;

    [[nodiscard]] const QVariantList &conversationsGet() const { return m_conversations; }

    [[nodiscard]] const QString &conversationIdGet() const { return m_conversationId; }

    [[nodiscard]] QString modelNameGet() const { return m_modelName; }

    [[nodiscard]] qint64 contextWindowGet() const { return m_contextWindow; }

    void agentConfigSave();

    Q_INVOKABLE void agentManage() const;

    Q_INVOKABLE void evalOpen() const;

    [[nodiscard]] RuntimeServices runtimeServicesGet() const;

    [[nodiscard]] AgentState::Value stateGet() const;

    [[nodiscard]] int goalStateGet() const;

    Q_INVOKABLE [[nodiscard]] qint64 goalRemainingGet() const;

    [[nodiscard]] QString undoGroupIdGet() const;

    Q_INVOKABLE void apikeySet(const QString &provider, const QString &apikey) const;

    Q_INVOKABLE void providerInsert(const QString &id, const QJsonObject &config);

    Q_INVOKABLE void providerEdit(const QString &id, const QJsonObject &config);

    Q_INVOKABLE void providerModelsGet(const QString &id) const;

    Q_INVOKABLE void providerRemove(const QString &id);

    Q_INVOKABLE [[nodiscard]] bool providerExists(const QString &id) const;

    Q_INVOKABLE void primaryModelSet(const QString &provider, const QString &model);

    Q_INVOKABLE void subagentModelSet(const QString &provider, const QString &model);

    Q_INVOKABLE void visionModelSet(const QString &provider, const QString &model);

    Q_INVOKABLE QString mcpInsert(const QUrl &url);

    Q_INVOKABLE void mcpRemove(const QUrl &url);

    Q_INVOKABLE void mcpEnabledSet(const QUrl &url, bool enabled);

    Q_INVOKABLE void hookEnabledSet(int event, bool enabled);

    Q_INVOKABLE void hookScriptInsert(int event, const QUrl &documentUrl);

    Q_INVOKABLE void hookScriptRemove(int event, const QUrl &documentUrl);

    Q_INVOKABLE [[nodiscard]] int compactThresholdGet() const;

    Q_INVOKABLE void compactThresholdSet(int threshold);

    Q_INVOKABLE [[nodiscard]] int toolFailureLimitGet() const;

    Q_INVOKABLE void toolFailureLimitSet(int limit);

    Q_INVOKABLE [[nodiscard]] int toolPlanIntervalGet() const;

    Q_INVOKABLE void toolPlanIntervalSet(int interval);

    Q_INVOKABLE [[nodiscard]] int toolCallLimitGet() const;

    Q_INVOKABLE void toolCallLimitSet(int limit);

    Q_INVOKABLE void conversationsRefresh();

    Q_INVOKABLE void conversationGet(const QString &id);

    Q_INVOKABLE void conversationInsert();

    Q_INVOKABLE void conversationRename(const QString &title);

    Q_INVOKABLE void conversationDelete();

    Q_INVOKABLE void attachmentAdd(const QUrl &documentUrl);

    Q_INVOKABLE void attachmentRemove(const QUrl &documentUrl);

    void strategySet(int strategy);

    void modeSet(AgentMode::Value mode);

    Q_INVOKABLE void conversationModelSet(const QString &provider, const QString &model);

    Q_INVOKABLE void conversationRollback();

    Q_INVOKABLE void changeRevert() const;

    Q_INVOKABLE void abort();

    Q_INVOKABLE void goalStart(const QString &prompt, int hours, int minutes);

    Q_INVOKABLE void goalPause();

    Q_INVOKABLE void goalResume();

    Q_INVOKABLE void goalStop();

    Q_INVOKABLE void pre(const QString &text);

    Q_INVOKABLE void steer(const QString &text) const;

    Q_INVOKABLE void compact() const;

    Q_INVOKABLE void permission(const QString &runtimeId, bool status) const;

    Q_INVOKABLE void userInput(const QString &runtimeId, const QString &answer) const;

    void permissionRequest(const QString &runtimeId, const QString &message) const;

    void userInputRequest(const QString &runtimeId, const QVariantMap &request) const;

    void planUpdate(const QString &runtimeId, const QJsonObject &plan) const;

    void changeUpdate(const QString &undoGroupId) const;

    void diffUpdate(const QString &undoGroupId, const QVariantMap &fileDiffs, int additions, int deletions);

    [[nodiscard]] RuntimeModule *subagentDispatch(const QString &role, const QString &prompt, const QList<QUrl> &attachments = {});

signals:
    void hooksChanged();

    void serversChanged();

    void providersChanged();

    void conversationsChanged();

    void conversationChanged();

    void modelChanged();

    void setInputText(const QString &text) const;

    void changeState();

    void changeGoal();

private:
    struct Goal {
        QString conversationId{};
        QString prompt{};
        qint64 remaining{};
        qint64 startedAt{};
        int state{GoalState::Idle};
    };

    void primaryRuntimeConnect(RuntimeModule *runtime);

    void goalContinue();

    void modelUpdate(const QString &provider, const QString &model);

    void turnCreate(const QString &turnId, qint64 startedAt) const;

    void turnFinish(const QString &turnId, qint64 finishedAt) const;

    QJsonObject m_config{};
    QQuickWidget *m_widget{};
    QQuickView *m_evalWindow{};
    QQuickView *m_manageWindow{};
    QObject *m_root{};

    QString m_conversationId{};
    QVariantList m_conversations;
    int m_strategy{AgentStrategy::Solo};
    AgentMode::Value m_mode{AgentMode::Chat};
    QString m_modelName;
    qint64 m_contextWindow{};
    ContextModule *m_contextModule{};
    McpModule *m_mcpModule{};
    ProviderModule *m_providerModule{};
    SqlModule *m_sqlModule{};
    EvalModule *m_evalModule{};
    HookModule *m_hookModule{};
    ToolsModule *m_toolsModule{};
    Conversation::Model *m_conversationModel{};
    QString m_general{};
    QString m_primary{};
    QString m_supervisor{};
    QList<QUrl> m_attachments{};
    QString m_undoGroupId{};
    QVariantMap m_fileDiffs{};
    int m_additions{};
    int m_deletions{};
    QHash<QString, RuntimeModule *> m_runtimes{};
    Goal m_goal{};
};

#endif //UNICOMM_AGENTMODULE_H
