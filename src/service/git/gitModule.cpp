#include "service/git/gitModule.h"

#include <kddockwidgets/core/DockWidget.h>
#include <QDir>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickWidget>

#include "core/globalManager.h"
#include "document/documentModule.h"
#include "mainWindow/statusModule.h"
#include "mainWindow/toastModule.h"
#include "service/git/gitFileModel.h"
#include "service/git/gitLogModel.h"
#include "service/git/gitPushWindow.h"
#include "service/git/gitService.h"
#include "service/serviceModule.h"

// public
GitModule::GitModule()
    : DockWidget("Git"),
      m_gitService(g_globalManager->serviceModuleGet()->gitServiceGet()),
      m_gitStatus(GitOperationState::Idle),
      m_config(g_workspaceConfig["gitConfig"].toObject()),
      m_widget(new QQuickWidget(g_globalManager->engineGet(), nullptr)),
      m_pushWindow(std::make_unique<GitPushWindow>()),
      m_refs(new QStandardItemModel(this)),
      m_log(new GitLogModel(this)),
      m_show(new GitFileModel(this)) {
    setWidget(m_widget);
    m_widget->installEventFilter(this);

    m_refs->setItemRoleNames({{Qt::DisplayRole, "display"}, {RefRole, "ref"}, {TypeRole, "type"}});
    m_refs->setColumnCount(1);
}

GitModule::~GitModule() {
    const auto timestamp = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    qDebug() << QString("[%1] %2 module destructed").arg(timestamp, uniqueName());
}

void GitModule::frontendInit() {
    m_widget->setInitialProperties({{"gitModule", QVariant::fromValue(this)}});
    m_widget->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_widget->setSource(QUrl("qrc:/qml/service/git/gitModule.qml"));
    if (auto *root = m_widget->rootObject()) m_splitView = qmlContext(root)->objectForName("splitView");

    m_pushWindow->frontendInit();

    connect(m_gitService, &GitService::gitDirChanged, this, &GitModule::gitRepo);
    connect(m_gitService, &GitService::refsChanged, this, &GitModule::refsGet);
    if (m_gitService->hasRepoGet()) {
        gitRepo();
        refsGet();
    }
}

void GitModule::layoutSave() const {
    QVariant state{};
    if (!QMetaObject::invokeMethod(m_splitView, "saveState", qReturnArg(state))) return;
    auto data = dockWidget()->userData();
    data.insert("splitView", QString::fromLatin1(state.toByteArray().toBase64()));
    dockWidget()->setUserData(data);
}

void GitModule::layoutRestore() const {
    const auto encoded = dockWidget()->userData().value("splitView").toString();
    if (!encoded.isEmpty())
        QMetaObject::invokeMethod(m_splitView, "restoreState", Q_ARG(QVariant, QByteArray::fromBase64(encoded.toLatin1())));
}

// public: operation
void GitModule::operationContinue(const QString &message) {
    m_gitService->operationContinue(m_gitStatus, message).then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Continue Failed"), result.text());
    });
}

void GitModule::operationAbort() {
    m_gitService->operationAbort(m_gitStatus).then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Abort Failed"), result.text());
    });
}

// public: repo
void GitModule::_init() {
    m_gitService->init().then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Git command failed"), result.text());
    });
}

void GitModule::gitRepo() {
    const auto &repo = m_gitService->repoGet();
    if (m_gitStatus == GitOperationState::Transfer) return;
    const QDir gitDir(repo.gitDirPath);
    auto state = GitOperationState::Idle;
    if (gitDir.exists("REBASE_HEAD") && (gitDir.exists("rebase-merge") || gitDir.exists("rebase-apply/rebasing"))) state = GitOperationState::Rebase;
    else if (gitDir.exists("MERGE_HEAD")) state = GitOperationState::Merge;
    else if (gitDir.exists("CHERRY_PICK_HEAD")) state = GitOperationState::CherryPick;
    else if (gitDir.exists("REVERT_HEAD")) state = GitOperationState::Revert;
    if (state != m_gitStatus) {
        auto *statusModule = g_globalManager->statusModuleGet();
        if (m_gitStatus != GitOperationState::Idle) statusModule->backgroundRemove(m_taskId);
        if (state != GitOperationState::Idle) {
            m_taskId = statusModule->backgroundAppend({
                .message = tr("Checking Git operation..."),
                .abort = [this] { operationAbort(); },
                .trigger = [this] { operationRefresh(); }
            });
        }
        gitStatusSet(state);
    }
    if (state != GitOperationState::Idle) operationRefresh();
}

