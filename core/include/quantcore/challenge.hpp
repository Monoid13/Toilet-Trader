#pragma once

#include "random.hpp"

#include <string>
#include <vector>

namespace qp {

struct ChallengeQuestion {
    std::string kind;
    std::string prompt;
    std::vector<std::string> choices;
    int correct = 0;
    std::string working;
    std::string level;
};

// A second time limit starts a fresh clock for section two. Zero means
// both sections share the first clock. Untimed interview sets have no clock.
struct ChallengePlan {
    int firstCount = 0, secondCount = 0;
    int seconds = 0, secondSeconds = 0;
    bool discussion = false;
    int size() const { return firstCount + secondCount; }
};

ChallengePlan challengePlan(const std::string& mode);
std::vector<ChallengeQuestion> challengePaper(Random& rng, const std::string& mode);

} // namespace qp
