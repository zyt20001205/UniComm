#ifndef UNICOMM_GITMODULE_H
#define UNICOMM_GITMODULE_H

#include <kddockwidgets/qtwidgets/views/DockWidget.h>
#include <QFuture>
#include <QJsonObject>
#include <QStandardItemModel>
#include <QtQmlIntegration/qqmlintegration.h>
#include <memory>

#include "types/gitTypes.h"

class QQuickWidget;

class GitFileModel;
Q_MOC_INCLUDE("service/git/gitFileModel.h")
class GitPushWindow;
class GitService;

class GitModule : public KDDockWidgets::QtWidgets::DockWidget {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("GitModule is created by C++.")
    Q_PROPERTY(GitOperationState::Value gitStatus READ gitStatusGet NOTIFY gitStatusChanged)
    Q_PROPERTY(QStandardItemModel* refs MEMBER m_refs CONSTANT)
    Q_PROPERTY(QString current READ currentGet NOTIFY refsChanged)
    Q_PROPERTY(QString upstream READ upstreamGet NOTIFY refsChanged)
    Q_PROPERTY(int behind READ behindGet NOTIFY refsChanged)
    Q_PROPERTY(QString target READ targetGet NOTIFY refsChanged)
    Q_PROPERTY(int ahead READ aheadGet NOTIFY refsChanged)
    Q_PROPERTY(QStandardItemModel* log MEMBER m_log CONSTANT)
    Q_PROPERTY(GitFileModel* show MEMBER m_show CONSTANT)
    Q_PROPERTY(int laneCount READ laneCountGet NOTIFY logChanged)

public:
    enum RefsRole { RefRole = Qt::UserRole + 1, TypeRole };

    Q_ENUM(RefsRole)

    enum LogRole { HashRole = Qt::UserRole + 1, PositionRole, ParentsRole, HeadRole };

    Q_ENUM(LogRole)

    explicit GitModule();

    ~GitModule() override;

    [[nodiscard]] GitOperationState::Value gitStatusGet() const {
        return m_gitStatus;
    }

    void gitStatusSet(const GitOperationState::Value state) {
        m_gitStatus = state;
        emit gitStatusChanged();
    }

    void propertySet();

    void saveState() const;

    void restoreState() const;

    // public: operation
    Q_INVOKABLE void operationContinue(const QString &message);

    void operationAbort();

    // public: repo
    Q_INVOKABLE void _init();

    void gitRepo();

    // public: remote
    Q_INVOKABLE void fetch();

    Q_INVOKABLE void pushShow();

    Q_INVOKABLE void push();

    // public: branch
    [[nodiscard]] const QString &currentGet() const { return m_current; }

    [[nodiscard]] const QString &upstreamGet() const { return m_upstream; }

    [[nodiscard]] int behindGet() const { return m_behind; }

    [[nodiscard]] const QString &targetGet() const { return m_target; }

    [[nodiscard]] int aheadGet() const { return m_ahead; }

    Q_INVOKABLE void upstreamSet(const QString &upstream);

    Q_INVOKABLE void upstreamUnset();

    Q_INVOKABLE void refsGet();

    Q_INVOKABLE void branchCreate(const QString &startPoint, const QString &name, bool checkout);

    Q_INVOKABLE void branchSwitch(const QString &name);

    Q_INVOKABLE void branchRename(const QString &oldName, const QString &newName);

    Q_INVOKABLE void branchDelete(const QString &name);

    Q_INVOKABLE void merge(const QString &ref);

    Q_INVOKABLE void rebase(const QString &ref);

    // public: history
    [[nodiscard]] int laneCountGet() const { return m_laneCount; }

    Q_INVOKABLE void logGet(const QString &ref);

    Q_INVOKABLE void showGet(const QString &hash);

    Q_INVOKABLE void diffShow(GitFileStatus::Value fileStatus, const QUrl &documentUrl, const QUrl &originalUrl, const QString &revision, const QString &base = {});

    Q_INVOKABLE void cherryPick(const QString &hash);

    Q_INVOKABLE void revert(const QString &hash);

    Q_INVOKABLE void reset(const QString &hash, GitResetMode::Value mode);

    // public: working tree
    Q_INVOKABLE QFuture<bool> add(const QUrl &url = QUrl());

    Q_INVOKABLE void untrack(const QUrl &url);

    Q_INVOKABLE void restore(const QUrl &url, GitRestoreMode::Value mode);

    Q_INVOKABLE void ignore(const QUrl &url);

    Q_INVOKABLE void unignore(const QUrl &url);

signals:
    void gitStatusChanged();

    void showContinueDialog();

    void showErrorDialog(const QString &title, const QString &text);

    void refsChanged();

    void logChanged();

    void setCommitDetails(const QString &subject, const QString &date, const QString &author);

    void openDocument(const QUrl &documentUrl);

    int appendBackground(const std::function<void()> &abort, const std::function<void()> &info);

    void removeBackground(int taskId);

    void refreshBackground(int taskId, const QString &message);

private:
    void operationRefresh();

    GitService *const m_gitService;
    GitOperationState::Value m_gitStatus{};
    QJsonObject m_config{};
    QQuickWidget *m_widget{};
    std::unique_ptr<GitPushWindow> m_pushWindow{};
    int m_taskId{-1};

    QString m_current{};
    QString m_upstream{};
    int m_behind{};
    QString m_target{};
    int m_ahead{};

    QStandardItemModel *m_refs{};
    QStandardItemModel *m_log{};
    int m_laneCount{};
    GitFileModel *m_show{};
};

#endif //UNICOMM_GITMODULE_H
