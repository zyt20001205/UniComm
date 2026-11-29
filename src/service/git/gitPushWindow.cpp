#include "service/git/gitPushWindow.h"

#include <QDir>

#include "core/globalManager.h"
#include "mainWindow/mainWindow.h"
#include "mainWindow/toastModule.h"
#include "service/git/gitService.h"
#include "service/serviceModule.h"

// public
GitPushWindow::GitPushWindow()
    : QQuickView(g_globalManager->engineGet(), nullptr),
      m_gitService(g_globalManager->serviceModuleGet()->gitServiceGet()),
      m_log(new QStandardItemModel(this)) {
    m_log->setItemRoleNames({{Qt::DisplayRole, "display"}, {TargetRole, "target"}, {HashRole, "hash"}});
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

// private
void GitPushWindow::logGet(const QString &current, const QString &upstream) {
    m_gitService->logGet(upstream + "..HEAD").then(this, [this, current, upstream](const GitLogResult &result) {
        m_log->removeRows(0, m_log->rowCount());
        if (!result.success) {
            g_globalManager->toastModuleGet()->show(ToastLevel::Error, tr("Git Push"), result.text());
            return;
        }
        auto *repo = new QStandardItem(QDir(m_gitService->repoGet().workTreePath).dirName());
        repo->setData(current + QStringLiteral(" → ") + upstream.section('/', 2), TargetRole);
        for (const auto &commit : result.commits) {
            auto *item = new QStandardItem(commit.subject);
            item->setData(commit.hash, HashRole);
            repo->appendRow(item);
        }
        m_log->appendRow(repo);
    });
}
