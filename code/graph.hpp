#pragma once
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct Edge {
    int to;
    double weight;
};

struct Airport {
    std::string iata;
    std::string name;
    double lat = 0.0;
    double lon = 0.0;
};

class Graph {
public:
    std::vector<Airport> airports;
    std::vector<std::vector<Edge>> adj;
    std::unordered_map<std::string, int> iataToId;

    int addNode(const std::string& code, const std::string& name = "",
                double lat = 0.0, double lon = 0.0) {
        auto it = iataToId.find(code);
        if (it != iataToId.end()) return it->second;
        int id = static_cast<int>(airports.size());
        airports.push_back({code, name, lat, lon});
        adj.emplace_back();
        iataToId[code] = id;
        return id;
    }

    void addEdge(int u, int v, double weight) {
        if (u < 0 || v < 0 || u >= (int)adj.size() || v >= (int)adj.size()) return;
        adj[u].push_back({v, weight});
    }

    int numNodes() const { return static_cast<int>(airports.size()); }

    static double haversineKm(double lat1, double lon1, double lat2, double lon2) {
        constexpr double R = 6371.0;
        constexpr double DEG2RAD = 3.14159265358979323846 / 180.0;
        double dLat = (lat2 - lat1) * DEG2RAD;
        double dLon = (lon2 - lon1) * DEG2RAD;
        double a = std::sin(dLat / 2) * std::sin(dLat / 2) +
                   std::cos(lat1 * DEG2RAD) * std::cos(lat2 * DEG2RAD) *
                   std::sin(dLon / 2) * std::sin(dLon / 2);
        return R * 2.0 * std::atan2(std::sqrt(a), std::sqrt(1.0 - a));
    }

    bool loadOpenFlights(const std::string& airportsFile, const std::string& routesFile) {
        std::ifstream af(airportsFile);
        if (!af.is_open()) return false;

        std::string line;
        while (std::getline(af, line)) {
            auto cols = parseCSVLine(line);
            if (cols.size() < 8) continue;
            std::string iata = cols[4];
            if (iata.empty() || iata == "\\N") continue;
            try {
                double lat = std::stod(cols[6]);
                double lon = std::stod(cols[7]);
                addNode(iata, cols[1], lat, lon);
            } catch (...) {
                continue;
            }
        }

        std::ifstream rf(routesFile);
        if (!rf.is_open()) return false;

        // Deduplicate parallel routes between the same airport pair
        std::unordered_set<long long> seenEdges;
        while (std::getline(rf, line)) {
            auto cols = parseCSVLine(line);
            if (cols.size() < 5) continue;
            auto itU = iataToId.find(cols[2]);
            auto itV = iataToId.find(cols[4]);
            if (itU == iataToId.end() || itV == iataToId.end()) continue;
            int u = itU->second, v = itV->second;
            if (u == v) continue;

            long long key = (static_cast<long long>(u) << 32) | static_cast<unsigned int>(v);
            if (!seenEdges.insert(key).second) continue;

            double dist = haversineKm(airports[u].lat, airports[u].lon,
                                      airports[v].lat, airports[v].lon);
            addEdge(u, v, dist);
        }
        return true;
    }

    // Extracts the top-N busiest airports (by out-degree) for V-scaling benchmarks
    Graph topBusiestSubgraph(int maxNodes) const {
        std::vector<int> order(numNodes());
        for (int i = 0; i < numNodes(); ++i) order[i] = i;
        std::sort(order.begin(), order.end(), [&](int a, int b) {
            return adj[a].size() > adj[b].size();
        });

        int limit = std::min(maxNodes, numNodes());
        Graph sub;
        std::unordered_map<int, int> oldToNew;
        for (int i = 0; i < limit; ++i) {
            int oldId = order[i];
            const auto& ap = airports[oldId];
            oldToNew[oldId] = sub.addNode(ap.iata, ap.name, ap.lat, ap.lon);
        }
        for (int i = 0; i < limit; ++i) {
            int oldU = order[i];
            int newU = oldToNew[oldU];
            for (const auto& e : adj[oldU]) {
                auto it = oldToNew.find(e.to);
                if (it != oldToNew.end()) {
                    sub.addEdge(newU, it->second, e.weight);
                }
            }
        }
        return sub;
    }

private:
    static std::vector<std::string> parseCSVLine(const std::string& line) {
        std::vector<std::string> fields;
        std::string cur;
        bool inQuotes = false;
        for (char c : line) {
            if (c == '"') {
                inQuotes = !inQuotes;
            } else if (c == ',' && !inQuotes) {
                fields.push_back(cur);
                cur.clear();
            } else {
                cur.push_back(c);
            }
        }
        fields.push_back(cur);
        return fields;
    }
};