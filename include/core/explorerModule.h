#ifndef UNICOMM_EXPLORER_H
#define UNICOMM_EXPLORER_H

#include <kddockwidgets/qtwidgets/views/DockWidget.h>
#include <QFileSystemModel>
#include <QSortFilterProxyModel>
#include <QtQmlIntegration/qqmlintegration.h>

#include "service/git/gitService.h"
#include "types/logTypes.h"

class QQuickWidget;
class ExplorerModel;
class ExplorerProxyModel;

class ExplorerModule : public KDDockWidgets::QtWidgets::DockWidget {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("ExplorerModule is created by C++.")
    Q_PROPERTY(QAbstractItemModel *model MEMBER m_proxyModel CONSTANT)

public:
    explicit ExplorerModule();

    ~ExplorerModule() override;

    void frontendInit() const;

    void indexUpdate();

signals:
    void appendLog(LogType::Value type, const QString &prefix, const QString &message);

private:
    QQuickWidget *m_widget{};
    ExplorerModel *m_model{};
    ExplorerProxyModel *m_proxy{};
};

class ExplorerModel final : public QFileSystemModel {
public:
    using QFileSystemModel::QFileSystemModel;

    enum Role {
        SourceRole = FilePermissions + 1,
        IsDirRole,
        DocumentUrlRole,
        FileStatusRole
    };

    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] QVariant data(const QModelIndex &index, int role) const override;

    [[nodiscard]] int columnCount(const QModelIndex &parent) const override;

    void gitStatusSet(const QList<GitStatusResult::Entry> &files);

private:
    void gitStatusNotify(const QModelIndex &parent);

    QHash<QUrl, GitFileStatus::Value> m_documentStatus{};
};

class ExplorerProxyModel final : public QSortFilterProxyModel {
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;

    void rootIndexSet(const QModelIndex &rootIndex);

protected:
    [[nodiscard]] bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    QHash<QPersistentModelIndex, QPersistentModelIndex> m_rootPath{};
};

#endif //UNICOMM_EXPLORER_H
