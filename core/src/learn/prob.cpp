#include "modules.hpp"

namespace qp {

using namespace learnkit;

LearnModule learnModuleProb()
{
    LearnModule m;
    m.id = "prob";
    m.title = "Probability";
    m.glyph = "½";
    m.summary = "Equally likely outcomes, conditional probability, Bayes' rule, independence and symmetry.";

    m.lessons.push_back(Lesson{
        "prob-basics", "Equally likely outcomes and complements",
        "Count outcomes carefully, and use the complement for \"at least one\".", 6,
        {
            formula("P(A) = favourable outcomes ÷ all outcomes"),
            bullets("This needs equally likely outcomes. For dice, count ordered pairs: (1, 6) and (6, 1) are "
                    "different.\n"
                    "Two dice have 36 equally likely outcomes; the totals 2 to 12 are not equally likely.\n"
                    "For cards, count ordered or unordered draws, but the same way on the top and bottom."),
            formula("P(at least one) = 1 − P(none)"),
            tip("Totals of two dice: 7 has 6 ways; 6 and 8 have 5; 5 and 9 have 4; 4 and 10 have 3; 3 and 11 "
                "have 2; 2 and 12 have 1."),
        },
        {
            {"prob-basics-e1", "Two dice total 7", "Two dice are rolled. What is the chance they total 7?",
             "Six ordered pairs: (1, 6), (2, 5), (3, 4), (4, 3), (5, 2), (6, 1).\n6/36 = 1/6.", "1/6"},
            {"prob-basics-e2", "At least one six", "What is the chance of at least one six in 4 rolls?",
             "P(no six) = (5/6)⁴ = 625/1296.\n1 − 625/1296 = 671/1296 ≈ 0.518.", "671/1296 ≈ 0.518"},
            {"prob-basics-e3", "Same suit", "Two cards are drawn. What is the chance they are the same suit?",
             "Whatever the first card, 12 of the remaining 51 match its suit: 12/51 = 4/17 ≈ 0.235.", "4/17"},
            {"prob-basics-e4", "Two aces", "Two cards are drawn. What is the chance both are aces?",
             "4/52 × 3/51 = 12/2652 = 1/221.", "1/221"},
        },
        {
            "Treating the totals 2 to 12 as equally likely.",
            "Adding chances that overlap: two sixes are counted twice.",
        },
        {"probability", "likelihood"},
    });

    m.lessons.push_back(Lesson{
        "prob-conditional", "Conditional probability",
        "Shrink the sample space to what you know, then count again.", 7,
        {
            formula("P(A | B) = P(A and B) ÷ P(B)"),
            para("Read it as: among the cases where B happened, what share also have A? Shrink the sample "
                 "space to B, then count again."),
            formula("P(A and B) = P(B) × P(A | B)"),
            bullets("Cards drawn without replacement change the odds for the next card.\n"
                    "P(A | B) and P(B | A) are different numbers: see Bayes' rule."),
            tip("When the reduced sample space is small, write it out. It beats any formula."),
        },
        {
            {"prob-conditional-e1", "Two children",
             "A family has two children, and at least one is a boy. What is the chance both are boys?",
             "Equally likely: BB, BG, GB, GG. \"At least one boy\" leaves BB, BG, GB.\nBoth boys in 1 of 3.",
             "1/3"},
            {"prob-conditional-e2", "Total of 8",
             "Two dice total 8. What is the chance that one of them shows 3?",
             "Totals of 8: (2, 6), (3, 5), (4, 4), (5, 3), (6, 2).\nTwo of the five contain a 3: 2/5.", "2/5"},
            {"prob-conditional-e3", "Second card red",
             "The first card dealt is red. What is the chance the second is red too?",
             "25 red cards remain among 51: 25/51.", "25/51"},
            {"prob-conditional-e4", "A six showing",
             "At least one of two dice shows a 6. What is the chance both do?",
             "11 of the 36 outcomes contain a 6 (6 + 6 − 1 for the double). Only (6, 6) has two: 1/11.",
             "1/11"},
        },
        {
            "\"At least one is a boy\" is not \"the older one is a boy\" (that gives 1/2).",
            "Forgetting that the cards already drawn are gone.",
        },
        {"probability", "likelihood"},
    });

    m.lessons.push_back(Lesson{
        "prob-bayes", "Bayes' rule",
        "Update a belief when evidence arrives, with base rates and likelihood ratios.", 8,
        {
            formula("P(H | E) = P(E | H) × P(H) ÷ P(E)"),
            formula("Posterior odds = prior odds × likelihood ratio"),
            para("The likelihood ratio is P(E | H) ÷ P(E | not H): how many times more likely the evidence is "
                 "if H is true. Odds of 1 : 4 mean a probability of 1/5."),
            tip("Use counts: imagine 10,000 people and split them into groups. It is hard to get wrong."),
        },
        {
            {"prob-bayes-e1", "A medical test",
             "1% of people have a disease. The test is positive for 99% of the sick and 5% of the healthy. "
             "You test positive. What is the chance you are sick?",
             "Of 10,000 people, 100 are sick and 99 of them test positive.\nOf the 9,900 healthy, 5% = 495 "
             "test positive.\nP(sick | positive) = 99 ÷ (99 + 495) = 99/594 = 1/6 ≈ 17%.",
             "1/6"},
            {"prob-bayes-e2", "A two-headed coin",
             "One coin is fair and one has two heads. You pick one at random and flip it: heads. What is the "
             "chance it is the two-headed coin?",
             "Prior odds 1 : 1.\nHeads is certain with the two-headed coin and has chance ½ with the fair "
             "one: likelihood ratio 2.\nPosterior odds 2 : 1, so 2/3.",
             "2/3"},
            {"prob-bayes-e3", "Heads twice",
             "The same set-up, but the coin shows heads twice in a row. What is the chance now?",
             "The likelihood ratio is now 1 ÷ (½ × ½) = 4.\nPosterior odds 4 : 1, so 4/5.", "4/5"},
            {"prob-bayes-e4", "Two urns",
             "Urn A holds 3 red and 1 blue ball; urn B holds 1 red and 3 blue. You pick an urn at random and "
             "draw red. What is the chance it was urn A?",
             "Likelihood ratio (3/4) ÷ (1/4) = 3, prior odds 1 : 1.\nPosterior odds 3 : 1, so 3/4.", "3/4"},
        },
        {
            "Ignoring the base rate: a good test for a rare disease still gives mostly false positives.",
            "Treating P(E | H) as if it were P(H | E).",
        },
        {"probability", "likelihood"},
    });

    m.lessons.push_back(Lesson{
        "prob-independence", "Independence and \"at least one\"",
        "When chances multiply, repeated trials and the birthday problem.", 6,
        {
            formula("Independent: P(A and B) = P(A) × P(B)"),
            formula("n independent tries with chance p: P(none) = (1 − p)ⁿ"),
            bullets("Mutually exclusive events (they cannot both happen) are not independent: knowing one "
                    "happened tells you the other did not.\n"
                    "Birthday problem: with 23 people the chance of a shared birthday is 50.7%, because there "
                    "are already C(23, 2) = 253 pairs."),
            formula("P(all birthdays differ) = (365/365) × (364/365) × … × ((365 − n + 1)/365)"),
        },
        {
            {"prob-independence-e1", "No six in six rolls", "What is the chance of no six in 6 rolls of a die?",
             "(5/6)⁶ ≈ 0.335. So even six rolls give a six only about 2 times in 3.", "≈ 0.335"},
            {"prob-independence-e2", "The birthday problem",
             "How many people do you need for a better-than-even chance that two share a birthday?",
             "Multiply the chances that each new person misses everyone before them. The chance of a shared "
             "birthday passes ½ at 23 people (0.507); with 22 it is 0.476.",
             "23"},
            {"prob-independence-e3", "A double in three throws",
             "A pair of dice is thrown 3 times. What is the chance of at least one double?",
             "A double has chance 1/6 each throw.\n1 − (5/6)³ = 1 − 125/216 = 91/216 ≈ 0.42.", "≈ 0.42"},
            {"prob-independence-e4", "Even die, even total",
             "Are \"the first die is even\" and \"the total is even\" independent?",
             "Each has chance ½. Both happen when both dice are even: ½ × ½ = ¼ = ½ × ½. So yes.", "Yes"},
        },
        {
            "Thinking 6 rolls make a six certain.",
            "Treating mutually exclusive events as independent.",
        },
        {"probability", "likelihood"},
    });

    m.lessons.push_back(Lesson{
        "prob-symmetry", "Symmetry and geometric probability",
        "Let symmetry do the work, and turn uniform points into areas.", 7,
        {
            bullets("Before any card is seen, every position in a shuffled deck is equally likely to hold any "
                    "card: the 3rd card is a heart with chance 1/4.\n"
                    "Of two particular cards, each is equally likely to come first.\n"
                    "For points chosen uniformly, probability is area (or length): draw the square and shade "
                    "the event."),
            tip("Look for a symmetry before you calculate. It often turns a page of algebra into one line."),
        },
        {
            {"prob-symmetry-e1", "Breaking a stick",
             "A stick is broken at two random points. What is the chance the three pieces make a triangle?",
             "Each piece must be shorter than half the stick. With the break points x and y in the unit "
             "square, that region is two triangles of area 1/8 each: 1/4 in total.",
             "1/4"},
            {"prob-symmetry-e2", "Meeting for coffee",
             "Two people arrive at random within the same hour and each waits 15 minutes. What is the chance "
             "they meet?",
             "They miss when their arrival times differ by more than 15 minutes: two corner triangles of the "
             "60 × 60 square with legs of 45. Together they cover 45² out of 60², which is (3/4)² = 9/16.\n"
             "1 − 9/16 = 7/16.",
             "7/16"},
            {"prob-symmetry-e3", "The third card", "What is the chance the third card dealt is a heart?",
             "By symmetry, the third card is as likely to be any card as the first: 13/52 = 1/4.", "1/4"},
            {"prob-symmetry-e4", "A semicircle",
             "Three points are placed at random on a circle. What is the chance they all lie in some "
             "semicircle?",
             "Name a point as the start of a half-circle going clockwise. The other two both land in that "
             "half with chance ¼. At most one point can be the start, so the three cases never overlap: "
             "3 × ¼ = 3/4.",
             "3/4"},
        },
        {
            "Thinking earlier cards in the deal \"use up\" the aces before anyone has seen them.",
        },
        {"probability", "likelihood"},
    });

    return m;
}

}  // namespace qp
