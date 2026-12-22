// trie.h
// =========================================================================
// DATA STRUCTURE 2 (INTERMEDIATE) -- Trie (prefix tree) with branch pruning.
//
// Implemented FROM SCRATCH: every node owns a fixed 26-way child-pointer array
// (one slot per letter a-z).  The pointer logic is explicit and defensible in
// the viva -- no std::map / std::unordered_map is used.
//
// Why a Trie fits the Wordle problem: the clues are *positional*, so we walk
// depth = letter position and PRUNE whole subtrees early:
//   * if a position is GREEN, descend into only that one child;
//   * never descend into a child whose letter is globally ABSENT;
//   * verify the remaining (yellow/present) clues at the leaf.
// =========================================================================
#ifndef WORDHUNT_TRIE_H
#define WORDHUNT_TRIE_H

#include <string>
#include <vector>
#include <cstddef>

#include "wordle.h"

struct TrieNode {
    TrieNode* children[ALPHA];   // fixed 26-way branching (raw pointers)
    int       endCount;          // how many words terminate here (dup-safe)
    TrieNode() : endCount(0) {
        for (int i = 0; i < ALPHA; ++i) children[i] = nullptr;
    }
};

class Trie {
public:
    explicit Trie(int length = WORD_LEN);
    ~Trie();

    // Owns a raw node tree -> forbid shallow copies, provide move semantics.
    Trie(const Trie&) = delete;
    Trie& operator=(const Trie&) = delete;
    Trie(Trie&& o) noexcept;
    Trie& operator=(Trie&& o) noexcept;

    void insert(const std::string& word);            // O(L)
    bool remove(const std::string& word);            // O(L) + prune
    bool contains(const std::string& word) const;    // O(L)

    std::vector<std::string> filter(const Constraints& c) const;  // guided DFS
    size_t candidateCount(const Constraints& c) const;
    std::string bestNextGuess(const Constraints& c) const;

    size_t size() const { return size_; }
    size_t nodeCount() const { return nodeCount_; }
    size_t memoryBytes() const { return nodeCount_ * sizeof(TrieNode); }

private:
    void destroy(TrieNode* node);
    void dfs(TrieNode* node, int depth, const Constraints& c,
             std::string& prefix, const bool absentIdx[ALPHA],
             std::vector<std::string>& out) const;

    int       length_;
    TrieNode* root_;
    size_t    size_;
    size_t    nodeCount_;
};

#endif  // WORDHUNT_TRIE_H
