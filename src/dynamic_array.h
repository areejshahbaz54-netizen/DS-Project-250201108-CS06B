// dynamic_array.h
// =========================================================================
// DATA STRUCTURE 1 (BASELINE) -- Dynamic Array + linear scan.
//
// Implemented FROM SCRATCH: a raw heap-allocated backing store plus an explicit
// size/capacity, grown by *doubling* with a manual element copy -- exactly how
// std::vector / ArrayList work internally.  No STL container holds the words.
//
// Query ("pattern filter") = scan every live word and keep those satisfying the
// current Wordle clues  ->  O(N * L) per query.
// =========================================================================
#ifndef WORDHUNT_DYNAMIC_ARRAY_H
#define WORDHUNT_DYNAMIC_ARRAY_H

#include <string>
#include <vector>
#include <cstddef>

#include "wordle.h"

class DynamicArray {
public:
    explicit DynamicArray(int length = WORD_LEN, size_t initialCapacity = 8);
    ~DynamicArray();

    // Owns a raw buffer -> forbid shallow copies, provide move semantics
    // (prevents the double-free that a default copy would cause).
    DynamicArray(const DynamicArray&) = delete;
    DynamicArray& operator=(const DynamicArray&) = delete;
    DynamicArray(DynamicArray&& o) noexcept;
    DynamicArray& operator=(DynamicArray&& o) noexcept;

    void insert(const std::string& word);           // amortised O(1)
    bool remove(const std::string& word);            // O(N) search + swap-pop
    bool contains(const std::string& word) const;    // O(N)

    std::vector<std::string> filter(const Constraints& c) const;  // O(N*L)
    size_t candidateCount(const Constraints& c) const;
    std::string bestNextGuess(const Constraints& c) const;

    size_t size() const { return size_; }
    size_t memoryBytes() const;                       // estimated footprint

private:
    void grow();                                      // double the backing store

    int          length_;
    size_t       capacity_;
    size_t       size_;
    std::string* data_;                               // raw backing store
};

#endif  // WORDHUNT_DYNAMIC_ARRAY_H
