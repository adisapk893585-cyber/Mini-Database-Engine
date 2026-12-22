CXX ?= g++
FLAGS = -std=c++17 -Wall -Wextra
SOURCES = $(wildcard src/*.cpp)
HEADERS = $(wildcard src/*.h)
LIBRARY = $(filter-out src/main.cpp,$(SOURCES))

MiniDB: $(SOURCES) $(HEADERS)
	$(CXX) $(FLAGS) -O2 $(SOURCES) -o $@

# Sanitizers turn hidden memory errors into visible test failures
run_tests: tests/test_minidb.cpp $(LIBRARY) $(HEADERS)
	$(CXX) $(FLAGS) -g -O1 -fsanitize=address,undefined $< $(LIBRARY) -o $@

run_bench: bench/bench.cpp $(LIBRARY) $(HEADERS)
	$(CXX) $(FLAGS) -O2 $< $(LIBRARY) -o $@

test: run_tests MiniDB
	./run_tests
	python3 tests/test_crash.py ./MiniDB

bench: run_bench
	./run_bench

clean:
	rm -f MiniDB run_tests run_bench

.PHONY: test bench clean
