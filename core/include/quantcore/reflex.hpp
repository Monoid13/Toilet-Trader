#pragma once

#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// Arrow Game: 60 seconds of five-arrow rows. Answer the direction of the centre arrow and ignore the ones either
// side of it; when the arrows are red, answer the opposite way. +1 for a right answer, −1 for a wrong one.
constexpr int kArrowSeconds = 60;

struct ArrowTrial {
    bool centreLeft = false; // the centre arrow points left
    bool flanksLeft = false; // the four outer arrows point left
    bool red = false;        // answer the opposite of the centre
    // The right answer: true for left.
    bool answerLeft() const { return red ? !centreLeft : centreLeft; }
    bool congruent() const { return centreLeft == flanksLeft; }
    // "<<<<<" style text, for tests and the results.
    std::string text() const;
};

// Half the trials have flanks that disagree with the centre, and about a third are red; never more than three
// red ones in a row.
std::vector<ArrowTrial> generateArrowTrials(Random& rng, int count);

// Reaction Time: the screen turns green after an unpredictable wait and you click as fast as you can. Five
// rounds, averaged. Clicking before green restarts the round.
constexpr int kReactionRounds = 5;
// A wait from 1.5 to 5 seconds, in milliseconds.
int reactionDelayMs(Random& rng);
// Points from an average reaction time: 100 at 200 ms or faster, falling by 1 for every 3 ms over that, 0 at
// 500 ms or slower.
int reactionPoints(double averageMs);

} // namespace qp
