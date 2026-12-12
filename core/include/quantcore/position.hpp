#pragma once

#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// Position Tracker: fills flash past one at a time, in trading lingo; keep the net position and the cash in
// your head, then mark the position to market. One lot moving one point is $1.
struct PositionFill {
    int side = 1;     // +1: you buy, −1: you sell
    int qty = 1;
    int price = 100;
    int phrasing = 0; // 0 .. kPositionPhrasingCount − 1
    std::string text;
};

constexpr int kPositionPhrasingCount = 8;

// +1 when the phrasing means you buy, −1 when you sell:
// 0 "You buy 3 @ 101", 1 "You sell 3 @ 101", 2 "You lift the 102 offer for 4", 3 "You hit the 101 bid for 4",
// 4 "Your 100 bid is hit for 6", 5 "Your 103 offer is lifted for 2", 6 "You're given on 5 at 102",
// 7 "You're taken on 5 at 103".
int positionPhrasingSide(int phrasing);
// The phrasing with {q} for the quantity and {p} for the price.
const char* positionPhrasingTemplate(int phrasing);
std::string positionFillText(int phrasing, int qty, int price);

struct PositionRound {
    std::vector<PositionFill> fills;
    int mark = 100;
    int position = 0;   // net lots, + long
    long long cash = 0; // + received, − paid
    long long pnl = 0;  // position × mark + cash
    int tier = 1;
    std::string explanation;
};

// Tier 1: 5 plain buys and sells of 1-5 lots. Tier 2: 7 fills of 1-9 lots, adding hit / lift phrasings.
// Tier 3: 9 fills of 1-20 lots in dealer lingo only. Prices drift by at most 2 a fill; the mark is within 3
// of the last price.
PositionRound generatePositionRound(Random& rng, int tier);
// Tiers 1, 1, 1, 2, 2, 2, 3, 3 for eight rounds.
std::vector<PositionRound> generatePositionGame(Random& rng, int rounds = 8);
int positionRoundTier(int index, int rounds = 8);

// 2 when exact, 1 within max($2, 5% of the true P&L), else 0.
int gradePositionPnl(long long exact, long long given);
// "+$18", "−$502", "$0", with thousands commas.
std::string formatPnl(long long value);

} // namespace qp
