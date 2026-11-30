#ifndef UNICOMM_GITLOGMODEL_H
#define UNICOMM_GITLOGMODEL_H

#include "service/git/gitLogGraph.h"
#include "service/git/gitService.h"

class GitLogModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("GitLogModel is created by C++.")
    Q_PROPERTY(int laneCount READ laneCountGet NOTIFY laneCountChanged)

public:
    enum Role { HashRole = Qt::UserRole + 1, ElementsRole, AuthorRole, DateRole };

    Q_ENUM(Role)

    using QAbstractListModel::QAbstractListModel;

    void logSet(const GitLogResult &result);

    Q_INVOKABLE void filterSet(const QString &query);

    Q_INVOKABLE bool segmentToggle(int segment);

    Q_INVOKABLE QVariantHash segmentHighlightGet(const int segment) const { return m_graph.segmentHighlightGet(segment); }

    [[nodiscard]] int laneCountGet() const { return m_graph.laneCountGet(); }

    [[nodiscard]] int rowCount(const QModelIndex &parent) const override;

    [[nodiscard]] QVariant data(const QModelIndex &index, int role) const override;

    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

signals:
    void laneCountChanged();

private:
    void visibleRowsUpdate();

    QList<GitLogResult::Entry> m_commits;
    GitLogGraph m_graph;
    QList<GitLogGraph::Row> m_rows;
    QString m_query;
};

#endif //UNICOMM_GITLOGMODEL_H
