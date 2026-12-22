# WordHunt — Wordle Solver & Pattern-Constrained Word Search Engine

**209111 – Data Structures · Semester Project (Fall 2026)**

> Student: `Areej Shahbaz` · Reg. No: `250201108` · Section: `CS6B`
> GitHub: `https://github.com/areejshahbaz54-netizen/DS-Project-250201108-CS06B`

WordHunt finds **all words that match Wordle-style clues** (green / yellow / grey
letters) over a dictionary of **120,000 five-letter words**, and suggests the
**best next guess**. The exact same problem is solved by **three data structures
implemented from scratch in C++**, and benchmarked head-to-head across
`N = 10k, 25k, 50k, 100k` so we can conclude *which structure is best, which is
worst, and why*.

---

## 1. Problem statement

Given a set of accumulated Wordle clues:

| Clue | Meaning |
|------|---------|
| **Green** `g` at position *i* | the word **must** have letter `g` at position *i* |
| **Yellow** `y` (not at *i*) | the word **must contain** `y`, but **not** at position *i* |
| **Grey** `b` | the word **must not contain** `b` (unless required elsewhere) |

the engine must return every dictionary word consistent with the clues
(*pattern filter* / *candidate count*), recommend the most informative next
guess, and support **insert / delete** of words — all benchmarked for time
(ms / µs) and memory (MB).

## 2. Data structures compared (all from scratch — no `std::map`/`set`/`bitset`)

| # | Structure | Role | Core idea |
|---|-----------|------|-----------|
| 1 | **Dynamic Array** | Baseline | Raw heap buffer with capacity-doubling growth; **linear scan** filter, `O(N·L)` per query |
| 2 | **Trie** | Intermediate | 26-way child-pointer nodes; **branch pruning** on green/absent clues during a guided DFS |
| 3 | **Bitset Index** | Optimised | Hand-rolled 64-bit bitsets per `(position,letter)`; a query is a few **AND / AND-NOT** operations |

Standard containers are used only for auxiliary I/O (reading the word file).

## 3. Summary benchmark table (N = 100,000)

| Structure | Query (µs) | Throughput (q/s) | Insert (µs) | Delete (µs) | Build (ms) | Memory (MB) |
|-----------|-----------:|-----------------:|------------:|------------:|-----------:|------------:|
| Dynamic Array | 6492.8 | 154 | **0.12** | 1314.3 | 43.5 | **3.57** |
| Trie | 4535.7 | 220 | 1.32 | **2.78** | 85.1 | 17.39 |
| **Bitset Index** | **175.5** | **5699** | 0.27 | 2246.8 | **42.4** | 6.03 |

**Verdict:** for the Wordle workload — which is **query-dominated** (filter the
candidate list, then score the best guess) — the **Bitset Index is the best**
(≈ **37× faster** queries than the array and **≈ 26× faster** than the trie at
100k). The **Dynamic Array is the worst for querying at scale** (slowest, and it
scales `O(N·L)`), though it wins on memory and insert cost. The Trie wins only on
**delete** (`O(L)`) and needs the most memory. Full analysis, plots and
crossover thresholds are in [`report/`](report/).

## 4. Build & run (Windows + MinGW g++)

```bat
:: 1) build all four executables
build.bat
::    (or:  mingw32-make      or      cmake -B build && cmake --build build)

:: 2) generate the 120k-word dataset (reproducible, fixed seed)
generate_words.exe --count 120000 --out data\words_full.txt

:: 3) run the automated benchmark -> benchmarks\results\benchmark_results.csv
benchmark.exe

:: 4) render the plots (SVG, no external libraries)
plot_svg.exe

:: 5) interactive solver (live viva demo)
wordhunt.exe

:: 6) correctness check (all 3 structures must agree)
g++ -std=c++14 -O2 -Isrc src\wordle.cpp src\dynamic_array.cpp src\trie.cpp ^
    src\bitset_index.cpp src\dataset.cpp tests\correctness_test.cpp -o correctness_test.exe
correctness_test.exe
```

### Using the interactive solver
```
Choose: 1                 (load data\words_full.txt)
Choose: 2                 (enter clues)
  GREEN pattern:  c.a..    -> 'c' at pos 0, 'a' at pos 2, rest unknown
  YELLOW:         r1       -> 'r' is in the word but NOT at position 1
  GREY letters:   tson     -> none of t,s,o,n appear
  -> prints candidate counts from all 3 structures (cross-checked) + best guess
```

## 5. Repository structure

```
.
├── src/                 # from-scratch data structures + CLI driver
│   ├── wordle.{h,cpp}        # shared clue model, feedback, matcher, best-guess
│   ├── dynamic_array.{h,cpp} # DS1 baseline
│   ├── trie.{h,cpp}          # DS2 intermediate
│   ├── bitset_index.{h,cpp}  # DS3 optimised
│   ├── dataset.{h,cpp}       # word-file loader (auxiliary I/O)
│   └── main.cpp              # interactive CLI
├── data_scripts/
│   └── generate_words.cpp    # reproducible dataset generator
├── benchmarks/
│   ├── benchmark.cpp         # stress benchmark + CSV export
│   ├── plot_svg.cpp          # CSV -> SVG charts (no deps)
│   └── results/              # benchmark_results.csv + plots
├── tests/
│   └── correctness_test.cpp  # proves the 3 structures agree exactly
├── report/                   # technical report (HTML -> PDF) + plots
├── data/                     # sample_words.txt (full file is .gitignored)
├── build.bat / Makefile / CMakeLists.txt
└── README.md
```

## 6. Notes / honesty declaration

The bulk dictionary is **synthetically generated** pronounceable 5-letter tokens
(seeded with real English words) because fewer than ~15k real 5-letter English
words exist — far below the 50k+ mandate. Generation is deterministic (fixed
seed). Duplicate-letter clue handling uses the common simplified Wordle model.
See Section 6 of the technical report for the full declaration.
