// correctness_test.cpp
// =========================================================================
// Verifies that all THREE from-scratch structures solve the problem
// identically: for thousands of randomly generated Wordle clues they must
// return the SAME candidate set (same count AND same words).  This is what
// lets the report claim the structures are compared "under identical
// conditions" -- the Bitset Index's hand-written bit logic must reproduce the
// linear scan exactly.  Also exercises insert/delete consistency.
//
// Build:  g++ -std=c++14 -O2 -Isrc src/wordle.cpp src/dynamic_array.cpp \
//             src/trie.cpp src/bitset_index.cpp src/dataset.cpp \
//             tests/correctness_test.cpp -o correctness_test
// =========================================================================
#include <algorithm>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "wordle.h"
#include "dataset.h"
#include "dynamic_array.h"
#include "trie.h"
#include "bitset_index.h"

static std::vector<std::string> sorted(std::vector<std::string> v) {
    std::sort(v.begin(), v.end());
    return v;
}

int main(int argc, char** argv) {
    std::string path = "data/words_full.txt";
    if (argc > 1) path = argv[1];
    std::vector<std::string> words = loadWords(path, 20000, WORD_LEN);
    if (words.empty()) {
        words = loadWords("data/sample_words.txt", 0, WORD_LEN);
    }
    if (words.empty()) {
        std::cerr << "No dataset found (generate_words first).\n";
        return 2;
    }
    std::cout << "Loaded " << words.size() << " words for correctness testing.\n";

    DynamicArray arr(WORD_LEN);
    Trie trie(WORD_LEN);
    BitsetIndex bits(WORD_LEN);
    for (size_t i = 0; i < words.size(); ++i) {
        arr.insert(words[i]);
        trie.insert(words[i]);
        bits.insert(words[i]);
    }

    std::mt19937 rng(12345);
    std::uniform_int_distribution<size_t> pick(0, words.size() - 1);

    int trials = 3000, failures = 0;
    for (int t = 0; t < trials; ++t) {
        // random simulated game -> clues
        std::string secret = words[pick(rng)];
        Constraints c(WORD_LEN);
        int guesses = 1 + (t % 3);
        for (int g = 0; g < guesses; ++g) {
            const std::string& guess = words[pick(rng)];
            c.addGuess(guess, feedback(secret, guess));
        }
        std::vector<std::string> a = sorted(arr.filter(c));
        std::vector<std::string> tr = sorted(trie.filter(c));
        std::vector<std::string> b = sorted(bits.filter(c));
        if (a != tr || a != b) {
            if (failures < 5) {
                std::cout << "MISMATCH on trial " << t << " (secret=" << secret
                          << "): array=" << a.size() << " trie=" << tr.size()
                          << " bitset=" << b.size() << "\n";
            }
            ++failures;
        }
        // the secret itself must always survive its own clues
        if (!matches(secret, c)) { std::cout << "secret rejected!\n"; ++failures; }
    }

    // insert/delete consistency
    const std::string probe = "zzzzz";
    arr.insert(probe); trie.insert(probe); bits.insert(probe);
    bool okIns = arr.contains(probe) && trie.contains(probe) && bits.contains(probe);
    arr.remove(probe); trie.remove(probe); bits.remove(probe);
    bool okDel = !arr.contains(probe) && !trie.contains(probe) && !bits.contains(probe);
    if (!okIns || !okDel) { std::cout << "insert/delete consistency FAILED\n"; ++failures; }

    std::cout << "Query trials: " << trials << ", failures: " << failures << "\n";
    std::cout << "Insert/Delete consistency: " << (okIns && okDel ? "OK" : "FAIL") << "\n";
    if (failures == 0) {
        std::cout << "ALL TESTS PASSED -- the three structures agree exactly.\n";
        return 0;
    }
    std::cout << "TESTS FAILED.\n";
    return 1;
}
