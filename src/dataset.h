// dataset.h -- dictionary loader shared by the CLI and benchmark.
// Uses plain file I/O only (allowed as auxiliary I/O parsing).
#ifndef WORDHUNT_DATASET_H
#define WORDHUNT_DATASET_H

#include <string>
#include <vector>

#include "wordle.h"

// Load up to `limit` words of the given length from `path` (0 limit = all).
// Lowercases, keeps only alphabetic words of exactly `length` characters.
std::vector<std::string> loadWords(const std::string& path,
                                   size_t limit = 0,
                                   int length = WORD_LEN);

#endif  // WORDHUNT_DATASET_H
