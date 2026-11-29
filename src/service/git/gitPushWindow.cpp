#include "service/git/gitPushWindow.h"

#include <QDir>

#include "core/globalManager.h"
#include "mainWindow/mainWindow.h"
#include "mainWindow/toastModule.h"
#include "service/git/gitFileModel.h"
#include "service/git/gitService.h"
#include "service/serviceModule.h"

// public
GitPushWindow::GitPushWindow()
    : QQuickView(g_globalManager->engineGet(), nullptr),
      m_gitService(g_globalManager->serviceModuleGet()->gitServiceGet()),
      m_log(new QStandardItemModel(this)),
      m_show(new GitFileModel(this)) {
    m_log->setItemRoleNames({{Qt::DisplayRole, "display"}, {TargetRole, "target"}, {RevisionRole, "revision"}});
    m_log->setColumnCount(1);
}

void GitPushWindow::propertySet() {
    setTitle(tr("Git Push"));
    setTransientParent(g_globalManager->mainWindowGet()->windowHandle());
    setResizeMode(SizeRootObjectToView);
    resize(1080, 720);
    setInitialProperties({{"gitPushWindow", QVariant::fromValue(this)}});
    setSource(QUrl("qrc:/qml/service/git/gitPushWindow.qml"));
}

void GitPushWindow::open(const QString &current, const QString &upstream) {
    show();
    raise();
    logGet(current, upstream);
}

void GitPushWindow::showGet(const QString &revision, const bool outgoing) {
    if (revision.isEmpty()) {
        m_show->filesSet({}, {});
        return;
    }
    const auto showSet = [this](const GitFilesDiffResult &result) {
        m_show->filesSet(m_gitService->repoGet().workTreePath, result.files);
        if (!result.success) g_globalManager->toastModuleGet()->show(ToastLevel::Error, tr("Git Push"), result.text());
    };
    if (outgoing) m_gitService->diffGet(revision, "HEAD").then(this, showSet);
    else m_gitService->showGet(revision).then(this, showSet);
}

// private
void GitPushWindow::logGet(const QString &current, const QString &upstream) {
    if (m_log->removeRows(0, m_log->rowCount())) emit logUpdated();
    m_gitService->logGet(upstream + "..HEAD").then(this, [this, current, upstream](const GitLogResult &result) {
        if (!result.success) {
            g_globalManager->toastModuleGet()->show(ToastLevel::Error, tr("Git Push"), result.text());
            return;
        }
        auto *repo = new QStandardItem(QDir(m_gitService->repoGet().workTreePath).dirName());
        repo->setData(current + QStringLiteral(" → ") + upstream.section('/', 2), TargetRole);
        if (!result.commits.isEmpty()) repo->setData(upstream, RevisionRole);
        for (const auto &commit : result.commits) {
            auto *item = new QStandardItem(commit.subject);
            item->setData(commit.hash, RevisionRole);
            repo->appendRow(item);
        }
        m_log->setItem(0, repo);
        emit logUpdated();
    });
}
