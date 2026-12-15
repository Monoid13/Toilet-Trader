#include "modules.hpp"

namespace qp {

using namespace learnkit;

LearnModule learnModuleEv()
{
    LearnModule m;
    m.id = "ev";
    m.title = "Expected value";
    m.glyph = "E";
    m.summary = "Linearity, indicator variables, waiting times, optimal stopping and maxima and minima.";

    m.lessons.push_back(Lesson{
        "ev-linearity", "Expected value and linearity",
        "The average payoff, and the rule that makes most EV questions easy.", 6,
        {
            formula("E[X] = ∑ x × P(X = x)"),
            formula("E[X + Y] = E[X] + E[Y]"),
            para("This holds always, even when X and Y depend on each other."),
            formula("E[XY] = E[X] × E[Y]"),
            para("This one holds only when X and Y are independent."),
            para("The fair price of a bet is its expected payoff."),
        },
        {
            {"ev-linearity-e1", "Dice and coins",
             "What is the expected value of one die, of the sum of 10 dice, and of the heads in 100 flips?",
             "One die: (1 + 2 + … + 6) ÷ 6 = 21/6 = 3.5.\nTen dice: 10 × 3.5 = 35, by linearity.\nHeads in 100 "
             "flips: 100 × ½ = 50.",
             "3.5, 35 and 50"},
            {"ev-linearity-e2", "Paid the square",
             "A game rolls a die and pays the square of the face in dollars. What is its fair price?",
             "(1 + 4 + 9 + 16 + 25 + 36) ÷ 6 = 91/6 ≈ $15.17. Note this is more than 3.5² = 12.25.", "$15.17"},
            {"ev-linearity-e3", "Product of two dice", "What is the expected product of two dice?",
             "The dice are independent, so E[XY] = E[X] × E[Y] = 3.5 × 3.5 = 12.25.", "12.25"},
            {"ev-linearity-e4", "A $10 bet",
             "A bet pays $10 if two dice total 10 or more. What is it worth?",
             "Totals of 10, 11 and 12 have 3 + 2 + 1 = 6 ways: chance 6/36 = 1/6.\n$10 × 1/6 ≈ $1.67.",
             "$1.67"},
        },
        {
            "Thinking E[X²] = E[X]².",
            "Thinking linearity needs independence.",
        },
        {"probability", "fairprice"},
    });

    m.lessons.push_back(Lesson{
        "ev-indicators", "Indicator variables",
        "Find expected counts without finding the distribution.", 7,
        {
            para("To find an expected count, write it as a sum of 0/1 indicators, one for each thing that "
                 "might be counted. The expected count is the sum of their probabilities."),
            formula("E[count] = ∑ P(item i is counted)"),
            para("This works even when the indicators depend on each other, because linearity always holds."),
        },
        {
            {"ev-indicators-e1", "Fixed points of a shuffle",
             "A deck of n cards is shuffled. On average, how many cards stay in their original place?",
             "Card i stays put with chance 1/n. Add over n cards: n × 1/n = 1, whatever n is.", "1"},
            {"ev-indicators-e2", "Distinct faces",
             "A die is rolled 6 times. How many different faces appear, on average?",
             "Face j is missed with chance (5/6)⁶, so it appears with chance 1 − (5/6)⁶.\n"
             "6 × (1 − (5/6)⁶) ≈ 6 × 0.665 ≈ 3.99.",
             "≈ 3.99"},
            {"ev-indicators-e3", "Empty boxes",
             "4 balls are dropped at random into 4 boxes. How many boxes stay empty, on average?",
             "A box stays empty with chance (3/4)⁴ = 81/256.\n4 × 81/256 = 81/64 ≈ 1.27.", "81/64 ≈ 1.27"},
            {"ev-indicators-e4", "Shared birthdays",
             "In a room of 30 people, how many pairs share a birthday, on average?",
             "C(30, 2) = 435 pairs, each sharing with chance 1/365.\n435 ÷ 365 ≈ 1.19.", "≈ 1.19"},
        },
        {
            "Trying to find the full distribution first.",
        },
        {"probability", "intervals"},
    });

    m.lessons.push_back(Lesson{
        "ev-waiting", "Waiting times and first-step analysis",
        "Expected waits by conditioning on the first step, and why HH is slower than HT.", 8,
        {
            formula("Chance p each try: 1 ÷ p tries on average"),
            para("For anything more complex, condition on the first step. Write one unknown per state (for "
                 "patterns: how much of the pattern you already have) and one equation per state:"),
            formula("E(state) = 1 + ∑ P(next state) × E(next state)"),
            heading("Patterns of coin flips"),
            bullets("HH takes 6 flips on average, but HT takes only 4.\n"
                    "After an H, a T sends the HH hunt back to the start, but it finishes the HT hunt.\n"
                    "Three flips: HHH takes 14, HTH takes 10, THH takes 8."),
        },
        {
            {"ev-waiting-e1", "The first head", "How many flips until the first head, on average?",
             "Chance ½ each flip: 1 ÷ ½ = 2.", "2"},
            {"ev-waiting-e2", "Waiting for HH", "How many flips until two heads in a row, on average?",
             "Let a = flips needed from scratch and b = flips needed after an H.\n"
             "a = 1 + ½b + ½a and b = 1 + ½ × 0 + ½a.\n"
             "The first gives a = 2 + b; the second b = 1 + a/2. So a = 3 + a/2, and a = 6.",
             "6"},
            {"ev-waiting-e3", "Waiting for HT", "How many flips until H then T, on average?",
             "Wait for the first H: 2 flips on average. After it, the first T completes HT (more Hs change "
             "nothing): 2 more. Total 4.",
             "4"},
            {"ev-waiting-e4", "A 1 or a 2", "How many die rolls until a 1 or a 2, on average?",
             "Chance 2/6 = 1/3 each roll: 1 ÷ 1/3 = 3.", "3"},
        },
        {
            "Thinking every pattern of the same length takes the same time.",
            "Forgetting the \"1 +\" for the step you just took.",
        },
        {"probability", "intervals"},
    });

    m.lessons.push_back(Lesson{
        "ev-stopping", "Optimal stopping and reroll games",
        "Work backwards from the last decision to value a game with choices.", 8,
        {
            para("Work backwards from the last decision. At each step, keep what you have if it beats the "
                 "expected value of carrying on."),
            formula("Value now = max(value of stopping, expected value of continuing)"),
            bullets("One roll of a die is worth 3.5.\n"
                    "With one reroll left, keep 4, 5 and 6 (each beats 3.5). The game is worth 4.25.\n"
                    "With two rerolls left, keep only 5 and 6 (they beat 4.25). The game is worth 14/3 ≈ 4.67."),
        },
        {
            {"ev-stopping-e1", "One reroll",
             "Roll a die and win its face, with one optional reroll. What is the game worth?",
             "A reroll is worth 3.5, so keep 4, 5 and 6 and reroll 1, 2 and 3.\n"
             "(4 + 5 + 6) ÷ 6 + (3/6) × 3.5 = 2.5 + 1.75 = 4.25.",
             "4.25"},
            {"ev-stopping-e2", "A $4 floor",
             "Roll once and win the face, or take $4 instead. What is the game worth?",
             "Take $4 on 1 to 4; keep 5 and 6.\n(4 × 4 + 5 + 6) ÷ 6 = 27/6 = 4.5.", "4.5"},
            {"ev-stopping-e3", "Two rerolls", "The same die game with two optional rerolls. What is it worth now?",
             "After the first roll, carrying on is worth 4.25, so keep only 5 and 6.\n"
             "(5 + 6) ÷ 6 + (4/6) × 4.25 = 11/6 + 17/6 = 28/6 = 14/3 ≈ 4.67.",
             "14/3 ≈ 4.67"},
            {"ev-stopping-e4", "A reroll that costs $1",
             "One reroll is allowed, but it costs $1. What is the game worth?",
             "Rerolling is worth 3.5 − 1 = 2.5, so keep 3 and above.\n"
             "(3 + 4 + 5 + 6) ÷ 6 + (2/6) × 2.5 = 18/6 + 5/6 = 23/6 ≈ 3.83.",
             "23/6 ≈ 3.83"},
        },
        {
            "Using 3.5 as the threshold when more than one reroll remains.",
        },
        {"probability", "fairprice"},
    });

    m.lessons.push_back(Lesson{
        "ev-extremes", "Maximum, minimum and order statistics",
        "The largest and smallest of several dice or uniform draws.", 7,
        {
            formula("n dice: P(max ≤ k) = (k/6)ⁿ"),
            formula("n dice: P(min ≥ k) = ((7 − k)/6)ⁿ"),
            formula("n uniforms on [0, 1]: E[max] = n/(n + 1), E[min] = 1/(n + 1)"),
            para("The n points split [0, 1] into n + 1 gaps, and each gap is 1/(n + 1) long on average."),
            formula("For a whole number X ≥ 1: E[X] = ∑ P(X ≥ k), over k = 1, 2, …"),
        },
        {
            {"ev-extremes-e1", "Max of two dice", "What is the expected maximum of two dice?",
             "P(max = k) = (k² − (k − 1)²)/36 = (2k − 1)/36.\n"
             "E = (1 × 1 + 2 × 3 + 3 × 5 + 4 × 7 + 5 × 9 + 6 × 11) ÷ 36 = 161/36 ≈ 4.47.",
             "161/36 ≈ 4.47"},
            {"ev-extremes-e2", "Max of three uniforms",
             "Three numbers are drawn uniformly from [0, 1]. What is the expected largest?",
             "n/(n + 1) with n = 3: 3/4.", "3/4"},
            {"ev-extremes-e3", "Min of two dice", "What is the expected minimum of two dice?",
             "max + min = sum of the two dice, which averages 7.\n7 − 161/36 = 91/36 ≈ 2.53.", "91/36 ≈ 2.53"},
            {"ev-extremes-e4", "Distance between two points",
             "Two points are dropped uniformly on [0, 1]. What is the expected distance between them?",
             "They split [0, 1] into 3 gaps that average 1/3 each. The distance is the middle gap: 1/3.",
             "1/3"},
        },
        {
            "Guessing an expected maximum instead of working it out from P(max ≤ k).",
        },
        {"intervals", "probability"},
    });

    return m;
}

}  // namespace qp
