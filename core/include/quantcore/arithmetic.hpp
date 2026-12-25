#pragma once

#include "quantcore/random.hpp"

#include <string>

namespace qp {

// Zetamac-style arithmetic drill. Subtraction problems are addition problems
// in reverse and division problems are multiplication problems in reverse,
// exactly like the original game, so every answer is a whole number.
struct ArithmeticSettings {
    bool addition = true;
    int addLeftMin = 2;
    int addLeftMax = 100;
    int addRightMin = 2;
    int addRightMax = 100;

    bool subtraction = true;

    bool multiplication = true;
    int mulLeftMin = 2;
    int mulLeftMax = 12;
    int mulRightMin = 2;
    int mulRightMax = 100;

    bool division = true;

    int durationSeconds = 120;

    bool anyOperationEnabled() const { return addition || subtraction || multiplication || division; }
};

// Zetamac's Harder mode: sums of numbers from 50 to 999 and products of 6–19 by 12–99, and both in reverse. The
// defaults above are its Normal mode.
ArithmeticSettings harderArithmetic();

struct ArithmeticProblem {
    std::string text;
    long long answer = 0;
    char operation = '+';
};

class ArithmeticGenerator {
public:
    explicit ArithmeticGenerator(ArithmeticSettings settings = {});

    const ArithmeticSettings& settings() const { return settings_; }
    void setSettings(const ArithmeticSettings& settings);

    ArithmeticProblem next(Random& rng);

private:
    ArithmeticProblem generate(Random& rng) const;

    ArithmeticSettings settings_;
    std::string lastText_;
};

} // namespace qp
