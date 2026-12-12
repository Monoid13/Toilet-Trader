#include "quantcore/likelihood.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>

namespace qp {

namespace {

const char* const kTimes = "\xC3\x97"; // ×
const char* const kApprox = "\xE2\x89\x88"; // ≈

constexpr int kFamilies = 14;

long long gcdOf(long long a, long long b)
{
    while (b != 0) {
        const long long t = a % b;
        a = b;
        b = t;
    }
    return a < 0 ? -a : a;
}

double choose(int n, int k)
{
    if (k < 0 || k > n)
        return 0.0;
    double c = 1.0;
    for (int i = 1; i <= k; ++i)
        c = c * (n - k + i) / i;
    return std::round(c);
}

// A chance as a percentage with three significant figures (at most two decimals above 1%).
std::string percent(double p)
{
    const double v = 100.0 * p;
    char buf[32];
    if (v >= 10.0)
        std::snprintf(buf, sizeof buf, "%.1f%%", v);
    else if (v >= 1.0)
        std::snprintf(buf, sizeof buf, "%.2f%%", v);
    else if (v >= 0.1)
        std::snprintf(buf, sizeof buf, "%.3f%%", v);
    else
        std::snprintf(buf, sizeof buf, "%.4f%%", v);
    return buf;
}

std::string str(long long v)
{
    return std::to_string(v);
}

// "num/den = x%", reducing the fraction, with the unreduced form first when it reads better.
LikelihoodEvent exact(std::string text, long long num, long long den, int family, std::string how = {})
{
    LikelihoodEvent e;
    e.text = std::move(text);
    e.family = family;
    e.probability = static_cast<double>(num) / static_cast<double>(den);
    const long long g = gcdOf(num, den);
    std::string working = how.empty() ? "" : how + " = ";
    working += str(num) + "/" + str(den);
    if (g > 1)
        working += " = " + str(num / g) + "/" + str(den / g);
    working += " " + std::string(kApprox) + " " + percent(e.probability);
    e.working = working;
    return e;
}

LikelihoodEvent approx(std::string text, double p, int family, const std::string& how)
{
    LikelihoodEvent e;
    e.text = std::move(text);
    e.family = family;
    e.probability = p;
    e.working = how + " " + kApprox + " " + percent(p);
    return e;
}

int twoDiceWays(int total)
{
    return total < 2 || total > 12 ? 0 : 6 - std::abs(total - 7);
}

int threeDiceWays(int total)
{
    int ways = 0;
    for (int a = 1; a <= 6; ++a)
        for (int b = 1; b <= 6; ++b)
            for (int c = 1; c <= 6; ++c)
                ways += a + b + c == total ? 1 : 0;
    return ways;
}

// n in superscript digits: 12 -> ¹².
std::string superscript(long long n)
{
    static const char* const digits[] = {"\xE2\x81\xB0", "\xC2\xB9", "\xC2\xB2", "\xC2\xB3", "\xE2\x81\xB4",
                                         "\xE2\x81\xB5", "\xE2\x81\xB6", "\xE2\x81\xB7", "\xE2\x81\xB8", "\xE2\x81\xB9"};
    std::string out;
    for (char c : std::to_string(n))
        out += digits[c - '0'];
    return out;
}

std::string powText(const std::string& base, int n)
{
    return "(" + base + ")" + superscript(n);
}

} // namespace

int likelihoodFamilyCount()
{
    return kFamilies;
}

double likelihoodMinRatio(int tier)
{
    return tier <= 1 ? 1.6 : tier == 2 ? 1.3 : 1.15;
}

LikelihoodEvent generateLikelihoodEvent(Random& rng, int family)
{
    switch (family) {
    case 0: { // two dice, an exact total
        const int k = rng.uniformInt(2, 12);
        return exact("Two dice total exactly " + str(k), twoDiceWays(k), 36, family,
                     str(twoDiceWays(k)) + " of 36 rolls");
    }
    case 1: { // two dice, a total or more
        const int k = rng.uniformInt(5, 12);
        int ways = 0;
        for (int t = k; t <= 12; ++t)
            ways += twoDiceWays(t);
        return exact("Two dice total " + str(k) + " or more", ways, 36, family, str(ways) + " of 36 rolls");
    }
    case 2: { // at least one six in n rolls
        const int n = rng.uniformInt(1, 8);
        if (n == 1)
            return exact("A die shows a six", 1, 6, family);
        return approx("At least one six in " + str(n) + " rolls of a die", 1.0 - std::pow(5.0 / 6.0, n), family,
                      "1 " + std::string("\xE2\x88\x92 ") + powText("5/6", n));
    }
    case 3: { // exactly k heads in n flips
        const int n = rng.uniformInt(2, 10);
        const int k = rng.uniformInt(0, n);
        const long long ways = static_cast<long long>(choose(n, k));
        return exact("Exactly " + str(k) + (k == 1 ? " head in " : " heads in ") + str(n) + " coin flips", ways,
                     1LL << n, family, "C(" + str(n) + ", " + str(k) + ") / 2" + superscript(n));
    }
    case 4: { // at least k heads in n flips
        const int n = rng.uniformInt(3, 10);
        const int k = rng.uniformInt(1, n);
        long long ways = 0;
        for (int j = k; j <= n; ++j)
            ways += static_cast<long long>(choose(n, j));
        return exact("At least " + str(k) + (k == 1 ? " head in " : " heads in ") + str(n) + " coin flips", ways,
                     1LL << n, family, str(ways) + " of the 2" + superscript(n) + " sequences");
    }
    case 5: { // one card from a deck
        struct Card { const char* text; int count; };
        static const Card cards[] = {
            {"A card drawn from a deck is an ace", 4},
            {"A card drawn from a deck is a heart", 13},
            {"A card drawn from a deck is a face card (J, Q, K)", 12},
            {"A card drawn from a deck is red", 26},
            {"A card drawn from a deck is a red king", 2},
            {"A card drawn from a deck is the ace of spades", 1},
            {"A card drawn from a deck is a heart or a face card", 22},
            {"A card drawn from a deck is a 2, 3, 4 or 5", 16},
            {"A card drawn from a deck is not a heart", 39},
        };
        const Card& c = cards[rng.uniformInt(0, 8)];
        return exact(c.text, c.count, 52, family, str(c.count) + " of 52 cards");
    }
    case 6: { // two cards from a deck
        struct Pair { const char* text; long long num; const char* how; };
        static const Pair pairs[] = {
            {"Two cards drawn from a deck are both aces", 12, "4/52 \xC3\x97 3/51"},
            {"Two cards drawn from a deck are the same suit", 12 * 52, "12/51 for the second card"},
            {"Two cards drawn from a deck are a pair (same rank)", 3 * 52, "3/51 for the second card"},
            {"Two cards drawn from a deck are both red", 26 * 25, "26/52 \xC3\x97 25/51"},
            {"Two cards drawn from a deck include at least one ace", 52 * 51 - 48 * 47, "1 \xE2\x88\x92 48/52 \xC3\x97 47/51"},
            {"Two cards drawn from a deck are one red, one black", 2 * 26 * 26, "2 \xC3\x97 26/52 \xC3\x97 26/51"},
            {"Two cards drawn from a deck are both face cards", 12 * 11, "12/52 \xC3\x97 11/51"},
        };
        const Pair& c = pairs[rng.uniformInt(0, 6)];
        return exact(c.text, c.num, 52 * 51, family, c.how);
    }
    case 7: { // an urn, two draws without replacement
        const int r = rng.uniformInt(2, 7), b = rng.uniformInt(2, 7);
        const int n = r + b;
        const std::string urn = "An urn has " + str(r) + " red and " + str(b) + " blue balls: two drawn are ";
        if (rng.chance(0.5))
            return exact(urn + "both red", static_cast<long long>(r) * (r - 1), static_cast<long long>(n) * (n - 1),
                         family, str(r) + "/" + str(n) + " " + kTimes + " " + str(r - 1) + "/" + str(n - 1));
        return exact(urn + "one of each colour", 2LL * r * b, static_cast<long long>(n) * (n - 1), family,
                     "2 " + std::string(kTimes) + " " + str(r) + "/" + str(n) + " " + kTimes + " " + str(b) + "/"
                         + str(n - 1));
    }
    case 8: { // three dice
        switch (rng.uniformInt(0, 3)) {
        case 0:
            return exact("Three dice all show different numbers", 120, 216, family, "6 " + std::string(kTimes) + " 5 " + kTimes + " 4 of 216");
        case 1:
            return exact("Three dice all show the same number", 6, 216, family, "6 of 216 rolls");
        case 2:
            return exact("At least one six in a roll of three dice", 91, 216, family, "216 \xE2\x88\x92 125 of 216 rolls");
        default: {
            const int k = rng.uniformInt(4, 17);
            return exact("Three dice total exactly " + str(k), threeDiceWays(k), 216, family,
                         str(threeDiceWays(k)) + " of 216 rolls");
        }
        }
    }
    case 9: { // birthdays
        const int n = 5 * rng.uniformInt(1, 12);
        double none = 1.0;
        for (int i = 0; i < n; ++i)
            none *= (365.0 - i) / 365.0;
        return approx("Two of " + str(n) + " people share a birthday", 1.0 - none, family,
                      "1 \xE2\x88\x92 (365 " + std::string(kTimes) + " 364 " + kTimes + " \xE2\x80\xA6 " + kTimes + " "
                          + str(366 - n) + ") / 365" + superscript(n));
    }
    case 10: { // five-card poker hands
        struct Hand { const char* name; long long count; };
        static const Hand hands[] = {
            {"exactly one pair", 1098240},  {"two pair", 123552},     {"three of a kind", 54912},
            {"a straight (not a flush)", 10200}, {"a flush (not a straight)", 5108}, {"a full house", 3744},
            {"four of a kind", 624},
        };
        const Hand& h = hands[rng.uniformInt(0, 6)];
        return exact(std::string("A five-card poker hand is ") + h.name, h.count, 2598960, family,
                     str(h.count) + " of C(52, 5) hands");
    }
    case 11: { // a random whole number from 1 to 100
        struct Number { const char* text; int count; };
        static const Number numbers[] = {
            {"is prime", 25}, {"is a perfect square", 10}, {"is divisible by 3 or 5", 47},
            {"is divisible by 7", 14}, {"has a 7 among its digits", 19}, {"is a multiple of 4", 25},
            {"is a perfect cube", 4},
        };
        const Number& n = numbers[rng.uniformInt(0, 6)];
        return exact(std::string("A random whole number from 1 to 100 ") + n.text, n.count, 100, family,
                     str(n.count) + " of 100");
    }
    case 12: { // waiting for a head or a six
        if (rng.chance(0.5)) {
            const int k = rng.uniformInt(1, 7);
            return exact("The first head comes on flip " + str(k) + " exactly", 1, 1LL << k, family,
                         "(1/2)" + superscript(k));
        }
        const int k = rng.uniformInt(2, 12);
        return approx("No six in the first " + str(k) + " rolls of a die", std::pow(5.0 / 6.0, k), family,
                      powText("5/6", k));
    }
    default: { // all coins the same
        const int n = rng.uniformInt(2, 9);
        return exact(str(n) + " coin flips all land the same way", 2, 1LL << n, family,
                     "2 of the 2" + superscript(n) + " sequences");
    }
    }
}

LikelihoodRound generateLikelihoodRound(Random& rng, int tier)
{
    const double ratio = likelihoodMinRatio(tier);
    for (;;) {
        std::vector<LikelihoodEvent> chosen;
        std::set<std::string> texts;
        int familyCount[kFamilies] = {};
        for (int attempt = 0; attempt < 400 && static_cast<int>(chosen.size()) < kLikelihoodEvents; ++attempt) {
            const int family = rng.uniformInt(0, kFamilies - 1);
            if (familyCount[family] >= 2)
                continue;
            LikelihoodEvent e = generateLikelihoodEvent(rng, family);
            if (e.probability <= 0.0 || e.probability >= 1.0 || texts.count(e.text) > 0)
                continue;
            bool fits = true;
            for (const LikelihoodEvent& other : chosen) {
                const double hi = std::max(e.probability, other.probability);
                const double lo = std::min(e.probability, other.probability);
                if (hi / lo < ratio || hi - lo < 0.003)
                    fits = false;
            }
            if (!fits)
                continue;
            texts.insert(e.text);
            ++familyCount[family];
            chosen.push_back(std::move(e));
        }
        if (static_cast<int>(chosen.size()) < kLikelihoodEvents)
            continue;
        LikelihoodRound round;
        round.tier = tier;
        rng.shuffle(chosen.begin(), chosen.end());
        round.events = std::move(chosen);
        for (int i = 0; i < kLikelihoodEvents; ++i)
            round.ranking.push_back(i);
        std::sort(round.ranking.begin(), round.ranking.end(), [&](int a, int b) {
            return round.events[static_cast<std::size_t>(a)].probability
                   > round.events[static_cast<std::size_t>(b)].probability;
        });
        return round;
    }
}

std::vector<LikelihoodRound> generateLikelihoodGame(Random& rng)
{
    static const int tiers[kLikelihoodRounds] = {1, 1, 1, 2, 2, 2, 3, 3};
    std::vector<LikelihoodRound> rounds;
    for (int tier : tiers)
        rounds.push_back(generateLikelihoodRound(rng, tier));
    return rounds;
}

int likelihoodPairsRight(const LikelihoodRound& round, const std::vector<int>& order)
{
    const int n = static_cast<int>(round.events.size());
    if (static_cast<int>(order.size()) != n)
        return 0;
    std::vector<bool> used(static_cast<std::size_t>(n), false);
    for (int i : order) {
        if (i < 0 || i >= n || used[static_cast<std::size_t>(i)])
            return 0;
        used[static_cast<std::size_t>(i)] = true;
    }
    int right = 0;
    for (int a = 0; a < n; ++a)
        for (int b = a + 1; b < n; ++b)
            right += round.events[static_cast<std::size_t>(order[static_cast<std::size_t>(a)])].probability
                             > round.events[static_cast<std::size_t>(order[static_cast<std::size_t>(b)])].probability
                         ? 1
                         : 0;
    return right;
}

} // namespace qp
