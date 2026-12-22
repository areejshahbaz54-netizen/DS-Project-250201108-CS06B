// wordle.h
// =========================================================================
// Shared Wordle logic used by ALL three data structures, so that every
// structure solves *exactly the same problem under identical conditions*
// (required by the project mandate).
//
//   - feedback()        : given a secret word and a guess, produce the
//                         green/yellow/grey colouring (standard 2-pass rule).
//   - Constraints       : accumulating clues (greens / yellows / greys) built
//                         up over several guesses of one game.
//   - matches()         : the SINGLE source of truth for "does this word
//                         satisfy the current clues?".  The Dynamic Array and
//                         the Trie leaf-check both call this; the Bitset Index
//                         reproduces the SAME semantics with bit operations.
//   - scoreBestGuess()  : ranks the surviving candidates and returns the best
//                         next guess (positional-frequency information score).
//
// Letters are lowercase 'a'..'z'; words have a fixed length (default 5).
// Duplicate-letter handling uses the common simplified model (a letter is
// "absent" only if it never appears as green/yellow anywhere); this is
// disclosed in Section 6 of the report.
// =========================================================================
#ifndef WORDHUNT_WORDLE_H
#define WORDHUNT_WORDLE_H

#include <string>
#include <vector>

const int WORD_LEN = 5;   // Wordle word length used throughout the project
const int MAXLEN   = 15;  // upper bound for fixed-size per-position tables
const int ALPHA    = 26;  // size of the lowercase alphabet

inline int charToIndex(char c) { return c - 'a'; }
inline char indexToChar(int i) { return static_cast<char>('a' + i); }

// Standard 2-pass feedback that correctly handles duplicate letters.
// Returns a string of 'G' (green), 'Y' (yellow), 'B' (black/grey).
std::string feedback(const std::string& secret, const std::string& guess);

// Accumulated Wordle clues the engine filters against.
struct Constraints {
    int  length;
    char green[MAXLEN];            // 0 = unknown, else the required letter
    bool yforbid[MAXLEN][ALPHA];   // yellow: letter forbidden at this position
    bool present[ALPHA];           // letters that MUST appear somewhere
    bool absent[ALPHA];            // letters that must NOT appear at all

    explicit Constraints(int len = WORD_LEN);
    void reset(int len = WORD_LEN);
    // Fold one (guess, feedback) pair into the running constraint set.
    void addGuess(const std::string& guess, const std::string& fb);
};

// THE single source of truth: does `word` satisfy constraints `c`?
bool matches(const std::string& word, const Constraints& c);

// Pick the most informative surviving candidate (best next guess).
// Returns the chosen word, or "" if there are no candidates.
std::string scoreBestGuess(const std::vector<std::string>& candidates,
                           int length = WORD_LEN);

#endif  // WORDHUNT_WORDLE_H
