// dataset.cpp -- see dataset.h
#include "dataset.h"

#include <cctype>
#include <fstream>

std::vector<std::string> loadWords(const std::string& path, size_t limit,
                                   int length) {
    std::vector<std::string> words;
    std::ifstream in(path.c_str());
    if (!in) return words;                 // caller checks for emptiness

    std::string line;
    while (std::getline(in, line)) {
        // trim trailing CR/whitespace (handles Windows line endings)
        while (!line.empty() &&
               (line.back() == '\r' || line.back() == '\n' ||
                line.back() == ' '  || line.back() == '\t')) {
            line.pop_back();
        }
        if (static_cast<int>(line.size()) != length) continue;
        bool ok = true;
        for (size_t i = 0; i < line.size(); ++i) {
            char ch = line[i];
            if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
            if (ch < 'a' || ch > 'z') { ok = false; break; }
            line[i] = ch;
        }
        if (!ok) continue;
        words.push_back(line);
        if (limit && words.size() >= limit) break;
    }
    return words;
}
