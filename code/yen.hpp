#pragma once
#include "graph.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <set>
#include <utility>
#include <vector>

struct Path {
    std::vector<int> nodes;
    double cost = 0.0;
};

struct PathGreater {
    bool operator()(const Path& a, const Path& b) const {
        if (std::abs(a.cost - b.cost) > 1e-9) return a.cost > b.cost;
        return a.nodes > b.nodes; // deterministic tie-breaking
    }
};

// Chunk 1: Constrained Dijkstra (skips blocked nodes and blocked directed edges)
inline Path constrainedDijkstra(const Graph& g, int source, int target,
                                const std::vector<bool>& blockedNodes,
                                const std::set<std::pair<int, int>>& blockedEdges) {
    int n = g.numNodes();
    constexpr double INF = std::numeric_limits<double>::infinity();
    std::vector<double> dist(n, INF);
    std::vector<int> parent(n, -1);

    using State = std::pair<double, int>;
    std::priority_queue<State, std::vector<State>, std::greater<State>> pq;

    if (blockedNodes[source]) return {};
    dist[source] = 0.0;
    pq.push({0.0, source});

    while (!pq.empty()) {
        auto [d, u] = pq.top();
        pq.pop();
        if (d > dist[u]) continue;
        if (u == target) break;

        for (const auto& e : g.adj[u]) {
            if (blockedNodes[e.to]) continue;
            if (blockedEdges.count({u, e.to})) continue;
            if (dist[u] + e.weight < dist[e.to]) {
                dist[e.to] = dist[u] + e.weight;
                parent[e.to] = u;
                pq.push({dist[e.to], e.to});
            }
        }
    }

    if (dist[target] == INF) return {};

    Path result;
    result.cost = dist[target];
    for (int cur = target; cur != -1; cur = parent[cur]) {
        result.nodes.push_back(cur);
    }
    std::reverse(result.nodes.begin(), result.nodes.end());
    return result;
}

inline double getEdgeWeight(const Graph& g, int u, int v) {
    for (const auto& e : g.adj[u]) {
        if (e.to == v) return e.weight;
    }
    return std::numeric_limits<double>::infinity();
}

// Chunk 2: Yen's Algorithm for K-Shortest Loopless Paths
inline std::vector<Path> yenKShortestPaths(const Graph& g, int source, int target, int K) {
    std::vector<Path> A;
    if (K <= 0 || source < 0 || target < 0 || source >= g.numNodes() || target >= g.numNodes()) {
        return A;
    }

    std::vector<bool> blockedNodes(g.numNodes(), false);
    std::set<std::pair<int, int>> blockedEdges;

    // Step 1: Find the overall shortest path A[0]
    Path first = constrainedDijkstra(g, source, target, blockedNodes, blockedEdges);
    if (first.nodes.empty()) return A;
    A.push_back(first);

    // Min-heap of candidate paths + set to prevent duplicate candidates
    std::priority_queue<Path, std::vector<Path>, PathGreater> B;
    std::set<std::vector<int>> inB;

    // Step 2: Iteratively find A[1] ... A[K-1]
    for (int k = 1; k < K; ++k) {
        const Path& prevPath = A[k - 1];
        double rootCost = 0.0;

        for (size_t i = 0; i + 1 < prevPath.nodes.size(); ++i) {
            int spurNode = prevPath.nodes[i];
            std::vector<int> rootPath(prevPath.nodes.begin(), prevPath.nodes.begin() + i + 1);

            // Block edges that share the same rootPath in previously confirmed paths
            for (const auto& p : A) {
                if (p.nodes.size() > i + 1 &&
                    std::equal(rootPath.begin(), rootPath.end(), p.nodes.begin())) {
                    blockedEdges.insert({p.nodes[i], p.nodes[i + 1]});
                }
            }

            // Block rootPath nodes (except spurNode) to guarantee loopless paths
            for (size_t r = 0; r < i; ++r) {
                blockedNodes[rootPath[r]] = true;
            }

            Path spurPath = constrainedDijkstra(g, spurNode, target, blockedNodes, blockedEdges);

            if (!spurPath.nodes.empty()) {
                Path totalPath;
                totalPath.nodes = rootPath;
                totalPath.nodes.insert(totalPath.nodes.end(),
                                       spurPath.nodes.begin() + 1, spurPath.nodes.end());
                totalPath.cost = rootCost + spurPath.cost;

                if (inB.insert(totalPath.nodes).second) {
                    B.push(std::move(totalPath));
                }
            }

            // Reset constraints and advance rootCost for the next spur node
            for (size_t r = 0; r < i; ++r) blockedNodes[rootPath[r]] = false;
            blockedEdges.clear();
            rootCost += getEdgeWeight(g, prevPath.nodes[i], prevPath.nodes[i + 1]);
        }

        if (B.empty()) break;
        A.push_back(B.top());
        B.pop();
    }

    return A;
}