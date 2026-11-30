// Adapted from LinearFragmentGenerator, GraphElementComparatorByLayoutIndex and GraphColorManagerImpl
// in JetBrains/intellij-community. See 3rd/intellij-community/LICENSE.txt (Apache-2.0).
// Copyright 2000-2024 JetBrains s.r.o. and contributors.
#include "service/git/gitLogGraph.h"

#include <algorithm>
#include <cmath>
#include <QCollator>
#include "service/git/gitService.h"

// public
void GitLogGraph::build(const GitLogResult &log) {
    m_nodes.clear();
    m_nodes.resize(log.commits.size());

    QHash<QString, int> rows;
    rows.reserve(m_nodes.size());
    for (int row = 0; row < m_nodes.size(); ++row) {
        const auto &commit = log.commits.at(row);
        rows.insert(commit.hash, row);
    }
    for (int row = 0; row < m_nodes.size(); ++row) {
        for (const auto &hash: log.commits[row].parents) {
            const auto parent = rows.constFind(hash);
            if (parent == rows.cend()) continue;
            m_nodes[row].parents.append(parent.value());
            m_nodes[parent.value()].hasChildren = true;
        }
    }

    // Both orders walk Git's first parent first. Color priority does not move lanes.
    QList<int> pending;
    const auto visitHead = [&](const int row, int Node::*field, int &index) {
        pending.append(row);
        while (!pending.isEmpty()) {
            auto &node = m_nodes[pending.takeLast()];
            if (node.*field >= 0) continue;
            node.*field = index;
            bool hasNewParent = false;
            for (auto it = node.parents.crbegin(); it != node.parents.crend(); ++it) {
                if (m_nodes[*it].*field >= 0) continue;
                pending.append(*it);
                hasNewParent = true;
            }
            if (!hasNewParent) ++index;
        }
    };

    enum RefOrder { OriginMain, Remote, Main, Local, Tag, Head, NoRef };
    struct ColorHead {
        int row;
        RefOrder order;
        QString name;
    };
    QCollator collator{QLocale::English};
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    const auto precedes = [&](const ColorHead &a, const ColorHead &b) {
        if (a.order != b.order) return a.order < b.order;
        const int comparison = collator.compare(a.name, b.name);
        if (comparison) return comparison < 0;
        return a.name < b.name;
    };
    QList<ColorHead> heads;
    int layoutIndex = 0;
    for (int row = 0; row < m_nodes.size(); ++row) {
        const auto &commit = log.commits.at(row);
        auto &node = m_nodes[row];
        node.pinned = commit.head;
        ColorHead best{row, commit.head ? Head : NoRef, commit.head ? QStringLiteral("HEAD") : QString{}};
        for (const auto &ref: commit.refs) {
            ColorHead candidate{row, NoRef, {}};
            if (ref.startsWith("refs/remotes/")) {
                node.pinned = true;
                candidate.name = ref.sliced(13);
                if (candidate.name.endsWith("/HEAD")) continue;
                candidate.order = candidate.name == "origin/main" || candidate.name == "origin/master" ? OriginMain : Remote;
            } else if (ref.startsWith("refs/heads/")) {
                node.pinned = true;
                candidate.name = ref.sliced(11);
                candidate.order = candidate.name == "main" || candidate.name == "master" ? Main : Local;
            } else if (ref.startsWith("refs/tags/")) {
                candidate.name = ref.sliced(10);
                candidate.order = Tag;
            } else continue;
            if (precedes(candidate, best)) best = std::move(candidate);
        }
        if (node.pinned || !node.hasChildren) heads.append(std::move(best));
        if (!node.hasChildren) visitHead(row, &Node::layoutIndex, layoutIndex);
    }
    std::stable_sort(heads.begin(), heads.end(), precedes);
    m_headColors.clear();
    int colorIndex = 1;
    for (const auto &head: std::as_const(heads)) {
        if (m_nodes.at(head.row).colorIndex >= 0) continue;
        // Java String.hashCode() over UTF-16 code units, including 32-bit wraparound.
        quint32 hash = 0;
        for (const QChar ch: head.name) hash = hash * 31u + ch.unicode();
        m_headColors.insert(colorIndex, static_cast<qint32>(hash));
        visitHead(head.row, &Node::colorIndex, colorIndex);
    }
}

