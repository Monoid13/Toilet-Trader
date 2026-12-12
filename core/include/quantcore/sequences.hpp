#pragma once

#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// Number-sequence puzzles: find the next term. Medium to hard rules such as second differences,
// interleaved sequences, recurrences and alternating operations. Every term is a whole number.
struct SequencePuzzle {
    std::vector<long long> shown;
    long long answer = 0;
    std::string rule; // explanation shown after answering
    int difficulty = 1; // 1 medium, 2 hard, 3 Harder Sequences
    int kind = 0; // which rule (0 .. sequenceKindCount() - 1, or kHardKindBase + 0 .. hardSequenceKindCount() - 1)
};

// The number of different rules.
int sequenceKindCount();
// A puzzle with a random rule, or with the given one.
SequencePuzzle generateSequence(Random& rng);
SequencePuzzle generateSequence(Random& rng, int kind);
// A set of puzzles with no repeated sequence; each rule at most once while count <= sequenceKindCount().
std::vector<SequencePuzzle> generateSequenceSet(Random& rng, int count);

// Harder Sequences: a separate set of rules that take a second or third look: differences that are Fibonacci
// numbers or cubes, three interleaved sequences, cycles of three operations, running totals of primes and
// squares, factorials, products of neighbouring primes, squares minus the previous term and more.
constexpr int kHardKindBase = 100;
int hardSequenceKindCount();
SequencePuzzle generateHardSequence(Random& rng, int kind);
// Each hard rule at most once while count <= hardSequenceKindCount().
std::vector<SequencePuzzle> generateHardSequenceSet(Random& rng, int count);

} // namespace qp
