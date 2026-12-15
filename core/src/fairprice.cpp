#include "quantcore/fairprice.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <stdexcept>
#include <utility>

namespace qp {

namespace {

const std::string kTimes = "\xC3\x97";  // ×
const std::string kMinus = "\xE2\x88\x92"; // −
const std::string kEllipsis = "\xE2\x80\xA6"; // …
const std::string kGe = "\xE2\x89\xA5";    // ≥

using Named = std::pair<Rational, std::string>;

struct Built {
    std::vector<int> params;
    std::string prompt;
    Rational fair;
    std::vector<Named> mistakes;
    std::string working;
};

std::string str(long long v)
{
    return std::to_string(v);
}

std::string frac(long long n, long long d)
{
    return str(n) + "/" + str(d);
}

Rational absR(const Rational& r)
{
    return r < Rational(0) ? -r : r;
}

int pickInt(Random& rng, std::initializer_list<int> items)
{
    const std::vector<int> v(items);
    return v[static_cast<std::size_t>(rng.uniformInt(0, static_cast<int>(v.size()) - 1))];
}

long long binom(int n, int k)
{
    long long c = 1;
    for (int i = 1; i <= k; ++i)
        c = c * (n - k + i) / i;
    return c;
}

long long ipow(long long b, int e)
{
    long long r = 1;
    for (int i = 0; i < e; ++i)
        r *= b;
    return r;
}

// Ways for two dice to total t.
int ways2(int t)
{
    return (t < 2 || t > 12) ? 0 : 6 - std::abs(t - 7);
}

// Ways for three dice to total t: the two-dice counts, shifted by the third die.
int ways3(int t)
{
    int w = 0;
    for (int f = 1; f <= 6; ++f)
        w += ways2(t - f);
    return w;
}

const char* suitName(int s)
{
    static const char* const names[] = {"heart", "diamond", "club", "spade"};
    return names[s];
}

// Cards in each CardUnion / BothFromGroup group and its name.
int groupSize(int g, bool both)
{
    if (both) {
        static const int sizes[] = {12, 4, 13, 16};
        return sizes[g];
    }
    static const int sizes[] = {12, 4, 16, 20};
    return sizes[g];
}

// "a 6-sided", "an 8-sided".
std::string sided(int s)
{
    return std::string(s == 8 || s == 11 || s == 18 ? "an " : "a ") + std::to_string(s) + "-sided";
}

std::string mul(int m, const std::string& what)
{
    return "$" + str(m) + " " + kTimes + " " + what;
}

// ---- Tier 1 ----

Built diceThreshold(Random& rng)
{
    Built b;
    const int k = rng.uniformInt(4, 11);
    const int P = pickInt(rng, {12, 18, 24, 30, 36, 48, 72});
    int count = 0, strict = 0;
    for (int t = k; t <= 12; ++t)
        count += ways2(t);
    strict = count - ways2(k);
    b.params = {P, k};
    b.prompt = "Pays $" + str(P) + " if two dice total " + str(k) + " or more.";
    b.fair = Rational(P * count, 36);
    b.mistakes = {{Rational(P * (36 - count), 36), "the chance of missing"},
                  {Rational(P * strict, 36), "counted totals above " + str(k) + " only"},
                  {Rational(P * (13 - k), 11), "treated all 11 totals as equally likely"},
                  {Rational(P * (count + ways2(k - 1)), 36), "off by one: counted " + str(k - 1) + " too"}};
    b.working = str(count) + " of the 36 rolls total " + str(k) + " or more: $" + str(P) + " " + kTimes + " "
                + frac(count, 36);
    return b;
}

Built cardPair(Random& rng)
{
    Built b;
    const int rel = rng.uniformInt(0, 2);
    const int same = rel == 0 ? 25 : rel == 1 ? 12 : 3;
    const int P = rel == 0 ? pickInt(rng, {10, 20, 30, 50}) : rel == 1 ? pickInt(rng, {20, 30, 40, 50, 60})
                                                             : pickInt(rng, {51, 68, 85, 100, 102});
    static const char* const what[] = {"colour", "suit", "rank"};
    b.params = {P, rel};
    b.prompt = "Pays $" + str(P) + " if the top two cards of a shuffled deck are the same " + what[rel] + ".";
    b.fair = Rational(P * same, 51);
    const Rational replaced = rel == 0 ? Rational(P, 2) : rel == 1 ? Rational(P, 4) : Rational(P, 13);
    b.mistakes = {{replaced, "with replacement: the first card is not out of the deck"},
                  {Rational(P * (51 - same), 51), "the chance they differ"},
                  {Rational(P * (same + 1), 51), "off by one: counted the first card again"},
                  {Rational(P * same, 52), "divided by 52, not 51"}};
    b.working = "Whatever the first card, " + str(same) + " of the other 51 match its " + what[rel] + ": $" + str(P)
                + " " + kTimes + " " + frac(same, 51);
    return b;
}

Built coinsExactly(Random& rng)
{
    Built b;
    const int n = rng.uniformInt(3, 6), k = rng.uniformInt(1, n - 1);
    const long long all = ipow(2, n);
    const int P = static_cast<int>(all) * pickInt(rng, {1, 2, 3, 5});
    const long long c = binom(n, k);
    long long atLeast = 0;
    for (int j = k; j <= n; ++j)
        atLeast += binom(n, j);
    b.params = {P, n, k};
    b.prompt = "Pays $" + str(P) + " if " + str(n) + " coins show exactly " + str(k) + (k == 1 ? " head." : " heads.");
    b.fair = Rational(P * c, all);
    b.mistakes = {{Rational(P * atLeast, all), "priced at least " + str(k) + " heads"},
                  {Rational(P, n + 1), "treated 0 to " + str(n) + " heads as equally likely"},
                  {Rational(P * (all - c), all), "the chance of anything else"},
                  {Rational(P, all), "counted one order only"}};
    b.working = "C(" + str(n) + ", " + str(k) + ") = " + str(c) + " of the " + str(all) + " sequences: $" + str(P)
                + " " + kTimes + " " + frac(c, all);
    return b;
}

Built cardUnion(Random& rng)
{
    Built b;
    const int g = rng.uniformInt(0, 3), suit = rng.uniformInt(0, 3);
    static const char* const names[] = {"a face card", "an ace", "an ace or face card", "an even number card"};
    const int r = groupSize(g, false), both = r / 4, count = r + 13 - both;
    const int P = pickInt(rng, {13, 20, 26, 40, 52});
    b.params = {P, g, suit};
    b.prompt = "Pays $" + str(P) + " if a card drawn from a deck is " + names[g] + ", or a " + suitName(suit) + ".";
    b.fair = Rational(P * count, 52);
    b.mistakes = {{Rational(P * (r + 13), 52), "counted the " + str(both) + " cards in both twice"},
                  {Rational(P * (52 - count), 52), "the chance of neither"},
                  {Rational(P * r, 52), "forgot the " + std::string(suitName(suit)) + "s"},
                  {Rational(P * both, 52), "needed both at once"}};
    b.working = str(r) + " + 13 " + kMinus + " " + str(both) + " (in both) = " + str(count) + " cards: $" + str(P)
                + " " + kTimes + " " + frac(count, 52);
    return b;
}

Built anyFace(Random& rng)
{
    Built b;
    const int n = rng.uniformInt(2, 4), v = rng.uniformInt(1, 6);
    const long long all = ipow(6, n), none = ipow(5, n);
    const int P = pickInt(rng, {12, 18, 24, 30, 36});
    b.params = {P, n, v};
    b.prompt = "Pays $" + str(P) + " if at least one of " + str(n) + " dice shows a " + str(v) + ".";
    b.fair = Rational(P * (all - none), all);
    b.mistakes = {{Rational(P * n, 6), "added the chances: " + str(n) + " " + kTimes + " 1/6"},
                  {Rational(P * none, all), "the chance of no " + str(v)},
                  {Rational(P * n * ipow(5, n - 1), all), "priced exactly one " + str(v)},
                  {Rational(P, ipow(6, n)), "needed every die to show it"}};
    b.working = "1 " + kMinus + " (5/6)" + (n == 2 ? "\xC2\xB2" : n == 3 ? "\xC2\xB3" : "\xE2\x81\xB4") + " = "
                + frac(all - none, all) + ": $" + str(P) + " " + kTimes + " " + frac(all - none, all);
    return b;
}

Built threeDiceTotal(Random& rng)
{
    Built b;
    const int k = rng.uniformInt(5, 16);
    const int w = ways3(k);
    const int P = pickInt(rng, {54, 72, 108, 144, 216});
    b.params = {P, k};
    b.prompt = "Pays $" + str(P) + " if three dice total exactly " + str(k) + ".";
    b.fair = Rational(P * w, 216);
    b.mistakes = {{Rational(P, 16), "treated the 16 totals as equally likely"},
                  {Rational(P * ways3(k + (k <= 10 ? 1 : -1)), 216), "counted the ways for the total next to it"},
                  {Rational(P * ways2(std::min(12, std::max(2, k - 3))), 36), "two dice and the third as 3.5"},
                  {Rational(P * w, 216) * Rational(3, 2), "counted some orders twice"}};
    b.working = str(w) + " of the 216 rolls total " + str(k) + ": $" + str(P) + " " + kTimes + " " + frac(w, 216);
    return b;
}

Built bothFromGroup(Random& rng)
{
    Built b;
    const int g = rng.uniformInt(0, 3);
    static const char* const names[] = {"face cards", "aces", "hearts", "aces or face cards (any mix)"};
    const int s = groupSize(g, true);
    const int P = g == 1 ? pickInt(rng, {442, 663, 884}) : pickInt(rng, {26, 51, 52, 100, 102});
    b.params = {P, g};
    b.prompt = "Pays $" + str(P) + " if the top two cards of a shuffled deck are both " + names[g] + ".";
    b.fair = Rational(P * s * (s - 1), 52 * 51);
    b.mistakes = {{Rational(P * s * s, 52 * 52), "with replacement: (" + frac(s, 52) + ")\xC2\xB2"},
                  {Rational(P * (52 * 51 - (52 - s) * (51 - s)), 52 * 51), "priced at least one"},
                  {Rational(P * s, 52), "priced only the first card"},
                  {Rational(P * s * (s - 1), 52 * 51 * 2), "halved it for the order"}};
    b.working = "(" + frac(s, 52) + ") " + kTimes + " (" + frac(s - 1, 51) + ") = " + frac(s * (s - 1), 52 * 51)
                + ": $" + str(P) + " " + kTimes + " that";
    return b;
}

Built diceProduct(Random& rng)
{
    Built b;
    const int k = rng.uniformInt(6, 24);
    const int P = pickInt(rng, {12, 18, 24, 36, 72});
    int count = 0, strict = 0, sumCount = 0;
    for (int x = 1; x <= 6; ++x)
        for (int y = 1; y <= 6; ++y) {
            count += x * y >= k;
            strict += x * y > k;
            sumCount += x + y >= std::min(12, k);
        }
    b.params = {P, k};
    b.prompt = "Pays $" + str(P) + " if the product of two dice is " + str(k) + " or more.";
    b.fair = Rational(P * count, 36);
    b.mistakes = {{Rational(P * (36 - count), 36), "the chance of missing"},
                  {Rational(P * strict, 36), "counted products above " + str(k) + " only"},
                  {Rational(P * (count + 2), 36), "off by one pair, counted both ways"},
                  {Rational(P * count, 21), "counted unordered pairs: out of 21"}};
    (void)sumCount;
    b.working = str(count) + " of the 36 rolls have a product of " + str(k) + " or more: $" + str(P) + " " + kTimes
                + " " + frac(count, 36);
    return b;
}

// ---- Tier 2 ----

Built diceDifference(Random& rng)
{
    Built b;
    const int s = pickInt(rng, {4, 6, 6, 8});
    const int m = rng.uniformInt(2, 6);
    // E|X − Y| = (s² − 1) / 3s
    const Rational e(s * s - 1, 3 * s);
    b.params = {m, s};
    b.prompt = "Two " + str(s) + "-sided dice: pays " + mul(m, "the difference between them") + ".";
    b.fair = Rational(m) * e;
    b.mistakes = {{Rational(m * (s - 1), 2), "averaged 0 to " + str(s - 1) + " as if equally likely"},
                  {Rational(m) * e * Rational(s, s - 1), "left out the doubles"},
                  {Rational(m) * Rational(s + 1, 2), "priced one die instead"},
                  {Rational(m) * e / Rational(2), "halved it for the order"}};
    b.working = "E|difference| = (" + str(s) + "\xC2\xB2 " + kMinus + " 1) / (3 " + kTimes + " " + str(s) + ") = "
                + e.toString() + ": " + mul(m, e.toString());
    return b;
}

Built diceMinMax(Random& rng)
{
    Built b;
    const int s = pickInt(rng, {4, 6, 8, 10});
    const int which = rng.uniformInt(0, 1);
    const int m = rng.uniformInt(1, 5);
    int sumMax = 0;
    for (int k = 1; k <= s; ++k)
        sumMax += k * (2 * k - 1);
    const Rational eMax(sumMax, s * s);
    const Rational eMin = Rational(s + 1) - eMax;
    const Rational e = which == 0 ? eMin : eMax;
    b.params = {m, s, which};
    b.prompt = "Two " + str(s) + "-sided dice: pays " + mul(m, which == 0 ? "the smaller" : "the larger") + ".";
    b.fair = Rational(m) * e;
    const int pairs = s * (s - 1) / 2;
    int sumDistinct = 0;
    for (int x = 1; x <= s; ++x)
        for (int y = x + 1; y <= s; ++y)
            sumDistinct += which == 0 ? x : y;
    b.mistakes = {{Rational(m) * Rational(s + 1, 2), "used the mean of one die"},
                  {Rational(m) * (which == 0 ? eMax : eMin), "priced the " + std::string(which == 0 ? "larger" : "smaller")},
                  {Rational(m * sumDistinct, pairs), "left out the doubles"},
                  {Rational(m) * Rational(which == 0 ? s + 1 : 2 * (s + 1), 3), "used the rule for a continuous spread"}};
    b.working = std::string("E[") + (which == 0 ? "smaller" : "larger") + "] = sum over k of P("
                + (which == 0 ? "smaller" : "larger") + " " + kGe + " k) = " + e.toString() + ": " + mul(m, e.toString());
    return b;
}

Built distinctFaces(Random& rng)
{
    Built b;
    const int n = rng.uniformInt(2, 4);
    const int m = pickInt(rng, {2, 3, 5, 6, 10});
    const long long all = ipow(6, n);
    // Each face shows with chance 1 − (5/6)ⁿ.
    const Rational e = Rational(6) * Rational(all - ipow(5, n), all);
    b.params = {m, n};
    b.prompt = "Roll " + str(n) + " dice: pays $" + str(m) + " for each different number showing.";
    b.fair = Rational(m) * e;
    b.mistakes = {{Rational(m * n), "assumed every die differs"},
                  {Rational(m) * Rational(6) * Rational(all - 1, all), "used 1 " + kMinus + " (1/6)\xE2\x81\xBF"},
                  {Rational(m) * (Rational(n) - Rational(n * (n - 1), 12)), "took off pairs at 1/6 each, once"},
                  {Rational(m) * Rational(7, 2), "paid the average face"}};
    static const char* const sups[] = {"\xC2\xB2", "\xC2\xB3", "\xE2\x81\xB4"};
    b.working = "Each of the 6 numbers shows with chance 1 " + kMinus + " (5/6)" + sups[n - 2] + ", so E = 6 " + kTimes
                + " that = " + e.toString() + ": " + mul(m, e.toString());
    return b;
}

Built diceCall(Random& rng)
{
    Built b;
    const int k = rng.uniformInt(3, 10);
    const int m = rng.uniformInt(2, 6);
    int num = 0, above = 0;
    for (int t = k + 1; t <= 12; ++t) {
        num += (t - k) * ways2(t);
        above += ways2(t);
    }
    b.params = {m, k};
    b.prompt = "Two dice: pays $" + str(m) + " for each point the total is above " + str(k) + ", else nothing.";
    b.fair = Rational(m * num, 36);
    b.mistakes = {{Rational(m * (7 - k)), "forgot the floor: E[total] " + kMinus + " " + str(k)},
                  {Rational(m * above, 36), "paid $" + str(m) + " a win, not a point"},
                  {Rational(m * num, 36) + Rational(m * ways2(k), 36), "counted the total of " + str(k) + " as a point"},
                  {Rational(m * num, 11), "treated the 11 totals as equally likely"}};
    b.working = "Sum (total " + kMinus + " " + str(k) + ") " + kTimes + " ways over totals above " + str(k) + " = "
                + str(num) + ", out of 36: " + mul(m, frac(num, 36));
    return b;
}

Built diePut(Random& rng)
{
    Built b;
    const int s = pickInt(rng, {6, 8, 10, 12});
    const int k = rng.uniformInt(3, s);
    const int m = rng.uniformInt(2, 6);
    // Σ (k − f) over f < k = k(k − 1)/2
    b.params = {m, k, s};
    b.prompt = "One " + str(s) + "-sided die: pays $" + str(m) + " for each point the roll is below " + str(k)
               + ", else nothing.";
    b.fair = Rational(m * k * (k - 1), 2 * s);
    b.mistakes = {{Rational(m) * (Rational(k) - Rational(s + 1, 2)), "forgot the floor: " + str(k) + " " + kMinus + " E[roll]"},
                  {Rational(m * k * (k + 1), 2 * s), "off by one: counted the roll of " + str(k)},
                  {Rational(m * (k - 1), s), "paid $" + str(m) + " a win, not a point"},
                  {Rational(m * k * (k - 1), 2 * (k - 1 > 0 ? k - 1 : 1)), "averaged over the winning rolls only"}};
    b.working = "Rolls 1 to " + str(k - 1) + " pay " + str(k - 1) + " down to 1 points, " + str(k * (k - 1) / 2)
                + " in all, over " + str(s) + " faces: " + mul(m, frac(k * (k - 1) / 2, s));
    return b;
}

Built twoSided(Random& rng)
{
    Built b;
    static const int winSize[] = {26, 13, 6};
    static const int loseSize[] = {13, 2, 13, 26};
    static const char* const winName[] = {"red", "a heart", "a red face card"};
    static const char* const loseName[] = {"a club", "a black ace", "a spade", "black"};
    int a = 0, bb = 0, w = 0, l = 0;
    Rational e;
    do {
        w = rng.uniformInt(0, 2);
        l = rng.uniformInt(0, 3);
        a = pickInt(rng, {4, 6, 8, 10, 12, 20, 26});
        bb = pickInt(rng, {2, 3, 4, 5, 6, 8, 10, 13});
        e = Rational(a * winSize[w] - bb * loseSize[l], 52);
    } while (absR(e) < Rational(1, 2));
    b.params = {a, bb, w, l};
    b.prompt = "Draw a card: win $" + str(a) + " if it is " + winName[w] + ", lose $" + str(bb) + " if it is "
               + loseName[l] + ".";
    b.fair = e;
    b.mistakes = {{Rational(a * winSize[w], 52), "forgot the loss"},
                  {Rational(a - bb, 2), "treated each side as a coin flip"},
                  {-e, "got the sign the wrong way round"},
                  {Rational(a * winSize[w] + bb * loseSize[l], 52), "added the loss"}};
    b.working = "(" + str(winSize[w]) + " " + kTimes + " $" + str(a) + " " + kMinus + " " + str(loseSize[l]) + " "
                + kTimes + " $" + str(bb) + ") / 52; a negative price means you should be paid to take it";
    return b;
}

Built urnPair(Random& rng)
{
    Built b;
    const int n = rng.uniformInt(4, 9), which = rng.uniformInt(0, 1);
    const int m = rng.uniformInt(1, 5);
    // Without replacement: E[max] = 2(n + 1)/3, E[min] = (n + 1)/3.
    const Rational e = which == 0 ? Rational(2 * (n + 1), 3) : Rational(n + 1, 3);
    int sumMax = 0;
    for (int k = 1; k <= n; ++k)
        sumMax += k * (2 * k - 1);
    const Rational withMax(sumMax, n * n);
    const Rational with = which == 0 ? withMax : Rational(n + 1) - withMax;
    b.params = {m, n, which};
    b.prompt = "Balls numbered 1 to " + str(n) + " in a bag; draw two without replacement. Pays "
               + mul(m, which == 0 ? "the larger" : "the smaller") + ".";
    b.fair = Rational(m) * e;
    b.mistakes = {{Rational(m) * with, "drew with replacement"},
                  {Rational(m) * Rational(n + 1, 2), "used the mean of one ball"},
                  {Rational(m) * (which == 0 ? Rational(n + 1, 3) : Rational(2 * (n + 1), 3)),
                   "priced the " + std::string(which == 0 ? "smaller" : "larger")},
                  {Rational(m) * (which == 0 ? Rational(n) : Rational(1)) * Rational(5, 6), "anchored on the extreme ball"}};
    b.working = std::string("Without replacement E[") + (which == 0 ? "larger" : "smaller") + "] = "
                + (which == 0 ? "2" : "") + "(" + str(n) + " + 1)/3 = " + e.toString() + ": " + mul(m, e.toString());
    return b;
}

Built cardPoints(Random& rng)
{
    Built b;
    const int ace = pickInt(rng, {1, 11}), face = pickInt(rng, {0, 10});
    const int m = pickInt(rng, {1, 2, 3, 5});
    // 2 + 3 + … + 10 = 54 in each suit.
    const Rational e(ace + 54 + 3 * face, 13);
    b.params = {m, ace, face};
    b.prompt = "Draw a card: pays $" + str(m) + " a point. Ace " + str(ace) + ", J, Q, K " + str(face)
               + " each, others their number.";
    b.fair = Rational(m) * e;
    b.mistakes = {{Rational(m * 7), "averaged 1 to 13"},
                  {Rational(m) * Rational(ace + 54, 10), "averaged only the ten number ranks"},
                  {Rational(m) * Rational((ace == 1 ? 11 : 1) + 54 + 3 * face, 13), "gave the ace the other value"},
                  {Rational(m) * Rational(ace + 54 + 3 * (10 - face), 13), "gave J, Q, K the other value"}};
    b.working = "Per suit: " + str(ace) + " + (2 + " + kEllipsis + " + 10 = 54) + 3 " + kTimes + " " + str(face) + " = "
                + str(ace + 54 + 3 * face) + " over 13 cards: " + mul(m, e.toString());
    return b;
}

// ---- Tier 3 ----

Built callAfterReveal(Random& rng)
{
    Built b;
    const int v = rng.uniformInt(1, 6);
    const int x = rng.uniformInt(1, 5); // the second die must beat x
    const int k = v + x;
    const int m = rng.uniformInt(2, 6);
    int num = 0;
    for (int d = x + 1; d <= 6; ++d)
        num += d - x;
    int uncond = 0;
    for (int t = k + 1; t <= 12; ++t)
        uncond += (t - k) * ways2(t);
    b.params = {m, k, v};
    b.prompt = "Two dice; the first shows " + str(v) + ". Pays $" + str(m) + " for each point the total is above "
               + str(k) + ".";
    b.fair = Rational(m * num, 6);
    b.mistakes = {{Rational(m * uncond, 36), "ignored the first die"},
                  {Rational(m) * (Rational(v) + Rational(7, 2) - Rational(k)), "forgot the floor: " + str(v) + " + 3.5 " + kMinus + " " + str(k)},
                  {Rational(m * (6 - x), 6), "paid $" + str(m) + " a win, not a point"},
                  {Rational(m * (num + (6 - x)), 6), "off by one in each point"}};
    b.working = "The second die must beat " + str(x) + ": it pays " + str(num) + " points in all over 6 faces: "
                + mul(m, frac(num, 6));
    return b;
}

Built keepOrTake(Random& rng)
{
    Built b;
    const int s = pickInt(rng, {6, 6, 8});
    const int m = rng.uniformInt(2, 5);
    const int c = m * rng.uniformInt(2, s - 2) + rng.uniformInt(1, m - 1);
    int num = 0, keep = 0;
    for (int f = 1; f <= s; ++f) {
        num += std::max(m * f, c);
        keep += f;
    }
    b.params = {m, c, s};
    b.prompt = "Roll " + sided(s) + " die, then take $" + str(m) + " " + kTimes + " the roll or a fixed $"
               + str(c) + " instead.";
    b.fair = Rational(num, s);
    const Rational die = Rational(m * keep, s);
    b.mistakes = {{die < Rational(c) ? Rational(c) : die, "chose before seeing the roll"},
                  {die, "always kept the roll"},
                  {Rational(c), "always took the fixed amount"},
                  {Rational(num + c, s + 1), "averaged over one outcome too many"}};
    b.working = "Take the $" + str(c) + " when " + str(m) + " " + kTimes + " the roll is less; average the better of "
                + "the two over the " + str(s) + " faces: " + formatFairPrice(Rational(num, s));
    return b;
}

Built untilAce(Random& rng)
{
    Built b;
    const int aces = rng.uniformInt(1, 3);
    const int n = rng.uniformInt(aces + 4, 12);
    const int m = rng.uniformInt(1, 5);
    b.params = {m, n, aces};
    b.prompt = str(n) + " cards, " + str(aces) + (aces == 1 ? " of them an ace" : " of them aces")
               + ", are shuffled. Turn them over until the first ace: $" + str(m) + " a card, the ace included.";
    b.fair = Rational(m * (n + 1), aces + 1);
    b.mistakes = {{Rational(m * n, aces), "with replacement: " + str(n) + "/" + str(aces) + " cards"},
                  {Rational(m * (n - aces), aces + 1), "left out the ace"},
                  {Rational(m * (n + 1), aces), "divided by " + str(aces) + ", not " + str(aces + 1)},
                  {Rational(m * (n + 1), 2), "the middle of the deck"}};
    b.working = (aces == 1 ? std::string("The ace splits the other ") : "The " + str(aces) + " aces split the other ")
                + str(n - aces) + " cards into " + str(aces + 1)
                + " equal gaps on average: (" + str(n) + " + 1)/(" + str(aces) + " + 1) cards = "
                + Rational(n + 1, aces + 1).toString() + ", " + kTimes + " $" + str(m);
    return b;
}

Built untilHigh(Random& rng)
{
    Built b;
    const int s = pickInt(rng, {6, 6, 8});
    const int t = rng.uniformInt(s - 3, s);
    const int m = rng.uniformInt(1, 4);
    const int good = s + 1 - t;
    // Rolls: s/good on average, each averaging (s + 1)/2 by Wald's identity.
    const Rational rolls(s, good);
    const Rational e = rolls * Rational(s + 1, 2);
    b.params = {m, t, s};
    b.prompt = "Roll " + sided(s) + " die until it shows " + str(t) + " or more. Pays $" + str(m)
               + " a point for all the rolls added up.";
    b.fair = Rational(m) * e;
    b.mistakes = {{Rational(m) * rolls, "paid the number of rolls"},
                  {Rational(m) * Rational(t + s, 2), "paid only the last roll"},
                  {Rational(m) * (e - Rational(t + s, 2)), "left out the last roll"},
                  {Rational(m) * (Rational(s, good) - Rational(1)) * Rational(t, 2) + Rational(m) * Rational(t + s, 2),
                   "averaged the misses wrongly"}};
    b.working = "E[rolls] = " + str(s) + "/" + str(good) + " = " + rolls.toString() + ", each " + Rational(s + 1, 2).toString()
                + " on average: E = " + e.toString() + ", " + kTimes + " $" + str(m);
    return b;
}

Built rerollFee(Random& rng)
{
    Built b;
    const int s = pickInt(rng, {6, 8, 10});
    const int m = rng.uniformInt(2, 5);
    // The reroll is worth m(s + 1)/2 − c; keep any roll worth more.
    // The fee is small enough that a reroll beats the lowest roll, so the choice always matters.
    const int c = rng.uniformInt(1, (m * (s - 1) - 1) / 2);
    const Rational reroll = Rational(m * (s + 1), 2) - Rational(c);
    Rational sum(0), free(0);
    for (int f = 1; f <= s; ++f) {
        const Rational keep(m * f);
        sum = sum + (keep < reroll ? reroll : keep);
        free = free + (keep < Rational(m * (s + 1), 2) ? Rational(m * (s + 1), 2) : keep);
    }
    b.params = {m, c, s};
    b.prompt = "Roll " + sided(s) + " die for $" + str(m) + " " + kTimes + " the roll. You may pay $" + str(c)
               + " once to reroll, and keep the new roll.";
    b.fair = sum / Rational(s);
    b.mistakes = {{Rational(m * (s + 1), 2), "never rerolled"},
                  {free / Rational(s), "forgot the fee"},
                  {reroll, "always rerolled"},
                  {sum / Rational(s) - Rational(c), "charged the fee every time"}};
    b.working = "A reroll is worth " + formatFairPrice(reroll) + "; keep rolls worth more, reroll the rest: E = "
                + formatFairPrice(sum / Rational(s));
    return b;
}

Built atLeastOneGiven(Random& rng)
{
    Built b;
    const int v = rng.uniformInt(1, 6);
    const int m = rng.uniformInt(1, 5);
    // The 11 rolls with a v total 10v + 42.
    b.params = {m, v};
    b.prompt = "Two dice are rolled and you learn at least one shows a " + str(v) + ". Pays " + mul(m, "the total") + ".";
    b.fair = Rational(m * (10 * v + 42), 11);
    b.mistakes = {{Rational(m * 7), "ignored what you learnt"},
                  {Rational(m) * (Rational(v) + Rational(7, 2)), "treated it as the first die showing " + str(v)},
                  {Rational(m * (12 * v + 42), 12), "counted the double " + str(v) + "s twice"},
                  {Rational(m * 2 * v), "assumed both show it"}};
    b.working = "11 of the 36 rolls have a " + str(v) + "; their totals add to " + str(10 * v + 42) + ": "
                + mul(m, frac(10 * v + 42, 11));
    return b;
}

Built build(Random& rng, FairKind kind)
{
    switch (kind) {
    case FairKind::DiceThreshold: return diceThreshold(rng);
    case FairKind::CardPair: return cardPair(rng);
    case FairKind::CoinsExactly: return coinsExactly(rng);
    case FairKind::CardUnion: return cardUnion(rng);
    case FairKind::AnyFace: return anyFace(rng);
    case FairKind::ThreeDiceTotal: return threeDiceTotal(rng);
    case FairKind::BothFromGroup: return bothFromGroup(rng);
    case FairKind::DiceProduct: return diceProduct(rng);
    case FairKind::DiceDifference: return diceDifference(rng);
    case FairKind::DiceMinMax: return diceMinMax(rng);
    case FairKind::DistinctFaces: return distinctFaces(rng);
    case FairKind::DiceCall: return diceCall(rng);
    case FairKind::DiePut: return diePut(rng);
    case FairKind::TwoSided: return twoSided(rng);
    case FairKind::UrnPair: return urnPair(rng);
    case FairKind::CardPoints: return cardPoints(rng);
    case FairKind::CallAfterReveal: return callAfterReveal(rng);
    case FairKind::KeepOrTake: return keepOrTake(rng);
    case FairKind::UntilAce: return untilAce(rng);
    case FairKind::UntilHigh: return untilHigh(rng);
    case FairKind::RerollFee: return rerollFee(rng);
    case FairKind::AtLeastOneGiven: return atLeastOneGiven(rng);
    }
    return diceThreshold(rng);
}

// Far enough apart that the closest is never in doubt: at least $0.25 and at least 8% of the larger.
bool farApart(const Rational& x, const Rational& y)
{
    const Rational d = absR(x - y);
    const Rational big = absR(x) < absR(y) ? absR(y) : absR(x);
    return d >= Rational(1, 4) && d * Rational(100) >= big * Rational(8);
}

Rational toCents(const Rational& r)
{
    return Rational(std::llround(r.toDouble() * 100.0), 100);
}

} // namespace

int fairKindTier(FairKind kind)
{
    const int k = static_cast<int>(kind);
    return k < 8 ? 1 : k < 16 ? 2 : 3;
}

const char* fairKindName(FairKind kind)
{
    static const char* const names[kFairKinds] = {
        "Dice total",     "Two cards",       "Coins",           "Card or suit",   "Any die",
        "Three dice",     "Both cards",      "Dice product",    "Dice difference", "Smaller or larger",
        "Different faces", "Call on dice",   "Put on a die",    "Win or lose",    "Balls in a bag",
        "Card points",    "After a reveal",  "Keep or take",    "Until an ace",   "Roll until high",
        "Pay to reroll",  "Given a face"};
    return names[static_cast<int>(kind)];
}

FairBet generateFairBet(Random& rng, FairKind kind)
{
    for (int attempt = 0; attempt < 200; ++attempt) {
        Built built = build(rng, kind);
        FairBet bet;
        bet.tier = fairKindTier(kind);
        bet.kind = kind;
        bet.params = built.params;
        bet.prompt = built.prompt;
        bet.fair = built.fair;
        bet.working = built.working;

        std::vector<Named> picked{{built.fair, ""}};
        auto tryAdd = [&picked](const Rational& value, const std::string& label) {
            if (picked.size() >= 5)
                return;
            for (const Named& p : picked)
                if (!farApart(p.first, value))
                    return;
            picked.push_back({value, label});
        };
        rng.shuffle(built.mistakes.begin(), built.mistakes.end());
        for (const Named& m : built.mistakes)
            tryAdd(m.first, m.second);
        // Fill any gaps with plain misjudgements, rounded to the cent.
        const Rational f = built.fair;
        const Rational steps[] = {Rational(5, 4), Rational(4, 5), Rational(3, 2), Rational(2, 3), Rational(7, 4),
                                  Rational(1, 2), Rational(2), Rational(1, 3)};
        for (const Rational& s : steps)
            tryAdd(toCents(f * s), "a misjudged size");
        for (int d : {1, -1, 2, -2, 3, -3})
            tryAdd(toCents(f + Rational(d)), "a misjudged size");
        if (picked.size() < 5)
            continue;

        rng.shuffle(picked.begin(), picked.end());
        for (std::size_t i = 0; i < picked.size(); ++i) {
            bet.choices.push_back(picked[i].first);
            bet.mistakes.push_back(picked[i].second);
            if (picked[i].second.empty() && picked[i].first == built.fair)
                bet.correct = static_cast<int>(i);
        }
        return bet;
    }
    throw std::runtime_error("Fair Price: could not build the choices");
}

std::vector<FairBet> generateFairPricePaper(Random& rng)
{
    std::vector<FairBet> paper;
    const int perTier[3] = {7, 7, 6};
    for (int tier = 1; tier <= 3; ++tier) {
        std::vector<FairKind> kinds;
        for (int k = 0; k < kFairKinds; ++k)
            if (fairKindTier(static_cast<FairKind>(k)) == tier)
                kinds.push_back(static_cast<FairKind>(k));
        rng.shuffle(kinds.begin(), kinds.end());
        for (int i = 0; i < perTier[tier - 1] && i < static_cast<int>(kinds.size()); ++i)
            paper.push_back(generateFairBet(rng, kinds[static_cast<std::size_t>(i)]));
    }
    return paper;
}

std::string formatFairPrice(const Rational& r)
{
    const bool negative = r < Rational(0);
    const long long cents = std::llround(absR(r).toDouble() * 100.0);
    std::string c = std::to_string(cents % 100);
    if (c.size() < 2)
        c = "0" + c;
    return (negative && cents > 0 ? kMinus : std::string()) + "$" + std::to_string(cents / 100) + "." + c;
}

} // namespace qp
