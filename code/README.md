# CS 372 Final Project — Flight Layover Finder (Yen's Algorithm)

**Authors:** Dylan Regan & Sean Seurer  
**Algorithm:** Yen's Algorithm ($k$-shortest loopless paths)  
**Language:** C++17 (standard library only, no external dependencies)

## Overview
This command-line application loads a weighted directed graph of real-world airport routes from the OpenFlights dataset (edge weights computed via Haversine great-circle distance in kilometers) and uses Yen's Algorithm with a constrained Dijkstra subroutine to find the top $k$ shortest loopless multi-leg flight paths between any two airports.

## Directory Structure
```text
code/
├── main.cpp        # CLI entry point (--test, -q, --bench)
├── graph.hpp       # Directed weighted graph, Haversine distance, OpenFlights CSV loader
├── yen.hpp         # Constrained Dijkstra subroutine and Yen's Algorithm
├── tests.hpp       # 6 automated correctness tests
├── Makefile        # Build and clean rules
├── README.md       # Build and usage instructions
└── data/
    ├── airports.dat
    └── routes.dat