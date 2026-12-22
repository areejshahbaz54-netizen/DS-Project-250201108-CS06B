// bitset_index.h
// =========================================================================
// DATA STRUCTURE 3 (OPTIMISED) -- Bitset Index (per letter-position bit arrays)
//
// Implemented FROM SCRATCH: the Bitset stores bits inside 64-bit words and
// implements AND / AND-NOT / popcount / set-bit iteration BY HAND.  (The word
// buffer uses a std::vector<uint64_t> purely as raw storage; all bit logic is
// our own -- nothing like std::bitset or std::set drives the algorithm.)
//
// Idea: pre-compute, for every (position, letter), a bitset over word indices
// of which words carry that letter at that position.  A Wordle query becomes a
// handful of bitwise set operations over N-bit vectors, so filtering cost no
// longer depends on scanning each word's characters:
//
//   green[pos]=c   -> AND  posLetter[pos][c]
//   present c      -> AND  letterAny[c]
//   yellow(c,pos)  -> AND  NOT posLetter[pos][c]
//   absent c       -> AND  NOT letterAny[c]
//
// Deletes are lazy (clear a bit in the `active` set); inserts grow the bitsets
// by capacity doubling, mirroring the Dynamic Array.
// =========================================================================
#ifndef WORDHUNT_BITSET_INDEX_H
#define WORDHUNT_BITSET_INDEX_H

#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

#include "wordle.h"

// A fixed-length bit vector backed by 64-bit words, with hand-written ops.
class Bitset {
public:
    Bitset() : nbits_(0) {}
    explicit Bitset(size_t nbits)
        : nbits_(nbits), words_((nbits + 63) / 64, 0ULL) {}

    void set(size_t i)   { words_[i >> 6] |=  (1ULL << (i & 63)); }
    void clearBit(size_t i) { words_[i >> 6] &= ~(1ULL << (i & 63)); }
    int  get(size_t i) const { return (words_[i >> 6] >> (i & 63)) & 1ULL; }

    void growTo(size_t nbits);                 // extend when capacity doubles
    void andWith(const Bitset& o);             // this &= o
    void andNotWith(const Bitset& o);          // this &= ~o
    size_t count() const;                      // popcount of all words
    // append indices of all set bits to `out`
    void collectSetBits(std::vector<size_t>& out) const;

    size_t memoryBytes() const { return words_.capacity() * sizeof(uint64_t); }

private:
    size_t                nbits_;
    std::vector<uint64_t> words_;
};

class BitsetIndex {
public:
    explicit BitsetIndex(int length = WORD_LEN, size_t initialCapacity = 1024);

    void insert(const std::string& word);            // O(L) bit sets
    bool remove(const std::string& word);            // O(N) find + lazy clear
    bool contains(const std::string& word) const;

    std::vector<std::string> filter(const Constraints& c) const;
    size_t candidateCount(const Constraints& c) const;
    std::string bestNextGuess(const Constraints& c) const;

    size_t size() const { return active_.count(); }
    size_t memoryBytes() const;

private:
    void grow();
    Bitset resultBitset(const Constraints& c) const; // the shared query core

    int    length_;
    size_t capacity_;
    size_t rows_;                                    // rows ever inserted
    std::vector<std::string> words_;                 // row -> word string
    Bitset active_;                                  // live (not deleted) rows
    // posLetter_[pos][letter]: rows with `letter` at `pos`
    std::vector<std::vector<Bitset> > posLetter_;
    std::vector<Bitset> letterAny_;                  // rows containing `letter`
};

#endif  // WORDHUNT_BITSET_INDEX_H
