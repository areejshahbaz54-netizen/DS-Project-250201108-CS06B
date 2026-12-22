// benchmark.cpp
// =========================================================================
// Automated stress benchmark + CSV exporter (the "empirical rigor" deliverable)
//
// For each input size N in {10k, 25k, 50k, 100k} and each of the three
// from-scratch data structures it measures:
//   * build time (ms)         -- time to ingest N words
//   * estimated memory (MB)    -- analytic footprint of the structure
//   * peak process RSS (MB)    -- OS-reported peak working set (Windows)
//   * avg query time (us)      -- a "pattern filter" (candidate count)
//   * avg insert time (us)
//   * avg delete time (us)
//   * query throughput (ops/s)
//
// and runs a 10,000-operation mixed workload per (structure, N):
//   250 queries + 7750 inserts + 2000 deletes.
//
// Queries come from SIMULATED Wordle games: a random secret word is chosen, a
// couple of random guesses are played, and the resulting green/yellow/grey
// clues become the query -- realistic operational workload, not toy input.
//
// Output: benchmarks/results/benchmark_results.csv
// =========================================================================
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#if defined(_WIN32)
#include <direct.h>
#include <windows.h>
#include <psapi.h>
#define MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define MKDIR(p) mkdir(p, 0755)
#endif

#include "wordle.h"
#include "dataset.h"
#include "dynamic_array.h"
#include "trie.h"
#include "bitset_index.h"

static const long SIZES[] = {10000, 25000, 50000, 100000};
static const int  N_SIZES = 4;
static const int  N_QUERIES = 250;
static const int  QUERY_REPEAT = 3;     // repeat query batch for stable averages
static const int  N_INSERTS = 7750;
static const int  N_DELETES = 2000;     // 250 + 7750 + 2000 = 10,000 ops
static const unsigned SEED = 20261222u;

// High-resolution wall clock in seconds.  MinGW's high_resolution_clock is too
// coarse (~ms), so on Windows we use QueryPerformanceCounter directly.
static double nowSec() {
#if defined(_WIN32)
    LARGE_INTEGER freq, c;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&c);
    return static_cast<double>(c.QuadPart) / static_cast<double>(freq.QuadPart);
#else
    return std::chrono::duration<double>(
        std::chrono::high_resolution_clock::now().time_since_epoch()).count();
#endif
}

static double peakRssMB() {
#if defined(_WIN32)
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc)))
        return pmc.PeakWorkingSetSize / (1024.0 * 1024.0);
#endif
    return 0.0;
}

// Play a couple of random guesses against `secret` to accumulate clues.
static Constraints buildConstraints(const std::string& secret,
                                    const std::vector<std::string>& pool,
                                    std::mt19937& rng, int guesses = 2) {
    Constraints c(static_cast<int>(secret.size()));
    std::uniform_int_distribution<size_t> pick(0, pool.size() - 1);
    for (int g = 0; g < guesses; ++g) {
        const std::string& guess = pool[pick(rng)];
        c.addGuess(guess, feedback(secret, guess));
    }
    return c;
}

struct Row {
    std::string structure;
    long N;
    double buildMs, estMB, peakMB, queryUs, tput, insUs, delUs;
    long mixedOps;
    double avgCand;
};

// Generic measurement for one structure at one N (templated over the DS type).
template <typename DS>
Row benchOne(const std::string& name, const std::vector<std::string>& words,
             const std::vector<Constraints>& queries,
             const std::vector<std::string>& inserts,
             const std::vector<std::string>& deletes) {
    Row r;
    r.structure = name;
    r.N = static_cast<long>(words.size());

    // ---- build ---- //
    DS* ds = new DS(WORD_LEN);
    double t0 = nowSec();
    for (size_t i = 0; i < words.size(); ++i) ds->insert(words[i]);
    r.buildMs = (nowSec() - t0) * 1000.0;
    r.estMB = ds->memoryBytes() / (1024.0 * 1024.0);
    r.peakMB = peakRssMB();

    // ---- query (pattern filter -> candidate count), repeated for stability -- //
    t0 = nowSec();
    unsigned long long totalCand = 0;
    for (int rep = 0; rep < QUERY_REPEAT; ++rep)
        for (size_t i = 0; i < queries.size(); ++i)
            totalCand += ds->candidateCount(queries[i]);
    double qTotal = nowSec() - t0;                          // seconds
    long qCount = static_cast<long>(queries.size()) * QUERY_REPEAT;
    r.queryUs = (qTotal / qCount) * 1e6;
    r.tput = qTotal > 0 ? qCount / qTotal : 0.0;
    r.avgCand = static_cast<double>(totalCand) / qCount;

    // ---- insert ---- //
    t0 = nowSec();
    for (size_t i = 0; i < inserts.size(); ++i) ds->insert(inserts[i]);
    r.insUs = ((nowSec() - t0) * 1e6) / inserts.size();

    // ---- delete (remove random existing words) ---- //
    t0 = nowSec();
    for (size_t i = 0; i < deletes.size(); ++i) ds->remove(deletes[i]);
    r.delUs = ((nowSec() - t0) * 1e6) / deletes.size();

    r.mixedOps = (long)queries.size() + (long)inserts.size() + (long)deletes.size();
    delete ds;
    return r;
}

