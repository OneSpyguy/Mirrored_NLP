CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra

SRC = src/tokenizer/tokenizer.cpp src/bayes/frequency_map.cpp src/bayes/bayes.cpp \
      src/markov/MarkovChain.cpp src/detector/CorpusLoader.cpp src/detector/Detector.cpp
HEADERS = $(wildcard src/*/*.hpp src/*/*.h)

all: mirrored_nlp tests_runner

mirrored_nlp: src/main.cpp $(SRC) $(HEADERS)
	$(CXX) $(CXXFLAGS) src/main.cpp $(SRC) -o $@

tests_runner: tests/test_main.cpp $(SRC) $(HEADERS)
	$(CXX) $(CXXFLAGS) tests/test_main.cpp $(SRC) -o $@

test: tests_runner
	./tests_runner

demo: mirrored_nlp
	./mirrored_nlp --evaluate data/sample/source data/sample/suspicious

bench: mirrored_nlp
	./mirrored_nlp --benchmark
	python3 scripts/plot_results.py results/timing.csv --outdir results --scores results/scores.csv

clean:
	rm -f mirrored_nlp tests_runner mirrored_nlp.exe tests_runner.exe

.PHONY: all test demo bench clean
