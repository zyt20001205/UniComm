#include "core/explorerModule.h"

#include <QQuickWidget>

#include "globals.h"
#include "core/globalManager.h"
#include "service/serviceModule.h"
#include "util/uniCast.h"

// public
ExplorerModule::ExplorerModule()
    : DockWidget("Explorer"),
      m_widget(new QQuickWidget(g_globalManager->engineGet(), nullptr)),
      m_model(new ExplorerModel(this)),
      m_proxy(new ExplorerProxyModel(this)) {
    setWidget(m_widget);
    m_widget->setAcceptDrops(true);
    auto *git = g_globalManager->serviceModuleGet()->gitServiceGet();
    connect(git, &GitService::indexChanged, this, &ExplorerModule::indexUpdate);
    connect(git, &GitService::hasRepoChanged, this, [this, git] {
        if (!git->hasRepoGet()) indexUpdate();
    });
    indexUpdate();
}

ExplorerModule::~ExplorerModule() {
    const auto timestamp = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    qDebug() << QString("[%1] %2 module destructed").arg(timestamp, uniqueName());
}

void ExplorerModule::frontendInit() const {
    m_model->setFilter(QDir::AllDirs | QDir::Files | QDir::NoDotAndDotDot | QDir::Hidden);
    const auto rootIndex = m_model->setRootPath(g_workspaceUrl.toLocalFile());
    m_proxy->setSourceModel(m_model);
    m_proxy->rootIndexSet(rootIndex);

    m_widget->setInitialProperties({
        {"modelRootIndex", QVariant::fromValue(m_proxy->mapFromSource(rootIndex))},
        {"modelRootUrl", g_workspaceUrl}
    });

    m_widget->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_widget->setSource(QUrl("qrc:/qml/core/explorerModule.qml"));
}

void ExplorerModule::indexUpdate() {
    auto *git = g_globalManager->serviceModuleGet()->gitServiceGet();
    if (!git->hasRepoGet()) {
        m_model->gitStatusSet({});
        return;
    }
    git->statusGet(true).then(this, [this](const GitStatusResult &result) {
        if (!result.success) return;
        m_model->gitStatusSet(result.files);
    });
}

QHash<int, QByteArray> ExplorerModel::roleNames() const {
    auto roles = QFileSystemModel::roleNames();
    roles[SourceRole] = "source";
    roles[IsDirRole] = "isDir";
    roles[DocumentUrlRole] = "documentUrl";
    roles[FileStatusRole] = "fileStatus";
    return roles;
}

QVariant ExplorerModel::data(const QModelIndex &index, const int role) const {
    switch (role) {
        case SourceRole: return uni_cast<QFileIcon>(QUrl::fromLocalFile(filePath(index))).value;
        case IsDirRole: return isDir(index);
        case DocumentUrlRole: return QUrl::fromLocalFile(filePath(index));
        case FileStatusRole: return QVariant::fromValue(m_documentStatus.value(QUrl::fromLocalFile(filePath(index)), GitFileStatus::Unmodified));
        default: return QFileSystemModel::data(index, role);
    }
}

int ExplorerModel::columnCount(const QModelIndex &parent) const {
    return parent.column() > 0 ? 0 : 1;
}

void ExplorerModel::gitStatusSet(const QList<GitStatusResult::Entry> &files) {
    m_documentStatus.clear();
    // prefer untracked or ignored entries
    for (const auto &file: files) {
        if (!m_documentStatus.contains(file.documentUrl) || file.indexStatus == GitFileStatus::Untracked || file.indexStatus == GitFileStatus::Ignored)
            m_documentStatus.insert(file.documentUrl, file.fileStatus());
    }
    gitStatusNotify(index(rootPath()));
}

// private
void ExplorerModel::gitStatusNotify(const QModelIndex &parent) {
    const int rows = rowCount(parent);
    if (!rows) return;
    emit dataChanged(index(0, 0, parent), index(rows - 1, 0, parent), {FileStatusRole});
    for (int row = 0; row < rows; ++row) gitStatusNotify(index(row, 0, parent));
}

// public
void ExplorerProxyModel::rootIndexSet(const QModelIndex &rootIndex) {
    // Qt Quick TreeView can look for the next sibling above its root when appending rows.
    beginFilterChange();
    m_rootPath.clear();
    for (auto child = rootIndex; child.isValid(); child = child.parent()) {
        m_rootPath.insert(child.parent(), child);
    }
    endFilterChange(Direction::Rows);
}

bool ExplorerProxyModel::filterAcceptsRow(const int sourceRow, const QModelIndex &sourceParent) const {
    const auto it = m_rootPath.constFind(sourceParent);
    return it == m_rootPath.cend() || it.value().row() == sourceRow;
}
