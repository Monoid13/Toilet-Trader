#include "modules.hpp"

namespace qp {

using namespace learnkit;

LearnModule learnModuleProcess()
{
    LearnModule m;
    m.id = "process";
    m.title = "Random processes";
    m.glyph = "↻";
    m.summary = "Gambler's ruin, random walks, Markov chains, \"who wins first\" and the coupon collector.";

    m.lessons.push_back(Lesson{
        "process-ruin", "Gambler's ruin and random walks",
        "The chance of reaching a target before going broke, and how long it takes.", 8,
        {
            para("Bet $1 at a time with a chance p of winning each bet (q = 1 − p of losing), starting with k "
                 "and stopping at 0 or at N."),
            heading("Fair game (p = ½)"),
            formula("P(reach N before 0) = k ÷ N"),
            formula("Expected number of bets = k × (N − k)"),
            para("A fair game keeps your expected wealth at k, so k = P(reach N) × N, which gives k ÷ N."),
            heading("Biased game"),
            formula("P(reach N) = (1 − rᵏ) ÷ (1 − rᴺ), where r = q ÷ p"),
        },
        {
            {"process-ruin-e1", "A fair game",
             "You start with $3 and stop at $10 or $0 in a fair game. What is the chance of reaching $10, and "
             "how many bets does it take on average?",
             "P = 3 ÷ 10 = 0.3.\nExpected bets = 3 × (10 − 3) = 21.", "0.3, after 21 bets on average"},
            {"process-ruin-e2", "A biased game",
             "You win each bet with chance 0.6. Starting at 2, what is the chance of reaching 4 before 0?",
             "r = 0.4 ÷ 0.6 = 2/3.\n(1 − (2/3)²) ÷ (1 − (2/3)⁴) = (5/9) ÷ (65/81) = 45/65 = 9/13 ≈ 0.69.",
             "9/13 ≈ 0.69"},
            {"process-ruin-e3", "From 5 to 20",
             "In a fair game, start at 5 and stop at 20 or 0. Find the chance of reaching 20 and the expected "
             "number of bets.",
             "P = 5 ÷ 20 = 1/4.\nExpected bets = 5 × 15 = 75.", "1/4, and 75 bets"},
            {"process-ruin-e4", "Reaching ±3",
             "A fair walk starts at 0 and stops at +3 or −3. How many steps does it take on average?",
             "Shift everything up by 3: start at 3 with ends 0 and 6.\n3 × (6 − 3) = 9.", "9"},
        },
        {
            "Using the fair formula when the game is biased.",
            "Reading k(N − k) as the time to win: it is the time until either end is reached.",
        },
        {"probability", "intervals"},
    });

    m.lessons.push_back(Lesson{
        "process-markov", "Markov chains and \"who wins first\"",
        "Set up one equation per state, races between events and long-run shares.", 8,
        {
            bullets("Write one unknown per state: the chance of winning, or the expected time, from there.\n"
                    "Write one equation per state by conditioning on the next step.\n"
                    "Solve them, remembering that a state can lead back to itself."),
            heading("Taking turns"),
            formula("P(first player wins) = p ÷ (1 − (1 − p)²)"),
            para("Here p is the chance of success on each turn. The first player wins on turn 1, or after a "
                 "full round of misses the game starts again."),
            heading("Which comes first"),
            para("If on each try A happens with chance a and B with chance b, A comes first with chance "
                 "a ÷ (a + b): ignore the tries where neither happens."),
            heading("The long run"),
            formula("Stationary distribution: π = πP"),
            para("For two states, with chance a of leaving the first and b of leaving the second each step, "
                 "the long-run share of time in the first is b ÷ (a + b)."),
        },
        {
            {"process-markov-e1", "First head wins",
             "Two players take turns flipping a coin, and the first head wins. What is the first player's "
             "chance?",
             "½ ÷ (1 − (½)²) = ½ ÷ ¾ = 2/3. With a die and \"first six wins\" the same formula gives "
             "(1/6) ÷ (11/36) = 6/11.",
             "2/3"},
            {"process-markov-e2", "HH before TH",
             "A coin is flipped until HH or TH appears. What is the chance HH comes first?",
             "Once a T has appeared, the next H completes TH before HH can happen. So HH wins only if the "
             "first two flips are HH: ¼.",
             "1/4"},
            {"process-markov-e3", "8 before 7",
             "Two dice are rolled until the total is 7 or 8. What is the chance 8 comes first?",
             "8 has chance 5/36 and 7 has 6/36 each roll.\n5 ÷ (5 + 6) = 5/11.", "5/11"},
            {"process-markov-e4", "Sunny days",
             "A sunny day stays sunny with chance 0.8; a rainy day turns sunny with chance 0.4. What share of "
             "days are sunny in the long run?",
             "Sunny turns rainy with chance a = 0.2; rain turns sunny with b = 0.4.\n0.4 ÷ (0.2 + 0.4) = 2/3.",
             "2/3"},
        },
        {
            "Forgetting that a state can return to itself.",
        },
        {"probability"},
    });

    m.lessons.push_back(Lesson{
        "process-coupons", "Coupon collector and waiting for all",
        "How long it takes to see every type, by adding geometric waits.", 6,
        {
            formula("Tries to see all n types = n × (1 + 1/2 + … + 1/n)"),
            para("Break the wait into stages. With i types already seen, a new one turns up with chance "
                 "(n − i)/n, so that stage takes n/(n − i) tries on average. Add the stages."),
            para("For large n this is about n × (ln n + 0.58)."),
        },
        {
            {"process-coupons-e1", "Every face of a die",
             "How many rolls does it take to see all six faces, on average?",
             "6 × (1 + 1/2 + 1/3 + 1/4 + 1/5 + 1/6) = 6 × 49/20 = 14.7.", "14.7"},
            {"process-coupons-e2", "Three types", "There are 3 equally likely types. How many tries to see all?",
             "3 × (1 + 1/2 + 1/3) = 3 × 11/6 = 5.5.", "5.5"},
            {"process-coupons-e3", "Two types", "There are 2 equally likely types. How many tries to see both?",
             "1 for the first, then 2 on average for the other: 3.", "3"},
            {"process-coupons-e4", "The first repeat",
             "A die is rolled until some face repeats. How many rolls does it take, on average?",
             "Add P(more than k rolls are needed) for k = 0, 1, 2, …:\n"
             "1 + 1 + 5/6 + 20/36 + 60/216 + 120/1296 + 120/7776 = 1223/324 ≈ 3.77.",
             "≈ 3.77"},
        },
        {
            "Using n ln n for small n: it is too rough (6 ln 6 ≈ 10.8, against 14.7).",
        },
        {"probability", "intervals"},
    });

    return m;
}

}  // namespace qp
