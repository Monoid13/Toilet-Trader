#pragma once

#include "quantcore/random.hpp"

#include <array>
#include <string>
#include <vector>

namespace qp {

// Tower: a planning puzzle in the style of the Tower of London task. Three towers hold lettered, coloured
// floors, at most kTowerCapacity on each. Only the top floor of a tower can move, onto another tower with room.
// Rebuild the target in as few moves as you can before the level's clock runs out.
constexpr int kTowerCount = 3;
constexpr int kTowerCapacity = 4;
constexpr int kTowerLevels = 10;

struct TowerState {
    // Each tower from the bottom up; a floor is 0, 1, 2 ... (shown as A, B, C ... in its own colour).
    std::array<std::vector<int>, kTowerCount> towers;

    bool operator==(const TowerState& other) const { return towers == other.towers; }
    bool operator!=(const TowerState& other) const { return !(*this == other); }
};

// True when tower `from` has a floor and tower `to` (a different one) has room.
bool towerCanMove(const TowerState& state, int from, int to);
// The state after moving the top floor of `from` onto `to`; the same state when the move is not allowed.
TowerState towerMove(const TowerState& state, int from, int to);
// The fewest moves from one state to the other (breadth-first search); -1 when they hold different floors.
int towerDistance(const TowerState& from, const TowerState& to);
// "AB|C|" style text, bottom first, for tests and keys.
std::string towerKey(const TowerState& state);

struct TowerLevel {
    TowerState start;
    TowerState target;
    int floors = 3;
    int minMoves = 2;
    int seconds = 25; // the level's clock
};

// A level with this many floors whose target is exactly `minMoves` moves from the start.
TowerLevel generateTowerLevel(Random& rng, int floors, int minMoves);
// The ten levels of a game, from 2 minimum moves up to 9, with 3 floors at first and 6 at the end.
std::vector<TowerLevel> generateTowerGame(Random& rng);

// A level's points: 0 unless solved in time; otherwise 100 for the fewest moves, 20 less for each move over
// that (never below 20), plus up to 50 for the share of the clock left: round(50 × secondsLeft / seconds).
int towerLevelPoints(bool solved, int moves, int minMoves, double secondsLeft, int seconds);
constexpr int kTowerMaxPoints = 150 * kTowerLevels;

} // namespace qp
