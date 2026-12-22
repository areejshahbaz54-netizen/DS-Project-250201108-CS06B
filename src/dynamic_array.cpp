// dynamic_array.cpp -- see dynamic_array.h
#include "dynamic_array.h"

DynamicArray::DynamicArray(int length, size_t initialCapacity)
    : length_(length), capacity_(initialCapacity), size_(0) {
    data_ = new std::string[capacity_];
}

DynamicArray::~DynamicArray() { delete[] data_; }

DynamicArray::DynamicArray(DynamicArray&& o) noexcept
    : length_(o.length_), capacity_(o.capacity_), size_(o.size_),
      data_(o.data_) {
    o.data_ = nullptr;             // leave the source safe to destruct
    o.size_ = 0;
    o.capacity_ = 0;
}

DynamicArray& DynamicArray::operator=(DynamicArray&& o) noexcept {
    if (this != &o) {
        delete[] data_;            // release what we currently hold
        length_ = o.length_;
        capacity_ = o.capacity_;
        size_ = o.size_;
        data_ = o.data_;
        o.data_ = nullptr;
        o.size_ = 0;
        o.capacity_ = 0;
    }
    return *this;
}

// Double the backing store and copy the live elements across (the core
// "from scratch" growth step).
void DynamicArray::grow() {
    size_t newCap = capacity_ * 2;
    std::string* nd = new std::string[newCap];
    for (size_t i = 0; i < size_; ++i) nd[i] = data_[i];
    delete[] data_;
    data_ = nd;
    capacity_ = newCap;
}

void DynamicArray::insert(const std::string& word) {
    if (size_ == capacity_) grow();
    data_[size_++] = word;
}

// Linear search, then 'swap-and-pop': move the last live element into the hole
// so removal is O(1) once the element is found (classic array trick).
bool DynamicArray::remove(const std::string& word) {
    for (size_t i = 0; i < size_; ++i) {
        if (data_[i] == word) {
            data_[i] = data_[size_ - 1];
            data_[size_ - 1].clear();
            --size_;
            return true;
        }
    }
    return false;
}

bool DynamicArray::contains(const std::string& word) const {
    for (size_t i = 0; i < size_; ++i)
        if (data_[i] == word) return true;
    return false;
}

std::vector<std::string> DynamicArray::filter(const Constraints& c) const {
    std::vector<std::string> out;
    for (size_t i = 0; i < size_; ++i)
        if (matches(data_[i], c)) out.push_back(data_[i]);
    return out;
}

size_t DynamicArray::candidateCount(const Constraints& c) const {
    size_t n = 0;
    for (size_t i = 0; i < size_; ++i)
        if (matches(data_[i], c)) ++n;
    return n;
}

std::string DynamicArray::bestNextGuess(const Constraints& c) const {
    return scoreBestGuess(filter(c), length_);
}

size_t DynamicArray::memoryBytes() const {
    // backing array of string handles + the character payloads
    size_t bytes = capacity_ * sizeof(std::string);
    bytes += size_ * (static_cast<size_t>(length_) + 1);  // chars + terminator
    return bytes;
}
