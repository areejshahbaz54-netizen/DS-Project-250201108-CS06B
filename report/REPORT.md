# WordHunt — Technical Report

**209111 Data Structures · Semester Project · Fall 2026**

| | | | |
|---|---|---|---|
| **Student** | `Areej Shahbaz` | **Reg. No** | `250201108` |
| **Section** | `CS6B` | **GitHub** | `https://github.com/areejshahbaz54-netizen/DS-Project-250201108-CS06B` |

> The print-ready version with embedded plots is **[`report.html`](report.html)**
> (open in a browser → Ctrl+P → *Save as PDF* to produce the 1–5 page submission PDF).

---

## Section 1 — Problem Formulation

**Motivation.** Wordle, spell-checkers and constrained word search all repeatedly
ask: *given partial positional knowledge of a hidden word, which dictionary words
are still possible, and what is the best next guess?* On a large dictionary this
is a real data-structures problem — a naive scan is simple but slow; the right
index turns each query from milliseconds into microseconds.

**Formal definition.** Dictionary `D` of `N` words of length `L = 5` over
`Σ = {a..z}`. A query is `C = (G, Y, A)`: `G` = required green letters per
position; `Y` = (letter, forbidden-position) yellow pairs; `A` = absent grey
letters. Output: the candidate set `{ w ∈ D : matches(w, C) }`, its size, and the
best next guess (max positional-frequency information score). Operations:
pattern-filter / candidate-count, best-guess, insert, delete.

**Dataset.** One lowercase 5-letter word per line, **120,000 words**, benchmarked
at `N = 10k, 25k, 50k, 100k`. Deterministically generated (see Section 6).

## Section 2 — Theoretical Complexity Analysis

`N` words, `L = 5`, `Σ = 26`, `K` candidates, `w = 64` (machine word).

| Structure | Operation | Best | Average | Worst | Space |
|-----------|-----------|------|---------|-------|-------|
| **Dynamic Array** | Query | Θ(N·L) | Θ(N·L) | Θ(N·L) | Θ(N·L) |
| | Insert | Θ(1) | Θ(1) amort. | Θ(N) resize | |
| | Delete | Θ(1) | Θ(N) | Θ(N) | |
| **Trie** | Query | Θ(L) | Θ(P·L)\* | Θ(N·L) | O(nodes·Σ) |
| | Insert | Θ(L) | Θ(L) | Θ(L) | |
| | Delete | Θ(L) | Θ(L) | Θ(L) | |
| **Bitset Index** | Query (count) | Θ(N/w) | Θ(N/w) | Θ(N/w) | Θ(Σ·L·N/w) |
| | Query (filter) | Θ(N/w + K) | Θ(N/w + K) | Θ(N/w + K) | |
| | Insert / Delete | Θ(L) / Θ(1)† | Θ(L) / Θ(N) | Θ(N·ΣL/w) / Θ(N) | |

\* `P` = nodes left after green/absent pruning (strongest when clues are selective).
† Bitset delete is O(1) once the row is found, but the membership scan to find it
is O(N).

**Takeaway:** only the Bitset Index drops the per-character `L` factor and divides
`N` by the 64-bit word width, so it is the same linear class as the array but with
a ~64× smaller constant and no character comparisons. The Trie is the only
structure with sub-linear **Θ(L) delete**.

## Section 3 — System Architecture & Implementation Details

- **Shared core (`wordle.cpp`).** One `matches(word, C)` used by all three →
  identical problem. `feedback()` is the standard two-pass colouring (duplicate-safe).
  A `correctness_test` fires 3,000 random queries and asserts the three structures
  agree exactly.
- **Dynamic Array.** Raw `std::string*` buffer + size/capacity; **capacity doubling**
  on growth; delete via linear search + **swap-and-pop**. Rule-of-five move semantics
  (copy deleted) prevent a double-free of the raw buffer.
- **Trie.** Nodes own `TrieNode* children[26]` + `endCount`. Query = guided DFS with
  **depth = position**: green → follow one child; absent letters → skip the subtree;
  yellow/present verified at the leaf. Delete prunes empty nodes bottom-up.
- **Bitset Index.** Hand-written `Bitset` (64-bit words) per `(position, letter)` plus
  `letterAny[letter]`. Query = set algebra: green/present → `AND`,
  yellow/absent → `AND-NOT`. `AND`, `AND-NOT`, `popcount`, lowest-set-bit iteration all
  hand-coded. No hash collisions (direct bit addressing); **lazy delete** via an
  `active` bitset; capacity doubling on insert.
- **Edge cases:** duplicate letters, empty candidate set, deleting an absent word,
  10k+ inserts triggering growth, Windows CRLF trimming.

## Section 4 — Experimental Setup & Empirical Benchmarks

