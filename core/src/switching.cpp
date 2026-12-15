#include "quantcore/switching.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace qp {

namespace {

const int kDigits[] = {1, 2, 3, 4, 6, 7, 8, 9};

bool isPrimeDigit(int d)
{
    return d == 2 || d == 3 || d == 7;
}

int otherRule(int rule)
{
    return rule == 0 ? 1 : 0;
}

} // namespace

bool switchAnswerLeft(int rule, int digit)
{
    switch (rule) {
    case 0: return digit % 2 == 1;
    case 1: return digit < 5;
    default: return isPrimeDigit(digit);
    }
}

double switchRate(int phase)
{
    return phase >= 2 ? 0.6 : 0.5;
}

std::vector<SwitchTrial> generateSwitchTrials(Random& rng, int phase, int count)
{
    std::vector<SwitchTrial> trials;
    int run = 0;
    bool lastLeft = false;
    int lastDigit = 0;
    for (int i = 0; i < count; ++i) {
        SwitchTrial t;
        if (phase <= 0) {
            t.rule = (i / 2) % 2;
        } else if (i == 0) {
            t.rule = rng.uniformInt(0, phase >= 2 ? 2 : 1);
        } else {
            const int prev = trials.back().rule;
            if (!rng.chance(switchRate(phase)))
                t.rule = prev;
            else if (phase == 1)
                t.rule = 1 - prev;
            else
                t.rule = (prev + rng.uniformInt(1, 2)) % 3;
        }
        t.switched = i > 0 && t.rule != trials.back().rule;
        t.incongruent = rng.chance(0.5);
        // After four answers on one side, the next goes the other way.
        const bool forced = run >= 4;
        std::vector<int> options, fresh;
        for (int d : kDigits) {
            const bool left = switchAnswerLeft(t.rule, d);
            if (forced && left == lastLeft)
                continue;
            if ((left != switchAnswerLeft(otherRule(t.rule), d)) != t.incongruent)
                continue;
            options.push_back(d);
            if (d != lastDigit)
                fresh.push_back(d);
        }
        t.digit = rng.pick(fresh.empty() ? options : fresh);
        t.answerLeft = switchAnswerLeft(t.rule, t.digit);
        run = (i > 0 && t.answerLeft == lastLeft) ? run + 1 : 1;
        lastLeft = t.answerLeft;
        lastDigit = t.digit;
        trials.push_back(t);
    }
    return trials;
}

const char* lookBackLetter(int index)
{
    static const char* const letters[kLookBackLetterCount] = {"B", "D", "G", "P", "T", "V", "K", "H"};
    return letters[std::max(0, std::min(kLookBackLetterCount - 1, index))];
}

std::vector<BackBlock> generateLookBack(Random& rng)
{
    std::vector<BackBlock> blocks;
    for (int n = 1; n <= kLookBackBlocks; ++n) {
        for (;;) {
            const int length = kLookBackItems + n;
            std::vector<int> eligible;
            for (int i = n; i < length; ++i)
                eligible.push_back(i);
            rng.shuffle(eligible.begin(), eligible.end());
            BackBlock b;
            b.n = n;
            b.target.assign(static_cast<std::size_t>(length), false);
            b.lure.assign(static_cast<std::size_t>(length), false);
            std::vector<bool>& target = b.target;
            std::vector<bool>& lure = b.lure;
            for (int k = 0; k < kLookBackTargets; ++k)
                target[static_cast<std::size_t>(eligible[static_cast<std::size_t>(k)])] = true;
            int lures = 0;
            for (std::size_t k = kLookBackTargets; k < eligible.size() && lures < kLookBackLures; ++k) {
                const int i = eligible[k];
                if (n >= 2 || i >= n + 1) {
                    lure[static_cast<std::size_t>(i)] = true;
                    ++lures;
                }
            }

            std::vector<int>& letters = b.letters;
            bool ok = true;
            for (int i = 0; i < length && ok; ++i) {
                auto at = [&letters](int j) { return letters[static_cast<std::size_t>(j)]; };
                if (target[static_cast<std::size_t>(i)]) {
                    letters.push_back(at(i - n));
                    continue;
                }
                if (lure[static_cast<std::size_t>(i)]) {
                    std::vector<int> options;
                    if (n >= 2 && at(i - n + 1) != at(i - n))
                        options.push_back(at(i - n + 1));
                    if (i - n - 1 >= 0 && at(i - n - 1) != at(i - n))
                        options.push_back(at(i - n - 1));
                    if (options.empty()) {
                        ok = false;
                        break;
                    }
                    letters.push_back(rng.pick(options));
                    continue;
                }
                // Anything else must not match N back, nor N ± 1 back.
                std::vector<int> options;
                for (int c = 0; c < kLookBackLetterCount; ++c) {
                    if (i - n >= 0 && c == at(i - n))
                        continue;
                    if (n >= 2 && i - n + 1 >= 0 && c == at(i - n + 1))
                        continue;
                    if (i - n - 1 >= 0 && c == at(i - n - 1))
                        continue;
                    options.push_back(c);
                }
                letters.push_back(rng.pick(options));
            }
            if (!ok)
                continue;
            blocks.push_back(std::move(b));
            break;
        }
    }
    return blocks;
}

int lookBackScore(int hits, int falseAlarms, int targets)
{
    if (targets <= 0)
        return 0;
    const double s = 100.0 * (hits - falseAlarms) / targets;
    return std::max(0, static_cast<int>(std::lround(s)));
}

} // namespace qp
