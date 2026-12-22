// main.cpp
// =========================================================================
// WordHunt interactive CLI driver.
//
// Menu-driven interface to demo the engine live during the viva:
//   1. Load dataset
//   2. Enter Wordle clues (pattern) and see candidates + best next guess,
//      answered by ALL THREE structures (and cross-checked for agreement)
//   3. Insert / delete a word
//   4. Quick timing probe on the current clues
//
// Clue entry format (one token per letter position), e.g. for a 5-letter word:
//      g:crane   -> treat 'crane' as a GUESS against an unknown secret? No --
// Instead we enter the colouring directly, position by position, so the user
// has full control:
//      pattern:  r.a..           (lowercase letter = GREEN at that position)
//      yellows:  s1 e3           (letter present but NOT at the given position)
//      greys:    tiou            (letters known to be absent)
// =========================================================================
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "wordle.h"
#include "dataset.h"
#include "dynamic_array.h"
#include "trie.h"
#include "bitset_index.h"

static void printHeader() {
    std::cout <<
    "============================================================\n"
    " WordHunt : Wordle Solver & Pattern-Constrained Word Search\n"
    " Data structures: Dynamic Array | Trie | Bitset Index\n"
    "============================================================\n";
}

static void printMenu() {
    std::cout <<
    "\n--- MENU ------------------------------------------------\n"
    " 1  Load dataset (path)\n"
    " 2  Solve: enter clues -> candidates + best next guess\n"
    " 3  Insert a word\n"
    " 4  Delete a word\n"
    " 5  Dataset / structure stats\n"
    " 0  Quit\n"
    "Choose: ";
}

// Build a Constraints object interactively.
static Constraints readClues(int length) {
    Constraints c(length);
    std::cout << "\nEnter clues (press Enter to skip any line).\n";
    std::cout << "GREEN pattern (" << length
              << " chars, '.' = unknown, e.g. r.a..): ";
    std::string pat;
    std::getline(std::cin, pat);
    for (int i = 0; i < length && i < (int)pat.size(); ++i)
        if (pat[i] >= 'a' && pat[i] <= 'z') c.green[i] = pat[i];

    std::cout << "YELLOW (letter+position pairs, e.g. 's1 e3'): ";
    std::string yl;
    std::getline(std::cin, yl);
    {
        std::istringstream ss(yl);
        std::string tok;
        while (ss >> tok) {
            if (tok.size() >= 2 && tok[0] >= 'a' && tok[0] <= 'z') {
                int pos = std::atoi(tok.c_str() + 1);
                if (pos >= 0 && pos < length) {
                    int ci = charToIndex(tok[0]);
                    c.yforbid[pos][ci] = true;
                    c.present[ci] = true;
                }
            }
        }
    }

    std::cout << "GREY letters (absent, e.g. tiou): ";
    std::string gr;
    std::getline(std::cin, gr);
    for (size_t i = 0; i < gr.size(); ++i)
        if (gr[i] >= 'a' && gr[i] <= 'z') c.absent[charToIndex(gr[i])] = true;

    return c;
}

int main(int argc, char** argv) {
    printHeader();

    int length = WORD_LEN;
    DynamicArray arr(length);
    Trie trie(length);
    BitsetIndex bits(length);
    bool loaded = false;

    std::string defaultPath = "data/words_full.txt";
    if (argc > 1) defaultPath = argv[1];

    while (true) {
        printMenu();
        std::string choice;
        if (!std::getline(std::cin, choice)) break;
        if (choice == "0") break;

        if (choice == "1") {
            std::cout << "Dataset path [" << defaultPath << "]: ";
            std::string path;
            std::getline(std::cin, path);
            if (path.empty()) path = defaultPath;
            std::vector<std::string> words = loadWords(path, 0, length);
            if (words.empty()) {
                std::cout << "!! No words loaded. Generate one first:\n"
                             "   generate_words.exe --count 120000 "
                             "--out data/words_full.txt\n";
                continue;
            }
            // (re)build all three structures
            arr = DynamicArray(length);
            trie = Trie(length);
            bits = BitsetIndex(length);
            for (size_t i = 0; i < words.size(); ++i) {
                arr.insert(words[i]);
                trie.insert(words[i]);
                bits.insert(words[i]);
            }
            loaded = true;
            std::cout << "Loaded " << words.size() << " words into all 3 "
                         "structures.\n";
        } else if (choice == "2") {
            if (!loaded) { std::cout << "Load a dataset first (option 1).\n"; continue; }
            Constraints c = readClues(length);

            size_t nA = arr.candidateCount(c);
            size_t nT = trie.candidateCount(c);
            size_t nB = bits.candidateCount(c);
            std::cout << "\nCandidate counts  ->  Array=" << nA
                      << "  Trie=" << nT << "  Bitset=" << nB;
            std::cout << ((nA == nT && nT == nB) ? "   [AGREE]\n"
                                                 : "   [MISMATCH!]\n");

            std::vector<std::string> cands = bits.filter(c);
            std::cout << "Showing up to 15 candidates:\n  ";
            for (size_t i = 0; i < cands.size() && i < 15; ++i)
                std::cout << cands[i] << ' ';
            std::cout << "\nBest next guess: " << bits.bestNextGuess(c) << "\n";
        } else if (choice == "3") {
            std::cout << "Word to insert: ";
            std::string w; std::getline(std::cin, w);
            if ((int)w.size() == length) {
                arr.insert(w); trie.insert(w); bits.insert(w);
                std::cout << "Inserted into all 3 structures.\n";
            } else std::cout << "Word must be " << length << " letters.\n";
        } else if (choice == "4") {
            std::cout << "Word to delete: ";
            std::string w; std::getline(std::cin, w);
            bool a = arr.remove(w), t = trie.remove(w), b = bits.remove(w);
            std::cout << "Deleted (array=" << a << ", trie=" << t
                      << ", bitset=" << b << ").\n";
        } else if (choice == "5") {
            std::cout << "Words: array=" << arr.size()
                      << " trie=" << trie.size()
                      << " bitset=" << bits.size() << "\n";
            std::cout << "Est. memory (MB): array="
                      << arr.memoryBytes() / (1024.0 * 1024.0)
                      << " trie=" << trie.memoryBytes() / (1024.0 * 1024.0)
                      << " (" << trie.nodeCount() << " nodes)"
                      << " bitset=" << bits.memoryBytes() / (1024.0 * 1024.0)
                      << "\n";
        } else {
            std::cout << "Unknown option.\n";
        }
    }
    std::cout << "Goodbye.\n";
    return 0;
}
