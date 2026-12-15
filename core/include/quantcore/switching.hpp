#pragma once

#include "quantcore/random.hpp"

#include <vector>

namespace qp {

// Two Rules: 90 seconds of digits from 1 to 9 (never 5). Where the digit sits says which rule to answer by:
//   rule 0, top band:    odd (left) or even (right)
//   rule 1, bottom band: under 5 (left) or over 5 (right)
//   rule 2, middle ring: prime (left) or not prime (right); only in the last 30 seconds
// +1 for a right answer, −1 for a wrong one.
constexpr int kTwoRulesSeconds = 90;
constexpr int kTwoRulesPhases = 3;     // a new phase every 30 seconds
constexpr int kTwoRulesPhaseSeconds = 30;

struct SwitchTrial {
    int digit = 1;
    int rule = 0;
    bool switched = false;    // a different rule from the trial before (false for the first of a phase)
    bool answerLeft = false;
    // The rule's answer differs from the other two-way rule's: odd/even against under/over 5 for rules 0 and 1,
    // and prime against odd/even for rule 2.
    bool incongruent = false;
};

// The answer to a digit under a rule: true for left.
bool switchAnswerLeft(int rule, int digit);

// Phase 0: the rules alternate two at a time (0, 0, 1, 1, 0, 0, …). Phase 1: rules 0 and 1 at random, switching on
// half the trials. Phase 2: all three rules, switching on about 60% of trials. In every phase about half the
// trials are incongruent, and never more than four answers in a row are on the same side.
std::vector<SwitchTrial> generateSwitchTrials(Random& rng, int phase, int count);
// The target share of switch trials in a phase: 0.5, 0.5, 0.6.
double switchRate(int phase);

// Look Back: three blocks, 1-back, 2-back and 3-back. Letters flash one at a time; tap MATCH when the letter is the
// same as the one N before it.
constexpr int kLookBackBlocks = 3;
constexpr int kLookBackItems = 20;   // scored items in a block, after the first N
constexpr int kLookBackTargets = 6;  // 30% of them
constexpr int kLookBackLures = 3;    // 15%: the same as the letter N − 1 or N + 1 before, but not N before
constexpr int kLookBackShowMs = 600;
constexpr int kLookBackGapMs = 1600;
// The letters, chosen to look alike: B D G P T V K H.
constexpr int kLookBackLetterCount = 8;
const char* lookBackLetter(int index);

struct BackBlock {
    int n = 1;
    std::vector<int> letters;  // indices into the letter set; kLookBackItems + n of them
    std::vector<bool> target;  // the same as the letter n before
    std::vector<bool> lure;    // not a target, but the same as the letter n − 1 (when n ≥ 2) or n + 1 before
};

std::vector<BackBlock> generateLookBack(Random& rng);
// round(100 × (hits − false alarms) / targets), never below 0; 0 when there are no targets.
int lookBackScore(int hits, int falseAlarms, int targets);

} // namespace qp
