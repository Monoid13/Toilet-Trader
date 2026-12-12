#pragma once

#include "quantcore/random.hpp"

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace qp {

// Battery: five short, unrelated games back to back, each scored out of 100, like the gamified assessment
// batteries trading firms screen with. Part of the test is switching: each game's rules have to be picked up
// cold.
//   1. Target: reach a target number from four numbers with + − × ÷ (2 minutes).
//   2. Code Match: pick the code that matches exactly among near copies (75 seconds).
//   3. Hidden Figure: deduce a hidden figure from how many properties each guess shares with it (2 minutes).
//   4. Balloon: pump balloons and bank them before they burst (90 seconds, 8 balloons).
//   5. Window: click inside a window that shrinks with every hit (45 seconds).
enum class BatteryPart { Target, Code, Figure, Balloon, Window };
constexpr int kBatteryParts = 5;
const char* batteryPartName(BatteryPart part);
int batteryPartSeconds(BatteryPart part);

// ---- Target ----
struct TargetPuzzle {
    std::array<int, 4> numbers{};
    int target = 0;
    std::string solution; // one way, e.g. "(8 − 2) × (3 + 4) = 42"
};
// a op b for op one of + - * / (the ASCII characters); nothing for a division that isn't exact, a negative
// result or division by zero.
std::optional<int> targetCombine(int a, int b, char op);
// A way to make `target` using every number exactly once with whole-number steps, or nothing.
std::optional<std::string> solveTarget(const std::vector<int>& numbers, int target);
// Four numbers from 1 to 12 and a target from 10 to 99 that can be made from all four, but not just by adding
// them up.
TargetPuzzle generateTargetPuzzle(Random& rng);

// ---- Code Match ----
struct CodeItem {
    std::string code;                 // e.g. "K7P-Q2X9"
    std::vector<std::string> choices; // four, distinct
    int correct = 0;
};
// The code and three near copies, each a different single change: a look-alike character (S/5, B/8, O/0 ...)
// or two neighbouring characters swapped.
CodeItem generateCodeItem(Random& rng);

// ---- Hidden Figure ----
// Three properties: shape (circle, square, triangle, diamond), colour (4) and fill (solid, outline, striped),
// 48 figures in all. Each guess is told how many of the three properties it shares with the hidden figure.
struct BatteryFigure {
    int shape = 0;
    int colour = 0;
    int fill = 0;
    bool operator==(const BatteryFigure& o) const { return shape == o.shape && colour == o.colour && fill == o.fill; }
};
constexpr int kFigureShapes = 4, kFigureColours = 4, kFigureFills = 3;
int figureMatches(const BatteryFigure& a, const BatteryFigure& b);
BatteryFigure randomFigure(Random& rng);
// Points for finding a figure in this many guesses: 6 for one guess, one fewer per extra guess, at least 1.
int figurePoints(int guesses);

// ---- Balloon ----
// The pump on which each balloon bursts, uniform from 1 to 32: a balloon pumped fewer times than that can be
// banked for one point per pump. Stopping at 16 pumps is best on average (8 points a balloon).
constexpr int kBalloonMaxBurst = 32;
constexpr int kBatteryBalloons = 8;
std::vector<int> generateBurstPoints(Random& rng, int count = kBatteryBalloons);

// ---- Window ----
// The side of the window, as a share of the play area's shorter side, after `level` net hits: 0.32 × 0.9^level,
// never below 0.035. A miss takes the level down one.
double windowSide(int level);

// Each part's raw result scaled to 0-100: Target 12.5 a solve (8 solves for 100); Code 4 a net right answer
// (25 for 100); Figure 100 × points / 24; Balloon 100 × banked / 64; Window 2.5 a hit (40 for 100).
int batteryPartScore(BatteryPart part, double raw);

} // namespace qp