int main(int argc, char** argv) {
    std::string path = "data/words_full.txt";
    if (argc > 1) path = argv[1];

    std::vector<std::string> full = loadWords(path, 0, WORD_LEN);
    if (full.empty()) {
        std::cerr << "No dataset at '" << path << "'. Generate it first:\n"
                     "  generate_words.exe --count 120000 --out data/words_full.txt\n";
        return 1;
    }
    std::cout << "Loaded " << full.size() << " words.\n\n";

    MKDIR("benchmarks");
    MKDIR("benchmarks/results");
    std::ofstream csv("benchmarks/results/benchmark_results.csv");
    csv << "structure,N,build_ms,est_mem_mb,peak_rss_mb,query_avg_us,"
           "query_throughput_ops,insert_avg_us,delete_avg_us,mixed_ops,"
           "avg_candidates\n";

    for (int s = 0; s < N_SIZES; ++s) {
        long N = SIZES[s];
        if ((long)full.size() < N) {
            std::cout << "-- skipping N=" << N << " (not enough data) --\n";
            continue;
        }
        std::vector<std::string> words(full.begin(), full.begin() + N);

        // Build a fixed workload reused by all three structures.
        std::mt19937 rng(SEED);
        std::uniform_int_distribution<size_t> pick(0, words.size() - 1);

        std::vector<Constraints> queries;
        queries.reserve(N_QUERIES);
        for (int i = 0; i < N_QUERIES; ++i)
            queries.push_back(buildConstraints(words[pick(rng)], words, rng));

        std::vector<std::string> inserts;
        inserts.reserve(N_INSERTS);
        std::uniform_int_distribution<int> letter(0, 25);
        for (int i = 0; i < N_INSERTS; ++i) {
            std::string w(WORD_LEN, 'a');
            for (int k = 0; k < WORD_LEN; ++k) w[k] = indexToChar(letter(rng));
            inserts.push_back(w);
        }

        std::vector<std::string> deletes;
        deletes.reserve(N_DELETES);
        for (int i = 0; i < N_DELETES; ++i) deletes.push_back(words[pick(rng)]);

        std::cout << "=== N = " << N << "  (" << N_QUERIES << " queries, "
                  << N_INSERTS << " inserts, " << N_DELETES << " deletes) ===\n";

        std::vector<Row> rows;
        rows.push_back(benchOne<DynamicArray>("DynamicArray", words, queries, inserts, deletes));
        rows.push_back(benchOne<Trie>("Trie", words, queries, inserts, deletes));
        rows.push_back(benchOne<BitsetIndex>("BitsetIndex", words, queries, inserts, deletes));

        for (size_t i = 0; i < rows.size(); ++i) {
            const Row& r = rows[i];
            std::printf("  %-13s build=%9.1fms  query=%10.1fus  ins=%7.3fus  "
                        "del=%8.2fus  mem=%7.1fMB\n",
                        r.structure.c_str(), r.buildMs, r.queryUs, r.insUs,
                        r.delUs, r.estMB);
            csv << r.structure << ',' << r.N << ',' << r.buildMs << ','
                << r.estMB << ',' << r.peakMB << ',' << r.queryUs << ','
                << r.tput << ',' << r.insUs << ',' << r.delUs << ','
                << r.mixedOps << ',' << r.avgCand << '\n';
        }
        std::cout << '\n';
    }
    csv.close();
    std::cout << "Wrote benchmarks/results/benchmark_results.csv\n";
    return 0;
}
