#pragma once

#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// Chain Arithmetic: a start number, then one operation at a time; keep the running total in your head.
struct ChainStep {
    char op = '+';    // '+', '-', '*' or '/'
    int operand = 0;
    int value = 0;    // the running total after this step
    std::string text; // "+ 37", "− 15", "× 3", "÷ 4"
};

struct ChainPuzzle {
    int start = 0;
    std::vector<ChainStep> steps;
    int answer = 0;
    int tier = 1;
};

// Tier 1: add and subtract two-digit numbers. Tier 2: also × and ÷ by 2-5 (÷ only when exact). Tier 3: also
// × and ÷ by 6-9 and ± three-digit numbers. Every running total stays within 1..999, every division is exact,
// and no step repeats the one before it.
ChainPuzzle generateChain(Random& rng, int length, int tier);
// 12 chains: 4 of 4 steps at tier 1, 4 of 6 at tier 2, 4 of 8 at tier 3.
std::vector<ChainPuzzle> generateChainGame(Random& rng, int count = 12);
// The length and tier of chain `index` (0-based) in a game of `count`.
int chainLength(int index, int count = 12);
int chainTier(int index, int count = 12);

} // namespace qp
