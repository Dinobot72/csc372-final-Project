CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra

all: flight_finder

flight_finder: main.cpp graph.hpp yen.hpp tests.hpp
	$(CXX) $(CXXFLAGS) main.cpp -o flight_finder

clean:
	rm -f flight_finder bench_k.csv bench_v.csv