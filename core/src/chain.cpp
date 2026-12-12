#include "quantcore/chain.hpp"

#include <algorithm>
#include <string>

namespace qp {

namespace {
constexpr int kMax = 999;

struct Option {
    char op;
    int lo;
    int hi;
};

std::string stepText(char op, int operand)
{
    switch (op) {
    case '+': return "+ " + std::to_string(operand);
    case '-': return "\xE2\x88\x92 " + std::to_string(operand);
    case '*': return "\xC3\x97 " + std::to_string(operand);
    default: return "\xC3\xB7 " + std::to_string(operand);
    }
}

int apply(char op, int value, int operand)
{
    switch (op) {
    case '+': return value + operand;
    case '-': return value - operand;
    case '*': return value * operand;
    default: return value / operand;
    }
}

// The operations open to a running total, each with the operand range that keeps the total within 1..999.
std::vector<Option> options(int value, int tier)
{
    std::vector<Option> raw = {{'+', 10, 99}, {'-', 10, 99}};
    if (tier >= 2) {
        raw.push_back({'*', 2, 5});
        raw.push_back({'/', 2, 5});
    }
    if (tier >= 3) {
        raw.push_back({'*', 6, 9});
        raw.push_back({'/', 6, 9});
        raw.push_back({'+', 100, 999});
        raw.push_back({'-', 100, 999});
    }
    std::vector<Option> open;
    for (Option o : raw) {
        if (o.op == '+')
            o.hi = std::min(o.hi, kMax - value);
        else if (o.op == '-')
            o.hi = std::min(o.hi, value - 1);
        else if (o.op == '*')
            o.hi = std::min(o.hi, kMax / std::max(1, value));
        if (o.op == '/') {
            bool any = false;
            for (int d = o.lo; d <= o.hi; ++d)
                any = any || value % d == 0;
            if (!any)
                continue;
        }
        if (o.hi >= o.lo)
            open.push_back(o);
    }
    return open;
}

// An operand for the option: any in range, or for ÷ an exact divisor.
int drawOperand(Random& rng, const Option& o, int value)
{
    if (o.op != '/')
        return rng.uniformInt(o.lo, o.hi);
    std::vector<int> divisors;
    for (int d = o.lo; d <= o.hi; ++d)
        if (value % d == 0)
            divisors.push_back(d);
    return rng.pick(divisors);
}
} // namespace

int chainLength(int index, int count)
{
    const int third = std::max(1, count / 3);
    return index < third ? 4 : index < 2 * third ? 6 : 8;
}

int chainTier(int index, int count)
{
    const int third = std::max(1, count / 3);
    return index < third ? 1 : index < 2 * third ? 2 : 3;
}

ChainPuzzle generateChain(Random& rng, int length, int tier)
{
    ChainPuzzle puzzle;
    puzzle.tier = tier;
    puzzle.start = rng.uniformInt(12, tier >= 3 ? 199 : 99);
    int value = puzzle.start;
    char lastOp = 0;
    int lastOperand = 0;
    for (int i = 0; i < length; ++i) {
        const std::vector<Option> open = options(value, tier);
        char op = 0;
        int operand = 0;
        for (int tries = 0; tries < 20; ++tries) {
            const Option& o = open[static_cast<std::size_t>(rng.uniformInt(0, static_cast<int>(open.size()) - 1))];
            op = o.op;
            operand = drawOperand(rng, o, value);
            if (op != lastOp || operand != lastOperand)
                break;
        }
        if (op == lastOp && operand == lastOperand) {
            // Twenty draws all repeated the last step: take the first different step there is.
            for (const Option& o : open) {
                for (int v = o.lo; v <= o.hi; ++v) {
                    const bool exact = o.op != '/' || value % v == 0;
                    if (exact && (o.op != lastOp || v != lastOperand)) {
                        op = o.op;
                        operand = v;
                        break;
                    }
                }
                if (op != lastOp || operand != lastOperand)
                    break;
            }
        }
        value = apply(op, value, operand);
        ChainStep step;
        step.op = op;
        step.operand = operand;
        step.value = value;
        step.text = stepText(op, operand);
        puzzle.steps.push_back(step);
        lastOp = op;
        lastOperand = operand;
    }
    puzzle.answer = value;
    return puzzle;
}

std::vector<ChainPuzzle> generateChainGame(Random& rng, int count)
{
    std::vector<ChainPuzzle> game;
    for (int i = 0; i < count; ++i)
        game.push_back(generateChain(rng, chainLength(i, count), chainTier(i, count)));
    return game;
}

} // namespace qp
