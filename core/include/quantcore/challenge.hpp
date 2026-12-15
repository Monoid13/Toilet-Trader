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
};

// Ten distinct prompts. Mixed papers switch skills halfway through.
std::vector<ChallengeQuestion> challengePaper(Random& rng, const std::string& mode);

} // namespace qp