void GitLogGraph::visibleSet(const QList<int> &nodes) {
    m_visible = nodes;
    m_folds.clear();
    m_filteredEdges.clear();
    const QSet visible(nodes.cbegin(), nodes.cend());
    QList<int> visited(m_nodes.size(), -1);
    for (const int node: nodes) {
        const auto &parents = m_nodes.at(node).parents;
        QList pending = parents;
        while (!pending.isEmpty()) {
            const int parent = pending.takeLast();
            if (visited[parent] == node) continue;
            visited[parent] = node;
            if (visible.contains(parent)) m_filteredEdges.append({node, parent, !parents.contains(parent)});
            else pending.append(m_nodes.at(parent).parents);
        }
    }
}

QList<GitLogGraph::Row> GitLogGraph::layout() {
    QSet<int> hidden;
    QSet<QPair<int, int> > foldedEdges;
    for (const auto &fold: std::as_const(m_folds)) {
        hidden.unite(fold.middle);
        foldedEdges.insert({fold.top, fold.bottom});
    }
    QList<Row> rows;
    m_links = QList<Links>(m_nodes.size());
    for (const int node: std::as_const(m_visible)) {
        if (hidden.contains(node)) continue;
        m_links[node].row = static_cast<int>(rows.size());
        const int index = m_nodes.at(node).colorIndex;
        rows.append({.node = node, .color = m_headColors.value(index, index)});
    }

    m_edges.clear();
    for (const auto &edge: std::as_const(m_filteredEdges)) {
        if (!hidden.contains(edge.child) && !hidden.contains(edge.parent) && !foldedEdges.contains({edge.child, edge.parent}))
            m_edges.append(edge);
    }
    for (int i = 0; i < m_folds.size(); ++i) m_edges.append({m_folds[i].top, m_folds[i].bottom, true, i});
    for (int i = 0; i < m_edges.size(); ++i) {
        const auto &edge = m_edges.at(i);
        m_links[edge.child].down.append(edge.parent);
        m_links[edge.child].outgoing.append(i);
        m_links[edge.parent].up.append(edge.child);
        m_links[edge.parent].incoming.append(i);
        if (edge.dotted) {
            m_links[edge.child].dotted.append(i);
            m_links[edge.parent].dotted.append(i);
        }
    }

    // Upstream GraphElementComparatorByLayoutIndex: compare two crossing edges
    // at the first endpoint that distinguishes them, using permanent layout order.
    const auto compareNode = [&](const Edge &edge, const int node) {
        const int rank = qMax(m_nodes.at(edge.child).layoutIndex, m_nodes.at(edge.parent).layoutIndex);
        const int other = m_nodes.at(node).layoutIndex;
        return rank == other ? edge.child - node : rank - other;
    };
    const auto edgeColor = [&](const Edge &edge) {
        const int index = qMax(m_nodes.at(edge.child).colorIndex, m_nodes.at(edge.parent).colorIndex);
        return m_headColors.value(index, index);
    };
    QList<int> crossing;
    QList<int> previousLane(m_edges.size());
    constexpr int longEdgeSize = 30;
    QHash<int, QList<int> > resumeAt;
    const int sampleSize = qMin(20000, static_cast<int>(rows.size()));
    double mean = 0.0, meanSquare = 0.0;
    m_laneCount = 0;
    for (int row = 0; row < rows.size(); ++row) {
        const int node = rows.at(row).node;
        const auto incomingCount = crossing.size();
        crossing.removeIf([&](const int i) { return m_edges.at(i).parent == node; });
        crossing.append(resumeAt.take(row));
        crossing.append(-1); // The commit itself occupies one of the lanes.
        std::sort(crossing.begin(), crossing.end(), [&](const int a, const int b) {
            if (a == b) return false;
            if (a < 0) return compareNode(m_edges.at(b), node) > 0;
            if (b < 0) return compareNode(m_edges.at(a), node) < 0;
            const auto &left = m_edges.at(a), &right = m_edges.at(b);
            if (left.child == right.child)
                return left.parent < right.parent ? compareNode(right, left.parent) > 0 : compareNode(left, right.parent) < 0;
            return left.child < right.child ? compareNode(left, right.child) < 0 : compareNode(right, left.child) > 0;
        });
        rows[row].lane = static_cast<int>(crossing.indexOf(-1));
        rows[row].lanes = static_cast<int>(crossing.size());
        m_laneCount = qMax(m_laneCount, static_cast<int>(crossing.size()));
        const auto connectRows = [&](const int i, const int lane) {
            const auto &edge = m_edges.at(i);
            // Each cell paints its half of the diagonal to the next row.
            const double middleLanes = (previousLane[i] + lane) / 2.0 + 1;
            rows[row - 1].lanes = qMax(rows[row - 1].lanes, middleLanes);
            rows[row].lanes = qMax(rows[row].lanes, middleLanes);
            const QVariant line = QVariantHash{
                {"child", QPoint(previousLane[i], row - 1)}, {"parent", QPoint(lane, row)},
                {"segment", m_nodes.size() + i}, {"dotted", edge.dotted},
                {"color", edgeColor(edge)}
            };
            rows[row - 1].edges.append(line);
            rows[row].edges.append(line);
        };
        for (const int i: m_links.at(node).incoming) connectRows(i, rows[row].lane);
        for (int lane = 0; lane < crossing.size(); ++lane) {
            const int i = crossing[lane];
            if (i < 0) continue;
            if (previousLane[i] >= 0) connectRows(i, lane);
            previousLane[i] = lane;
            const auto &edge = m_edges.at(i);
            const int top = m_links.at(edge.child).row;
            const int bottom = m_links.at(edge.parent).row;
            if (bottom - top >= longEdgeSize && (row == top + 1 || row == bottom - 1)) {
                rows[row].edges.append(QVariantHash{
                    {"child", QPoint(lane, row)}, {"targetRow", row == top + 1 ? bottom : top},
                    {"segment", m_nodes.size() + i},
                    {"color", edgeColor(edge)}
                });
                if (row == top + 1) {
                    previousLane[i] = -1;
                    resumeAt[bottom - 1].append(i);
                }
            }
        }
        crossing.removeAt(rows[row].lane);
        crossing.removeIf([&](const int i) { return previousLane[i] < 0; });
        for (const int i: m_links.at(node).outgoing) {
            previousLane[i] = rows[row].lane;
            crossing.append(i);
        }
        if (row < sampleSize) {
            // Give the newest rows more weight when choosing the shared text indent.
            const double weight = sampleSize == 1 ? 1.0 : 2.0 / (sampleSize * 1.1) * (1.0 - 0.9 * row / (sampleSize - 1));
            const auto width = qMax(incomingCount, crossing.size());
            mean += weight * width;
            meanSquare += weight * width * width;
        }
    }
    const int standardLanes = qMin(6, qRound(mean + std::sqrt(qMax(0.0, meanSquare - mean * mean))));
    for (auto &row: rows) row.lanes = qMax(row.lanes, static_cast<double>(standardLanes));
    m_laneCount = qMax(m_laneCount, standardLanes);
    return rows;
}

