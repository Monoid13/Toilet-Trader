#pragma once

#include "quantcore/random.hpp"
#include "quantcore/rational.hpp"

#include <string>
#include <vector>

namespace qp {

// Fair Price: 20 bets in 10 minutes, no going back. Each bet describes a game on dice, cards, coins or a bag of
// balls and what it pays; pick its fair price (the expected payoff) from five prices. +1 for the right one, −1
// for a wrong one when negative marking is on, 0 for a skip.
constexpr int kFairPriceQuestions = 20;
constexpr int kFairPriceSeconds = 600;

// The kinds of bet, and what their params mean. Cards come from a shuffled 52-card deck; "face card" is J, Q or K.
// Tier 1, a fixed payout P (dollars) on an event:
//   DiceThreshold   {P, k}            two dice total k or more
//   CardPair        {P, rel}          the top two cards are the same colour (rel 0), suit (1) or rank (2)
//   CoinsExactly    {P, n, k}         n coins show exactly k heads
//   CardUnion       {P, group, suit}  one card is in the group or of the suit; group 0 face card (12 cards),
//                                     1 ace (4), 2 ace or face card (16), 3 even number card 2–10 (20);
//                                     suit 0 heart, 1 diamond, 2 club, 3 spade
//   AnyFace         {P, n, v}         at least one of n dice shows v
//   ThreeDiceTotal  {P, k}            three dice total exactly k
//   BothFromGroup   {P, group}        the top two cards are both in the group: 0 face card, 1 ace, 2 heart,
//                                     3 ace or face card
//   DiceProduct     {P, k}            the product of two dice is k or more
// Tier 2, a payout that varies, $m per unit:
//   DiceDifference  {m, s}            two s-sided dice: m × |difference|
//   DiceMinMax      {m, s, which}     two s-sided dice: m × the smaller (which 0) or the larger (1)
//   DistinctFaces   {m, n}            n dice: m for each different number showing
//   DiceCall        {m, k}            two dice: m × max(total − k, 0)
//   DiePut          {m, k, s}         one s-sided die: m × max(k − roll, 0)
//   TwoSided        {a, b, win, lose} one card: +a if it is in the win group (0 red, 1 heart, 2 red face card),
//                                     −b if in the lose group (0 club, 1 black ace, 2 spade, 3 black card)
//   UrnPair         {m, n, which}     balls 1..n, two drawn without replacement: m × the larger (0) or smaller (1)
//   CardPoints      {m, ace, face}    one card: m × its points, ace = ace points, J/Q/K = face points, others pips
// Tier 3, conditioning and choices:
//   CallAfterReveal {m, k, v}         two dice, the first shows v: m × max(total − k, 0)
//   KeepOrTake      {m, c, s}         one s-sided die: after seeing it, take m × roll or a fixed c
//   UntilAce        {m, n, aces}      n cards with `aces` aces, turned over until the first ace: m per card turned,
//                                     the ace included
//   UntilHigh       {m, t, s}         roll an s-sided die until it shows t or more: m × the total of all rolls
//   RerollFee       {m, c, s}         one s-sided die for m × roll; you may pay c once to reroll and keep the
//                                     new roll
//   AtLeastOneGiven {m, v}            two dice, and at least one shows v: m × the total
enum class FairKind { DiceThreshold, CardPair, CoinsExactly, CardUnion, AnyFace, ThreeDiceTotal, BothFromGroup,
                      DiceProduct, DiceDifference, DiceMinMax, DistinctFaces, DiceCall, DiePut, TwoSided, UrnPair,
                      CardPoints, CallAfterReveal, KeepOrTake, UntilAce, UntilHigh, RerollFee, AtLeastOneGiven };
constexpr int kFairKinds = 22;

struct FairBet {
    int tier = 1;
    FairKind kind{};
    std::vector<int> params; // as listed above, so a test can rebuild the game
    std::string prompt;
    Rational fair;           // the expected payoff
    std::vector<Rational> choices; // five prices, one of them fair
    int correct = 0;
    std::vector<std::string> mistakes; // per choice: the mistake that leads to it ("" for the right one)
    std::string working;
};

// 1, 2 or 3.
int fairKindTier(FairKind kind);
const char* fairKindName(FairKind kind);

// One bet of this kind. Its five choices differ from each other by at least $0.25 and by at least 8% of the
// larger, so the closest is never in doubt.
FairBet generateFairBet(Random& rng, FairKind kind);
// Twenty bets: 7 of tier 1, 7 of tier 2 and 6 of tier 3, in that order, each kind at most once.
std::vector<FairBet> generateFairPricePaper(Random& rng);

// "$4.17", "−$1.50", to the cent.
std::string formatFairPrice(const Rational& r);

} // namespace qp
