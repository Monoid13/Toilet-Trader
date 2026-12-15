#include "modules.hpp"

namespace qp {

using namespace learnkit;

LearnModule learnModuleOptions()
{
    LearnModule m;
    m.id = "options";
    m.title = "Options";
    m.glyph = "Δ";
    m.summary = "Payoffs, put–call parity and arbitrage, the straddle rule of thumb and the Greeks.";

    m.lessons.push_back(Lesson{
        "opt-payoffs", "Calls, puts and payoffs",
        "What options pay at expiry, and the common combinations.", 6,
        {
            formula("Call payoff = max(S − K, 0)"),
            formula("Put payoff = max(K − S, 0)"),
            formula("Profit = payoff − premium"),
            bullets("S is the stock price at expiry and K the strike.\n"
                    "A straddle is a call plus a put at the same strike: it pays when the stock moves a lot "
                    "either way.\n"
                    "A bull call spread is a long call at a lower strike and a short call at a higher one: the "
                    "most it pays is the gap between the strikes.\n"
                    "A short call's loss has no cap; a short put's worst loss is the strike minus the premium."),
        },
        {
            {"opt-payoffs-e1", "A call",
             "A call with strike 100 costs 5. The stock ends at 112. What is the profit, and the break-even?",
             "Payoff 112 − 100 = 12. Profit 12 − 5 = 7.\nBreak-even where the payoff covers the premium: "
             "100 + 5 = 105.",
             "Profit 7; break-even 105"},
            {"opt-payoffs-e2", "A straddle", "A 100-strike straddle costs 8. Where does it break even?",
             "It needs a move of 8 either way: 92 and 108.", "92 and 108"},
            {"opt-payoffs-e3", "A put", "A put with strike 50 costs 3. The stock ends at 44. What is the profit?",
             "Payoff 50 − 44 = 6. Profit 6 − 3 = 3.", "3"},
            {"opt-payoffs-e4", "A short put", "You sell a 40-strike put for 2. What is the most you can lose?",
             "If the stock goes to 0 you pay 40, less the 2 you received: 38.", "38"},
        },
        {
            "Forgetting the premium.",
            "Thinking a short call's loss is capped.",
        },
        {"options"},
    });

    m.lessons.push_back(Lesson{
        "opt-parity", "Put–call parity and arbitrage",
        "The link between calls, puts and the stock, and how to trade a break in it.", 8,
        {
            formula("C − P = S − K   (zero interest rates)"),
            para("A call minus a put with the same strike and expiry pays S − K at expiry, just like owning "
                 "the stock and owing K. So the two must cost the same now. With interest rates, use the "
                 "present value of K."),
            bullets("If C − P is more than S − K, the call is dear: sell the call, buy the put and buy the "
                    "stock.\n"
                    "If C − P is less than S − K, the call is cheap: buy the call, sell the put and short the "
                    "stock.\n"
                    "A call is never worth more than the stock itself.\n"
                    "An ETF should trade close to the value of its basket. If it doesn't, buy the cheap side "
                    "and sell the dear one."),
        },
        {
            {"opt-parity-e1", "A dear call",
             "C = 8, P = 5, S = 100, K = 100, zero rates. Is there an arbitrage?",
             "C − P = 3 but S − K = 0, so the call is dear.\nSell the call (+8), buy the put (−5), buy the "
             "stock (−100): you pay 97 now.\nAt expiry the position is worth exactly K = 100, a locked-in "
             "profit of 3.",
             "Yes: 3"},
            {"opt-parity-e2", "An ETF arbitrage",
             "The stocks in an ETF's basket have bids adding up to 59.97, and the ETF is offered at 59.80. "
             "What is the trade?",
             "Buy the ETF at 59.80 and sell the stocks at 59.97: 0.17 locked in.",
             "Buy the ETF, sell the stocks: +0.17"},
            {"opt-parity-e3", "Pricing a call", "S = 52, K = 50, P = 2, zero rates. What should C be?",
             "C = P + S − K = 2 + 52 − 50 = 4.", "4"},
            {"opt-parity-e4", "Which way?", "C = 7, P = 2, S = 100, K = 98, zero rates. What is the trade?",
             "C − P = 5 and S − K = 2, so the call is dear by 3.\nSell the call, buy the put, buy the stock: "
             "pay 100 + 2 − 7 = 95 now and receive 98 at expiry.",
             "Sell C, buy P, buy stock: +3"},
        },
        {
            "Getting the direction wrong: buy the cheap side and sell the dear one.",
        },
        {"options", "etf"},
    });

    m.lessons.push_back(Lesson{
        "opt-vol", "Volatility and the straddle rule",
        "Price at-the-money options in your head from volatility and time.", 7,
        {
            formula("At the money: straddle ≈ 0.8 × σ × S × √T"),
            formula("At-the-money call ≈ put ≈ 0.4 × σ × S × √T"),
            bullets("σ is the annual volatility and T the time to expiry in years. 0.4 is about 1 ÷ √(2π).\n"
                    "Option prices grow with √T, not T: four times the time is twice the price.\n"
                    "An annual volatility of 16% is about 1% a day, since √252 ≈ 16."),
        },
        {
            {"opt-vol-e1", "One year", "S = 100, σ = 20%, T = 1 year. Price the at-the-money straddle.",
             "0.8 × 0.2 × 100 × 1 = 16. Black–Scholes gives 15.93.", "≈ 16"},
            {"opt-vol-e2", "Three months", "Price the same straddle with 3 months to expiry.",
             "√0.25 = 0.5, so 16 × 0.5 = 8.", "≈ 8"},
            {"opt-vol-e3", "Another straddle", "S = 50, σ = 32%, T = 3 months. Price the straddle and the call.",
             "0.8 × 0.32 × 50 × 0.5 = 6.4 for the straddle, so the call is about 3.2.\nBlack–Scholes gives "
             "6.38.",
             "≈ 6.4 and 3.2"},
            {"opt-vol-e4", "Longer expiry",
             "What happens to the at-the-money straddle if the time to expiry is quadrupled?",
             "Price grows with √T: √4 = 2, so it doubles.", "It doubles"},
        },
        {
            "Scaling the price with T instead of √T.",
        },
        {"options"},
    });

    m.lessons.push_back(Lesson{
        "opt-greeks", "Delta, gamma and hedging",
        "How option values move, and how to hedge them with stock.", 7,
        {
            bullets("Delta: how much the option's value changes for a $1 move in the stock. About 0.5 for an "
                    "at-the-money call, near 1 deep in the money and near 0 far out of it.\n"
                    "Put delta = call delta − 1, for the same strike and expiry.\n"
                    "Gamma: how fast delta changes. Long options have positive gamma.\n"
                    "Vega: sensitivity to volatility. Positive for long options.\n"
                    "Theta: time decay. Negative for long options."),
            formula("Shares to hedge = −delta × contracts × multiplier"),
        },
        {
            {"opt-greeks-e1", "Hedging calls",
             "You are long 10 calls with delta 0.4, each on 100 shares. How do you hedge?",
             "Delta = 10 × 0.4 × 100 = 400 shares long. Sell 400 shares.", "Short 400 shares"},
            {"opt-greeks-e2", "Put delta", "A call has delta 0.3. What is the delta of the put?",
             "0.3 − 1 = −0.7.", "−0.7"},
            {"opt-greeks-e3", "Hedging puts",
             "You are long 5 puts with delta −0.6, each on 100 shares. How do you hedge?",
             "Delta = 5 × (−0.6) × 100 = −300. Buy 300 shares.", "Buy 300 shares"},
            {"opt-greeks-e4", "A straddle's delta", "What is the delta of a long at-the-money straddle?",
             "Call about 0.5 plus put about −0.5: about 0.", "≈ 0"},
        },
        {
            "Forgetting the contract multiplier.",
            "Getting the sign of a put's delta wrong.",
        },
        {"options"},
    });

    return m;
}

}  // namespace qp
