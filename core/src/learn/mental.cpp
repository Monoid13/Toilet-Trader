#include "modules.hpp"

namespace qp {

using namespace learnkit;

LearnModule learnModuleMental()
{
    LearnModule m;
    m.id = "mental";
    m.title = "Mental maths";
    m.glyph = "×";
    m.summary = "Multiplication shortcuts, fractions and percentages, powers and logs, estimation and sequences.";

    m.lessons.push_back(Lesson{
        "mental-multiply", "Multiplication shortcuts",
        "Split, square and round your way through products without paper.", 6,
        {
            bullets("Split: 47 × 6 = 40 × 6 + 7 × 6 = 240 + 42 = 282.\n"
                    "×5 is ×10 then ÷ 2; ×25 is ×100 then ÷ 4; ×50 is ×100 then ÷ 2.\n"
                    "×11: write the digit sum between the two digits: 36 × 11 = 3|9|6 = 396. If the sum is 10 "
                    "or more, carry the 1.\n"
                    "Near 100: 97 × 103 = 100² − 3² = 9,991."),
            heading("Difference of squares"),
            formula("(a − b)(a + b) = a² − b²"),
            para("Two numbers the same distance either side of a round number: 49 × 51 = 50² − 1² = 2,499."),
            heading("Squares ending in 5"),
            formula("(10n + 5)² = 100 × n(n + 1) + 25"),
            para("Multiply the tens digit by the next number up and write 25 after it: 65² → 6 × 7 = 42 → "
                 "4,225."),
            heading("Squares near a known square"),
            formula("(a + b)² = a² + 2ab + b²"),
            para("52² = 50² + 2 × 50 × 2 + 2² = 2,500 + 200 + 4 = 2,704."),
        },
        {
            {"mental-multiply-e1", "48 × 52", "Work out 48 × 52 in your head.",
             "48 and 52 sit 2 either side of 50.\n48 × 52 = 50² − 2² = 2,500 − 4 = 2,496.", "2,496"},
            {"mental-multiply-e2", "35²", "Work out 35².",
             "Tens digit 3, times the next number up: 3 × 4 = 12.\nWrite 25 after it: 1,225.", "1,225"},
            {"mental-multiply-e3", "23 × 11", "Work out 23 × 11.",
             "Digit sum 2 + 3 = 5 goes between the digits: 2|5|3.", "253"},
            {"mental-multiply-e4", "64 × 25", "Work out 64 × 25.",
             "×25 is ×100 then ÷ 4.\n64 × 100 = 6,400, and 6,400 ÷ 4 = 1,600.", "1,600"},
        },
        {
            "The ×11 carry: 87 × 11 = 8|15|7 → 957, not 8,157.",
            "Subtracting b instead of b²: 48 × 52 is 2,500 − 4, not 2,500 − 2.",
        },
        {"zetamac", "eighty", "chain", "maths"},
    });

    m.lessons.push_back(Lesson{
        "mental-fractions", "Fractions, decimals and percentages",
        "The conversions to know by heart, and why percentage changes multiply.", 7,
        {
            heading("Fractions to know by heart"),
            bullets("1/7 = 0.142857… and 2/7 = 0.285714… (the same six digits, rotated).\n"
                    "1/8 = 0.125, 3/8 = 0.375, 5/8 = 0.625, 7/8 = 0.875.\n"
                    "1/9 = 0.111…, 1/11 = 0.0909…, 1/12 = 0.0833….\n"
                    "1/16 = 0.0625, 1/32 = 0.03125."),
            heading("Percentages"),
            bullets("x% of y = y% of x: 8% of 25 = 25% of 8 = 2.\n"
                    "10% is ÷ 10, 5% is half of that, 1% is ÷ 100."),
            heading("Changes multiply"),
            formula("+a% then −b%: × (1 + a/100) × (1 − b/100)"),
            para("+20% then −20% is 1.2 × 0.8 = 0.96: a 4% fall, not zero. +25% then −20% is 1.25 × 0.8 = 1: "
                 "back where you started."),
            tip("To undo a fall of f you need a rise of f ÷ (1 − f): a 20% fall needs 25% back, a 50% fall "
                "needs 100%."),
        },
        {
            {"mental-fractions-e1", "3/8 as a decimal", "Write 3/8 as a decimal.",
             "1/8 = 0.125, so 3/8 = 3 × 0.125 = 0.375.", "0.375"},
            {"mental-fractions-e2", "16% of 75", "Work out 16% of 75.",
             "Swap them: 16% of 75 = 75% of 16 = ¾ × 16 = 12.", "12"},
            {"mental-fractions-e3", "Recovering a loss", "A stock falls 50%. What rise takes it back?",
             "From 100 it falls to 50. Getting back to 100 needs +50 on 50, which is +100%.", "100%"},
            {"mental-fractions-e4", "5/16 as a decimal", "Write 5/16 as a decimal.",
             "1/16 = 0.0625, so 5/16 = 5 × 0.0625 = 0.3125.", "0.3125"},
        },
        {
            "Adding percentage changes: +10% then +10% is +21%, not +20%.",
            "Mixing up 1/12 (0.0833) and 1/11 (0.0909).",
        },
        {"eighty", "zetamac", "estimates"},
    });

    m.lessons.push_back(Lesson{
        "mental-powers", "Powers, roots and logs",
        "Powers of 2, the roots and logs worth memorising, and the rule of 72.", 7,
        {
            heading("Powers of 2"),
            formula("2¹⁰ = 1,024 ≈ 10³"),
            para("So 2²⁰ ≈ 10⁶ (a million) and 2³⁰ ≈ 10⁹ (a billion). Know 2¹ to 2¹⁰ and 2¹⁶ = 65,536 by "
                 "heart."),
            heading("Roots and logs"),
            bullets("√2 ≈ 1.414, √3 ≈ 1.732, √5 ≈ 2.236, √10 ≈ 3.162.\n"
                    "log₁₀ 2 ≈ 0.301, log₁₀ 3 ≈ 0.477, log₁₀ 7 ≈ 0.845.\n"
                    "ln 2 ≈ 0.693, ln 10 ≈ 2.303, e ≈ 2.718."),
            para("For square roots, move the decimal point in pairs: √0.0016 = √16 ÷ √10,000 = 4 ÷ 100 = 0.04."),
            heading("Rule of 72"),
            formula("Doubling time ≈ 72 ÷ r years at r% a year"),
            para("It works because ln 2 ≈ 0.69 and ln(1 + r) ≈ r for small r. 72 divides easily and corrects a "
                 "little for larger rates."),
        },
        {
            {"mental-powers-e1", "2³⁷", "Estimate 2³⁷.",
             "2³⁷ = 2⁷ × 2³⁰.\n2⁷ = 128 and 2³⁰ ≈ 1.074 × 10⁹.\n128 × 1.074 ≈ 137, so 2³⁷ ≈ 1.37 × 10¹¹ "
             "(exactly 137,438,953,472).",
             "≈ 1.37 × 10¹¹"},
            {"mental-powers-e2", "√50", "Estimate √50.", "√50 = √(25 × 2) = 5√2 ≈ 5 × 1.414 = 7.07.", "≈ 7.07"},
            {"mental-powers-e3", "Doubling at 8%", "Money grows 8% a year. Roughly how long until it doubles?",
             "72 ÷ 8 = 9 years. The exact answer, ln 2 ÷ ln 1.08, is 9.006.", "About 9 years"},
            {"mental-powers-e4", "2³⁰ or 10⁹?", "Which is bigger, 2³⁰ or 10⁹?",
             "2³⁰ = (2¹⁰)³ = 1,024³, and 1,024 > 1,000, so 2³⁰ is bigger: 1,073,741,824.", "2³⁰"},
        },
        {
            "2¹⁰ is not exactly 10³: the 2.4% error compounds, so 2⁴⁰ ≈ 1.10 × 10¹², not 10¹².",
            "Square roots of small numbers: √0.0016 is 0.04, not 0.004.",
        },
        {"sizeup", "fermi", "estimates"},
    });

    m.lessons.push_back(Lesson{
        "mental-estimate", "Estimation and comparing sizes",
        "Round sensibly, correct for the rounding, and compare huge numbers with logs.", 7,
        {
            bullets("Round to easy numbers, then correct for the rounding: 389 × 211 = 389 × 200 + 389 × 11.\n"
                    "When you multiply, relative errors roughly add: 2% high times 3% high is about 5% high.\n"
                    "In a division, round the top and bottom the same way so the errors cancel."),
            heading("Comparing powers"),
            para("To compare aᵇ with cᵈ, compare their logs instead:"),
            formula("b × log a  vs  d × log c"),
            heading("Comparing fractions"),
            para("Cross-multiply: 7/9 vs 0.78 becomes 7 vs 0.78 × 9 = 7.02, so 0.78 is bigger."),
        },
        {
            {"mental-estimate-e1", "389 × 211", "Work out 389 × 211.",
             "389 × 200 = 77,800 and 389 × 11 = 4,279.\n77,800 + 4,279 = 82,079.", "82,079"},
            {"mental-estimate-e2", "3⁴⁰ or 4³⁰?", "Which is bigger, 3⁴⁰ or 4³⁰?",
             "40 × log 3 ≈ 40 × 0.477 = 19.1.\n30 × log 4 ≈ 30 × 0.602 = 18.1.\nSo 3⁴⁰ is about ten times "
             "bigger.",
             "3⁴⁰"},
            {"mental-estimate-e3", "1 ÷ 0.0396", "Estimate 1 ÷ 0.0396.",
             "0.0396 = 0.04 × 0.99.\n1 ÷ 0.04 = 25, and 1 ÷ 0.99 ≈ 1.0101.\n25 × 1.0101 ≈ 25.25.", "≈ 25.25"},
            {"mental-estimate-e4", "6,120 ÷ 29.7", "Estimate 6,120 ÷ 29.7.",
             "6,120 ÷ 30 = 204.\nDividing by 29.7 instead of 30 gives about 1% more: 204 × 1.01 ≈ 206.\nThe "
             "exact value is 206.06.",
             "≈ 206"},
        },
        {
            "Rounding both numbers in a product the same way: the errors add.",
            "In a division, rounding the top and bottom in opposite directions: the errors add instead of "
            "cancelling.",
        },
        {"estimates", "sizeup", "intervals", "fermi"},
    });

    m.lessons.push_back(Lesson{
        "mental-sequences", "Number sequences",
        "A fixed order of checks that cracks most next-term puzzles.", 7,
        {
            para("Work through these checks in order:"),
            bullets("Differences.\n"
                    "Second differences.\n"
                    "Ratios.\n"
                    "Alternate terms: two sequences interleaved.\n"
                    "Each term from the two before it, as in Fibonacci.\n"
                    "Squares, cubes, primes and factorials, plus or minus a constant.\n"
                    "Digit sums and other digit tricks."),
            tip("Write the differences under the sequence. Most patterns show up within two rows."),
            heading("Shapes to recognise"),
            bullets("Differences 3, 5, 7, 9: squares plus a constant.\n"
                    "Differences that double: powers of 2 plus a constant.\n"
                    "Two step patterns taking turns: an interleave, or alternating operations such as ×2 then "
                    "−2 (5, 10, 8, 16, 14, 28)."),
        },
        {
            {"mental-sequences-e1", "Odd differences", "2, 5, 10, 17, 26, ?",
             "The differences are 3, 5, 7, 9, so the next is 11.\nThe terms are n² + 1: 26 + 11 = 37.", "37"},
            {"mental-sequences-e2", "Growing ratios", "1, 2, 6, 24, 120, ?",
             "The ratios are ×2, ×3, ×4, ×5. These are factorials, so next is 120 × 6 = 720.", "720"},
            {"mental-sequences-e3", "Fibonacci-like", "3, 4, 7, 11, 18, ?",
             "Each term is the sum of the two before it: 3 + 4 = 7, 4 + 7 = 11, 7 + 11 = 18.\n11 + 18 = 29.",
             "29"},
            {"mental-sequences-e4", "Interleaved", "2, 12, 4, 10, 6, 8, ?",
             "Take alternate terms: 2, 4, 6, … and 12, 10, 8.\nThe next term belongs to the first: 8.", "8"},
        },
        {
            "Stopping at the first rule that fits four terms: check it against every term.",
            "Missing two sequences interleaved.",
        },
        {"sequences", "sequences-hard", "pattern"},
    });

    return m;
}

}  // namespace qp
