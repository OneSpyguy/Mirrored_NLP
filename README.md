# Mirrored NLP: Plagiarism Detection with a Markov Chain and Naive Bayes

COP 3530 Project 3. This program checks whether a document reuses text from a source corpus. It runs two algorithms on the same tokens and compares their accuracy and speed:

| | Markov chain | Naive Bayes |
|---|---|---|
| Looks at | **word order**: which word follows which | **word frequency**: which words appear, and how often |
| Data structure | directed, weighted graph stored as an adjacency map (`unordered_map<string, unordered_map<string,int>>`) | two hash-table frequency maps (`unordered_map<string,int>`), one per class |
| Trained on | source documents | source + labelled plagiarized documents vs. labelled original documents |
| Score | share of the document's word pairs that are already edges in the source graph | log P(plagiarized \| doc) vs. log P(original \| doc), Laplace-smoothed |

The data comes from the **PAN-PC-11** plagiarism corpus (Webis). A small sample in the same layout is included in `data/sample/`, so everything runs without downloading anything.

## Requirements

- A C++17 compiler: g++ 8+ (MinGW/MSYS2 on Windows), clang 7+, or MSVC 2019+
- Optional: `make` or CMake 3.16+
- Optional, for graphs: Python 3 with matplotlib (`pip install matplotlib`)

## Build

**With make** (Linux, macOS, or MSYS2/MinGW on Windows):
```bash
make            # builds mirrored_nlp and tests_runner
make test       # runs the unit tests
```

**With CMake** (any platform, including Visual Studio and CLion):
```bash
cmake -S . -B build
cmake --build build --config Release
```

**With g++ directly:**
```bash
g++ -std=c++17 -O2 src/main.cpp src/tokenizer/tokenizer.cpp src/bayes/frequency_map.cpp src/bayes/bayes.cpp src/markov/MarkovChain.cpp src/detector/CorpusLoader.cpp src/detector/Detector.cpp -o mirrored_nlp
```

Run all commands from the repository root, because the sample-data paths are relative to it.

## Run

### Interactive menu
```bash
./mirrored_nlp
```
```
1.) Train algorithms (source folder + optional labelled suspicious folder)
2.) Check a document
3.) Check an input (typed text)
4.) Evaluate both algorithms on a labelled corpus
5.) Run timing benchmark
6.) Show model statistics
0.) Exit
```
Quick demo: choose **1**, enter `data/sample/source` and then `data/sample/suspicious`. Next choose **2** and enter `data/sample/suspicious/suspicious-document00001.txt`, or choose **3** and paste a sentence from a source file. Both algorithms print their score and verdict.

### Evaluate both algorithms (accuracy, precision, recall, F1)
```bash
./mirrored_nlp --evaluate data/sample/source data/sample/suspicious
./mirrored_nlp --evaluate SOURCE_DIR SUSPICIOUS_DIR --max-docs 2000 --csv results/scores.csv
```
The labelled suspicious documents are split 50/50 within each class. Bayes learns from the training half, and the Markov threshold is tuned on that same half. Both algorithms are then scored on the held-out half.

### Timing benchmark and graphs
```bash
./mirrored_nlp --benchmark                    # 1,000 to 500,000 tokens (synthetic, Zipf-distributed)
./mirrored_nlp --benchmark --source DIR       # time on a real corpus instead
python scripts/plot_results.py results/timing.csv --outdir results --scores results/scores.csv
```
This writes `results/train_time.png`, `results/score_time.png` (one line per algorithm, log-log axes) and `results/coverage_by_document.png`.

### Using PAN-PC-11
Download the corpus from Webis (PAN-PC-11), then point the program at the external-detection folders:
```bash
./mirrored_nlp --evaluate pan-plagiarism-corpus-2011/external-detection-corpus/source-document \
                          pan-plagiarism-corpus-2011/external-detection-corpus/suspicious-document --max-docs 2000
```
Labels are read from the `.xml` file next to each suspicious document. If it contains `<feature name="plagiarism">`, the document is plagiarized. If the XML has no such entry, the document is original.

## Project layout
```
src/main.cpp                    menu + --evaluate / --benchmark modes
src/tokenizer/                  tokenize(), fetch_file(), fetch_input()
src/bayes/frequency_map.*       FreqMap: hash-table word counts
src/bayes/bayes.*               NaiveBayesEngine::log_score (log-sum + Laplace smoothing)
src/markov/MarkovChain.*        directed weighted word-transition graph
src/detector/CorpusLoader.*     loads .txt files + PAN-PC-11 XML labels
src/detector/Detector.*         runs both algorithms, metrics, train/test split, threshold tuning
src/detector/Benchmark.hpp      timing framework (std::chrono) -> CSV
tests/test_main.cpp             unit tests
scripts/plot_results.py         graphs from the benchmark CSV
data/sample/                    small corpus in PAN-PC-11 layout
```

## Team

| Member | GitHub | Main contributions |
|---|---|---|
| Gabriel | [OneSpyguy](https://github.com/OneSpyguy) | repository + issues setup, tokenizer, frequency map, Naive Bayes engine |
| Juan | [jrev189](https://github.com/jrev189) | Markov chain graph |
| Mark Szomstein | [markszomstein](https://github.com/markszomstein) | corpus loader, integration of both algorithms, evaluation, benchmark + graphs, tests, README |
