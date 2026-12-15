#include "quantcore/wholenumbers.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <stdexcept>

namespace qp {

namespace {

const std::string kTimes = "\xC3\x97";   // ×
const std::string kMinus = "\xE2\x88\x92"; // −
const std::string kGe = "\xE2\x89\xA5"; // ≥
const std::string kEllipsis = "\xE2\x80\xA6"; // …
const std::string kBlank = "\xE2\x96\xA1"; // □
const std::string kCent = "\xC2\xA2";     // ¢
const std::string kSquared = "\xC2\xB2";  // ²

std::string str(long long v)
{
    return std::to_string(v);
}

long long gcdOf(long long a, long long b)
{
    while (b != 0) {
        const long long t = a % b;
        a = b;
        b = t;
    }
    return a < 0 ? -a : a;
}

// Solutions (x, y) with x, y ≥ 1 of a·x + b·y = c.
std::vector<std::pair<long long, long long>> positiveSolutions(long long a, long long b, long long c)
{
    std::vector<std::pair<long long, long long>> out;
    for (long long x = 1; a * x < c; ++x)
        if ((c - a * x) % b == 0)
            out.push_back({x, (c - a * x) / b});
    return out;
}

std::string money(long long cents)
{
    if (cents < 100)
        return str(cents) + kCent;
    std::string c = str(cents % 100);
    if (c.size() < 2)
        c = "0" + c;
    return "$" + str(cents / 100) + "." + c;
}

WholePuzzle countAndCost(Random& rng)
{
    static const char* const stories[][3] = {{"pens", "pencils", "items"},
                                             {"adult tickets", "child tickets", "tickets"},
                                             {"large boxes", "small boxes", "boxes"},
                                             {"coffees", "teas", "drinks"}};
    WholePuzzle p;
    const long long price = rng.uniformLong(4, 12), cheap = rng.uniformLong(1, price - 1);
    const long long n = rng.uniformLong(6, 20), x = rng.uniformLong(1, n - 1);
    const long long total = price * x + cheap * (n - x);
    const int story = rng.uniformInt(0, 3);
    p.params = {price, cheap, n, total, story};
    p.prompt = std::string(stories[story][0]) + " cost $" + str(price) + " and " + stories[story][1] + " $" + str(cheap)
               + ". " + str(n) + " " + stories[story][2] + " cost $" + str(total) + ". How many " + stories[story][0] + "?";
    p.prompt[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(p.prompt[0])));
    p.answer = x;
    p.working = "All at $" + str(cheap) + " would be $" + str(cheap * n) + "; each of the dearer adds $" + str(price - cheap)
                + ": (" + str(total) + " " + kMinus + " " + str(cheap * n) + ") / " + str(price - cheap) + " = " + str(x);
    return p;
}

WholePuzzle sumProduct(Random& rng)
{
    WholePuzzle p;
    const long long a = rng.uniformLong(2, 25);
    const long long b = rng.uniformLong(a + 1, 30);
    p.params = {a + b, a * b};
    p.prompt = "Two whole numbers add to " + str(a + b) + " and multiply to " + str(a * b) + ". What is the larger?";
    p.answer = b;
    p.working = str(a) + " + " + str(b) + " = " + str(a + b) + " and " + str(a) + " " + kTimes + " " + str(b) + " = "
                + str(a * b);
    return p;
}

WholePuzzle ages(Random& rng)
{
    for (;;) {
        const long long b = rng.uniformLong(3, 15), k = rng.uniformLong(3, 6), j = rng.uniformLong(2, k - 1);
        // k·B + y = j(B + y)  =>  y = B(k − j)/(j − 1)
        if ((b * (k - j)) % (j - 1) != 0)
            continue;
        const long long y = b * (k - j) / (j - 1);
        if (y < 2 || y > 30)
            continue;
        WholePuzzle p;
        p.params = {k, y, j};
        p.prompt = "Ann is " + str(k) + " times as old as Ben. In " + str(y) + " years she will be " + str(j)
                   + " times as old as him. How old is Ann now?";
        p.answer = k * b;
        p.working = str(k) + "B + " + str(y) + " = " + str(j) + "(B + " + str(y) + ") gives B = " + str(b) + ", so Ann is "
                    + str(k * b);
        return p;
    }
}

WholePuzzle consecutiveSum(Random& rng)
{
    WholePuzzle p;
    const long long count = rng.uniformLong(3, 6), start = rng.uniformLong(5, 60);
    const int ask = rng.uniformInt(0, 1);
    const long long total = count * start + count * (count - 1) / 2;
    p.params = {count, total, ask};
    p.prompt = str(count) + " consecutive whole numbers add to " + str(total) + ". What is the "
               + (ask == 0 ? "largest" : "smallest") + "?";
    p.answer = ask == 0 ? start + count - 1 : start;
    const std::string mean = str(start + (count - 1) / 2) + (count % 2 == 0 ? ".5" : "");
    p.working = "Their average is " + str(total) + " / " + str(count) + " = " + mean + ", so they run " + str(start) + " to "
                + str(start + count - 1);
    return p;
}

WholePuzzle ratioSplit(Random& rng)
{
    WholePuzzle p;
    long long a = 0, b = 0;
    do {
        a = rng.uniformLong(1, 9);
        b = rng.uniformLong(1, 9);
    } while (a == b || gcdOf(a, b) != 1);
    const long long unit = rng.uniformLong(3, 25);
    p.params = {a, b, (a + b) * unit};
    p.prompt = "$" + str((a + b) * unit) + " is split between Cal and Dee in the ratio " + str(a) + " : " + str(b)
               + ". How much does Dee get?";
    p.answer = b * unit;
    p.working = str(a + b) + " parts of $" + str(unit) + "; Dee gets " + str(b) + " " + kTimes + " $" + str(unit);
    return p;
}

WholePuzzle twoTerm(Random& rng)
{
    for (;;) {
        const long long a = rng.uniformLong(3, 13), b = rng.uniformLong(3, 13);
        if (a == b || gcdOf(a, b) != 1)
            continue;
        const long long x = rng.uniformLong(1, 12), y = rng.uniformLong(1, 12);
        const long long c = a * x + b * y;
        if (c > 200 || positiveSolutions(a, b, c).size() != 1)
            continue;
        WholePuzzle p;
        p.params = {a, b, c};
        p.prompt = str(a) + "x + " + str(b) + "y = " + str(c) + ", where x and y are whole numbers of at least 1. What is x?";
        p.answer = x;
        p.working = "y = (" + str(c) + " " + kMinus + " " + str(a) + "x) / " + str(b) + " is whole and at least 1 only for x = "
                    + str(x) + " (y = " + str(y) + ")";
        return p;
    }
}

WholePuzzle digitRelation(Random& rng)
{
    for (;;) {
        const long long mult = rng.uniformLong(2, 10), diff = rng.uniformLong(1, 8);
        long long found = -1;
        int count = 0;
        for (long long t = 1; t <= 9; ++t)
            for (long long u = 0; u <= 9; ++u)
                if (10 * t + u == mult * (t + u) && std::llabs(t - u) == diff) {
                    found = 10 * t + u;
                    ++count;
                }
        if (count != 1)
            continue;
        WholePuzzle p;
        p.params = {mult, diff};
        p.prompt = "A two-digit number is " + str(mult) + " times the sum of its digits, and its digits differ by "
                   + str(diff) + ". What is the number?";
        p.answer = found;
        p.working = str(found) + " = " + str(mult) + " " + kTimes + " (" + str(found / 10) + " + " + str(found % 10) + ")";
        return p;
    }
}

WholePuzzle divisibilityDigit(Random& rng)
{
    static const long long divisors[] = {4, 6, 7, 8, 9, 11};
    for (;;) {
        const int digits = rng.uniformInt(3, 4);
        const long long divisor = divisors[rng.uniformInt(0, 5)];
        const int pos = rng.uniformInt(0, digits - 1);
        long long base = 0, place = 1;
        for (int i = 0; i < digits; ++i, place *= 10) {
            const long long d = i == pos ? 0 : (i == digits - 1 ? rng.uniformLong(1, 9) : rng.uniformLong(0, 9));
            base += d * place;
        }
        long long pow10 = 1;
        for (int i = 0; i < pos; ++i)
            pow10 *= 10;
        int count = 0;
        long long answer = -1;
        for (long long d = (pos == digits - 1 ? 1 : 0); d <= 9; ++d)
            if ((base + d * pow10) % divisor == 0) {
                ++count;
                answer = d;
            }
        if (count != 1)
            continue;
        std::string text = str(base);
        while (text.size() < static_cast<std::size_t>(digits))
            text.insert(text.begin(), '0');
        text.replace(text.size() - 1 - static_cast<std::size_t>(pos), 1, kBlank);
        WholePuzzle p;
        p.params = {base, pos, divisor};
        p.prompt = text + " is divisible by " + str(divisor) + ". What is the missing "
                   + (pos == digits - 1 ? "nonzero " : "") + "digit?";
        p.answer = answer;
        p.working = str(base + answer * pow10) + " = " + str(divisor) + " " + kTimes + " " + str((base + answer * pow10) / divisor)
                    + ", and no other digit works";
        return p;
    }
}

WholePuzzle remainders(Random& rng)
{
    long long a = 0, b = 0;
    do {
        a = rng.uniformLong(3, 12);
        b = rng.uniformLong(3, 12);
    } while (a >= b || gcdOf(a, b) != 1);
    const long long r1 = rng.uniformLong(1, a - 1), r2 = rng.uniformLong(1, b - 1);
    long long n = r2 == 0 ? b : r2;
    while (n % a != r1)
        n += b;
    WholePuzzle p;
    p.params = {a, r1, b, r2};
    p.prompt = "What is the smallest whole number that leaves " + str(r1) + " when divided by " + str(a) + " and "
               + str(r2) + " when divided by " + str(b) + "?";
    p.answer = n;
    p.working = "Step through " + str(r2) + ", " + str(r2 + b) + ", " + str(r2 + 2 * b) + ", " + kEllipsis + " (all leave " + str(r2)
                + " on " + str(b) + ") until one leaves " + str(r1) + " on " + str(a) + ": " + str(n);
    return p;
}

WholePuzzle digitReverse(Random& rng)
{
    const long long t = rng.uniformLong(1, 8), u = rng.uniformLong(t + 1, 9);
    const long long n = 10 * t + u, rev = 10 * u + t;
    WholePuzzle p;
    p.params = {rev - n, t + u};
    p.prompt = "Reversing the digits of a two-digit number adds " + str(rev - n) + " to it, and its digits add to "
               + str(t + u) + ". What is the number?";
    p.answer = n;
    p.working = "Reversing adds 9 " + kTimes + " (units " + kMinus + " tens), so the digits differ by " + str(u - t)
                + " and add to " + str(t + u) + ": " + str(n);
    return p;
}

// Whether a coin count meets the extra condition.
bool coinsExtra(int extra, long long x, long long y, long long z)
{
    switch (extra) {
    case 1: return x > y;
    case 2: return x < y;
    case 3: return y > z;
    case 4: return y < z;
    default: return true;
    }
}

WholePuzzle threeCoins(Random& rng)
{
    static const long long sets[][3] = {{5, 10, 25}, {1, 5, 10}, {10, 20, 50}, {2, 5, 20}};
    for (;;) {
        const int s = rng.uniformInt(0, 3);
        const long long v1 = sets[s][0], v2 = sets[s][1], v3 = sets[s][2];
        const long long x = rng.uniformLong(1, 9), y = rng.uniformLong(1, 9), z = rng.uniformLong(1, 6);
        const long long n = x + y + z, total = v1 * x + v2 * y + v3 * z;
        for (int extra = 0; extra <= 4; ++extra) {
            if (!coinsExtra(extra, x, y, z))
                continue;
            int count = 0;
            for (long long a = 1; a <= n; ++a)
                for (long long b = 1; a + b < n; ++b) {
                    const long long c = n - a - b;
                    if (v1 * a + v2 * b + v3 * c == total && coinsExtra(extra, a, b, c))
                        ++count;
                }
            if (count != 1)
                continue;
            static const char* const extras[] = {"", " There are more %1 coins than %2 coins.",
                                                 " There are fewer %1 coins than %2 coins.",
                                                 " There are more %2 coins than %3 coins.",
                                                 " There are fewer %2 coins than %3 coins."};
            std::string e = extras[extra];
            const std::string names[3] = {str(v1) + kCent, str(v2) + kCent, str(v3) + kCent};
            for (int i = 0; i < 3; ++i) {
                const std::string tag = "%" + str(i + 1);
                const std::size_t at = e.find(tag);
                if (at != std::string::npos)
                    e.replace(at, tag.size(), names[i]);
            }
            WholePuzzle p;
            p.params = {v1, v2, v3, n, total, extra};
            p.prompt = str(n) + " coins of " + names[0] + ", " + names[1] + " and " + names[2] + ", at least one of each, make "
                       + money(total) + "." + e + " How many " + names[2] + " coins?";
            p.answer = z;
            p.working = str(x) + " " + kTimes + " " + names[0] + " + " + str(y) + " " + kTimes + " " + names[1] + " + " + str(z)
                        + " " + kTimes + " " + names[2] + " = " + money(total) + "; no other count fits";
            return p;
        }
    }
}

WholePuzzle differenceOfSquares(Random& rng)
{
    for (;;) {
        const long long n = rng.uniformLong(20, 400);
        long long best = 0, bestY = 0;
        int count = 0;
        // x² − y² = (x − y)(x + y): factor pairs of the same parity.
        for (long long d = 1; d * d < n; ++d) {
            if (n % d != 0)
                continue;
            const long long e = n / d;
            if ((d + e) % 2 != 0)
                continue;
            const long long x = (d + e) / 2, y = (e - d) / 2;
            if (y < 1)
                continue;
            ++count;
            if (x > best) {
                best = x;
                bestY = y;
            }
        }
        if (count < 2)
            continue;
        WholePuzzle p;
        p.params = {n};
        p.prompt = "x" + kSquared + " " + kMinus + " y" + kSquared + " = " + str(n)
                   + " with whole numbers x > y " + kGe + " 1. What is the largest possible x?";
        p.answer = best;
        p.working = "(x " + kMinus + " y)(x + y) = " + str(n) + "; the most lopsided pair of factors of the same parity, "
                    + str(best - bestY) + " " + kTimes + " " + str(best + bestY) + ", gives x = " + str(best) + ", y = " + str(bestY);
        return p;
    }
}

WholePuzzle cryptarithm(Random& rng)
{
    for (;;) {
        const long long a = rng.uniformLong(2, 9), b = rng.uniformLong(1, a - 1);
        const int rel = rng.uniformInt(0, 1);
        const long long val = rel == 0 ? a - b : a * b;
        int count = 0;
        for (long long x = 1; x <= 9; ++x)
            for (long long y = 1; y <= 9; ++y)
                if (11 * (x + y) == 11 * (a + b) && (rel == 0 ? x - y == val : (x * y == val && x > y)))
                    ++count;
        if (count != 1)
            continue;
        WholePuzzle p;
        p.params = {11 * (a + b), rel, val};
        p.prompt = "AB and BA are two-digit numbers with digits A, B. AB + BA = " + str(11 * (a + b)) + " and "
                   + (rel == 0 ? "A " + kMinus + " B = " : "A " + kTimes + " B = ") + str(val)
                   + (rel == 1 ? " with A > B" : "") + ". What is AB?";
        p.answer = 10 * a + b;
        p.working = "AB + BA = 11(A + B), so A + B = " + str(a + b) + "; with " + (rel == 0 ? "A " + kMinus + " B" : "A " + kTimes + " B")
                    + " = " + str(val) + ", A = " + str(a) + " and B = " + str(b);
        return p;
    }
}

WholePuzzle countSolutions(Random& rng)
{
    for (;;) {
        const long long a = rng.uniformLong(2, 9), b = rng.uniformLong(2, 11);
        if (a == b || gcdOf(a, b) != 1)
            continue;
        const long long c = rng.uniformLong(30, 120);
        const auto sols = positiveSolutions(a, b, c);
        if (sols.size() < 2 || sols.size() > 8)
            continue;
        WholePuzzle p;
        p.params = {a, b, c};
        p.prompt = "How many pairs of whole numbers x, y " + kGe + " 1 solve " + str(a) + "x + " + str(b) + "y = " + str(c) + "?";
        p.answer = static_cast<long long>(sols.size());
        p.working = "x = " + str(sols.front().first) + ", then every " + str(b) + " more up to " + str(sols.back().first)
                    + " (y falls by " + str(a) + "): " + str(sols.size()) + " pairs";
        return p;
    }
}

WholePuzzle divisibleCount(Random& rng)
{
    for (;;) {
        const long long p1 = rng.uniformLong(2, 12), q = rng.uniformLong(2, 12);
        if (p1 >= q || q % p1 == 0)
            continue;
        const long long n = rng.uniformLong(50, 500);
        const long long l = p1 / gcdOf(p1, q) * q;
        WholePuzzle p;
        p.params = {n, p1, q};
        p.prompt = "How many of the whole numbers 1 to " + str(n) + " are divisible by " + str(p1) + " or by " + str(q) + "?";
        p.answer = n / p1 + n / q - n / l;
        p.working = str(n / p1) + " + " + str(n / q) + " " + kMinus + " " + str(n / l) + " (divisible by both, i.e. by "
                    + str(l) + ") = " + str(p.answer);
        return p;
    }
}

} // namespace

