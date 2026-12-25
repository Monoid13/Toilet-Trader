#include "quantcore/arithmetic.hpp"

#include <utility>
#include <vector>

namespace qp {

namespace {

void orderRange(int& lo, int& hi)
{
    if (lo > hi)
        std::swap(lo, hi);
}

} // namespace

ArithmeticSettings harderArithmetic()
{
    ArithmeticSettings s;
    s.addLeftMin = s.addRightMin = 50;
    s.addLeftMax = s.addRightMax = 999;
    s.mulLeftMin = 6;
    s.mulLeftMax = 19;
    s.mulRightMin = 12;
    s.mulRightMax = 99;
    return s;
}

ArithmeticGenerator::ArithmeticGenerator(ArithmeticSettings settings)
{
    setSettings(settings);
}

void ArithmeticGenerator::setSettings(const ArithmeticSettings& settings)
{
    settings_ = settings;
    orderRange(settings_.addLeftMin, settings_.addLeftMax);
    orderRange(settings_.addRightMin, settings_.addRightMax);
    orderRange(settings_.mulLeftMin, settings_.mulLeftMax);
    orderRange(settings_.mulRightMin, settings_.mulRightMax);
    if (!settings_.anyOperationEnabled())
        settings_.addition = true;
    lastText_.clear();
}

ArithmeticProblem ArithmeticGenerator::next(Random& rng)
{
    ArithmeticProblem problem = generate(rng);
    for (int attempt = 0; attempt < 5 && problem.text == lastText_; ++attempt)
        problem = generate(rng);
    lastText_ = problem.text;
    return problem;
}

ArithmeticProblem ArithmeticGenerator::generate(Random& rng) const
{
    std::vector<char> ops;
    if (settings_.addition)
        ops.push_back('+');
    if (settings_.subtraction)
        ops.push_back('-');
    if (settings_.multiplication)
        ops.push_back('*');
    if (settings_.division)
        ops.push_back('/');

    const char op = rng.pick(ops);
    ArithmeticProblem p;
    p.operation = op;

    switch (op) {
    case '+':
    case '-': {
        const long long a = rng.uniformInt(settings_.addLeftMin, settings_.addLeftMax);
        const long long b = rng.uniformInt(settings_.addRightMin, settings_.addRightMax);
        if (op == '+') {
            p.text = std::to_string(a) + " + " + std::to_string(b);
            p.answer = a + b;
        } else {
            p.text = std::to_string(a + b) + " \xE2\x88\x92 " + std::to_string(a);
            p.answer = b;
        }
        break;
    }
    case '*': {
        const long long a = rng.uniformInt(settings_.mulLeftMin, settings_.mulLeftMax);
        const long long b = rng.uniformInt(settings_.mulRightMin, settings_.mulRightMax);
        p.text = std::to_string(a) + " \xC3\x97 " + std::to_string(b);
        p.answer = a * b;
        break;
    }
    default: {
        long long a = rng.uniformInt(settings_.mulLeftMin, settings_.mulLeftMax);
        if (a == 0)
            a = 1;
        const long long b = rng.uniformInt(settings_.mulRightMin, settings_.mulRightMax);
        p.text = std::to_string(a * b) + " \xC3\xB7 " + std::to_string(a);
        p.answer = b;
        break;
    }
    }
    return p;
}

} // namespace qp
