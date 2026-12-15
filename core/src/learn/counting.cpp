#include "modules.hpp"

namespace qp {

using namespace learnkit;

LearnModule learnModuleCounting()
{
    LearnModule m;
    m.id = "counting";
    m.title = "Counting";
    m.glyph = "n!";
    m.summary = "Arrangements, combinations, repeated items, stars and bars, inclusion–exclusion and "
                "derangements.";

    m.lessons.push_back(Lesson{
        "count-arrange", "Arrangements and the rule of product",
        "Count ordered choices by multiplying, and handle round tables.", 6,
        {
            para("Rule of product: if one choice can be made in m ways and the next in n ways, together there "
                 "are m × n ways."),
            formula("n distinct items in a row: n! = n × (n − 1) × … × 1"),
            formula("An ordered pick of k from n: n! ÷ (n − k)!"),
            formula("n people round a table: (n − 1)!"),
            para("At a round table only the positions relative to each other matter, so fix one person's seat "
                 "and arrange the rest."),
            tip("Know the small factorials: 5! = 120, 6! = 720, 7! = 5,040, 8! = 40,320, 10! = 3,628,800."),
        },
        {
            {"count-arrange-e1", "Five in a row", "In how many orders can five people stand in a row?",
             "5 choices for the first place, 4 for the next, and so on: 5! = 5 × 4 × 3 × 2 × 1 = 120.", "120"},
            {"count-arrange-e2", "Three officers",
             "In how many ways can 10 people fill the posts of president, vice-president and secretary?",
             "Order matters (the roles differ): 10 × 9 × 8 = 720.", "720"},
            {"count-arrange-e3", "Codes without repeats",
             "How many four-letter codes use no letter twice?",
             "26 × 25 × 24 × 23 = 358,800.", "358,800"},
            {"count-arrange-e4", "A round table", "In how many ways can 6 people sit at a round table?",
             "Fix one person; arrange the other 5 around them: 5! = 120.", "120"},
        },
        {
            "Using combinations when the order matters.",
            "Treating rotations of a round table as different seatings.",
        },
        {"counting"},
    });

    m.lessons.push_back(Lesson{
        "count-choose", "Combinations",
        "Unordered picks, Pascal's rule and paths on a grid.", 6,
        {
            formula("C(n, k) = n! ÷ (k! × (n − k)!)"),
            para("C(n, k) counts unordered picks: committees, hands, subsets. It is the ordered count "
                 "n! ÷ (n − k)! divided by the k! orders of each pick."),
            bullets("Symmetry: C(n, k) = C(n, n − k), so C(10, 7) = C(10, 3) = 120.\n"
                    "Pascal's rule: C(n, k) = C(n − 1, k − 1) + C(n − 1, k).\n"
                    "Handshakes among n people: C(n, 2) = n(n − 1) ÷ 2.\n"
                    "Grid paths with a steps right and b steps up: C(a + b, a)."),
            tip("Separate choices multiply: 2 men from 5 and 2 women from 4 is C(5, 2) × C(4, 2) = 10 × 6 = 60."),
        },
        {
            {"count-choose-e1", "A committee", "How many committees of 3 can be chosen from 10 people?",
             "C(10, 3) = (10 × 9 × 8) ÷ (3 × 2 × 1) = 720 ÷ 6 = 120.", "120"},
            {"count-choose-e2", "Poker hands", "How many five-card hands can be dealt from 52 cards?",
             "C(52, 5) = (52 × 51 × 50 × 49 × 48) ÷ 120 = 311,875,200 ÷ 120 = 2,598,960.", "2,598,960"},
            {"count-choose-e3", "Grid paths", "How many paths go 4 steps right and 3 steps up?",
             "Choose which 3 of the 7 steps go up: C(7, 3) = 35.", "35"},
            {"count-choose-e4", "All hearts", "How many five-card hands are all hearts?",
             "Choose 5 of the 13 hearts: C(13, 5) = 1,287.", "1,287"},
        },
        {
            "Dividing by k! when the order does matter.",
            "Double-counting in \"at least one\" questions: use the complement or inclusion–exclusion.",
        },
        {"counting", "likelihood", "routes", "samples"},
    });

    m.lessons.push_back(Lesson{
        "count-repeats", "Repeated letters and stars and bars",
        "Arrangements with repeats, and sharing identical items between boxes.", 7,
        {
            formula("Arrangements with repeats: n! ÷ (a! × b! × …)"),
            para("Here a, b, … are how many times each item repeats. Swapping identical letters gives the "
                 "same word, so divide out those orders."),
            heading("Stars and bars"),
            formula("k whole numbers ≥ 0 adding to n: C(n + k − 1, k − 1)"),
            formula("k whole numbers ≥ 1 adding to n: C(n − 1, k − 1)"),
            para("Picture n stars in a row and k − 1 bars that split them into k groups: you only choose where "
                 "the bars go. For the ≥ 1 version, put the bars in the n − 1 gaps between stars."),
        },
        {
            {"count-repeats-e1", "MISSISSIPPI", "How many arrangements of the letters of MISSISSIPPI are there?",
             "11 letters: M once, I four times, S four times, P twice.\n11! ÷ (4! × 4! × 2!) = 39,916,800 ÷ "
             "1,152 = 34,650.",
             "34,650"},
            {"count-repeats-e2", "BANANA", "How many arrangements of BANANA are there?",
             "6 letters: A three times, N twice.\n6! ÷ (3! × 2!) = 720 ÷ 12 = 60.", "60"},
            {"count-repeats-e3", "Three numbers adding to 10",
             "How many solutions has x + y + z = 10 with x, y, z ≥ 0?",
             "10 stars and 2 bars: C(12, 2) = 66.", "66"},
            {"count-repeats-e4", "Each at least 1", "How many solutions has a + b + c + d = 10 with every value ≥ 1?",
             "Bars go in 3 of the 9 gaps between 10 stars: C(9, 3) = 84.", "84"},
        },
        {
            "Using the ≥ 0 formula when each value must be at least 1.",
            "Counting unordered dice outcomes as 6³: unordered outcomes of 3 dice are C(8, 3) = 56.",
        },
        {"counting"},
    });

    m.lessons.push_back(Lesson{
        "count-ie", "Inclusion–exclusion and derangements",
        "Count unions without double-counting, and orderings where nothing is in its place.", 7,
        {
            formula("|A ∪ B| = |A| + |B| − |A ∩ B|"),
            formula("|A ∪ B ∪ C| = |A| + |B| + |C| − |A ∩ B| − |A ∩ C| − |B ∩ C| + |A ∩ B ∩ C|"),
            para("Add the singles, subtract the pairs, add back the triples. To count \"divisible by\", use "
                 "⌊n ÷ d⌋ for each set and the lowest common multiple for each overlap."),
            heading("Derangements"),
            para("A derangement is an ordering where nothing is in its own place: nobody gets their own hat. "
                 "Write D(n) for the number of them."),
            formula("D(1) = 0, D(2) = 1, D(n) = (n − 1) × (D(n − 1) + D(n − 2))"),
            bullets("D(1) to D(6): 0, 1, 2, 9, 44, 265.\n"
                    "The chance that a random shuffle is a derangement tends to 1/e ≈ 0.368, and is already "
                    "44/120 ≈ 0.367 at n = 5."),
        },
        {
            {"count-ie-e1", "Divisible by 2 or 3", "How many of 1 to 100 are divisible by 2 or 3?",
             "⌊100/2⌋ = 50, ⌊100/3⌋ = 33, and both means divisible by 6: ⌊100/6⌋ = 16.\n50 + 33 − 16 = 67.",
             "67"},
            {"count-ie-e2", "Derangements of 4", "In how many orders of 4 items is no item in its own place?",
             "D(4) = 3 × (D(3) + D(2)) = 3 × (2 + 1) = 9.", "9"},
            {"count-ie-e3", "Hats", "Four people take hats at random. What is the chance nobody gets their own?",
             "9 derangements out of 4! = 24 orders: 9/24 = 3/8.", "3/8"},
            {"count-ie-e4", "Divisible by 3, 5 or 7", "How many of 1 to 1,000 are divisible by 3, 5 or 7?",
             "Singles: 333 + 200 + 142 = 675.\nPairs (15, 21, 35): 66 + 47 + 28 = 141.\nTriple (105): 9.\n"
             "675 − 141 + 9 = 543.",
             "543"},
        },
        {
            "Forgetting to add back the triple overlap.",
            "Rounding up: ⌊100/6⌋ is 16, not 17.",
        },
        {"counting"},
    });

    return m;
}

}  // namespace qp