bool GitLogGraph::segmentToggle(const int segment) {
    auto fragment = fragmentGet(segment, std::numeric_limits<int>::max());
    if (!fragment) return false;
    if (fragment->fold >= 0) {
        m_folds.removeAt(fragment->fold);
    } else {
        // Expanding the outer fragment restores the original commits, including nested folds.
        m_folds.removeIf([&](const Fragment &fold) {
            if (!fragment->middle.contains(fold.top) && !fragment->middle.contains(fold.bottom)) return false;
            fragment->middle.unite(fold.middle);
            return true;
        });
        m_folds.append(std::move(*fragment));
    }
    return true;
}

QVariantHash GitLogGraph::segmentHighlightGet(const int segment) const {
    const auto fragment = fragmentGet(segment, 500);
    if (!fragment) return {};
    QVariantHash highlight;
    auto selected = fragment->middle;
    selected.insert(fragment->top);
    selected.insert(fragment->bottom);
    for (const int node: std::as_const(selected)) {
        highlight.insert(QString::number(node), true);
        for (const int i: m_links.at(node).outgoing) {
            const auto &edge = m_edges.at(i);
            if (selected.contains(edge.parent) && (fragment->fold < 0 || edge.fold == fragment->fold))
                highlight.insert(QString::number(m_nodes.size() + i), true);
        }
    }
    return highlight;
}

