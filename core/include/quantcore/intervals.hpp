#pragma once

#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// Intervals: eighteen quantities, 30 seconds each, no going back and no calculator. For each, type a lower and
// an upper bound. If the truth lies between them (inclusive) the question scores 100 × lower / upper, rounded;
// otherwise it scores nothing. So a range must be tight to score well and must hold the truth to score at all.
//
// Kinds: chances as percentages (dice, coins, cards, birthdays...), expected values (collecting a full set, the
// highest of several dice, waiting for a run of heads...), arithmetic too long to finish exactly, dots to count
// by eye, and a grid of 48 numbers to average.
constexpr int kIntervalQuestions = 18;
constexpr int kIntervalSeconds = 30;
constexpr int kIntervalMaxPoints = 100;
constexpr int kIntervalGridSize = 48; // 6 rows of 8

enum class IntervalKind { Chance, Expectation, Arithmetic, Dots, Grid };

struct IntervalQuestion {
    IntervalKind kind = IntervalKind::Chance;
    std::string prompt;  // UTF-8
    std::string unit;    // "%" for chances, else may be empty
    double truth = 0.0;  // always > 0
    std::string working; // how to reach it, shown at the end
    // Dots: positions in the unit square (x, y pairs); their count is the truth.
    std::vector<double> dots;
    // Grid: the 48 numbers, row by row; their mean is the truth.
    std::vector<int> grid;
};

const char* intervalKindName(IntervalKind kind);
IntervalQuestion generateIntervalQuestion(Random& rng, IntervalKind kind);
// Eighteen questions: four chances, four expectations, four arithmetic, three dot counts and three grids,
// shuffled.
std::vector<IntervalQuestion> generateIntervalPaper(Random& rng);

// 0 unless 0 < lower <= truth <= upper (bounds swapped if given the wrong way round); then
// round(100 × lower / upper).
int scoreInterval(double lower, double upper, double truth);

} // namespace qp
