#pragma once
#include "yen.hpp"
#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>

inline bool approxEq(double a, double b) { return std::abs(a - b) < 1e-6; }

inline void printResult(const std::string& name, const std::string& input,
                        const std::string& expected, const std::string& actual, bool pass) {
    std::cout << (pass ? "[PASS] " : "[FAIL] ") << name << "\n"
              << "       Input:    " << input << "\n"
              << "       Expected: " << expected << "\n"
              << "       Actual:   " << actual << "\n\n";
}

inline void runAllTests() {
    int passed = 0;
    const int total = 6;

    // Test 1: Single unique path when K > 1
    {
        Graph g;
        int a = g.addNode("A"), b = g.addNode("B"), c = g.addNode("C");
        g.addEdge(a, b, 5); g.addEdge(b, c, 7);
        auto res = yenKShortestPaths(g, a, c, 3);
        bool ok = (res.size() == 1 && approxEq(res[0].cost, 12.0));
        if (ok) passed++;
        printResult("1. Single Unique Path", "A->B(5)->C(7), K=3",
                    "1 path [cost 12]",
                    std::to_string(res.size()) + " path(s) [cost " +
                    (res.empty() ? "none" : std::to_string((int)res[0].cost)) + "]", ok);
    }

    // Test 2: Diamond graph with 3 distinct paths
    {
        Graph g;
        int s = g.addNode("S"), a = g.addNode("A"), b = g.addNode("B"), t = g.addNode("T");
        g.addEdge(s, a, 2); g.addEdge(a, t, 5); // cost 7
        g.addEdge(s, b, 3); g.addEdge(b, t, 2); // cost 5
        g.addEdge(a, b, 1);                     // S->A->B->T cost 5
        auto res = yenKShortestPaths(g, s, t, 3);
        bool ok = (res.size() == 3 && approxEq(res[0].cost, 5.0) &&
                   approxEq(res[1].cost, 5.0) && approxEq(res[2].cost, 7.0));
        if (ok) passed++;
        printResult("2. Diamond Graph", "S-A-B-T with diagonal A->B(1), K=3",
                    "3 paths [costs 5, 5, 7]",
                    std::to_string(res.size()) + " paths [costs " +
                    std::to_string((int)res[0].cost) + ", " +
                    std::to_string((int)res[1].cost) + ", " +
                    std::to_string((int)res[2].cost) + "]", ok);
    }

    // Test 3: Graph with cheap cycle (must remain loopless)
    {
        Graph g;
        int a = g.addNode("A"), b = g.addNode("B"), c = g.addNode("C");
        g.addEdge(a, b, 1); g.addEdge(b, a, 1); // cheap cycle
        g.addEdge(b, c, 1); g.addEdge(a, c, 10);
        auto res = yenKShortestPaths(g, a, c, 3);
        bool ok = (res.size() == 2 && approxEq(res[0].cost, 2.0) && approxEq(res[1].cost, 10.0));
        if (ok) passed++;
        printResult("3. Cycle Avoidance (Loopless)", "A<->B(1), B->C(1), A->C(10), K=3",
                    "2 loopless paths [costs 2, 10]",
                    std::to_string(res.size()) + " paths [costs " +
                    std::to_string((int)res[0].cost) + ", " +
                    std::to_string((int)res[1].cost) + "]", ok);
    }

    // Test 4: Disconnected origin and destination
    {
        Graph g;
        int a = g.addNode("A"), b = g.addNode("B"), c = g.addNode("C");
        g.addEdge(a, b, 4);
        auto res = yenKShortestPaths(g, a, c, 3);
        bool ok = res.empty();
        if (ok) passed++;
        printResult("4. Disconnected Graph", "A->B(4), isolated C, query A->C",
                    "0 paths", std::to_string(res.size()) + " paths", ok);
    }

    // Test 5: Classic 6-node Yen benchmark graph (C->D->E->F->G->H)
    {
        Graph g;
        int c = g.addNode("C"), d = g.addNode("D"), e = g.addNode("E"),
            f = g.addNode("F"), gNode = g.addNode("G"), h = g.addNode("H");
        g.addEdge(c, d, 3); g.addEdge(c, e, 2);
        g.addEdge(d, f, 4); g.addEdge(e, d, 1); g.addEdge(e, f, 2); g.addEdge(e, gNode, 3);
        g.addEdge(f, gNode, 2); g.addEdge(f, h, 1);
        g.addEdge(gNode, h, 2);
        auto res = yenKShortestPaths(g, c, h, 3);
        // Expected: C-E-F-H (5), C-E-G-H (7), C-D-F-H (8)
        bool ok = (res.size() == 3 && approxEq(res[0].cost, 5.0) &&
                   approxEq(res[1].cost, 7.0) && approxEq(res[2].cost, 8.0));
        if (ok) passed++;
        printResult("5. Classic Yen 6-Node Graph", "C->H, K=3",
                    "3 paths [costs 5, 7, 8]",
                    std::to_string(res.size()) + " paths [costs " +
                    std::to_string((int)res[0].cost) + ", " +
                    std::to_string((int)res[1].cost) + ", " +
                    std::to_string((int)res[2].cost) + "]", ok);
    }

    // Test 6: Equal-weight tie-breaking
    {
        Graph g;
        int s = g.addNode("S"), a = g.addNode("A"), b = g.addNode("B"), t = g.addNode("T");
        g.addEdge(s, a, 5); g.addEdge(a, t, 5);
        g.addEdge(s, b, 5); g.addEdge(b, t, 5);
        auto res = yenKShortestPaths(g, s, t, 2);
        bool ok = (res.size() == 2 && approxEq(res[0].cost, 10.0) &&
                   approxEq(res[1].cost, 10.0) && res[0].nodes != res[1].nodes);
        if (ok) passed++;
        printResult("6. Equal-Weight Tie-Breaking", "Two distinct S->T paths of cost 10, K=2",
                    "2 distinct paths [cost 10, 10]",
                    std::to_string(res.size()) + " distinct paths", ok);
    }

    std::cout << "Summary: " << passed << "/" << total << " correctness tests passed.\n";
}