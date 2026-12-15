#include "modules.hpp"

namespace qp {

using namespace learnkit;

LearnModule learnModuleBetting()
{
    LearnModule m;
    m.id = "betting";
    m.title = "Betting & sizing";
    m.glyph = "f*";
    m.summary = "Odds and fair prices, the Kelly criterion, and how variance and ruin limit your bets.";

    m.lessons.push_back(Lesson{
        "bet-odds", "Odds, edge and fair price",
        "Convert between odds and probabilities, and price a bet.", 6,
        {
            formula("Odds of a to b against → probability b ÷ (a + b)"),
            formula("EV of $1 at b to 1 = p × b − (1 − p)"),
            formula("Decimal odds d → implied probability 1 ÷ d"),
            para("Fair odds make the EV zero. The fair price of a bet is its expected payout."),
        },
        {
            {"bet-odds-e1", "4 to 1 on a six",
             "You are offered 4 to 1 on rolling a six. What is the EV of a $1 bet, and what are fair odds?",
             "Win $4 with chance 1/6, lose $1 with chance 5/6.\nEV = 4/6 − 5/6 = −1/6 of a dollar.\nFair odds "
             "are 5 to 1 (five losing faces to one winning).",
             "−$1/6; fair is 5 to 1"},
            {"bet-odds-e2", "A $24 prize", "A ticket pays $24 if a die shows 6. What is it worth?",
             "$24 × 1/6 = $4.", "$4"},
            {"bet-odds-e3", "Paying for double six",
             "You pay $5 to receive $36 if two dice total 12. What is your EV?",
             "Double six has chance 1/36, so the payout is worth $36 × 1/36 = $1.\n$1 − $5 = −$4.", "−$4"},
            {"bet-odds-e4", "Same colour",
             "A bet pays $50 if two cards drawn are the same colour. What is it worth?",
             "After the first card, 25 of the 51 left match its colour.\n$50 × 25/51 ≈ $24.51.", "$24.51"},
        },
        {
            "Reading \"4 to 1\" as a 1/4 chance: it means 1/5.",
            "Mixing up payout and profit: decimal odds of 2.5 return $2.50 per $1, a profit of $1.50.",
        },
        {"betting", "fairprice"},
    });

    m.lessons.push_back(Lesson{
        "bet-kelly", "The Kelly criterion",
        "How much of your bankroll to stake when you have an edge.", 7,
        {
            formula("Kelly fraction f* = p − q ÷ b"),
            para("p is the chance of winning, q = 1 − p, and b is the net odds (you win b for each 1 staked). "
                 "Staking f* of your bankroll each time gives the fastest long-run growth: it maximises the "
                 "expected log of your wealth."),
            formula("Growth per bet = p × ln(1 + bf) + q × ln(1 − f)"),
            bullets("f* ≤ 0 means there is no edge: don't bet.\n"
                    "At even money (b = 1), f* = p − q: the edge itself.\n"
                    "Betting twice Kelly gives about zero long-run growth; more than that shrinks the "
                    "bankroll.\n"
                    "Half Kelly keeps about 75% of the growth with half the volatility."),
        },
        {
            {"bet-kelly-e1", "60% at evens", "You win an even-money bet with chance 0.6. What should you stake?",
             "f* = 0.6 − 0.4 ÷ 1 = 0.2.", "20%"},
            {"bet-kelly-e2", "A coin at 2 to 1", "A fair coin pays 2 to 1. What should you stake?",
             "f* = 0.5 − 0.5 ÷ 2 = 0.25.", "25%"},
            {"bet-kelly-e3", "Long odds", "You win with chance 1/3 at 3 to 1. What should you stake?",
             "f* = 1/3 − (2/3) ÷ 3 = 3/9 − 2/9 = 1/9 ≈ 11%.", "≈ 11%"},
            {"bet-kelly-e4", "No edge", "You win an even-money bet with chance 0.4. What should you stake?",
             "f* = 0.4 − 0.6 = −0.2. It is negative: don't bet.", "Nothing"},
        },
        {
            "Staking the whole edge at long odds: Kelly is the edge ÷ b, so at 3 to 1 stake a third of the edge.",
            "Full Kelly when you are unsure of p: use a fraction, such as half Kelly.",
        },
        {"betting"},
    });

    m.lessons.push_back(Lesson{
        "bet-risk", "Variance and risk of ruin",
        "Why a small edge needs many bets, and why fractional Kelly is popular.", 6,
        {
            formula("After n bets: mean = n × edge, SD = √n × σ"),
            bullets("The mean grows like n but the SD only like √n, so an edge wins in the long run.\n"
                    "A $1 even-money bet with win chance p has mean 2p − 1 and variance 1 − (2p − 1)².\n"
                    "Fractional Kelly cuts volatility much more than it cuts growth."),
        },
        {
            {"bet-risk-e1", "A small edge",
             "You make 100 even-money $1 bets, winning each with chance 0.55. What is the chance you end down?",
             "Profit: mean 100 × 0.1 = +$10, variance 100 × (1 − 0.1²) = 99, so SD ≈ $9.95.\nEnding down means "
             "49 wins or fewer. Wins have mean 55 and SD √(100 × 0.55 × 0.45) ≈ 4.97.\n"
             "z ≈ (49.5 − 55) ÷ 4.97 ≈ −1.1, so about 13.5% (the exact binomial value is 13.5%).",
             "About 13.5%"},
            {"bet-risk-e2", "Half Kelly",
             "At p = 0.6 and even money, how much of full Kelly's growth does half Kelly keep?",
             "Growth = 0.6 ln(1 + f) + 0.4 ln(1 − f): 0.0201 at f = 0.2 and 0.0150 at f = 0.1.\n"
             "0.0150 ÷ 0.0201 ≈ 0.75.",
             "≈ 75%"},
            {"bet-risk-e3", "400 fair bets",
             "What is the SD of your profit after 400 fair even-money $1 bets?",
             "Each bet has SD 1, so √400 × 1 = 20.", "$20"},
            {"bet-risk-e4", "Below zero",
             "Your profit has mean +10 and SD 10 and is roughly normal. What is the chance it is below 0?",
             "0 is 1 SD below the mean: one tail beyond 1 SD ≈ 16%.", "≈ 16%"},
        },
        {
            "Judging a strategy on a short run of results.",
            "Forgetting that a 50% loss needs a 100% gain to recover.",
        },
        {"betting", "balloons"},
    });

    return m;
}

}  // namespace qp
