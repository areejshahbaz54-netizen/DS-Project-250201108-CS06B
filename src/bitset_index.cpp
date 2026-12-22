// bitset_index.cpp -- see bitset_index.h
#include "bitset_index.h"

// ---- Bitset: hand-written bit operations -------------------------------- //
void Bitset::growTo(size_t nbits) {
    size_t need = (nbits + 63) / 64;
    if (need > words_.size()) words_.resize(need, 0ULL);
    nbits_ = nbits;
}

void Bitset::andWith(const Bitset& o) {
    size_t n = words_.size() < o.words_.size() ? words_.size() : o.words_.size();
    for (size_t i = 0; i < n; ++i) words_[i] &= o.words_[i];
    for (size_t i = n; i < words_.size(); ++i) words_[i] = 0ULL;
}

void Bitset::andNotWith(const Bitset& o) {
    size_t n = words_.size() < o.words_.size() ? words_.size() : o.words_.size();
    for (size_t i = 0; i < n; ++i) words_[i] &= ~o.words_[i];
}

size_t Bitset::count() const {
    size_t total = 0;
    for (size_t i = 0; i < words_.size(); ++i)
        total += __builtin_popcountll(words_[i]);   // CPU popcount
    return total;
}

void Bitset::collectSetBits(std::vector<size_t>& out) const {
    for (size_t wi = 0; wi < words_.size(); ++wi) {
        uint64_t w = words_[wi];
        size_t base = wi << 6;
        while (w) {
            uint64_t lsb = w & (~w + 1ULL);          // isolate lowest set bit
            out.push_back(base + __builtin_ctzll(lsb));
            w ^= lsb;
        }
    }
}

// ---- BitsetIndex -------------------------------------------------------- //
BitsetIndex::BitsetIndex(int length, size_t initialCapacity)
    : length_(length), capacity_(initialCapacity), rows_(0),
      active_(initialCapacity),
      posLetter_(length, std::vector<Bitset>(ALPHA, Bitset(initialCapacity))),
      letterAny_(ALPHA, Bitset(initialCapacity)) {
    words_.reserve(initialCapacity);
}

void BitsetIndex::grow() {
    size_t newCap = capacity_ * 2;
    active_.growTo(newCap);
    for (int p = 0; p < length_; ++p)
        for (int c = 0; c < ALPHA; ++c) posLetter_[p][c].growTo(newCap);
    for (int c = 0; c < ALPHA; ++c) letterAny_[c].growTo(newCap);
    capacity_ = newCap;
}

void BitsetIndex::insert(const std::string& word) {
    if (rows_ == capacity_) grow();
    size_t row = rows_;
    words_.push_back(word);
    active_.set(row);
    for (int p = 0; p < length_; ++p) {
        int c = charToIndex(word[p]);
        posLetter_[p][c].set(row);
        letterAny_[c].set(row);
    }
    ++rows_;
}

bool BitsetIndex::remove(const std::string& word) {
    for (size_t row = 0; row < rows_; ++row) {
        if (active_.get(row) && words_[row] == word) {
            active_.clearBit(row);                   // lazy delete
            return true;
        }
    }
    return false;
}

bool BitsetIndex::contains(const std::string& word) const {
    for (size_t row = 0; row < rows_; ++row)
        if (active_.get(row) && words_[row] == word) return true;
    return false;
}

// The shared query core: combine the pre-computed bitsets per the clues.
Bitset BitsetIndex::resultBitset(const Constraints& c) const {
    Bitset result = active_;                         // start from live rows
    for (int pos = 0; pos < length_; ++pos)
        if (c.green[pos])
            result.andWith(posLetter_[pos][charToIndex(c.green[pos])]);
    for (int i = 0; i < ALPHA; ++i)
        if (c.present[i]) result.andWith(letterAny_[i]);
    for (int pos = 0; pos < length_; ++pos)
        for (int i = 0; i < ALPHA; ++i)
            if (c.yforbid[pos][i]) result.andNotWith(posLetter_[pos][i]);
    for (int i = 0; i < ALPHA; ++i)
        if (c.absent[i] && !c.present[i]) result.andNotWith(letterAny_[i]);
    return result;
}

std::vector<std::string> BitsetIndex::filter(const Constraints& c) const {
    Bitset r = resultBitset(c);
    std::vector<size_t> bits;
    r.collectSetBits(bits);
    std::vector<std::string> out;
    out.reserve(bits.size());
    for (size_t i = 0; i < bits.size(); ++i) out.push_back(words_[bits[i]]);
    return out;
}

size_t BitsetIndex::candidateCount(const Constraints& c) const {
    return resultBitset(c).count();
}

std::string BitsetIndex::bestNextGuess(const Constraints& c) const {
    return scoreBestGuess(filter(c), length_);
}

size_t BitsetIndex::memoryBytes() const {
    size_t bytes = active_.memoryBytes();
    for (int p = 0; p < length_; ++p)
        for (int c = 0; c < ALPHA; ++c) bytes += posLetter_[p][c].memoryBytes();
    for (int c = 0; c < ALPHA; ++c) bytes += letterAny_[c].memoryBytes();
    bytes += words_.capacity() * sizeof(std::string);
    bytes += rows_ * (static_cast<size_t>(length_) + 1);
    return bytes;
}
