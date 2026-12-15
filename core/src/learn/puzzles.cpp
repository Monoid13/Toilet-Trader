#include "modules.hpp"

namespace qp {

using namespace learnkit;

LearnModule learnModulePuzzles()
{
    LearnModule m;
    m.id = "puzzles";
    m.title = "Fermi, puzzles & games";
    m.glyph = "♞";
    m.summary = "Fermi estimates and honest ranges, classic brainteasers, game theory and whole-number puzzles.";

    m.lessons.push_back(Lesson{
        "puzzle-fermi", "Fermi estimates and honest ranges",
        "Estimate anything from factors you know, and quote ranges that are honest.", 7,
        {
            bullets("Break the quantity into factors you can estimate, and keep track of the powers of 10.\n"
                    "Round each factor to 1, 2, 3 or 5 times a power of 10.\n"
                    "Say your assumptions out loud: the method is what gets graded."),
            formula("One year ≈ π × 10⁷ seconds"),
            bullets("About 8 billion people live in the world.\n"
                    "A day has 86,400 seconds; a week has 10,080 minutes."),
            heading("Honest ranges"),
            para("For an 80% range, give your 10th and 90th percentiles. When the ends are powers of 10 apart, "
                 "your middle estimate is their geometric mean, √(low × high), not their average."),
        },
        {
            {"puzzle-fermi-e1", "Seconds in a year", "About how many seconds are there in a year?",
             "365 × 24 × 3,600 = 31,536,000 ≈ 3.15 × 10⁷, close to π × 10⁷.", "≈ π × 10⁷"},
            {"puzzle-fermi-e2", "Piano tuners", "Estimate the number of piano tuners in a city of 3 million.",
             "3 million people ÷ 2.5 per household ≈ 1.2 million households.\nOne in 20 has a piano: 60,000 "
             "pianos, each tuned once a year.\nA tuner does 4 a day for 250 days: 1,000 a year.\n60,000 ÷ "
             "1,000 = 60.",
             "About 60"},
            {"puzzle-fermi-e3", "Heartbeats", "About how many times does a heart beat in 80 years, at 70 a minute?",
             "70 × 60 × 24 × 365 × 80 ≈ 2.9 × 10⁹.", "≈ 3 × 10⁹"},
            {"puzzle-fermi-e4", "The middle of a range", "Your range is 10 to 1,000. What is your middle estimate?",
             "√(10 × 1,000) = √10,000 = 100, not the average 505.", "100"},
        },
        {
            "Ranges that are too narrow: an 80% range should miss 1 time in 5, not 1 time in 2.",
        },
        {"fermi", "intervals"},
    });

    m.lessons.push_back(Lesson{
        "puzzle-order", "Ordering from relative positions",
        "Turn finishing gaps into a line and read off positions or neighbours.", 3,
        {
            para("Give one runner a temporary position of zero. A runner two places before that person gets −2. "
                 "One place after gets +1. Connect each new clue through a runner already on the line."),
            formula("Finishing position = offset − smallest offset + 1"),
            tip("For four runners without ties, the offsets must cover four consecutive integers. Check every "
                "clue against your finished line."),
        },
        {
            {"puzzle-order-e1", "Find the leader", "A, B, C and D finish without ties. A is two places before B. C is immediately after A. D is immediately before A. Who wins?",
             "Set A to 0. Then B is +2, C is +1 and D is −1. Reading from the lowest offset gives D, A, C, B.", "D"},
            {"puzzle-order-e2", "Find a position", "Four runners finish without ties. B is one place before C. D is two places after B. A is immediately after D. Where does D finish?",
             "Set B to 0. C is +1, D is +2 and A is +3. B takes first place, so D takes third.", "3"},
        },
        {"Two places before means a difference of two positions, with just one runner in between."},
        {"logic"},
    });

    m.lessons.push_back(Lesson{
        "puzzle-trace", "Tracing a conditional loop",
        "Track one update at a time and spot repeating states.", 3,
        {
            para("Write the initial value in row zero. For each repetition, test the current value, apply one "
                 "branch and put the result in the next row."),
            heading("Check the boundary"),
            para("With a rule such as ‘below 10’, a value of exactly 10 takes the other branch. If the rule "
                 "says ‘at most 10’, equality belongs to the first branch."),
            tip("If the same value returns and the update rule depends only on that value, the following steps "
                "repeat. Skip whole cycles and trace just the remaining steps."),
        },
        {
            {"puzzle-trace-e1", "Recheck parity", "Start at 6. Repeat three times. Halve an even value, otherwise double it and add 2. Where do you finish?",
             "6 → 3 → 8 → 4. The second update produces 8, so the third update halves it.", "4"},
            {"puzzle-trace-e2", "Equality and a cycle", "Start at 10. If below 10, add 2. Otherwise subtract 4. What is the value after 20 updates?",
             "10 → 6 → 8 → 10. Six complete cycles use 18 updates. Two more updates leave 8.", "8"},
        },
        {"The starting value is row zero. Count arrows to check the number of updates."},
        {"trace"},
    });

    m.lessons.push_back(Lesson{
        "puzzle-logic", "Classic brainteasers",
        "Small cases, invariants, symmetry and information.", 7,
        {
            bullets("Try small cases and look for the pattern.\n"
                    "Look for an invariant: something that never changes, such as a parity or a sum.\n"
                    "Use symmetry.\n"
                    "Ask what each action or answer tells you."),
            heading("Ideas behind the classics"),
            bullets("The divisors of n pair up (d with n ÷ d), except √n when n is a perfect square.\n"
                    "A balance has three outcomes, so k weighings can tell 3ᵏ cases apart.\n"
                    "Someone who knows the answer gives information by what they choose to show you.\n"
                    "Lighting a rope at both ends halves whatever time it has left."),
        },
        {
            {"puzzle-logic-e1", "100 lockers",
             "100 lockers start closed. On pass k you toggle every k-th locker, for k = 1 to 100. How many end "
             "open?",
             "Locker n is toggled once for each divisor of n. Divisors pair up (d with n ÷ d) except in perfect "
             "squares, so only squares are toggled an odd number of times: 1, 4, 9, …, 100.",
             "10"},
            {"puzzle-logic-e2", "Monty Hall",
             "A car is behind one of 3 doors. You pick one; the host, who knows, opens an empty door from the "
             "other two. Should you switch?",
             "Your first pick is right with chance 1/3. When it is wrong (2/3), the host's door leaves the car "
             "behind the other door, so switching wins 2/3 of the time.",
             "Switch: 2/3"},
            {"puzzle-logic-e3", "The heavy coin",
             "One of 9 coins is heavier. How many weighings on a balance do you need to find it?",
             "Weigh 3 against 3: the heavier side has it, or the 3 left out if they balance. Then weigh 1 "
             "against 1 from that group the same way. Each weighing has 3 outcomes, and 3² = 9.",
             "2"},
            {"puzzle-logic-e4", "Burning ropes",
             "Two ropes each burn in 60 minutes, but unevenly. How do you time 45 minutes?",
             "Light rope A at both ends and rope B at one end. A burns out after 30 minutes; then light B's "
             "other end. Its last 30 minutes burn in 15. Total 45.",
             "Light both ends of one rope"},
        },
        {
            "In Monty Hall, the host's choice is not random: he never opens the car.",
            "Assuming the ropes burn evenly.",
        },
        {"matrix", "tower"},
    });

    m.lessons.push_back(Lesson{
        "puzzle-games", "Game theory and winning strategies",
        "Winning and losing positions, Nim and mixed strategies.", 8,
        {
            bullets("Work backwards from the end. A position is a win for the player to move if some move "
                    "leads to a losing position, and a loss if every move leads to a winning one.\n"
                    "In take-away games (take 1 to m each turn, taking the last one wins), the losing "
                    "positions are the multiples of m + 1.\n"
                    "In a mixed-strategy equilibrium each player randomises so that the other is indifferent "
                    "between their choices."),
            formula("Nim: the player to move wins exactly when heap₁ ⊕ heap₂ ⊕ … ≠ 0"),
            para("⊕ is bitwise XOR: write the heap sizes in binary and add each column without carrying."),
        },
        {
            {"puzzle-games-e1", "Race to 21",
             "Players take turns adding 1, 2 or 3 to a running total from 0; whoever says 21 wins. How do "
             "you win?",
             "Say 17 and the opponent cannot stop you reaching 21. The same holds for 13, 9, 5 and 1. Start "
             "with 1, then always make the total 4 more.",
             "Start by saying 1"},
            {"puzzle-games-e2", "Nim with 3, 4 and 5",
             "Nim with heaps of 3, 4 and 5. Who wins, and how?",
             "011 ⊕ 100 ⊕ 101 = 010 = 2, not 0, so the first player wins.\nTake 2 from the heap of 3, leaving "
             "1, 4 and 5: 001 ⊕ 100 ⊕ 101 = 0.",
             "First player: take 2 from the 3"},
            {"puzzle-games-e3", "20 stones",
             "20 stones; take 1 to 3 a turn; taking the last stone wins. Who wins?",
             "20 is a multiple of 4, a losing position for the player to move. The second player wins by "
             "always making the two moves add to 4.",
             "The second player"},
            {"puzzle-games-e4", "Rock, paper, scissors", "What is the equilibrium of rock, paper, scissors?",
             "Any bias can be exploited, so each player plays each option with chance 1/3.", "1/3 each"},
        },
        {
            "Trusting a pattern without checking it on small positions.",
        },
        {"tower"},
    });

    m.lessons.push_back(Lesson{
        "puzzle-integers", "Whole-number puzzles",
        "Equations whose answers must be whole numbers, and divisibility tricks.", 7,
        {
            bullets("Turn the words into equations, then use the fact that the answers are whole numbers.\n"
                    "Solve for one unknown and test the few values that keep the other whole and positive.\n"
                    "Divisibility: by 3 or 9, use the digit sum; by 11, the alternating digit sum; by 4, the "
                    "last two digits."),
            formula("x² − y² = (x − y)(x + y)"),
        },
        {
            {"puzzle-integers-e1", "7a + 11b = 100", "Find whole numbers a, b ≥ 1 with 7a + 11b = 100.",
             "Try b = 1, 2, …: 100 − 11b must be a multiple of 7. Only b = 4 works: 100 − 44 = 56 = 7 × 8.",
             "a = 8, b = 4"},
            {"puzzle-integers-e2", "Four times the digit sum",
             "A two-digit number equals 4 times its digit sum, and its digits differ by 3. What is it?",
             "10a + b = 4(a + b) gives 6a = 3b, so b = 2a: 12, 24, 36 or 48.\nDigits differ by 3 only in 36.",
             "36"},
            {"puzzle-integers-e3", "Pens and pencils",
             "Pens cost $7 and pencils $3. Ten items cost $50. How many pens?",
             "7p + 3(10 − p) = 50, so 4p = 20 and p = 5.", "5 pens"},
            {"puzzle-integers-e4", "A difference of squares",
             "x² − y² = 45 with x > y > 0. What is the largest x?",
             "(x − y)(x + y) = 45 = 1 × 45 = 3 × 15 = 5 × 9. The pair 1 and 45 gives x = 23, y = 22.", "23"},
        },
        {
            "Missing solutions: check every case.",
            "Allowing 0 when the question says positive.",
        },
        {"wholenumbers", "eighty"},
    });

    return m;
}

}  // namespace qp
