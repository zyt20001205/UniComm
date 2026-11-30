#ifndef UNICOMM_GITLOGGRAPH_H
#define UNICOMM_GITLOGGRAPH_H

#include <QVariantList>
#include <QSet>
#include <optional>

struct GitLogResult;

class GitLogGraph {
public:
    struct Row {
        int node;
        int lane{};
        double lanes{};
        int color{};
        QVariantList edges;
    };

    void build(const GitLogResult &log);

    void visibleSet(const QList<int> &nodes);

    QList<Row> layout();

    bool segmentToggle(int segment);

    [[nodiscard]] QVariantHash segmentHighlightGet(int segment) const;

    [[nodiscard]] int laneCountGet() const { return m_laneCount; }

private:
    struct Node {
        bool pinned{};
        bool hasChildren{};
        QList<int> parents;
        int layoutIndex{-1};
        int colorIndex{-1};
    };

    struct Edge {
        int child;
        int parent;
        bool dotted;
        int fold{-1};
    };

    struct Links {
        int row{-1};
        QList<int> up;
        QList<int> down;
        QList<int> incoming;
        QList<int> outgoing;
        QList<int> dotted;
    };

    struct Fragment {
        int top;
        int bottom;
        QSet<int> middle;
        int fold{-1};
    };

    [[nodiscard]] int fragmentEndGet(int start, bool down) const;

    [[nodiscard]] std::optional<Fragment> fragmentGet(int segment, int limit) const;

    QList<Node> m_nodes;
    QHash<int, int> m_headColors;
    QList<int> m_visible;
    QList<Edge> m_filteredEdges;
    QList<Edge> m_edges;
    QList<Links> m_links;
    QList<Fragment> m_folds;
    int m_laneCount{};
};

#endif //UNICOMM_GITLOGGRAPH_H
