#include "graph.hpp"
#include "tests.hpp"
#include "yen.hpp"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

void runQuery(const Graph& g, const std::string& srcCode,
              const std::string& dstCode, int K) {
    auto itS = g.iataToId.find(srcCode);
    auto itD = g.iataToId.find(dstCode);
    if (itS == g.iataToId.end() || itD == g.iataToId.end()) {
        std::cerr << "Error: Unknown airport IATA code.\n";
        return;
    }

    auto paths = yenKShortestPaths(g, itS->second, itD->second, K);
    if (paths.empty()) {
        std::cout << "No route found from " << srcCode << " to " << dstCode << ".\n";
        return;
    }

    std::cout << "Top " << paths.size() << " loopless routes from "
              << srcCode << " to " << dstCode << ":\n";
    for (size_t i = 0; i < paths.size(); ++i) {
        int stops = static_cast<int>(paths[i].nodes.size()) - 2;
        std::cout << "  " << (i + 1) << ". ";
        for (size_t j = 0; j < paths[i].nodes.size(); ++j) {
            if (j > 0) std::cout << " -> ";
            std::cout << g.airports[paths[i].nodes[j]].iata;
        }
        std::cout << "  |  " << std::fixed << std::setprecision(1)
                  << paths[i].cost << " km (" << stops << " layover"
                  << (stops == 1 ? "" : "s") << ")\n";
    }
}

void runBenchmarks(const Graph& fullGraph) {
    // Benchmark 1: Vary K on the full airport graph
    int src = fullGraph.iataToId.at("DEN");
    int dst = fullGraph.iataToId.at("JFK");
    std::ofstream fk("bench_k.csv");
    fk << "K,time_ms\n";
    for (int K : {1, 5, 10, 20, 35, 50, 75, 100}) {
        auto t0 = std::chrono::high_resolution_clock::now();
        yenKShortestPaths(fullGraph, src, dst, K);
        auto t1 = std::chrono::high_resolution_clock::now();
        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        fk << K << "," << ms << "\n";
    }

    // Benchmark 2: Vary V (subgraph size) with fixed K = 15
    std::ofstream fv("bench_v.csv");
    fv << "V,E,time_ms\n";
    for (int V : {200, 500, 1000, 1500, 2000, 2500, 3000}) {
        Graph sub = fullGraph.topBusiestSubgraph(V);
        if (!sub.iataToId.count("DEN") || !sub.iataToId.count("JFK")) continue;
        size_t edges = 0;
        for (const auto& list : sub.adj) edges += list.size();

        auto t0 = std::chrono::high_resolution_clock::now();
        yenKShortestPaths(sub, sub.iataToId.at("DEN"), sub.iataToId.at("JFK"), 15);
        auto t1 = std::chrono::high_resolution_clock::now();
        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        fv << sub.numNodes() << "," << edges << "," << ms << "\n";
    }
    std::cout << "Wrote bench_k.csv and bench_v.csv\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage:\n"
                  << "  ./flight_finder --test\n"
                  << "  ./flight_finder -q <SRC_IATA> <DST_IATA> <K>\n"
                  << "  ./flight_finder --bench\n";
        return 0;
    }

    std::string mode = argv[1];
    if (mode == "--test") {
        runAllTests();
        return 0;
    }

    Graph g;
    if (!g.loadOpenFlights("data/airports.dat", "data/routes.dat")) {
        std::cerr << "Error: Could not load data/airports.dat or data/routes.dat\n";
        return 1;
    }

    if (mode == "-q" && argc == 5) {
        runQuery(g, argv[2], argv[3], std::stoi(argv[4]));
    } else if (mode == "--bench") {
        runBenchmarks(g);
    } else {
        std::cerr << "Invalid arguments.\n";
        return 1;
    }
    return 0;
}