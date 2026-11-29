#include "service/git/gitFileModel.h"

#include <QDir>
#include <QFileInfo>
#include <utility>

#include "util/uniCast.h"

// public
GitFileModel::GitFileModel(QObject *parent)
    : QStandardItemModel(parent) {
    setItemRoleNames({{Qt::DisplayRole, "display"}, {Qt::DecorationRole, "decoration"}, {StatusRole, "status"},
                      {DocumentUrlRole, "documentUrl"}, {OriginalUrlRole, "originalUrl"}, {DirectoryRole, "directory"}});
    setColumnCount(1);
    connect(this, &GitFileModel::groupByDirectoryChanged, this, &GitFileModel::rebuild);
}

void GitFileModel::filesSet(const QString &workTreePath, const QList<GitFilesDiffResult::Entry> &files) {
    m_workTreePath = workTreePath;
    m_files = files;
    rebuild();
}

// private
void GitFileModel::rebuild() {
    removeRows(0, rowCount());
    const QDir workTree(m_workTreePath);
    QHash<QString, QStandardItem *> folders{};
    for (const auto &file: std::as_const(m_files)) {
        const auto relativePath = workTree.relativeFilePath(file.documentUrl.toLocalFile());
        auto *parent = invisibleRootItem();
        if (m_groupByDirectory) {
            const auto path = relativePath.split('/');
            QString folderPath{};
            for (qsizetype i = 0; i + 1 < path.size(); ++i) {
                folderPath += path.at(i) + '/';
                auto *&folder = folders[folderPath];
                if (!folder) {
                    folder = new QStandardItem(path.at(i));
                    folder->setData(QUrl("qrc:/icon/fileTypeFolder.svg"), Qt::DecorationRole);
                    parent->appendRow(folder);
                }
                parent = folder;
            }
        }

        auto *item = new QStandardItem(GitFileStatus::displayName(file.documentUrl, file.originalUrl, file.similarity));
        item->setData(uni_cast<QFileIcon>(file.documentUrl).value, Qt::DecorationRole);
        item->setData(file.status, StatusRole);
        item->setData(file.documentUrl, DocumentUrlRole);
        item->setData(file.originalUrl, OriginalUrlRole);
        if (!m_groupByDirectory) item->setData(QFileInfo(relativePath).path(), DirectoryRole);
        parent->appendRow(item);
    }
}