// private
// A short fragment closes when all paths from the starting commit meet again.
// Each interior commit must be reachable only through this fragment.
int GitLogGraph::fragmentEndGet(const int start, const bool down) const {
    const auto next = down ? &Links::down : &Links::up;
    const auto previous = down ? &Links::up : &Links::down;
    const auto &first = m_links.at(start).*next;
    if (first.size() == 1 && (m_links.at(first.first()).*previous).size() == 1) return first.first();

    QSet visited{start};
    QSet frontier(first.cbegin(), first.cend());
    while (visited.size() < 10) {
        const auto it = std::ranges::find_if(frontier, [&](const int node) {
            return std::ranges::all_of(m_links.at(node).*previous, [&](const int entry) { return visited.contains(entry); });
        });
        if (it == frontier.end()) return -1;
        const int node = *it;
        if (frontier.size() == 1) return node;
        const auto &neighbors = m_links.at(node).*next;
        if (neighbors.isEmpty() || m_nodes.at(node).pinned) return -1;
        visited.insert(node);
        frontier.erase(it);
        for (const int neighbor: neighbors) frontier.insert(neighbor);
    }
    return -1;
}

std::optional<GitLogGraph::Fragment> GitLogGraph::fragmentGet(const int segment, const int limit) const {
    if (segment < 0) return {};
    const int edgeIndex = segment - static_cast<int>(m_nodes.size());
    if (edgeIndex >= m_edges.size()) return {};
    const Edge *edge = edgeIndex >= 0 ? &m_edges.at(edgeIndex) : nullptr;
    if (!edge) {
        for (const int i: m_links.at(segment).dotted) {
            if (m_edges.at(i).fold >= 0) {
                edge = &m_edges.at(i);
                break;
            }
        }
        if (!edge && !m_links.at(segment).dotted.isEmpty()) return {};
    }
    if (edge && edge->dotted) {
        if (edge->fold < 0) return {};
        return Fragment{edge->child, edge->parent, {}, edge->fold};
    }

    int top = edge ? edge->child : segment;
    const int requiredBottom = edge ? edge->parent : segment;
    int bottom = -1;
    for (int i = 0; i < 10; ++i) {
        bottom = fragmentEndGet(top, true);
        if (bottom >= requiredBottom) break;
        const auto &up = m_links.at(top).up;
        if (up.size() != 1) return {};
        top = up.first();
    }
    if (bottom < requiredBottom) return {};

    const int initialTop = top, initialBottom = bottom;
    while (!m_nodes.at(bottom).pinned) {
        const int end = fragmentEndGet(bottom, true);
        if (end < 0) break;
        bottom = end;
        if (m_links.at(bottom).row - m_links.at(initialBottom).row > limit) break;
    }
    while (!m_nodes.at(top).pinned) {
        const int end = fragmentEndGet(top, false);
        if (end < 0) break;
        top = end;
        if (m_links.at(initialTop).row - m_links.at(top).row > limit) break;
    }
    if (top == initialTop && bottom == initialBottom && m_links.at(top).down.size() == 1) return {};

    Fragment result{top, bottom, {}};
    QList pending = m_links.at(top).down;
    while (!pending.isEmpty()) {
        const int node = pending.takeLast();
        if (node == bottom || result.middle.contains(node)) continue;
        result.middle.insert(node);
        pending.append(m_links.at(node).down);
    }
    if (result.middle.isEmpty()) return {};
    return result;
}