// public: remote
void GitModule::fetch() {
    if (m_gitStatus != GitOperationState::Idle) return;
    gitStatusSet(GitOperationState::Transfer);
    auto future = m_gitService->fetch();
    auto *statusModule = g_globalManager->statusModuleGet();
    const int taskId = statusModule->backgroundAppend({
        .message = tr("Fetching from remote..."),
        .abort = [this] { m_gitService->transferCancel(); }
    });
    future.then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Fetch Failed"), result.text());
    }).onCanceled(this, [] {
    }).then(this, [this, statusModule, taskId] {
        statusModule->backgroundRemove(taskId);
        gitStatusSet(GitOperationState::Idle);
    });
}

void GitModule::pushShow() {
    if (!m_target.isEmpty()) {
        m_pushWindow->open(m_current, m_target);
        return;
    }
    m_gitService->remotesRefresh().then(this, [this](const GitRemotesResult &result) {
        if (!result.success) emit showErrorDialog(tr("Git command failed"), result.text());
        else if (!m_target.isEmpty()) {
            m_pushWindow->open(m_current, m_target);
        } else if (result.remotes.isEmpty()) {
            m_gitService->manage();
            g_globalManager->toastModuleGet()->show(ToastLevel::Warning, tr("Git Push"), tr("Add a remote before pushing."));
        } else emit showErrorDialog(tr("Git Push"), tr("No push target for the current branch."));
    });
}

void GitModule::push() {
    if (m_gitStatus != GitOperationState::Idle) return;
    m_pushWindow->close();
    gitStatusSet(GitOperationState::Transfer);
    auto future = m_gitService->push();
    auto *statusModule = g_globalManager->statusModuleGet();
    const int taskId = statusModule->backgroundAppend({
        .message = tr("Pushing to remote..."),
        .abort = [this] { m_gitService->transferCancel(); }
    });
    future.then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Push Failed"), result.text());
    }).onCanceled(this, [] {
    }).then(this, [this, statusModule, taskId] {
        statusModule->backgroundRemove(taskId);
        gitStatusSet(GitOperationState::Idle);
    });
}

// public: branch

// failure -> showErrorDialog()
void GitModule::upstreamSet(const QString &upstream) {
    m_gitService->upstreamSet(upstream).then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Git command failed"), result.text());
    });
}

// failure -> showErrorDialog()
void GitModule::upstreamUnset() {
    m_gitService->upstreamUnset().then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Git command failed"), result.text());
    });
}

