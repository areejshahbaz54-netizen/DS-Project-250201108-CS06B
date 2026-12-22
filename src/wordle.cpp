// wordle.cpp -- implementation of the shared Wordle logic (see wordle.h).
#include "wordle.h"

#include <cstring>

std::string feedback(const std::string& secret, const std::string& guess) {
    int n = static_cast<int>(secret.size());
    std::string res(n, 'B');
    int remaining[ALPHA] = {0};

    // Pass 1: greens, and tally the letters left over in the secret.
    for (int i = 0; i < n; ++i) {
        if (guess[i] == secret[i]) {
            res[i] = 'G';
        } else {
            remaining[charToIndex(secret[i])]++;
        }
    }
    // Pass 2: yellows, consuming the leftover tally so duplicates behave.
    for (int i = 0; i < n; ++i) {
        if (res[i] == 'G') continue;
        int c = charToIndex(guess[i]);
        if (remaining[c] > 0) {
            res[i] = 'Y';
            remaining[c]--;
        }
    }
    return res;
}

Constraints::Constraints(int len) { reset(len); }

void Constraints::reset(int len) {
    length = len;
    std::memset(green, 0, sizeof(green));
    std::memset(yforbid, 0, sizeof(yforbid));
    std::memset(present, 0, sizeof(present));
    std::memset(absent, 0, sizeof(absent));
}

void Constraints::addGuess(const std::string& guess, const std::string& fb) {
    int n = static_cast<int>(fb.size());
    bool presentThisGuess[ALPHA] = {false};

    for (int i = 0; i < n; ++i) {
        int c = charToIndex(guess[i]);
        if (fb[i] == 'G') {
            green[i] = guess[i];
            present[c] = true;
            presentThisGuess[c] = true;
        } else if (fb[i] == 'Y') {
            yforbid[i][c] = true;
            present[c] = true;
            presentThisGuess[c] = true;
        }
    }
    // Greys: only mark absent if the letter was never green/yellow this guess.
    for (int i = 0; i < n; ++i) {
        if (fb[i] == 'B') {
            int c = charToIndex(guess[i]);
            if (!presentThisGuess[c]) absent[c] = true;
        }
    }
}

bool matches(const std::string& word, const Constraints& c) {
    if (static_cast<int>(word.size()) != c.length) return false;

    bool has[ALPHA] = {false};
    for (int pos = 0; pos < c.length; ++pos) {
        char ch = word[pos];
        int ci = charToIndex(ch);
        // green: fixed letter at this position
        if (c.green[pos] && ch != c.green[pos]) return false;
        // yellow: this letter is forbidden at this position
        if (c.yforbid[pos][ci]) return false;
        has[ci] = true;
    }
    for (int i = 0; i < ALPHA; ++i) {
        // present: required letter missing
        if (c.present[i] && !has[i]) return false;
        // absent: forbidden letter present (unless it is required elsewhere)
        if (c.absent[i] && !c.present[i] && has[i]) return false;
    }
    return true;
}

std::string scoreBestGuess(const std::vector<std::string>& candidates,
                           int length) {
    if (candidates.empty()) return "";

    // positional frequency table across the surviving candidates
    static int freq[MAXLEN][ALPHA];
    for (int p = 0; p < length; ++p)
        for (int a = 0; a < ALPHA; ++a) freq[p][a] = 0;

    for (size_t k = 0; k < candidates.size(); ++k) {
        const std::string& w = candidates[k];
        for (int p = 0; p < length; ++p) freq[p][charToIndex(w[p])]++;
    }

    std::string best;
    double bestScore = -1.0;
    for (size_t k = 0; k < candidates.size(); ++k) {
        const std::string& w = candidates[k];
        bool seen[ALPHA] = {false};
        double score = 0.0;
        for (int p = 0; p < length; ++p) {
            int ci = charToIndex(w[p]);
            double weight = freq[p][ci];
            if (seen[ci]) weight *= 0.5;   // repeated letter reveals less
            seen[ci] = true;
            score += weight;
        }
        if (score > bestScore) { bestScore = score; best = w; }
    }
    return best;
}
