#include "modules.hpp"

namespace qp {

using namespace learnkit;

LearnModule learnModuleStats()
{
    LearnModule m;
    m.id = "stats";
    m.title = "Distributions & statistics";
    m.glyph = "σ";
    m.summary = "Variance, the common distributions, the normal curve, correlation and scaling with √time.";

    m.lessons.push_back(Lesson{
        "stats-update", "Correcting a mean",
        "Recover a total, then decide whether the number of observations changes.", 3,
        {
            para("A mean spreads a total evenly across a group. To repair a mean, undo that division first."),
            formula("Total = mean × count"),
            heading("What changed?"),
            bullets("Replacement. Subtract the old reading and add the corrected one. Keep the count.\n"
                    "Omission. Add the missing reading and increase the count by one.\n"
                    "Duplicate. Remove one copy of the reading and reduce the count by one."),
            tip("Check the direction. Adding a reading above the old mean must raise the mean, but the new mean "
                "still lies below that reading."),
        },
        {
            {"stats-update-e1", "A transposed number", "Six readings average 20. One was entered as 13 instead of 31. What is the corrected mean?",
             "The total was 120. Replacing 13 with 31 adds 18. Divide 138 by the same six readings.", "23"},
            {"stats-update-e2", "An omitted reading", "Six readings average 20. A seventh reading of 34 was left out. What is the new mean?",
             "The total rises from 120 to 154. There are now seven readings, so the mean is 154 ÷ 7.", "22"},
            {"stats-update-e3", "A duplicate reading", "Six entries average 20. One is an extra copy of 30. What is the mean after deleting that copy?",
             "Remove 30 from 120 and divide the remaining 90 by five.", "18"},
        },
        {"A replacement changes the total but keeps the original count."},
        {"shift"},
    });

    m.lessons.push_back(Lesson{
        "stats-variance", "Variance and standard deviation",
        "How spread behaves when you scale, add and average.", 7,
        {
            formula("Var X = E[X²] − (E[X])²"),
            formula("Var(aX + b) = a² × Var X"),
            formula("Independent: Var(X + Y) = Var(X − Y) = Var X + Var Y"),
            formula("SD of the mean of n draws = σ ÷ √n"),
            bullets("Variances add; standard deviations do not. SDs of 3 and 4 give the sum an SD of 5.\n"
                    "A fair die has variance 35/12 ≈ 2.92.\n"
                    "A 0/1 coin with chance p has variance p(1 − p): ¼ for a fair coin."),
        },
        {
            {"stats-variance-e1", "Variance of a die", "What is the variance of one fair die? Of two dice?",
             "E[X²] = (1 + 4 + 9 + 16 + 25 + 36) ÷ 6 = 91/6, and (E[X])² = 3.5² = 49/4.\n"
             "91/6 − 49/4 = 182/12 − 147/12 = 35/12 ≈ 2.92. Two independent dice: 35/6.",
             "35/12 ≈ 2.92"},
            {"stats-variance-e2", "SD of an average",
             "Draws have an SD of 10. What is the SD of the average of 25 draws?",
             "10 ÷ √25 = 10 ÷ 5 = 2.", "2"},
            {"stats-variance-e3", "Scaling", "Var X = 4. What is Var(3X + 2)?",
             "The +2 shifts but does not spread. 3² × 4 = 36.", "36"},
            {"stats-variance-e4", "Adding SDs", "X and Y are independent with SDs 3 and 4. What is the SD of X + Y?",
             "Add the variances: 9 + 16 = 25. SD = √25 = 5.", "5"},
        },
        {
            "Adding standard deviations instead of variances.",
            "Forgetting that Var(X − Y) also adds the variances.",
        },
        {"stats"},
    });

    m.lessons.push_back(Lesson{
        "stats-discrete", "Binomial, geometric and Poisson",
        "The three counting distributions that come up again and again.", 7,
        {
            heading("Binomial: k successes in n tries"),
            formula("P(k of n) = C(n, k) × pᵏ × (1 − p)ⁿ⁻ᵏ"),
            formula("Mean np, variance np(1 − p)"),
            heading("Geometric: tries until the first success"),
            formula("Mean 1/p"),
            heading("Poisson: rare events at an average rate λ"),
            formula("P(k) = λᵏ × exp(−λ) ÷ k!"),
            para("Here exp(−λ) means e to the power −λ. The mean and the variance are both λ, and "
                 "P(0) = exp(−λ)."),
        },
        {
            {"stats-discrete-e1", "Two heads in four", "What is the chance of exactly 2 heads in 4 flips?",
             "C(4, 2) = 6 orders, each with chance (½)⁴ = 1/16.\n6/16 = 3/8.", "3/8"},
            {"stats-discrete-e2", "100 flips",
             "What are the mean and SD of the number of heads in 100 flips?",
             "Mean np = 50. Variance np(1 − p) = 100 × ½ × ½ = 25, so the SD is 5.", "Mean 50, SD 5"},
            {"stats-discrete-e3", "One six in three", "What is the chance of exactly one six in 3 rolls?",
             "3 places for the six: 3 × (1/6) × (5/6)² = 75/216 = 25/72 ≈ 0.35.", "25/72"},
            {"stats-discrete-e4", "Poisson zero",
             "Events arrive at an average of 3 per hour (Poisson). What is the chance of none in an hour?",
             "P(0) = e⁻³ ≈ 0.050.", "≈ 0.05"},
        },
        {
            "Forgetting the C(n, k) factor for the orders.",
        },
        {"stats", "probability"},
    });

    m.lessons.push_back(Lesson{
        "stats-normal", "The normal curve and 68-95-99.7",
        "Read off probabilities from standard deviations.", 6,
        {
            formula("z = (x − μ) ÷ σ"),
            bullets("Within 1 SD of the mean: about 68%.\n"
                    "Within 2 SD: about 95%. Within 3 SD: about 99.7%.\n"
                    "So one tail is about 16% beyond 1 SD, 2.5% beyond 2 SD and 0.15% beyond 3 SD."),
            para("Sums and averages of many independent pieces are close to normal (the central limit "
                 "theorem), so these rules work for coin counts, dice totals and P&L over many trades."),
        },
        {
            {"stats-normal-e1", "60 heads", "What is the chance of 60 or more heads in 100 flips?",
             "Mean 50, SD 5, so 60 is z = 2. One tail beyond 2 SD is about 2.5%.\nThe exact binomial value "
             "is 2.84%.",
             "About 2–3%"},
            {"stats-normal-e2", "Heights",
             "Heights have mean 170 cm and SD 10 cm. What share lie between 160 and 180?",
             "That is within 1 SD of the mean: about 68%.", "About 68%"},
            {"stats-normal-e3", "An uneven range",
             "X is normal with mean 50 and SD 5. What is P(40 < X < 55)?",
             "40 is z = −2 and 55 is z = 1.\nFrom −2 to 0: 95% ÷ 2 = 47.5%. From 0 to 1: 68% ÷ 2 = 34%.\n"
             "Total ≈ 82% (exactly 81.9%).",
             "≈ 82%"},
            {"stats-normal-e4", "Big daily moves",
             "Daily moves are roughly normal. How often is a move bigger than 2 SD, either way?",
             "About 5% of days: 1 day in 20.", "1 day in 20"},
        },
        {
            "Using both tails when the question asks about one.",
            "Trusting the normal curve for market returns: big moves happen more often than it says.",
        },
        {"stats", "intervals"},
    });

    m.lessons.push_back(Lesson{
        "stats-correlation", "Correlation, regression and portfolios",
        "How correlation sets portfolio risk, regression slopes and beta.", 8,
        {
            formula("Var(aX + bY) = a²σx² + b²σy² + 2abρσxσy"),
            formula("Slope of y on x = ρ × σy ÷ σx"),
            formula("R² = ρ²"),
            formula("β = ρ × σ(stock) ÷ σ(market)"),
            bullets("ρ runs from −1 to 1 and has no units. It is not the slope.\n"
                    "Two equal-weight assets with equal SDs and ρ = −1 hedge each other perfectly: zero "
                    "variance.\n"
                    "Diversifying helps most when ρ is low."),
        },
        {
            {"stats-correlation-e1", "An uncorrelated pair",
             "Half your money is in an asset with SD 20% and half in one with SD 10%, with ρ = 0. What is the "
             "portfolio SD?",
             "Var = 0.5² × 0.2² + 0.5² × 0.1² = 0.01 + 0.0025 = 0.0125.\nSD = √0.0125 ≈ 0.112.", "≈ 11.2%"},
            {"stats-correlation-e2", "A regression slope", "ρ = 0.5, σy = 10 and σx = 5. What is the slope of y on x?",
             "0.5 × 10 ÷ 5 = 1.", "1"},
            {"stats-correlation-e3", "Partly correlated",
             "Two assets with SD 10% each and ρ = 0.5, held 50/50. What is the portfolio SD?",
             "Var = 0.25 × 0.01 + 0.25 × 0.01 + 2 × 0.25 × 0.5 × 0.01 = 0.0075.\nSD = √0.0075 ≈ 0.087.",
             "≈ 8.7%"},
            {"stats-correlation-e4", "Beta",
             "A stock has ρ = 0.8 with the market, an SD of 30%, and the market's SD is 20%. What is its β?",
             "0.8 × 30 ÷ 20 = 1.2.", "1.2"},
        },
        {
            "Reading the correlation as the slope.",
            "Forgetting the factor 2 on the covariance term.",
        },
        {"stats"},
    });

    m.lessons.push_back(Lesson{
        "stats-sampling", "Sampling, confidence and √time",
        "Standard errors, confidence intervals and annualising volatility.", 7,
        {
            formula("Standard error = σ ÷ √n"),
            formula("95% interval ≈ mean ± 2 standard errors"),
            bullets("Quadrupling n halves the width of the interval.\n"
                    "Volatility grows with √time. A year has about 252 trading days and √252 ≈ 16.\n"
                    "Sharpe ratio = excess return ÷ volatility; it also scales with √time."),
            tip("Daily to annual: × 16. Annual to daily: ÷ 16."),
        },
        {
            {"stats-sampling-e1", "Annualising", "A daily volatility of 1% is about what a year?",
             "1% × √252 ≈ 1% × 15.87 ≈ 16%.", "≈ 16%"},
            {"stats-sampling-e2", "A poll",
             "A poll of 400 people finds about half in favour. What is the 95% margin?",
             "SE = √(½ × ½ ÷ 400) = 0.5 ÷ 20 = 2.5%.\n95% interval: ± 2 × 2.5% = ± 5%.", "± 5%"},
            {"stats-sampling-e3", "An interval for a mean",
             "100 samples have mean 50 and SD 15. Give a 95% interval for the true mean.",
             "SE = 15 ÷ √100 = 1.5.\n50 ± 2 × 1.5 = 47 to 53.", "47 to 53"},
            {"stats-sampling-e4", "Annual to daily", "An annual volatility of 32% is about what a day?",
             "32% ÷ 16 = 2%.", "≈ 2%"},
        },
        {
            "Scaling volatility with time instead of √time.",
            "Annualising a daily Sharpe ratio with × 252 instead of × √252.",
        },
        {"stats"},
    });

    return m;
}

}  // namespace qp