int wholeKindTier(WholeKind kind)
{
    return static_cast<int>(kind) / 5 + 1;
}

const char* wholeKindName(WholeKind kind)
{
    static const char* const names[kWholeKinds] = {
        "Items and costs", "Sum and product", "Ages", "Consecutive numbers", "Ratio split",
        "Integer equation", "Digit relation", "Missing digit", "Remainders", "Reversed digits",
        "Three coins", "Difference of squares", "Cryptarithm", "Counting solutions", "Divisible counts"};
    return names[static_cast<int>(kind)];
}

WholePuzzle generateWholePuzzle(Random& rng, WholeKind kind)
{
    WholePuzzle p;
    switch (kind) {
    case WholeKind::CountAndCost: p = countAndCost(rng); break;
    case WholeKind::SumProduct: p = sumProduct(rng); break;
    case WholeKind::Ages: p = ages(rng); break;
    case WholeKind::ConsecutiveSum: p = consecutiveSum(rng); break;
    case WholeKind::RatioSplit: p = ratioSplit(rng); break;
    case WholeKind::TwoTermDiophantine: p = twoTerm(rng); break;
    case WholeKind::DigitRelation: p = digitRelation(rng); break;
    case WholeKind::DivisibilityDigit: p = divisibilityDigit(rng); break;
    case WholeKind::Remainders: p = remainders(rng); break;
    case WholeKind::DigitReverse: p = digitReverse(rng); break;
    case WholeKind::ThreeCoins: p = threeCoins(rng); break;
    case WholeKind::DifferenceOfSquares: p = differenceOfSquares(rng); break;
    case WholeKind::Cryptarithm: p = cryptarithm(rng); break;
    case WholeKind::CountSolutions: p = countSolutions(rng); break;
    case WholeKind::DivisibleCount: p = divisibleCount(rng); break;
    }
    p.kind = kind;
    p.tier = wholeKindTier(kind);
    return p;
}

std::vector<WholePuzzle> generateWholeNumbersPaper(Random& rng)
{
    std::vector<WholePuzzle> paper;
    for (int tier = 0; tier < 3; ++tier) {
        std::vector<int> kinds = {5 * tier, 5 * tier + 1, 5 * tier + 2, 5 * tier + 3, 5 * tier + 4};
        rng.shuffle(kinds.begin(), kinds.end());
        for (int k : kinds)
            paper.push_back(generateWholePuzzle(rng, static_cast<WholeKind>(k)));
    }
    return paper;
}

} // namespace qp
