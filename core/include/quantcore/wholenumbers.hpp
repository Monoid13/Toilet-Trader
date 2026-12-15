#pragma once

#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// Whole Numbers: 15 puzzles in 8 minutes whose answers are whole numbers: items and costs, integer equations,
// digit puzzles and counts. Type the answer. +1 for a right answer; skips cost nothing.
constexpr int kWholeQuestions = 15;
constexpr int kWholeSeconds = 480;

// The kinds, five to a tier, and what their params mean. Unless a puzzle says otherwise, every unknown is a whole
// number of at least 1.
// Tier 1:
//   CountAndCost        {p, q, n, total, story}  n items, some at $p and the rest at $q, cost $total:
//                                               how many at $p?
//   SumProduct          {s, prod}               two whole numbers add to s and multiply to prod: the larger?
//   Ages                {k, y, j}               A is k times B's age; in y years A will be j times B's age: A now?
//   ConsecutiveSum      {count, total, ask}     count consecutive whole numbers add to total: the largest (ask 0)
//                                               or the smallest (1)?
//   RatioSplit          {a, b, total}           $total split in the ratio a : b: the second share?
// Tier 2:
//   TwoTermDiophantine  {a, b, c}               a·x + b·y = c with x, y ≥ 1: x?
//   DigitRelation       {mult, diff}            a two-digit number is mult × the sum of its digits, and its
//                                               digits differ by diff: the number?
//   DivisibilityDigit   {base, pos, divisor}    base with its digit at place pos (0 units, 1 tens, …) blanked
//                                               (base holds 0 there) is divisible by divisor: the missing digit?
//   Remainders          {a, r1, b, r2}          the smallest whole number ≥ 1 leaving r1 on division by a and
//                                               r2 on division by b
//   DigitReverse        {inc, sum}              a two-digit number grows by inc when its digits are reversed,
//                                               and its digits add to sum: the number?
// Tier 3:
//   ThreeCoins          {v1, v2, v3, n, total, extra}  n coins worth v1, v2 and v3 cents, at least one of each,
//                                               make total cents; extra 0 none, 1 more v1 than v2 coins,
//                                               2 fewer v1 than v2, 3 more v2 than v3, 4 fewer v2 than v3:
//                                               how many v3 coins?
//   DifferenceOfSquares {N}                     x² − y² = N with x > y ≥ 1: the largest x?
//   Cryptarithm         {s, rel, val}           digits A, B ≥ 1 with AB + BA = s (two-digit numbers) and
//                                               A − B = val (rel 0) or A × B = val with A > B (rel 1): AB?
//   CountSolutions      {a, b, c}               how many (x, y) with x, y ≥ 1 solve a·x + b·y = c?
//   DivisibleCount      {N, p, q}               how many of 1 to N are divisible by p or by q (or both)?
enum class WholeKind { CountAndCost, SumProduct, Ages, ConsecutiveSum, RatioSplit, TwoTermDiophantine,
                       DigitRelation, DivisibilityDigit, Remainders, DigitReverse, ThreeCoins, DifferenceOfSquares,
                       Cryptarithm, CountSolutions, DivisibleCount };
constexpr int kWholeKinds = 15;

struct WholePuzzle {
    int tier = 1;
    WholeKind kind{};
    std::vector<long long> params; // as listed above, so a test can rebuild the puzzle
    std::string prompt;
    long long answer = 0;
    std::string working;
};

int wholeKindTier(WholeKind kind);
const char* wholeKindName(WholeKind kind);

// One puzzle of this kind. The answer is picked first and the puzzle built around it; every puzzle has exactly
// one answer.
WholePuzzle generateWholePuzzle(Random& rng, WholeKind kind);
// Fifteen puzzles: five of each tier in order, every kind once.
std::vector<WholePuzzle> generateWholeNumbersPaper(Random& rng);

} // namespace qp
