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

// The seven reasoning drills: "routes", "samples", "logic", "maths", "pattern", "trace" and "shift". Ten questions in
// three minutes. An unknown mode has no questions.
constexpr int kChallengeQuestions = 10;
constexpr int kChallengeSeconds = 180;
std::vector<ChallengeQuestion> challengePaper(Random& rng, const std::string& mode);

// One question for a mock assessment: "logic", "trace" or "algorithms", from slot 0 (easiest) to 4. Trace and
// algorithm answers are whole numbers.
ChallengeQuestion challengeQuestion(Random& rng, const std::string& skill, int slot);

} // namespace qp
