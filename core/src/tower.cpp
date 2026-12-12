#include "quantcore/tower.hpp"

#include <algorithm>
#include <cmath>
#include <deque>
#include <map>

namespace qp {

bool towerCanMove(const TowerState& state, int from, int to)
{
    if (from < 0 || from >= kTowerCount || to < 0 || to >= kTowerCount || from == to)
        return false;
    return !state.towers[static_cast<std::size_t>(from)].empty()
           && static_cast<int>(state.towers[static_cast<std::size_t>(to)].size()) < kTowerCapacity;
}

TowerState towerMove(const TowerState& state, int from, int to)
{
    if (!towerCanMove(state, from, to))
        return state;
    TowerState next = state;
    auto& source = next.towers[static_cast<std::size_t>(from)];
    next.towers[static_cast<std::size_t>(to)].push_back(source.back());
    source.pop_back();
    return next;
}

std::string towerKey(const TowerState& state)
{
    std::string key;
    for (int t = 0; t < kTowerCount; ++t) {
        if (t > 0)
            key += '|';
        for (int floor : state.towers[static_cast<std::size_t>(t)])
            key += static_cast<char>('A' + floor);
    }
    return key;
}

namespace {

// Every state reachable from `start`, with its distance.
std::map<std::string, std::pair<TowerState, int>> explore(const TowerState& start)
{
    std::map<std::string, std::pair<TowerState, int>> seen;
    std::deque<TowerState> queue{start};
    seen.emplace(towerKey(start), std::make_pair(start, 0));
    while (!queue.empty()) {
        const TowerState state = queue.front();
        queue.pop_front();
        const int d = seen.at(towerKey(state)).second;
        for (int from = 0; from < kTowerCount; ++from)
            for (int to = 0; to < kTowerCount; ++to) {
                if (!towerCanMove(state, from, to))
                    continue;
                const TowerState next = towerMove(state, from, to);
                if (seen.emplace(towerKey(next), std::make_pair(next, d + 1)).second)
                    queue.push_back(next);
            }
    }
    return seen;
}

std::vector<int> sortedFloors(const TowerState& state)
{
    std::vector<int> all;
    for (const auto& tower : state.towers)
        all.insert(all.end(), tower.begin(), tower.end());
    std::sort(all.begin(), all.end());
    return all;
}

} // namespace

int towerDistance(const TowerState& from, const TowerState& to)
{
    if (sortedFloors(from) != sortedFloors(to))
        return -1;
    for (const auto& tower : to.towers)
        if (static_cast<int>(tower.size()) > kTowerCapacity)
            return -1;
    const auto seen = explore(from);
    const auto it = seen.find(towerKey(to));
    return it == seen.end() ? -1 : it->second.second;
}

TowerLevel generateTowerLevel(Random& rng, int floors, int minMoves)
{
    floors = std::max(2, std::min(floors, kTowerCount * kTowerCapacity));
    for (;;) {
        // Deal the floors, in a random order, onto random towers with room.
        std::vector<int> order(static_cast<std::size_t>(floors));
        for (int i = 0; i < floors; ++i)
            order[static_cast<std::size_t>(i)] = i;
        rng.shuffle(order.begin(), order.end());
        TowerState start;
        for (int floor : order) {
            int t = rng.uniformInt(0, kTowerCount - 1);
            while (static_cast<int>(start.towers[static_cast<std::size_t>(t)].size()) >= kTowerCapacity)
                t = (t + 1) % kTowerCount;
            start.towers[static_cast<std::size_t>(t)].push_back(floor);
        }
        std::vector<TowerState> candidates;
        for (const auto& entry : explore(start))
            if (entry.second.second == minMoves)
                candidates.push_back(entry.second.first);
        if (candidates.empty())
            continue;
        TowerLevel level;
        level.start = start;
        level.target = rng.pick(candidates);
        level.floors = floors;
        level.minMoves = minMoves;
        level.seconds = 15 + 5 * minMoves;
        return level;
    }
}

std::vector<TowerLevel> generateTowerGame(Random& rng)
{
    static const int moves[kTowerLevels] = {2, 3, 3, 4, 5, 5, 6, 7, 8, 9};
    static const int floors[kTowerLevels] = {3, 3, 4, 4, 4, 5, 5, 5, 6, 6};
    std::vector<TowerLevel> levels;
    for (int i = 0; i < kTowerLevels; ++i)
        levels.push_back(generateTowerLevel(rng, floors[i], moves[i]));
    return levels;
}

int towerLevelPoints(bool solved, int moves, int minMoves, double secondsLeft, int seconds)
{
    if (!solved || seconds <= 0)
        return 0;
    const int extra = std::max(0, moves - minMoves);
    const int movePoints = std::max(20, 100 - 20 * extra);
    const double share = std::max(0.0, std::min(1.0, secondsLeft / seconds));
    return movePoints + static_cast<int>(std::lround(50.0 * share));
}

} // namespace qp