// success -> logGet()
// failure -> showErrorDialog()
void GitModule::refsGet() {
    m_gitService->refsGet().then(this, [this](const GitRefsResult &result) {
        if (!result.success) {
            emit showErrorDialog(tr("Git command failed"), result.text());
            return;
        }

        m_refs->removeRows(0, m_refs->rowCount());
        m_current = result.current.section('/', 2);
        m_upstream = result.upstream;
        m_behind = result.behind;
        m_target = result.target;
        m_ahead = result.ahead;
        QHash<QString, QStandardItem *> groups{};
        for (const auto &ref: result.refs) {
            const auto kind = ref.section('/', 1, 1);
            const auto name = ref.section('/', 2);
            auto &group = groups[kind];
            if (!group) {
                group = new QStandardItem;
                if (kind == "heads") {
                    group->setText(tr("Local"));
                    group->setData(QVariant::fromValue(GitRefType::LocalGroup), TypeRole);
                } else if (kind == "remotes") {
                    group->setText(tr("Remote"));
                    group->setData(QVariant::fromValue(GitRefType::RemoteGroup), TypeRole);
                } else {
                    group->setText(tr("Tags"));
                    group->setData(QVariant::fromValue(GitRefType::TagGroup), TypeRole);
                }
                m_refs->appendRow(group);
            }

            auto *item = new QStandardItem(name);
            item->setData(ref, RefRole);
            if (kind == "heads") {
                item->setData(QVariant::fromValue(ref == result.current ? GitRefType::Current : GitRefType::Local), TypeRole);
            } else if (kind == "remotes") {
                item->setData(QVariant::fromValue(GitRefType::Remote), TypeRole);
            } else {
                item->setData(QVariant::fromValue(GitRefType::Tag), TypeRole);
            }
            if (ref == "refs/heads/master") group->insertRow(0, item);
            else group->appendRow(item);
        }
        emit refsChanged();
        if (!result.current.isEmpty()) logGet(result.current);
    });
}

// failure -> showErrorDialog()
void GitModule::branchCreate(const QString &startPoint, const QString &name, const bool checkout) {
    m_gitService->branchCreate(startPoint, name, checkout).then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Git command failed"), result.text());
    });
}

// failure -> showErrorDialog()
void GitModule::branchSwitch(const QString &name) {
    m_gitService->branchSwitch(name).then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Git command failed"), result.text());
    });
}

// failure -> showErrorDialog()
void GitModule::branchRename(const QString &oldName, const QString &newName) {
    m_gitService->branchRename(oldName, newName).then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Git command failed"), result.text());
    });
}

// failure -> showErrorDialog()
void GitModule::branchDelete(const QString &name) {
    m_gitService->branchDelete(name).then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Git command failed"), result.text());
    });
}

void GitModule::merge(const QString &ref) {
    m_gitService->merge(ref).then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Merge Failed"), result.text());
    });
}

void GitModule::rebase(const QString &ref) {
    m_gitService->rebase(ref).then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Rebase Failed"), result.text());
    });
}

// public: history

// success -> showGet()
// failure -> showErrorDialog()
void GitModule::logGet(const QString &ref) {
    m_gitService->logGet(ref).then(this, [this](const GitLogResult &result) {
        if (!result.success) {
            emit showErrorDialog(tr("Git command failed"), result.text());
            return;
        }

        m_log->logSet(result);
        emit logChanged();
    });
}

// failure -> showErrorDialog()
void GitModule::showGet(const QString &hash) {
    if (hash.isEmpty()) {
        m_show->filesSet({}, {});
        emit setCommitDetails({}, {}, {});
        return;
    }

    m_gitService->showGet(hash).then(this, [this](const GitShowResult &result) {
        if (!result.success) {
            emit showErrorDialog(tr("Git command failed"), result.text());
            return;
        }

        m_show->filesSet(m_gitService->repoGet().workTreePath, result.files);
        emit setCommitDetails('(' + result.shortHash + ')' + result.subject, result.date, result.author + '<' + result.email + '>');
    });
}

