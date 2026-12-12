#pragma once

#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// Likelihood List: put five events in order, from most likely to least likely. The events come from dice,
// coins, cards, urns, birthdays, poker hands and random numbers, each with an exact probability. Rounds get
// harder: in later rounds the chances sit closer together.
constexpr int kLikelihoodRounds = 8;
constexpr int kLikelihoodEvents = 5;
constexpr int kLikelihoodPairs = kLikelihoodEvents * (kLikelihoodEvents - 1) / 2; // 10 per round

struct LikelihoodEvent {
    std::string text;    // UTF-8, e.g. "Two dice total exactly 7"
    double probability = 0.0;
    std::string working; // e.g. "6/36 = 16.7%"
    int family = 0;      // which kind of event (0 .. likelihoodFamilyCount() - 1)
};

struct LikelihoodRound {
    std::vector<LikelihoodEvent> events; // in the order shown
    std::vector<int> ranking;            // indices into events, most likely first
    int tier = 1;                        // 1-3: how close the chances may be
};

int likelihoodFamilyCount();
// An event of the given family with random parameters.
LikelihoodEvent generateLikelihoodEvent(Random& rng, int family);
// Five events whose chances differ by at least a factor of 1.6 (tier 1), 1.3 (tier 2) or 1.15 (tier 3) from
// one to the next, and by at least 0.3 percentage points; no two with the same text, at most two of a family.
LikelihoodRound generateLikelihoodRound(Random& rng, int tier);
// Eight rounds: three of tier 1, three of tier 2, two of tier 3.
std::vector<LikelihoodRound> generateLikelihoodGame(Random& rng);
// The smallest ratio allowed between neighbouring chances in a round of this tier.
double likelihoodMinRatio(int tier);

// How many of the 10 pairs of events `order` (indices, most likely first) puts the right way round.
int likelihoodPairsRight(const LikelihoodRound& round, const std::vector<int>& order);

} // namespace qp
