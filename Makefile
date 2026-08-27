CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall

SRC = src/HashTable.cpp src/Cache.cpp

all: cachecraft

cachecraft: src/main.cpp $(SRC)
	$(CXX) $(CXXFLAGS) -o cachecraft src/main.cpp $(SRC)

test: tests/test_cache.cpp $(SRC)
	$(CXX) $(CXXFLAGS) -o test_cache tests/test_cache.cpp $(SRC)
	./test_cache

benchmark: benchmark/benchmark.cpp $(SRC)
	$(CXX) $(CXXFLAGS) -o benchmark_run benchmark/benchmark.cpp $(SRC)
	./benchmark_run

clean:
	rm -f cachecraft test_cache benchmark_run

.PHONY: all test benchmark clean