void GitModule::diffShow(const GitFileStatus::Value fileStatus, const QUrl &documentUrl, const QUrl &originalUrl, const QString &revision, const QString &base) {
    const QDir workTree(m_gitService->repoGet().workTreePath);
    const auto leftUrl = originalUrl.isEmpty() ? documentUrl : originalUrl;
    const auto leftRevision = base.isEmpty() ? revision + "^1" : base;
    const auto empty = QtFuture::makeReadyValueFuture(GitResult{.success = true});
    const auto left = fileStatus == GitFileStatus::Added ? empty : m_gitService->blobGet(leftRevision + ':' + workTree.relativeFilePath(leftUrl.toLocalFile()));
    const auto right = fileStatus == GitFileStatus::Deleted ? empty : m_gitService->blobGet(revision + ':' + workTree.relativeFilePath(documentUrl.toLocalFile()));
    const auto leftTitle = tr("%1 · %2").arg(leftUrl.fileName(), base.isEmpty() ? revision.left(7) + "^1" : base);
    const auto rightTitle = tr("%1 · %2").arg(documentUrl.fileName(), base.isEmpty() ? revision.left(7) : revision);
    QList blobs{left, right};
    QtFuture::whenAll(blobs.begin(), blobs.end()).then(this, [this, leftTitle, rightTitle](const QList<QFuture<GitResult> > &finished) {
        const auto before = finished.first().result();
        const auto after = finished.last().result();
        if (!before.success || !after.success) {
            emit showErrorDialog(tr("Compare failed"), !before.success ? before.text() : after.text());
            return;
        }
        g_globalManager->documentModuleGet()->diffOpen(leftTitle, before.raw, rightTitle, after.raw);
    });
}

void GitModule::cherryPick(const QString &hash) {
    if (hash.isEmpty()) return;
    m_gitService->cherryPick(hash).then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Cherry-pick Failed"), result.text());
    });
}

void GitModule::revert(const QString &hash) {
    if (hash.isEmpty()) return;
    m_gitService->revert(hash).then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Revert Failed"), result.text());
    });
}

void GitModule::reset(const QString &hash, const GitResetMode::Value mode) {
    m_gitService->reset(hash, mode).then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Git command failed"), result.text());
    });
}

// public: working tree
QFuture<bool> GitModule::add(const QUrl &url) {
    return m_gitService->add(url).then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Git command failed"), result.text());
        else if (m_gitStatus != GitOperationState::Idle && m_gitStatus != GitOperationState::Transfer) operationRefresh();
        return result.success;
    });
}

void GitModule::untrack(const QUrl &url) {
    m_gitService->untrack(url).then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Git command failed"), result.text());
    });
}

void GitModule::restore(const QUrl &url, const GitRestoreMode::Value mode) {
    QList<QUrl> urls{};
    if (!url.isEmpty()) urls.append(url);
    m_gitService->restore(urls, mode).then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Git command failed"), result.text());
    });
}

void GitModule::ignore(const QUrl &url) {
    m_gitService->ignore(url).then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Git command failed"), result.text());
    });
}

void GitModule::unignore(const QUrl &url) {
    m_gitService->unignore(url).then(this, [this](const GitResult &result) {
        if (!result.success) emit showErrorDialog(tr("Git command failed"), result.text());
    });
}

// private
void GitModule::operationRefresh() {
    m_gitService->diffGet().then(this, [this](const GitStagedDiffResult &result) {
        auto *statusModule = g_globalManager->statusModuleGet();
        QString operation{};
        switch (m_gitStatus) {
            case GitOperationState::Merge: operation = tr("Merging: ");
                break;
            case GitOperationState::Rebase: operation = tr("Rebasing: ");
                break;
            case GitOperationState::CherryPick: operation = tr("Cherry-picking: ");
                break;
            case GitOperationState::Revert: operation = tr("Reverting: ");
                break;
            default: return;
        }
        if (!result.success) {
            emit showErrorDialog(tr("Git command failed"), result.text());
        } else if (!result.conflicts.isEmpty()) {
            emit openDocument(result.conflicts.first());
            statusModule->backgroundRefresh(m_taskId, operation + tr("%1 file(s) left").arg(result.conflicts.size()));
        } else if ((m_gitStatus == GitOperationState::CherryPick || m_gitStatus == GitOperationState::Revert) && !result.hasChanges) {
            statusModule->backgroundRefresh(m_taskId, operation + tr("no changes to commit"));
        } else {
            statusModule->backgroundRefresh(m_taskId, operation + tr("ready to commit"));
            emit showContinueDialog();
        }
    });
}
