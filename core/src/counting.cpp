#include "quantcore/counting.hpp"

#include "superscript.hpp"

#include <algorithm>
#include <cstdlib>
#include <set>
#include <string>

namespace qp {

namespace {
const std::string kTimes = " \xC3\x97 ";  // ×
const std::string kDivide = " \xC3\xB7 "; // ÷
const std::string kMinus = " \xE2\x88\x92 "; // −

long long factorial(int n)
{
    long long f = 1;
    for (int i = 2; i <= n; ++i)
        f *= i;
    return f;
}

long long choose(int n, int k)
{
    if (k < 0 || n < 0 || k > n)
        return 0;
    k = std::min(k, n - k);
    long long c = 1;
    for (int i = 1; i <= k; ++i)
        c = c * (n - k + i) / i;
    return c;
}

std::string num(long long v)
{
    return formatCount(v);
}

// "10 × 9 × 8"
std::string fallingProduct(int n, int k)
{
    std::string s;
    for (int i = 0; i < k; ++i)
        s += (i > 0 ? kTimes : std::string()) + std::to_string(n - i);
    return s;
}

// "C(10, 3) = 10 × 9 × 8 ÷ 3! = 120"
std::string chooseWorking(int n, int k)
{
    const int kk = std::min(k, n - k);
    std::string s = "C(" + std::to_string(n) + ", " + std::to_string(k) + ") = ";
    if (kk <= 1)
        return s + num(choose(n, k));
    return s + fallingProduct(n, kk) + kDivide + std::to_string(kk) + "! = " + num(choose(n, k));
}

long long derangements(int n)
{
    if (n == 0)
        return 1;
    if (n == 1)
        return 0;
    long long a = 1, b = 0; // D(0), D(1)
    for (int i = 2; i <= n; ++i) {
        const long long c = (i - 1) * (a + b);
        a = b;
        b = c;
    }
    return b;
}

long long gcd(long long a, long long b)
{
    while (b != 0) {
        const long long t = a % b;
        a = b;
        b = t;
    }
    return a;
}

long long diceWays(int dice, int total)
{
    long long ways = 0;
    if (dice == 2) {
        for (int a = 1; a <= 6; ++a)
            for (int b = 1; b <= 6; ++b)
                ways += a + b == total ? 1 : 0;
    } else {
        for (int a = 1; a <= 6; ++a)
            for (int b = 1; b <= 6; ++b)
                for (int c = 1; c <= 6; ++c)
                    ways += a + b + c == total ? 1 : 0;
    }
    return ways;
}

const std::vector<std::string>& repeatWords()
{
    static const std::vector<std::string> words = {"LEVEL", "BANANA", "LETTER", "STREET", "COFFEE", "PEPPER",
                                                   "TOFFEE", "BUBBLE", "ASSESS", "ARRAY", "MISSISSIPPI", "SUCCESS",
                                                   "TATTOO", "ALABAMA", "CANNON", "GIGGLE", "PARALLEL", "BOOKKEEPER"};
    return words;
}

// The ordered ways three dice make `total`, by what the first die leaves for the other two.
std::string threeDiceWorking(int total)
{
    std::string s = "Go through the first die, 1 to 6, and count the ways the other two make the rest: ";
    for (int first = 1; first <= 6; ++first)
        s += (first > 1 ? " + " : "") + std::to_string(diceWays(2, total - first));
    return s;
}

// One of several wordings of the same question.
std::string pickText(Random& rng, const std::vector<std::string>& texts)
{
    return rng.pick(texts);
}
} // namespace

std::string formatCount(long long value)
{
    const bool negative = value < 0;
    std::string digits = std::to_string(negative ? -value : value);
    std::string out;
    const int n = static_cast<int>(digits.size());
    for (int i = 0; i < n; ++i) {
        if (i > 0 && (n - i) % 3 == 0)
            out += ',';
        out += digits[static_cast<std::size_t>(i)];
    }
    return negative ? "\xE2\x88\x92" + out : out;
}

const char* countingKindName(CountingKind kind)
{
    switch (kind) {
    case CountingKind::Arrange: return "Arrangements";
    case CountingKind::PermK: return "Ordered picks";
    case CountingKind::Choose: return "Combinations";
    case CountingKind::Handshakes: return "Pairs";
    case CountingKind::TwoDice: return "Two dice";
    case CountingKind::Repeats: return "Repeated letters";
    case CountingKind::Circular: return "Round table";
    case CountingKind::GridPaths: return "Grid paths";
    case CountingKind::StarsBars: return "Stars and bars";
    case CountingKind::DivisibleBy: return "Inclusion-exclusion";
    case CountingKind::Committee: return "At least one";
    case CountingKind::Derangement: return "Derangements";
    case CountingKind::NoAdjacent: return "No two adjacent";
    case CountingKind::PathsVia: return "Paths through a point";
    case CountingKind::ThreeDice: return "Three dice";
    case CountingKind::Together: return "Side by side";
    case CountingKind::Couples: return "Handshakes";
    case CountingKind::Rectangles: return "Rectangles";
    case CountingKind::DifferentDigits: return "Different digits";
    case CountingKind::HasDigit: return "Contains a digit";
    case CountingKind::Pairings: return "Pairing up";
    case CountingKind::EveryoneGets: return "Everyone gets one";
    }
    return "";
}

int countingKindTier(CountingKind kind)
{
    if (kind >= CountingKind::Couples)
        return kind <= CountingKind::DifferentDigits ? 2 : 3;
    const int k = static_cast<int>(kind);
    return k < 5 ? 1 : k < 10 ? 2 : 3;
}

CountingQuestion generateCountingQuestion(Random& rng, CountingKind kind)
{
    CountingQuestion q;
    q.kind = kind;
    q.tier = countingKindTier(kind);
    switch (kind) {
    case CountingKind::Arrange: {
        const int n = rng.uniformInt(4, 7);
        q.params = {n};
        q.answer = factorial(n);
        const std::string ns = std::to_string(n);
        q.text = pickText(rng, {"In how many different orders can " + ns + " runners finish a race, with no ties?",
                                "In how many ways can " + ns + " different books be arranged on a shelf?",
                                "How many different orders are there to play " + ns + " songs, each once?",
                                "In how many ways can " + ns + " people line up in a queue?"});
        q.explanation = std::to_string(n) + "! = " + fallingProduct(n, n) + " = " + num(q.answer) + ".";
        break;
    }
    case CountingKind::PermK: {
        const int n = rng.uniformInt(6, 10);
        const int k = rng.uniformInt(2, 3);
        q.params = {n, k};
        q.answer = factorial(n) / factorial(n - k);
        const std::string ns = std::to_string(n), ks = std::to_string(k);
        q.text = pickText(rng, {"In how many ways can the top " + ks + " places (in order) be filled from " + ns + " runners?",
                                "A club of " + ns + " members picks " + ks + " officers for " + ks
                                    + " different posts. In how many ways can it do this?",
                                "How many " + ks + "-letter codes can be made from " + ns
                                    + " different letters, using each letter at most once?",
                                ns + " horses run a race. How many different orders are there for the first "
                                    + ks + " to finish?"});
        q.explanation = std::to_string(n) + "P" + std::to_string(k) + " = " + fallingProduct(n, k) + " = "
                        + num(q.answer) + ": any of " + std::to_string(n) + " first, then any of the "
                        + std::to_string(n - 1) + " left, and so on.";
        break;
    }
    case CountingKind::Choose: {
        const int n = rng.uniformInt(6, 12);
        const int k = rng.uniformInt(2, 4);
        q.params = {n, k};
        q.answer = choose(n, k);
        const std::string ns = std::to_string(n), ks = std::to_string(k);
        q.text = pickText(rng, {"How many ways are there to choose a committee of " + ks + " from " + ns + " people?",
                                "A pizza place has " + ns + " toppings. How many different pizzas have exactly "
                                    + ks + " different toppings?",
                                "In how many ways can you pick " + ks + " cards from " + ns
                                    + " different cards, if the order doesn't matter?",
                                "A coach picks " + ks + " of " + ns + " players for a training squad. How many "
                                    "different squads are possible?"});
        q.explanation = chooseWorking(n, k) + ". Order doesn't matter, so divide the ordered picks by "
                        + std::to_string(k) + "!.";
        break;
    }
    case CountingKind::Handshakes: {
        const int variant = rng.uniformInt(0, 1);
        const int n = rng.uniformInt(6, 20);
        q.params = {n};
        if (variant == 0) {
            q.answer = choose(n, 2);
            const std::string ns = std::to_string(n);
            q.text = pickText(rng, {ns + " people meet and everyone shakes hands with everyone else once. "
                                         "How many handshakes are there?",
                                    ns + " teams play a league in which every team meets every other once. "
                                         "How many matches are played?",
                                    ns + " points lie on a circle. How many straight lines join two of them?"});
            q.explanation = "One per pair: C(" + std::to_string(n) + ", 2) = " + std::to_string(n) + kTimes
                            + std::to_string(n - 1) + kDivide + "2 = " + num(q.answer) + ".";
        } else {
            q.answer = static_cast<long long>(n) * (n - 3) / 2;
            q.text = "How many diagonals does a convex polygon with " + std::to_string(n) + " sides have?";
            q.explanation = "Each corner joins to " + std::to_string(n - 3) + " others that aren't neighbours, "
                            "and each diagonal has two ends: " + std::to_string(n) + kTimes + std::to_string(n - 3)
                            + kDivide + "2 = " + num(q.answer) + ".";
        }
        break;
    }
    case CountingKind::TwoDice: {
        const int s = rng.uniformInt(3, 11);
        q.params = {s};
        q.answer = 6 - std::abs(s - 7);
        q.text = pickText(rng, {"Two dice are rolled. In how many of the 36 ordered outcomes is the total "
                                    + std::to_string(s) + "?",
                                "A red die and a blue die are rolled. In how many of the 36 outcomes do they add up to "
                                    + std::to_string(s) + "?"});
        q.explanation = "Totals rise 1, 2, ... 6 ways up to 7, then fall: 6" + kMinus + "|" + std::to_string(s)
                        + kMinus + "7| = " + num(q.answer) + ".";
        break;
    }
    case CountingKind::Repeats: {
        const std::string word = rng.pick(repeatWords());
        int counts[26] = {};
        for (char c : word)
            ++counts[c - 'A'];
        long long denominator = 1;
        std::string below;
        for (int i = 0; i < 26; ++i) {
            if (counts[i] > 1) {
                denominator *= factorial(counts[i]);
                below += (below.empty() ? "" : " ") + std::to_string(counts[i]) + "!";
            }
        }
        const int n = static_cast<int>(word.size());
        q.answer = factorial(n) / denominator;
        q.text = "How many different arrangements are there of the letters of " + word + "?";
        q.explanation = std::to_string(n) + " letters, with repeats: " + std::to_string(n) + "!" + kDivide + "("
                        + below + ") = " + num(factorial(n)) + kDivide + num(denominator) + " = " + num(q.answer) + ".";
        break;
    }
    case CountingKind::Circular: {
        const int n = rng.uniformInt(4, 7);
        q.params = {n};
        q.answer = factorial(n - 1);
        const std::string ns = std::to_string(n);
        q.text = pickText(rng, {"In how many ways can " + ns + " people sit around a round table, if rotations of "
                                     "the same seating count as one?",
                                "In how many ways can " + ns + " children stand in a ring for a game, if turning the "
                                     "whole ring round gives the same ring?",
                                "In how many ways can " + ns + " guests be seated at a round dinner table, if only who "
                                     "sits next to whom on each side matters (rotations count as the same)?"});
        q.explanation = "Fix one person's seat, then arrange the rest: (" + std::to_string(n) + kMinus + "1)! = "
                        + std::to_string(n - 1) + "! = " + num(q.answer) + ".";
        break;
    }
    case CountingKind::GridPaths: {
        const int a = rng.uniformInt(2, 6);
        const int b = rng.uniformInt(2, 6);
        q.params = {a, b};
        q.answer = choose(a + b, a);
        const std::string as = std::to_string(a), bs = std::to_string(b);
        q.text = pickText(rng, {"Moving one step right or up at a time, how many shortest paths go from (0, 0) to ("
                                    + as + ", " + bs + ")?",
                                "A city has a grid of streets. You walk " + as + " blocks east and " + bs
                                    + " blocks north, never going west or south. How many different routes are there?",
                                "How many different strings can be made from " + as + " letters R and " + bs
                                    + " letters U?"});
        q.explanation = std::to_string(a + b) + " steps, " + std::to_string(a) + " of them right: "
                        + chooseWorking(a + b, a) + ".";
        break;
    }
    case CountingKind::StarsBars: {
        const int variant = rng.uniformInt(0, 1);
        const int n = rng.uniformInt(5, 10);
        const int k = rng.uniformInt(2, 4);
        q.params = {n, k};
        if (variant == 0) {
            q.answer = choose(n + k - 1, k - 1);
            q.text = pickText(rng, {"In how many ways can " + std::to_string(n) + " identical sweets be shared among "
                                        + std::to_string(k) + " children, if some may get none?",
                                    "In how many ways can " + std::to_string(n) + " identical sweets be put into "
                                        + std::to_string(k) + " different jars, if some jars may stay empty?"});
            q.explanation = "Stars and bars: " + std::to_string(n) + " sweets and " + std::to_string(k - 1)
                            + " dividers in a row, " + chooseWorking(n + k - 1, k - 1) + ".";
        } else {
            q.answer = choose(n - 1, k - 1);
            q.text = pickText(rng, {"In how many ways can " + std::to_string(n) + " identical sweets be shared among "
                                        + std::to_string(k) + " children, if every child gets at least one?",
                                    "In how many ways can " + std::to_string(n) + " identical sweets be put into "
                                        + std::to_string(k) + " different jars, if every jar gets at least one?"});
            q.explanation = "Put " + std::to_string(k - 1) + " dividers in the " + std::to_string(n - 1)
                            + " gaps between the sweets: " + chooseWorking(n - 1, k - 1) + ".";
        }
        break;
    }
    case CountingKind::DivisibleBy: {
        static const std::vector<int> tops = {60, 100, 120, 200, 300, 360, 1000};
        const int top = rng.pick(tops);
        const int a = rng.uniformInt(2, 7);
        int b = rng.uniformInt(2, 7);
        while (b == a)
            b = rng.uniformInt(2, 7);
        const long long l = static_cast<long long>(a) / gcd(a, b) * b;
        q.params = {top, a, b};
        q.answer = top / a + top / b - top / l;
        const std::string ts = std::to_string(top), as = std::to_string(a), bs = std::to_string(b);
        q.text = pickText(rng, {"How many of the whole numbers from 1 to " + ts + " are divisible by " + as + " or by "
                                    + bs + "?",
                                "Lockers are numbered 1 to " + ts + ". How many have a number that is a multiple of "
                                    + as + " or a multiple of " + bs + " (or both)?"});
        q.explanation = "Inclusion-exclusion: " + std::to_string(top / a) + " + " + std::to_string(top / b) + kMinus
                        + std::to_string(top / l) + " (divisible by both, i.e. by " + std::to_string(l) + ") = "
                        + num(q.answer) + ".";
        break;
    }
    case CountingKind::Committee: {
        const int m = rng.uniformInt(4, 7);
        const int w = rng.uniformInt(3, 6);
        const int k = rng.uniformInt(3, 4);
        q.params = {m, w, k};
        q.answer = choose(m + w, k) - choose(m, k);
        const std::string ks = std::to_string(k), ms = std::to_string(m), ws = std::to_string(w);
        const std::vector<std::string> texts{
            "A committee of " + ks + " is chosen from " + ms + " men and " + ws
                + " women. How many committees include at least one woman?",
            "A team of " + ks + " is picked from " + ms + " juniors and " + ws
                + " seniors. How many teams have at least one senior?",
            "A bag holds " + ms + " plain and " + ws + " striped marbles, all different. How many "
                "ways are there to take " + ks + " marbles that include at least one striped one?"};
        const int story = rng.uniformInt(0, 2);
        q.text = texts[static_cast<std::size_t>(story)];
        static const char* const without[] = {"All committees minus the all-men ones: C(",
                                              "All teams minus the all-junior ones: C(",
                                              "All handfuls minus the all-plain ones: C("};
        q.explanation = std::string(without[story]) + std::to_string(m + w) + ", " + std::to_string(k)
                        + ")" + kMinus + "C(" + std::to_string(m) + ", " + std::to_string(k) + ") = "
                        + num(choose(m + w, k)) + kMinus + num(choose(m, k)) + " = " + num(q.answer) + ".";
        break;
    }
    case CountingKind::Derangement: {
        const int n = rng.uniformInt(3, 6);
        q.params = {n};
        q.answer = derangements(n);
        const std::string ns = std::to_string(n);
        q.text = pickText(rng, {ns + " people leave their hats at the door and get them back at random. In how "
                                     "many ways can nobody get their own hat?",
                                ns + " letters are put into their " + ns + " addressed envelopes at random. In how "
                                     "many ways can every letter end up in a wrong envelope?",
                                ns + " friends draw names for a gift swap. In how many ways can the draw go so that "
                                     "nobody draws their own name?"});
        q.explanation = "Derangements: D(n) = (n" + kMinus + "1)(D(n" + kMinus + "1) + D(n" + kMinus
                        + "2)), giving 1, 2, 9, 44, 265 for n = 2 to 6. D(" + std::to_string(n) + ") = "
                        + num(q.answer) + ".";
        break;
    }
    case CountingKind::NoAdjacent: {
        int n = rng.uniformInt(6, 10);
        int k = rng.uniformInt(2, 4);
        for (int tries = 0; tries < 20 && n - k + 1 < k; ++tries) {
            n = rng.uniformInt(6, 10);
            k = rng.uniformInt(2, 4);
        }
        q.params = {n, k};
        q.answer = choose(n - k + 1, k);
        const std::string ns = std::to_string(n), ks = std::to_string(k);
        const std::vector<std::string> texts{
            "How many strings of " + ns + " bits have exactly " + ks
                + " ones, with no two ones next to each other?",
            "In how many ways can " + ks + " people sit in a row of " + ns
                + " seats so that no two of them sit side by side? (Only which seats are taken counts.)",
            "In how many ways can you pick " + ks + " of " + ns
                + " fence posts in a line to paint red, with no two red posts next to each other?"};
        const int story = rng.uniformInt(0, 2);
        q.text = texts[static_cast<std::size_t>(story)];
        static const char* const laidOut[] = {" zeros; the ones go in ", " empty seats; the people go in ",
                                              " unpainted posts; the red ones go in "};
        q.explanation = "Lay out the " + std::to_string(n - k) + laidOut[story] + std::to_string(k)
                        + " of the " + std::to_string(n - k + 1) + " gaps: " + chooseWorking(n - k + 1, k) + ".";
        break;
    }
    case CountingKind::PathsVia: {
        const int a = rng.uniformInt(3, 6);
        const int b = rng.uniformInt(3, 6);
        const int p = rng.uniformInt(1, a - 1);
        const int r = rng.uniformInt(1, b - 1);
        q.params = {a, b, p, r};
        const long long first = choose(p + r, p);
        const long long second = choose(a + b - p - r, a - p);
        q.answer = first * second;
        const std::string as = std::to_string(a), bs = std::to_string(b), ps = std::to_string(p), rs = std::to_string(r);
        q.text = pickText(rng, {"Moving one step right or up at a time, how many shortest paths from (0, 0) to (" + as + ", "
                                    + bs + ") pass through (" + ps + ", " + rs + ")?",
                                "On a grid of streets you walk " + as + " blocks east and " + bs
                                    + " blocks north, never west or south, and stop for coffee at the corner " + ps
                                    + " east and " + rs + " north of the start. How many routes are there?"});
        q.explanation = "Paths to (" + std::to_string(p) + ", " + std::to_string(r) + ") times paths on from there: C("
                        + std::to_string(p + r) + ", " + std::to_string(p) + ")" + kTimes + "C("
                        + std::to_string(a + b - p - r) + ", " + std::to_string(a - p) + ") = " + num(first) + kTimes
                        + num(second) + " = " + num(q.answer) + ".";
        break;
    }
    case CountingKind::ThreeDice: {
        const int s = rng.uniformInt(5, 16);
        q.params = {s};
        q.answer = diceWays(3, s);
        q.text = pickText(rng, {"Three dice are rolled. In how many of the 216 ordered outcomes is the total "
                                    + std::to_string(s) + "?",
                                "A red, a blue and a green die are rolled. In how many of the 216 outcomes do they add up to "
                                    + std::to_string(s) + "?"});
        q.explanation = threeDiceWorking(s) + " = " + num(q.answer) + ".";
        break;
    }
    case CountingKind::Together: {
        const int n = rng.uniformInt(4, 7);
        q.params = {n};
        q.answer = 2 * factorial(n - 1);
        const std::string ns = std::to_string(n);
        q.text = pickText(rng, {"In how many ways can " + ns + " people stand in a row if two of them, Ann and Bob, "
                                     "must stand next to each other?",
                                "In how many ways can " + ns + " different books go on a shelf if two of them, a "
                                     "dictionary and an atlas, must be side by side?",
                                ns + " runners line up in a row of lanes for a photo. In how many ways can they stand "
                                     "if the two twins insist on standing next to each other?"});
        q.explanation = "Glue the two together into one block: (" + std::to_string(n) + kMinus + "1)! = "
                        + num(factorial(n - 1)) + " rows, times 2 for their order = " + num(q.answer) + ".";
        break;
    }
    case CountingKind::Couples: {
        const int n = rng.uniformInt(3, 12);
        q.params = {n};
        q.answer = 2LL * n * (n - 1);
        const std::string ns = std::to_string(n);
        q.text = pickText(rng, {ns + " couples meet at a party. Everyone shakes hands once with everyone except their own partner. "
                                     "How many handshakes are there?",
                                ns + " teams of two play a tournament in which every player faces every other player once, except their own "
                                     "teammate. How many games are played?"});
        q.explanation = "All pairs of " + std::to_string(2 * n) + " people, less the " + ns + " who are partners: C(" + std::to_string(2 * n)
                        + ", 2)" + kMinus + ns + " = " + num(choose(2 * n, 2)) + kMinus + ns + " = " + num(q.answer) + ".";
        break;
    }
    case CountingKind::Rectangles: {
        const int a = rng.uniformInt(2, 6);
        const int b = rng.uniformInt(2, 6);
        q.params = {a, b};
        q.answer = choose(a + 1, 2) * choose(b + 1, 2);
        const std::string as = std::to_string(a), bs = std::to_string(b);
        q.text = pickText(rng, {"How many rectangles, squares included, can be traced along the lines of a grid of " + as + " by " + bs
                                    + " small squares?",
                                "A chocolate bar is " + as + " squares by " + bs
                                    + " squares. How many different rectangular blocks, of any size and position, can you point to in it?"});
        q.explanation = "A rectangle is two of the " + std::to_string(a + 1) + " lines one way and two of the " + std::to_string(b + 1)
                        + " the other: C(" + std::to_string(a + 1) + ", 2)" + kTimes + "C(" + std::to_string(b + 1) + ", 2) = "
                        + num(choose(a + 1, 2)) + kTimes + num(choose(b + 1, 2)) + " = " + num(q.answer) + ".";
        break;
    }
    case CountingKind::DifferentDigits: {
        const int d = rng.uniformInt(2, 5);
        q.params = {d};
        q.answer = 9;
        std::string product = "9";
        for (int i = 0; i < d - 1; ++i) {
            q.answer *= 9 - i;
            product += kTimes + std::to_string(9 - i);
        }
        const std::string ds = std::to_string(d);
        q.text = pickText(rng, {"How many " + ds + "-digit numbers have no digit repeated? (A number can't start with 0.)",
                                "A door code is a " + ds + "-digit number whose digits are all different and whose first digit is not 0. "
                                    "How many codes are possible?"});
        q.explanation = "Nine choices for the first digit (no 0), nine for the second (0 is back, the first is gone), then one fewer each time: "
                        + product + " = " + num(q.answer) + ".";
        break;
    }
    case CountingKind::HasDigit: {
        const int d = rng.uniformInt(2, 4);
        const int digit = rng.uniformInt(1, 9);
        q.params = {d, digit};
        long long all = 9, without = 8;
        for (int i = 1; i < d; ++i) {
            all *= 10;
            without *= 9;
        }
        q.answer = all - without;
        const std::string ds = std::to_string(d), gs = std::to_string(digit);
        q.text = pickText(rng, {"How many " + ds + "-digit numbers contain at least one " + gs + "?",
                                "You write down every " + ds + "-digit number. How many of them have the digit " + gs + " somewhere in it?"});
        q.explanation = "Count the ones without it: 8 choices for the first digit and 9 for each of the others, "
                        + withSuperscripts(d == 2 ? "8 × 9" : "8 × 9^" + std::to_string(d - 1)) + " = " + num(without) + ". Then " + num(all) + kMinus
                        + num(without) + " = " + num(q.answer) + ".";
        break;
    }
    case CountingKind::Pairings: {
        const int n = rng.uniformInt(2, 5);
        q.params = {2 * n};
        q.answer = 1;
        std::string product;
        for (int i = 2 * n - 1; i >= 1; i -= 2) {
            q.answer *= i;
            product += (product.empty() ? std::string() : kTimes) + std::to_string(i);
        }
        const std::string ps = std::to_string(2 * n);
        q.text = pickText(rng, {"In how many ways can " + ps + " people split into pairs?",
                                ps + " teams are left in a cup. In how many ways can the draw pair them all up, if who is at home doesn't matter?"});
        q.explanation = "The first person has " + std::to_string(2 * n - 1) + " possible partners, the next one left over has "
                        + std::to_string(2 * n - 3) + ", and so on: " + product + " = " + num(q.answer) + ".";
        break;
    }
    case CountingKind::EveryoneGets: {
        const int n = rng.uniformInt(4, 7);
        q.params = {n, 3};
        long long three = 1, two = 1;
        for (int i = 0; i < n; ++i) {
            three *= 3;
            two *= 2;
        }
        q.answer = three - 3 * two + 3;
        const std::string ns = std::to_string(n);
        q.text = pickText(rng, {"In how many ways can " + ns + " different presents be given to 3 children so that every child gets at least one?",
                                ns + " traders are each sent to one of 3 desks. In how many ways can it be done if no desk is left empty?"});
        q.explanation = withSuperscripts("Start with 3^" + ns + " = ") + num(three) + ". Take away the ways that miss one given choice, "
                        + withSuperscripts("3 × 2^" + ns + " = ") + num(3 * two) + ", and add back the 3 that miss two, which went twice: "
                        + num(q.answer) + ".";
        break;
    }
    }
    return q;
}

std::vector<CountingQuestion> generateCountingPaper(Random& rng, int count)
{
    std::vector<CountingQuestion> paper;
    std::set<std::string> seen;
    const int perTier = std::max(1, count / 3);
    for (int tier = 1; tier <= 3; ++tier) {
        std::vector<CountingKind> kinds;
        for (int k = 0; k < kCountingKindCount; ++k)
            if (countingKindTier(static_cast<CountingKind>(k)) == tier)
                kinds.push_back(static_cast<CountingKind>(k));
        rng.shuffle(kinds.begin(), kinds.end());
        const int want = tier == 3 ? count - 2 * perTier : perTier;
        for (int i = 0; i < want; ++i) {
            const CountingKind kind = kinds[static_cast<std::size_t>(i) % kinds.size()];
            CountingQuestion q = generateCountingQuestion(rng, kind);
            for (int tries = 0; tries < 20 && seen.count(q.text) > 0; ++tries)
                q = generateCountingQuestion(rng, kind);
            seen.insert(q.text);
            paper.push_back(q);
        }
    }
    return paper;
}

} // namespace qp
