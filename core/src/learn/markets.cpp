#include "modules.hpp"

namespace qp {

using namespace learnkit;

LearnModule learnModuleMarkets()
{
    LearnModule m;
    m.id = "markets";
    m.title = "Markets & trading";
    m.glyph = "⇅";
    m.summary = "Bids and asks, making a market, adverse selection, position and P&L, and order books.";

    m.lessons.push_back(Lesson{
        "mkt-quotes", "Bid, ask and making a market",
        "The words of a quote, and where to centre your market.", 6,
        {
            bullets("Bid: the price you will buy at. Ask (or offer): the price you will sell at.\n"
                    "Spread = ask − bid. Mid = (bid + ask) ÷ 2.\n"
                    "Hit the bid: sell at the bid. Lift the offer: buy at the ask.\n"
                    "A quote is written bid @ ask, for example 6.5 @ 7.5."),
            para("Centre your quote on your own fair value. A tighter spread trades more often, but each trade "
                 "earns less and leaves you more exposed to people who know more than you."),
            formula("Edge = fair value − price when you buy; price − fair value when you sell"),
        },
        {
            {"mkt-quotes-e1", "Two dice", "Make a market on the sum of two dice.",
             "The fair value is 7. A market of 6.5 @ 7.5 is centred on it with a spread of 1.", "6.5 @ 7.5"},
            {"mkt-quotes-e2", "Selling high",
             "You sell at 8 something worth 7. What is your edge?", "8 − 7 = +1 per lot.", "+1 a lot"},
            {"mkt-quotes-e3", "Mid and cost",
             "The market is 98 @ 102 and fair value is 100. What is the mid, and what does buying cost you?",
             "Mid = (98 + 102) ÷ 2 = 100.\nBuying at the 102 ask: 100 − 102 = −2 per lot.", "Mid 100; −2 a lot"},
            {"mkt-quotes-e4", "Ten flips", "What is a fair value for the number of heads in 10 flips?",
             "10 × ½ = 5.", "5"},
        },
        {
            "Quoting a bid above your ask.",
            "Centring your quote on someone else's price instead of your own fair value.",
        },
        {"market", "position"},
    });

    m.lessons.push_back(Lesson{
        "mkt-adverse", "Updating fair value and adverse selection",
        "Recompute fair value as information arrives, and learn from who trades with you.", 7,
        {
            bullets("When information is revealed, recompute the fair value: what is known at its value, plus "
                    "the expected value of what is still hidden.\n"
                    "Cards drawn without replacement change the average of the rest of the deck.\n"
                    "If someone keeps trading with you in one direction, they may know more: move your quotes "
                    "their way, and widen if you are unsure."),
            formula("Fair value = revealed total + hidden count × average of what can remain"),
        },
        {
            {"mkt-adverse-e1", "One die revealed",
             "The sum of 3 dice is worth 10.5. One die is shown: a 6. What is the sum worth now?",
             "6 + 2 × 3.5 = 13.", "13"},
            {"mkt-adverse-e2", "A king revealed",
             "Five cards (A = 1 … K = 13) are dealt; their sum is worth 5 × 7 = 35. One is shown: a K. What "
             "is the sum worth now?",
             "The other 51 cards add to 4 × 91 − 13 = 351, an average of 351/51 ≈ 6.88.\n"
             "13 + 4 × 6.88 ≈ 40.5.",
             "≈ 40.5"},
            {"mkt-adverse-e3", "Coins revealed",
             "Ten coins pay $10 a head. Four are revealed, with 3 heads. What is the fair value now?",
             "3 × $10 = $30 known, plus 6 hidden coins × $5 = $30.\n$30 + $30 = $60.", "$60"},
            {"mkt-adverse-e4", "Getting lifted",
             "Your offer keeps getting lifted, trade after trade. What should you do?",
             "Buyers may know the value is higher. Raise both your bid and your ask, and consider widening.",
             "Raise your bid and ask"},
        },
        {
            "Forgetting that a revealed card has gone from the deck.",
        },
        {"market"},
    });

    m.lessons.push_back(Lesson{
        "mkt-pnl", "Position and P&L",
        "Keep track of what you own and what it is worth.", 6,
        {
            formula("Position = units bought − units sold"),
            formula("Cash = money from sales − money spent on buys"),
            formula("P&L = cash + position × mark price"),
            tip("Watch the sign of a short: short 2 at a mark of 100 adds −200 to the P&L sum."),
        },
        {
            {"mkt-pnl-e1", "A partial sale", "Buy 10 at 100, sell 4 at 103. The mark is 101. What is your P&L?",
             "Cash = −1,000 + 412 = −588. Position = 6.\nP&L = −588 + 6 × 101 = −588 + 606 = +18.", "+18"},
            {"mkt-pnl-e2", "A round trip", "Buy 5 @ 50, buy 5 @ 52, sell 10 @ 51. What is your P&L?",
             "Cash = −250 − 260 + 510 = 0, and the position is flat.", "0"},
            {"mkt-pnl-e3", "Short then cover", "Sell 8 @ 20, buy 3 @ 18. The mark is 19. What is your P&L?",
             "Cash = 160 − 54 = 106. Position = −5.\nP&L = 106 − 5 × 19 = 106 − 95 = +11.", "+11"},
            {"mkt-pnl-e4", "Hitting the bid", "\"You hit the 101 bid for 4.\" What did you do?",
             "Hitting a bid is selling into it: you sold 4 at 101.", "Sold 4 at 101"},
        },
        {
            "Marking a short position with the wrong sign.",
        },
        {"position", "market"},
    });

    m.lessons.push_back(Lesson{
        "mkt-book", "Order books and execution",
        "Fill prices, the microprice and book imbalance.", 7,
        {
            formula("VWAP = ∑ price × size ÷ ∑ size"),
            formula("Microprice = (bid × ask size + ask × bid size) ÷ (bid size + ask size)"),
            formula("Imbalance = (bid size − ask size) ÷ (bid size + ask size)"),
            bullets("A market order walks the book: it fills at the best price, then the next level, and so "
                    "on.\n"
                    "More size on the bid than on the ask hints the price will tick up, so the microprice "
                    "leans toward the ask.\n"
                    "A basis point (bp) is 0.01%."),
        },
        {
            {"mkt-book-e1", "Walking the book",
             "You buy 300 into asks of 100 at 100.0 and 400 at 100.5. What is your average price?",
             "100 × 100.0 + 200 × 100.5 = 10,000 + 20,100 = 30,100.\n30,100 ÷ 300 ≈ 100.33.", "≈ 100.33"},
            {"mkt-book-e2", "Microprice",
             "The bid is 99.5 for 300 and the ask 100.0 for 100. Find the microprice and imbalance.",
             "(99.5 × 100 + 100.0 × 300) ÷ 400 = (9,950 + 30,000) ÷ 400 = 99.875.\n"
             "Imbalance = (300 − 100) ÷ 400 = 0.5.",
             "99.875; imbalance 0.5"},
            {"mkt-book-e3", "Another sweep",
             "You buy 250 into asks of 100 at 10.00 and 200 at 10.10. What is your average price?",
             "100 × 10.00 + 150 × 10.10 = 1,000 + 1,515 = 2,515.\n2,515 ÷ 250 = 10.06.", "10.06"},
            {"mkt-book-e4", "Spread in basis points",
             "The bid is 99.95 and the ask 100.05. How wide is the spread in basis points of the mid?",
             "0.10 ÷ 100 = 0.1% = 10 bp.", "10 bp"},
        },
        {
            "Averaging prices without weighting them by size.",
            "Flipping the microprice weights: each price is weighted by the size on the other side.",
        },
        {"orderbook", "etf"},
    });

    return m;
}

}  // namespace qp
