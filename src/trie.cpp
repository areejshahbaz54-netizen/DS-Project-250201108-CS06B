// trie.cpp -- see trie.h
#include "trie.h"

Trie::Trie(int length)
    : length_(length), root_(new TrieNode()), size_(0), nodeCount_(1) {}

Trie::~Trie() { destroy(root_); }

Trie::Trie(Trie&& o) noexcept
    : length_(o.length_), root_(o.root_), size_(o.size_),
      nodeCount_(o.nodeCount_) {
    o.root_ = nullptr;             // destroy(nullptr) is a safe no-op
    o.size_ = 0;
    o.nodeCount_ = 0;
}

Trie& Trie::operator=(Trie&& o) noexcept {
    if (this != &o) {
        destroy(root_);            // free our current tree
        length_ = o.length_;
        root_ = o.root_;
        size_ = o.size_;
        nodeCount_ = o.nodeCount_;
        o.root_ = nullptr;
        o.size_ = 0;
        o.nodeCount_ = 0;
    }
    return *this;
}

void Trie::destroy(TrieNode* node) {
    if (!node) return;
    for (int i = 0; i < ALPHA; ++i) destroy(node->children[i]);
    delete node;
}

void Trie::insert(const std::string& word) {
    TrieNode* node = root_;
    for (size_t i = 0; i < word.size(); ++i) {
        int idx = charToIndex(word[i]);
        if (!node->children[idx]) {
            node->children[idx] = new TrieNode();
            ++nodeCount_;
        }
        node = node->children[idx];
    }
    node->endCount++;
    ++size_;
}

bool Trie::remove(const std::string& word) {
    // Walk down remembering the path so we can prune empty nodes afterwards.
    std::vector<std::pair<TrieNode*, int> > path;
    TrieNode* node = root_;
    for (size_t i = 0; i < word.size(); ++i) {
        int idx = charToIndex(word[i]);
        if (!node->children[idx]) return false;        // not present
        path.push_back(std::make_pair(node, idx));
        node = node->children[idx];
    }
    if (node->endCount == 0) return false;
    node->endCount--;
    --size_;

    // Prune now-empty leaves from the bottom up.
    TrieNode* child = node;
    for (int k = static_cast<int>(path.size()) - 1; k >= 0; --k) {
        TrieNode* parent = path[k].first;
        int idx = path[k].second;
        bool empty = (child->endCount == 0);
        if (empty) {
            for (int a = 0; a < ALPHA && empty; ++a)
                if (child->children[a]) empty = false;
        }
        if (empty) {
            delete child;
            --nodeCount_;
            parent->children[idx] = nullptr;
            child = parent;
        } else {
            break;
        }
    }
    return true;
}

bool Trie::contains(const std::string& word) const {
    TrieNode* node = root_;
    for (size_t i = 0; i < word.size(); ++i) {
        node = node->children[charToIndex(word[i])];
        if (!node) return false;
    }
    return node->endCount > 0;
}

void Trie::dfs(TrieNode* node, int depth, const Constraints& c,
               std::string& prefix, const bool absentIdx[ALPHA],
               std::vector<std::string>& out) const {
    if (depth == length_) {
        if (node->endCount > 0 && matches(prefix, c)) out.push_back(prefix);
        return;
    }
    if (c.green[depth]) {
        // GREEN pruning: only one child can possibly match.
        int idx = charToIndex(c.green[depth]);
        TrieNode* child = node->children[idx];
        if (child) {
            prefix[depth] = indexToChar(idx);
            dfs(child, depth + 1, c, prefix, absentIdx, out);
        }
    } else {
        for (int idx = 0; idx < ALPHA; ++idx) {
            if (absentIdx[idx]) continue;              // ABSENT pruning
            TrieNode* child = node->children[idx];
            if (child) {
                prefix[depth] = indexToChar(idx);
                dfs(child, depth + 1, c, prefix, absentIdx, out);
            }
        }
    }
}

std::vector<std::string> Trie::filter(const Constraints& c) const {
    std::vector<std::string> out;
    bool absentIdx[ALPHA];
    for (int i = 0; i < ALPHA; ++i)
        absentIdx[i] = (c.absent[i] && !c.present[i]);  // effective absent
    std::string prefix(length_, 'a');
    dfs(root_, 0, c, prefix, absentIdx, out);
    return out;
}

size_t Trie::candidateCount(const Constraints& c) const {
    return filter(c).size();
}

std::string Trie::bestNextGuess(const Constraints& c) const {
    return scoreBestGuess(filter(c), length_);
}