**Hardware/OS:** Intel Core i7-9850H @ 2.60 GHz, 32 GB RAM, Windows 11 Pro (26300).
**Compiler:** g++ (MinGW) 6.3.0, `-std=c++14 -O2`. **Timing:**
`QueryPerformanceCounter`. **Memory:** analytic `memoryBytes()` + OS peak working set
(`psapi`). **Workload per (structure, N):** 250 queries (×3) + 7,750 inserts +
2,000 deletes = **10,000 mixed operations**; queries from simulated Wordle games.

| Structure | N | Query µs | Throughput q/s | Insert µs | Delete µs | Build ms | Mem MB |
|-----------|---|---------:|---------------:|----------:|----------:|---------:|-------:|
| DynamicArray | 10k | 545.5 | 1,833 | 0.49 | 167.0 | 4.5 | 0.43 |
| Trie | 10k | 649.3 | 1,540 | 1.00 | 3.28 | 9.0 | 2.50 |
| **BitsetIndex** | 10k | **14.5** | **69,168** | 0.31 | 229.7 | 2.7 | 0.74 |
| DynamicArray | 25k | 1,413.3 | 708 | 0.14 | 467.7 | 9.0 | 0.89 |
| Trie | 25k | 2,200.4 | 454 | 0.95 | 2.37 | 34.8 | 5.43 |
| **BitsetIndex** | 25k | **25.7** | **38,942** | 0.13 | 474.3 | 6.7 | 1.51 |
| DynamicArray | 50k | 2,545.6 | 393 | 0.12 | 665.6 | 17.0 | 1.79 |
| Trie | 50k | 3,220.5 | 311 | 0.98 | 1.88 | 37.0 | 9.76 |
| **BitsetIndex** | 50k | **49.1** | **20,357** | 0.12 | 1,080.8 | 11.8 | 3.01 |
| DynamicArray | 100k | 6,492.8 | 154 | **0.12** | 1,314.3 | 43.5 | **3.57** |
| Trie | 100k | 4,535.7 | 220 | 1.32 | **2.78** | 85.1 | 17.39 |
| **BitsetIndex** | 100k | **175.5** | **5,699** | 0.27 | 2,246.8 | 42.4 | 6.03 |

![Query time vs N](plot_query_time.svg)
![Throughput vs N](plot_throughput.svg)
![Memory vs N](plot_memory.svg)
![Build time vs N](plot_build_time.svg)

**Histogram view (per-structure comparison)** — same data as grouped bars per N:

![Query time histogram](plot_hist_query.svg)
![Memory histogram](plot_hist_memory.svg)

## Section 5 — Comparative Verdict & Trade-off Analysis

- **BEST — Bitset Index.** Query-dominated workload; **175 µs at 100k** vs 6,493 µs
  (array) and 4,536 µs (trie) → **≈37× / ≈26× faster**, **5,699 q/s**, 6 MB memory,
  fastest build. Winner for an interactive solver.
- **WORST (primary metric) — Dynamic Array.** Linear scan scales `Θ(N·L)`; throughput
  falls to **154 q/s at 100k**. But it is the **most memory-efficient** (3.6 MB) with
  the cheapest insert — fine as a small-`N` / write-heavy baseline.
- **Trie — middle ground.** Actually *slower than the array at 10k–50k* (pruning only
  helps on green/absent clues; otherwise most of the tree is visited) and overtakes it
  only at 100k. Its real win is **Θ(L) ≈ 2.8 µs delete** (~500× faster) and the
  largest memory cost (17 MB, 26 pointers/node).

**Crossover thresholds:** Trie overtakes Array on query between **N ≈ 50k–100k**;
Bitset Index is fastest at **every** size (no crossover); in a **delete-heavy**
workload the Trie wins at any N.

**Rule of thumb:** *query-heavy → Bitset Index · memory-tight / write-only →
Dynamic Array · delete-heavy or prefix queries → Trie.*

## Section 6 — Conclusion & AI / Reference Declaration

**Conclusion.** Three implementations of one problem make the Big-O vs real-systems
gap concrete: all share a roughly linear query class on paper, yet the Bitset Index
is ~37× faster in practice because constant factors, word-level parallelism and memory
access dominate at scale, while the Trie's pruning helps only when clues are selective.

**Dataset declaration.** Real 5-letter English words (~15k) fall below the 50k+ mandate,
so the dictionary is a **deterministic synthetic set** (seeded real words + pronounceable
tokens) built by `generate_words.cpp`. Duplicate-letter handling uses the simplified
Wordle model.

**Tools / references.** C++14, g++ (MinGW) 6.3.0. No third-party libraries for the data
structures, benchmarking or plotting (SVG charts are hand-generated in C++).
`__builtin_popcountll`, `psapi` and `QueryPerformanceCounter` are used for popcount and
measurement only. AI assistance (Anthropic Claude) helped scaffold boilerplate and draft
this report; all data-structure logic is understood by the author for the live viva.
*(Edit this declaration to match your own usage before submitting.)*
