#include "service/git/gitLogModel.h"

// public
void GitLogModel::logSet(const GitLogResult &result) {
    beginResetModel();
    m_commits = result.commits;
    m_graph.build(result);
    visibleRowsUpdate();
    endResetModel();
}

void GitLogModel::filterSet(const QString &query) {
    if (m_query == query) return;
    beginResetModel();
    m_query = query;
    visibleRowsUpdate();
    endResetModel();
}

bool GitLogModel::segmentToggle(const int segment) {
    if (!m_graph.segmentToggle(segment)) return false;
    const int oldLaneCount = laneCountGet();
    beginResetModel();
    m_rows = m_graph.layout();
    endResetModel();
    if (laneCountGet() != oldLaneCount) emit laneCountChanged();
    return true;
}

int GitLogModel::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_rows.size());
}

QVariant GitLogModel::data(const QModelIndex &index, const int role) const {
    if (!index.isValid()) return {};
    const auto &row = m_rows.at(index.row());
    const auto &commit = m_commits.at(row.node);
    switch (role) {
        case Qt::DisplayRole: return commit.subject;
        case HashRole: return commit.hash;
        case AuthorRole: return commit.author;
        case DateRole: return commit.date;
        case ElementsRole:
            return QVariantHash{{"lane", row.lane}, {"lanes", row.lanes}, {"color", row.color}, {"head", commit.head}, {"segment", row.node}, {"edges", row.edges}};
        default: return {};
    }
}

QHash<int, QByteArray> GitLogModel::roleNames() const {
    return {{Qt::DisplayRole, "display"}, {HashRole, "hash"}, {ElementsRole, "elements"}, {AuthorRole, "author"}, {DateRole, "date"}};
}

// private
void GitLogModel::visibleRowsUpdate() {
    QList<int> nodes;
    nodes.reserve(m_commits.size());
    for (int i = 0; i < m_commits.size(); ++i) {
        const auto &commit = m_commits.at(i);
        if (m_query.isEmpty() || commit.subject.contains(m_query, Qt::CaseInsensitive) || commit.hash.startsWith(m_query, Qt::CaseInsensitive))
            nodes.append(i);
    }
    const int oldLaneCount = laneCountGet();
    m_graph.visibleSet(nodes);
    m_rows = m_graph.layout();
    if (laneCountGet() != oldLaneCount) emit laneCountChanged();
}
