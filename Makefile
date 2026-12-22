# WordHunt Makefile (portable: works with MinGW mingw32-make or GNU make)
CXX      ?= g++
CXXFLAGS ?= -std=c++14 -O2 -Wall -Isrc
CORE      = src/wordle.cpp src/dynamic_array.cpp src/trie.cpp \
            src/bitset_index.cpp src/dataset.cpp

# psapi is only needed/available on Windows (peak-RSS reporting)
ifeq ($(OS),Windows_NT)
  BENCH_LIBS = -lpsapi
  EXE = .exe
else
  BENCH_LIBS =
  EXE =
endif

all: wordhunt$(EXE) benchmark$(EXE) generate_words$(EXE) plot_svg$(EXE)

wordhunt$(EXE): $(CORE) src/main.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@

benchmark$(EXE): $(CORE) benchmarks/benchmark.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@ $(BENCH_LIBS)

generate_words$(EXE): data_scripts/generate_words.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@

plot_svg$(EXE): benchmarks/plot_svg.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@

clean:
	rm -f wordhunt$(EXE) benchmark$(EXE) generate_words$(EXE) plot_svg$(EXE)

.PHONY: all clean
