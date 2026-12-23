#pragma once

#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// Counting Sprint: combinatorics questions with an exact whole-number answer, in three tiers.
enum class CountingKind {
    // Tier 1
    Arrange,     // n!
    PermK,       // nPk
    Choose,      // C(n, k)
    Handshakes,  // C(n, 2), or a polygon's diagonals n(n − 3)/2
    TwoDice,     // ordered ways two dice make a total
    // Tier 2
    Repeats,     // arrangements of a word with repeated letters
    Circular,    // (n − 1)! round a table
    GridPaths,   // C(a + b, a) right/up paths
    StarsBars,   // identical sweets to children: C(n + k − 1, k − 1), or C(n − 1, k − 1) with at least one each
    DivisibleBy, // inclusion-exclusion on 1..N
    // Tier 3
    Committee,   // at least one woman: C(m + w, k) − C(m, k)
    Derangement, // D(n), nobody gets their own hat
    NoAdjacent,  // bit strings with k ones, none adjacent: C(n − k + 1, k)
    PathsVia,    // grid paths through a point
    ThreeDice,   // ordered ways three dice make a total
    Together,    // two people side by side in a row: 2 (n − 1)!
    // Added later, so the numbers above keep their meaning; countingKindTier says which tier each is in.
    Couples,        // tier 2: handshakes when nobody greets their own partner: 2n(n − 1)
    Rectangles,     // tier 2: rectangles in an a by b grid: C(a + 1, 2) C(b + 1, 2)
    DifferentDigits, // tier 2: d-digit numbers with no repeated digit
    HasDigit,       // tier 3: d-digit numbers that contain a given digit
    Pairings,       // tier 3: 2n people split into n pairs: (2n − 1)(2n − 3)...
    EveryoneGets,   // tier 3: n different presents to 3 children, each at least one: 3ⁿ − 3·2ⁿ + 3
};

constexpr int kCountingKindCount = 22;

const char* countingKindName(CountingKind kind);
// 1, 2 or 3.
int countingKindTier(CountingKind kind);

struct CountingQuestion {
    std::string text;
    long long answer = 0;
    CountingKind kind = CountingKind::Arrange;
    int tier = 1;
    // The numbers the question is built from, each shown in the text (Repeats has none: the word is shown).
    // Handshakes and StarsBars say in the text which variant they are.
    std::vector<long long> params;
    std::string explanation;
};

CountingQuestion generateCountingQuestion(Random& rng, CountingKind kind);
// `count` questions in thirds by tier (5, 5, 5 for 15), easiest first, with no kind repeated.
std::vector<CountingQuestion> generateCountingPaper(Random& rng, int count = 15);

// A whole number with thousands commas: 34,650.
std::string formatCount(long long value);

} // namespace qp
