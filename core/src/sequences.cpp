#include "quantcore/sequences.hpp"

#include <cstdlib>
#include <functional>
#include <set>

namespace qp {

namespace {

std::string signedText(long long v)
{
    return v < 0 ? "\xE2\x88\x92" + std::to_string(-v) : "+" + std::to_string(v);
}

// The same without the plus sign.
std::string plainText(long long v)
{
    return v < 0 ? signedText(v) : std::to_string(v);
}

// Builds a puzzle from a term function: shows terms 0..shown-1 and asks for term `shown`.
SequencePuzzle fromTerms(const std::function<long long(int)>& term, int shown, std::string rule, int difficulty)
{
    SequencePuzzle p;
    for (int i = 0; i < shown; ++i)
        p.shown.push_back(term(i));
    p.answer = term(shown);
    p.rule = std::move(rule);
    p.difficulty = difficulty;
    return p;
}

SequencePuzzle fromRecurrence(std::vector<long long> start, int shown,
                              const std::function<long long(const std::vector<long long>&)>& next,
                              std::string rule, int difficulty)
{
    std::vector<long long> terms = std::move(start);
    while (static_cast<int>(terms.size()) <= shown)
        terms.push_back(next(terms));
    SequencePuzzle p;
    p.shown.assign(terms.begin(), terms.begin() + shown);
    p.answer = terms[static_cast<std::size_t>(shown)];
    p.rule = std::move(rule);
    p.difficulty = difficulty;
    return p;
}

int nonZero(Random& rng, int lo, int hi)
{
    for (;;) {
        const int v = rng.uniformInt(lo, hi);
        if (v != 0)
            return v;
    }
}

long long digitSum(long long v)
{
    long long sum = 0;
    for (long long x = std::llabs(v); x > 0; x /= 10)
        sum += x % 10;
    return sum;
}

const std::vector<long long> kPrimes = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71};

SequencePuzzle make(Random& rng, int kind)
{
    switch (kind) {
    case 0: { // second differences constant
        const long long a = rng.uniformInt(-20, 40), d = nonZero(rng, -9, 15), s = nonZero(rng, -4, 6);
        return fromTerms([=](int n) { return a + d * n + s * n * (n - 1) / 2; }, 6,
                         "Differences grow by " + plainText(s) + " each step (start " + plainText(d) + ").", 1);
    }
    case 1: { // multiply then add
        const long long a = rng.uniformInt(1, 9), k = rng.uniformInt(2, 3), c = nonZero(rng, -5, 7);
        return fromRecurrence({a}, 6, [=](const auto& t) { return t.back() * k + c; },
                              "Each term is the previous " + std::string("\xC3\x97 ") + std::to_string(k) + " " + signedText(c) + ".", 1);
    }
    case 2: { // Fibonacci-like
        const long long a = rng.uniformInt(1, 12), b = rng.uniformInt(1, 15);
        return fromRecurrence({a, b}, 7, [](const auto& t) { return t[t.size() - 1] + t[t.size() - 2]; },
                              "Each term is the sum of the previous two.", 1);
    }
    case 3: { // two interleaved arithmetic sequences
        const long long a = rng.uniformInt(1, 50), da = nonZero(rng, -9, 12);
        const long long b = rng.uniformInt(1, 50), db = nonZero(rng, -9, 12);
        return fromTerms([=](int n) { return n % 2 == 0 ? a + da * (n / 2) : b + db * (n / 2); }, 8,
                         "Two sequences interleaved: odd places go " + signedText(da) + ", even places go " + signedText(db) + ".", 1);
    }
    case 4: { // alternating operations
        const long long a = rng.uniformInt(1, 12), add = nonZero(rng, -6, 9), mul = rng.uniformInt(2, 3);
        return fromRecurrence({a}, 7,
                              [=](const auto& t) { return t.size() % 2 == 1 ? t.back() + add : t.back() * mul; },
                              "Alternately " + signedText(add) + " and \xC3\x97 " + std::to_string(mul) + ".", 2);
    }
    case 5: { // squares or cubes, shifted
        const bool cubes = rng.chance(0.35);
        const long long start = rng.uniformInt(1, cubes ? 4 : 9), c = nonZero(rng, -7, 7);
        return fromTerms([=](int n) { const long long m = start + n; return (cubes ? m * m * m : m * m) + c; }, 6,
                         std::string(cubes ? "Cubes" : "Squares") + " of " + std::to_string(start) + ", " + std::to_string(start + 1)
                             + ", ... " + signedText(c) + ".", cubes ? 2 : 1);
    }
    case 6: { // differences are primes / differences double
        if (rng.chance(0.5)) {
            const long long a = rng.uniformInt(1, 30);
            const int offset = rng.uniformInt(0, 4);
            return fromTerms([=](int n) { long long v = a; for (int i = 0; i < n; ++i) v += kPrimes[static_cast<std::size_t>(offset + i)]; return v; },
                             6, "Differences are consecutive primes, starting at " + std::to_string(kPrimes[static_cast<std::size_t>(offset)]) + ".", 2);
        }
        const long long a = rng.uniformInt(1, 30), d = nonZero(rng, -3, 5), r = rng.uniformInt(2, 3);
        return fromTerms([=](int n) { long long v = a, step = d; for (int i = 0; i < n; ++i) { v += step; step *= r; } return v; },
                         6, "Differences multiply by " + std::to_string(r) + " (starting " + plainText(d) + ").", 2);
    }
    case 7: { // tribonacci-like
        const long long a = rng.uniformInt(0, 5), b = rng.uniformInt(1, 6), c = rng.uniformInt(1, 8);
        return fromRecurrence({a, b, c}, 7, [](const auto& t) { const auto n = t.size(); return t[n - 1] + t[n - 2] + t[n - 3]; },
                              "Each term is the sum of the previous three.", 2);
    }
    case 8: { // n-th term times n: a*n + b with multipliers 1,2,3...
        const long long a = rng.uniformInt(1, 6);
        return fromRecurrence({a}, 6, [](const auto& t) { return t.back() * static_cast<long long>(t.size()) + 1; },
                              "Multiply by 1, 2, 3, ... then add 1.", 2);
    }
    case 9: { // differences alternate sign / interleaved geometric and arithmetic
        const long long a = rng.uniformInt(1, 6), r = rng.uniformInt(2, 3), b = rng.uniformInt(10, 60), d = nonZero(rng, -8, 8);
        return fromTerms([=](int n) {
            if (n % 2 == 0) { long long v = a; for (int i = 0; i < n / 2; ++i) v *= r; return v; }
            return b + d * (n / 2);
        }, 8, "Interleaved: odd places \xC3\x97 " + std::to_string(r) + ", even places " + signedText(d) + ".", 2);
    }
    case 10: { // product of neighbours minus constant / n(n+1) style
        const long long k = rng.uniformInt(1, 5), c = rng.uniformInt(-5, 5);
        return fromTerms([=](int n) { const long long m = n + k; return m * (m + 1) + c; }, 6,
                         "n(n + 1) " + signedText(c) + " for n = " + std::to_string(k) + ", " + std::to_string(k + 1) + ", ...", 2);
    }
    case 11: { // a(n) = a(n-1) + a(n-2) - k
        const long long a = rng.uniformInt(5, 20), b = rng.uniformInt(5, 25), k = rng.uniformInt(1, 6);
        return fromRecurrence({a, b}, 7, [=](const auto& t) { return t[t.size() - 1] + t[t.size() - 2] - k; },
                              "Sum of the previous two, minus " + std::to_string(k) + ".", 2);
    }
    case 12: { // geometric
        static const std::vector<int> ratios = {2, 3, 4, 5, -2, -3};
        const long long a = rng.uniformInt(1, 9);
        const long long r = rng.pick(ratios);
        return fromRecurrence({a}, 6, [=](const auto& t) { return t.back() * r; },
                              "Each term is the previous \xC3\x97 " + (r < 0 ? "(" + signedText(r) + ")" : std::to_string(r)) + ".", 1);
    }
    case 13: { // halving or thirding down to a small number
        const long long a = rng.uniformInt(1, 9);
        const long long r = rng.uniformInt(2, 3);
        long long start = a;
        for (int i = 0; i < 6; ++i)
            start *= r;
        return fromRecurrence({start}, 6, [=](const auto& t) { return t.back() / r; },
                              "Each term is the previous \xC3\xB7 " + std::to_string(r) + ".", 1);
    }
    case 14: { // add, then multiply
        const long long a = rng.uniformInt(1, 9);
        const long long c = nonZero(rng, -4, 5);
        const long long k = rng.uniformInt(2, 3);
        return fromRecurrence({a}, 6, [=](const auto& t) { return (t.back() + c) * k; },
                              "Each term is (the previous " + signedText(c) + ") \xC3\x97 " + std::to_string(k) + ".", 2);
    }
    case 15: { // primes, doubled and shifted
        const int offset = rng.uniformInt(0, 8);
        const long long m = rng.uniformInt(1, 2);
        const long long c = rng.uniformInt(-3, 3);
        return fromTerms([=](int n) { return m * kPrimes[static_cast<std::size_t>(offset + n)] + c; }, 6,
                         std::string(m == 2 ? "Twice the primes" : "The primes") + " from "
                             + std::to_string(kPrimes[static_cast<std::size_t>(offset)])
                             + (c != 0 ? ", " + signedText(c) : std::string()) + ".", 2);
    }
    case 16: { // × 2, × 3, × 4, ...
        const long long a = rng.uniformInt(1, 3);
        return fromRecurrence({a}, 6, [](const auto& t) { return t.back() * static_cast<long long>(t.size() + 1); },
                              "Multiply by 2, 3, 4, ... in turn.", 2);
    }
    case 17: { // differences are consecutive squares
        const long long a = rng.uniformInt(1, 30);
        const long long s = rng.uniformInt(1, 4);
        return fromTerms([=](int n) { long long v = a; for (int i = 0; i < n; ++i) v += (s + i) * (s + i); return v; }, 6,
                         "Differences are the squares " + std::to_string(s * s) + ", " + std::to_string((s + 1) * (s + 1))
                             + ", " + std::to_string((s + 2) * (s + 2)) + ", ...", 2);
    }
    case 18: { // add the sum of the digits
        const long long a = rng.uniformInt(10, 60);
        return fromRecurrence({a}, 6, [](const auto& t) { return t.back() + digitSum(t.back()); },
                              "Each term is the previous plus the sum of its digits.", 2);
    }
    case 19: { // powers of two, shifted
        const int s = rng.uniformInt(1, 4);
        const long long c = nonZero(rng, -5, 5);
        return fromTerms([=](int n) { long long v = 1; for (int i = 0; i < n + s; ++i) v *= 2; return v + c; }, 6,
                         "Powers of 2 from " + std::to_string(1LL << s) + ", " + signedText(c) + ".", 2);
    }
    case 20: { // alternately × p and × q
        const long long a = rng.uniformInt(1, 5);
        const long long p = rng.uniformInt(2, 3);
        const long long q = 5 - p;
        return fromRecurrence({a}, 7, [=](const auto& t) { return t.back() * (t.size() % 2 == 1 ? p : q); },
                              "Alternately \xC3\x97 " + std::to_string(p) + " and \xC3\x97 " + std::to_string(q) + ".", 2);
    }
    case 21: { // Pell-like
        const long long a = rng.uniformInt(1, 4);
        long long b = rng.uniformInt(2, 6);
        while (b <= a)
            b = rng.uniformInt(2, 6);
        return fromRecurrence({a, b}, 7, [](const auto& t) { return 2 * t[t.size() - 1] + t[t.size() - 2]; },
                              "Each term is twice the previous plus the one before.", 2);
    }
    case 22: { // products of three consecutive numbers
        const long long start = rng.uniformInt(1, 5);
        return fromTerms([=](int n) { const long long m = start + n; return m * (m + 1) * (m + 2); }, 6,
                         "m \xC3\x97 (m + 1) \xC3\x97 (m + 2) for m = " + std::to_string(start) + ", " + std::to_string(start + 1) + ", ...", 2);
    }
    case 23: { // third differences constant
        const long long a = rng.uniformInt(-10, 30);
        const long long d = nonZero(rng, -5, 8);
        const long long s = rng.uniformInt(-3, 4);
        const long long u = nonZero(rng, 1, 3);
        return fromTerms([=](int n) {
            const long long c2 = static_cast<long long>(n) * (n - 1) / 2;
            const long long c3 = static_cast<long long>(n) * (n - 1) * (n - 2) / 6;
            return a + d * n + s * c2 + u * c3;
        }, 7, "The third differences are all " + std::to_string(u) + ".", 2);
    }
    case 25: { // triangular numbers, shifted
        const long long start = rng.uniformInt(1, 6), c = rng.uniformInt(-6, 6);
        return fromTerms([=](int n) { const long long m = start + n; return m * (m + 1) / 2 + c; }, 6,
                         "Triangular numbers m(m + 1) / 2 for m = " + std::to_string(start) + ", " + std::to_string(start + 1)
                             + ", ..." + (c != 0 ? " " + signedText(c) : std::string()) + ".", 1);
    }
    case 26: { // differences alternate between two steps
        const long long a = rng.uniformInt(1, 40), up = rng.uniformInt(3, 12);
        long long down = rng.uniformInt(1, 9);
        while (down == up)
            down = rng.uniformInt(1, 9);
        return fromRecurrence({a}, 7, [=](const auto& t) { return t.size() % 2 == 1 ? t.back() + up : t.back() - down; },
                              "Alternately +" + std::to_string(up) + " and \xE2\x88\x92" + std::to_string(down) + ".", 1);
    }
    case 27: { // each term is the sum of all the terms before it
        const long long a = rng.uniformInt(1, 6), b = rng.uniformInt(1, 9);
        return fromRecurrence({a, b}, 6, [](const auto& t) { long long sum = 0; for (long long v : t) sum += v; return sum; },
                              "From the third term on, add all earlier terms. From the fourth term on, this doubles the previous term.", 2);
    }
    case 28: { // n × 2ⁿ, or n × 3ⁿ
        const long long base = rng.uniformInt(2, 3), start = rng.uniformInt(1, 2);
        return fromTerms([=](int n) { const long long m = start + n; long long v = m; for (long long i = 0; i < m; ++i) v *= base; return v; }, 6,
                         "n \xC3\x97 " + std::to_string(base) + "\xE2\x81\xBF for n = " + std::to_string(start) + ", "
                             + std::to_string(start + 1) + ", ...", 2);
    }
    case 29: { // each term is the previous plus twice the one before
        const long long a = rng.uniformInt(1, 5), b = rng.uniformInt(1, 7);
        return fromRecurrence({a, b}, 7, [](const auto& t) { return t[t.size() - 1] + 2 * t[t.size() - 2]; },
                              "Each term is the previous plus twice the one before it.", 2);
    }
    default: { // Collatz
        for (;;) {
            const long long start = rng.uniformInt(7, 40);
            SequencePuzzle p = fromRecurrence({start}, 7, [](const auto& t) { return t.back() % 2 == 0 ? t.back() / 2 : 3 * t.back() + 1; },
                                              "Halve when even; otherwise \xC3\x97 3 + 1.", 2);
            bool hasOne = p.answer == 1;
            for (long long v : p.shown)
                hasOne = hasOne || v == 1;
            if (!hasOne)
                return p;
        }
    }
    }
}


// ---- Harder Sequences: rules that take two or three looks to see ----

long long nonZeroDigitProduct(long long v)
{
    long long product = 1;
    for (long long x = std::llabs(v); x > 0; x /= 10)
        if (x % 10 != 0)
            product *= x % 10;
    return product;
}

constexpr int kHardKinds = 18;

SequencePuzzle makeHard(Random& rng, int kind)
{
    const std::string times = "\xC3\x97 ";
    switch (kind) {
    case 0: { // differences are Fibonacci numbers
        const long long a = rng.uniformInt(1, 30);
        const int skip = rng.uniformInt(0, 3);
        return fromTerms([=](int n) {
            long long v = a, f0 = 1, f1 = 1;
            for (int i = 0; i < skip; ++i) { const long long f2 = f0 + f1; f0 = f1; f1 = f2; }
            for (int i = 0; i < n; ++i) { v += f0; const long long f2 = f0 + f1; f0 = f1; f1 = f2; }
            return v;
        }, 7, "The differences are Fibonacci numbers: each difference is the sum of the previous two.", 3);
    }
    case 1: { // three interleaved arithmetic sequences
        const long long a = rng.uniformInt(1, 30), b = rng.uniformInt(1, 30), c = rng.uniformInt(1, 30);
        const long long da = nonZero(rng, -6, 9), db = nonZero(rng, -6, 9), dc = nonZero(rng, -6, 9);
        return fromTerms([=](int n) {
            const long long k = n / 3;
            return n % 3 == 0 ? a + da * k : n % 3 == 1 ? b + db * k : c + dc * k;
        }, 9, "Three sequences take turns: every third term goes " + signedText(da) + ", " + signedText(db) + " and "
                  + signedText(dc) + ".", 3);
    }
    case 2: { // a cycle of three operations
        const long long a = rng.uniformInt(2, 9), add = rng.uniformInt(1, 6), mul = rng.uniformInt(2, 3),
                        sub = rng.uniformInt(1, 7);
        return fromRecurrence({a}, 8, [=](const auto& t) {
            switch ((t.size() - 1) % 3) {
            case 0: return t.back() + add;
            case 1: return t.back() * mul;
            default: return t.back() - sub;
            }
        }, "A cycle of three steps: +" + std::to_string(add) + ", " + times + std::to_string(mul) + ", \xE2\x88\x92"
               + std::to_string(sub) + ".", 3);
    }
    case 3: { // three times the previous minus the one before
        const long long a = rng.uniformInt(1, 4);
        const long long b = a + rng.uniformInt(1, 5);
        return fromRecurrence({a, b}, 7, [](const auto& t) { return 3 * t[t.size() - 1] - t[t.size() - 2]; },
                              "Each term is three times the previous minus the one before it.", 3);
    }
    case 4: { // running totals of the primes
        const int offset = rng.uniformInt(0, 4);
        return fromTerms([=](int n) {
            long long sum = 0;
            for (int i = 0; i <= n; ++i)
                sum += kPrimes[static_cast<std::size_t>(offset + i)];
            return sum;
        }, 7, "Running totals of the primes from " + std::to_string(kPrimes[static_cast<std::size_t>(offset)]) + ".", 3);
    }
    case 5: { // sums of squares
        const long long c = rng.uniformInt(-5, 5);
        return fromTerms([=](int n) {
            long long sum = 0;
            for (long long m = 1; m <= n + 1; ++m)
                sum += m * m;
            return sum + c;
        }, 6, "Running totals of the squares 1, 4, 9, 16, ..." + (c != 0 ? " " + signedText(c) : std::string()) + ".", 3);
    }
    case 6: { // factorials, shifted
        const long long c = nonZero(rng, -6, 6);
        return fromTerms([=](int n) { long long f = 1; for (long long m = 2; m <= n + 1; ++m) f *= m; return f + c; }, 6,
                         "Factorials 1!, 2!, 3!, ... " + signedText(c) + ".", 3);
    }
    case 7: { // squares of the primes, shifted
        const int offset = rng.uniformInt(0, 3);
        const long long c = rng.uniformInt(-4, 4);
        return fromTerms([=](int n) { const long long p = kPrimes[static_cast<std::size_t>(offset + n)]; return p * p + c; }, 6,
                         "Squares of the primes from " + std::to_string(kPrimes[static_cast<std::size_t>(offset)])
                             + (c != 0 ? ", " + signedText(c) : std::string()) + ".", 3);
    }
    case 8: { // differences are cubes
        const long long a = rng.uniformInt(1, 20), s = rng.uniformInt(1, 3);
        return fromTerms([=](int n) { long long v = a; for (long long i = 0; i < n; ++i) v += (s + i) * (s + i) * (s + i); return v; }, 6,
                         "The differences are the cubes " + std::to_string(s * s * s) + ", "
                             + std::to_string((s + 1) * (s + 1) * (s + 1)) + ", ...", 3);
    }
    case 9: { // Fibonacci-like interleaved with doubling
        const long long a = rng.uniformInt(1, 5), b = rng.uniformInt(1, 6), g = rng.uniformInt(1, 5);
        return fromTerms([=](int n) {
            if (n % 2 == 1) { long long v = g; for (int i = 0; i < n / 2; ++i) v *= 2; return v; }
            long long x = a, y = b;
            for (int i = 0; i < n / 2; ++i) { const long long z = x + y; x = y; y = z; }
            return x;
        }, 9, "Interleaved: odd places add the two before them (Fibonacci-style), even places double.", 3);
    }
    case 10: { // double and add the position
        const long long a = rng.uniformInt(1, 6);
        const bool add = rng.chance(0.6);
        return fromRecurrence({a}, 6, [=](const auto& t) {
            const long long n = static_cast<long long>(t.size()) + 1;
            return add ? 2 * t.back() + n : 2 * t.back() - n;
        }, std::string("Term n is twice the previous ") + (add ? "plus n" : "minus n") + " (n = 2, 3, 4, ...).", 3);
    }
    case 11: { // squares plus primes
        const long long s = rng.uniformInt(1, 4);
        return fromTerms([=](int n) { const long long m = s + n; return m * m + kPrimes[static_cast<std::size_t>(n)]; }, 6,
                         "A square plus a prime: " + std::to_string(s) + "\xC2\xB2 + 2, " + std::to_string(s + 1)
                             + "\xC2\xB2 + 3, " + std::to_string(s + 2) + "\xC2\xB2 + 5, ...", 3);
    }
    case 12: { // differences multiply by −2
        const long long a = rng.uniformInt(-10, 30), d = nonZero(rng, -3, 3);
        return fromTerms([=](int n) { long long v = a, step = d; for (int i = 0; i < n; ++i) { v += step; step *= -2; } return v; }, 7,
                         "The differences multiply by \xE2\x88\x92" "2 each time (starting " + signedText(d) + ").", 3);
    }
    case 13: { // products of neighbouring primes
        const int offset = rng.uniformInt(0, 4);
        return fromTerms([=](int n) {
            return kPrimes[static_cast<std::size_t>(offset + n)] * kPrimes[static_cast<std::size_t>(offset + n + 1)];
        }, 6, "Products of neighbouring primes: " + std::to_string(kPrimes[static_cast<std::size_t>(offset)]) + " "
                  + times + std::to_string(kPrimes[static_cast<std::size_t>(offset + 1)]) + ", "
                  + std::to_string(kPrimes[static_cast<std::size_t>(offset + 1)]) + " " + times
                  + std::to_string(kPrimes[static_cast<std::size_t>(offset + 2)]) + ", ...", 3);
    }
    case 14: { // squares and cubes interleaved
        const long long s = rng.uniformInt(1, 3);
        return fromTerms([=](int n) { const long long m = s + n / 2; return n % 2 == 0 ? m * m : m * m * m; }, 8,
                         "Each number squared, then cubed: " + std::to_string(s) + "\xC2\xB2, " + std::to_string(s)
                             + "\xC2\xB3, " + std::to_string(s + 1) + "\xC2\xB2, " + std::to_string(s + 1) + "\xC2\xB3, ...", 3);
    }
    case 15: { // second differences double
        const long long a = rng.uniformInt(1, 20), d = rng.uniformInt(1, 6), s = rng.uniformInt(1, 3);
        return fromTerms([=](int n) {
            long long v = a, step = d, inc = s;
            for (int i = 0; i < n; ++i) { v += step; step += inc; inc *= 2; }
            return v;
        }, 7, "The differences grow by " + std::to_string(s) + ", " + std::to_string(2 * s) + ", " + std::to_string(4 * s)
                  + ", ...: the second differences double.", 3);
    }
    case 16: { // n² minus the previous term
        const long long a = rng.uniformInt(1, 9), s = rng.uniformInt(2, 4);
        return fromRecurrence({a}, 7, [=](const auto& t) {
            const long long m = s + static_cast<long long>(t.size()) - 1;
            return m * m - t.back();
        }, "Each term is the next square minus the previous term: " + std::to_string(s) + "\xC2\xB2 \xE2\x88\x92 "
               + std::to_string(a) + ", then " + std::to_string(s + 1) + "\xC2\xB2 \xE2\x88\x92 that, ...", 3);
    }
    default: { // add the product of the digits
        const long long a = rng.uniformInt(11, 49);
        return fromRecurrence({a}, 6, [](const auto& t) { return t.back() + nonZeroDigitProduct(t.back()); },
                              "Each term is the previous plus the product of its digits (ignoring zeros).", 3);
    }
    }
}

constexpr int kKinds = 30;

// Rejects puzzles with huge numbers or a flat start (such as 3, 3, 3, ...), which give the rule away
// or have more than one sensible answer.
bool usable(const SequencePuzzle& p)
{
    if (std::llabs(p.answer) >= 100000)
        return false;
    for (long long v : p.shown)
        if (std::llabs(v) >= 100000)
            return false;
    for (std::size_t i = 1; i < p.shown.size(); ++i)
        if (p.shown[i] == p.shown[i - 1])
            return false;
    return true;
}

} // namespace

int sequenceKindCount()
{
    return kKinds;
}

SequencePuzzle generateSequence(Random& rng)
{
    const int kind = rng.uniformInt(0, kKinds - 1);
    return generateSequence(rng, kind);
}

SequencePuzzle generateSequence(Random& rng, int kind)
{
    for (;;) {
        SequencePuzzle p = make(rng, kind);
        if (usable(p)) {
            p.kind = kind;
            return p;
        }
    }
}

std::vector<SequencePuzzle> generateSequenceSet(Random& rng, int count)
{
    // Cycle through the rule kinds in a shuffled order so a set has variety.
    // Whole shuffled rounds of every kind, cut to `count`, so each kind comes up at most once while
    // count <= kKinds and every kind can come up.
    std::vector<int> kinds;
    while (static_cast<int>(kinds.size()) < count) {
        std::vector<int> round;
        for (int k = 0; k < kKinds; ++k)
            round.push_back(k);
        rng.shuffle(round.begin(), round.end());
        for (int k : round)
            if (static_cast<int>(kinds.size()) < count)
                kinds.push_back(k);
    }
    std::vector<SequencePuzzle> set;
    std::set<std::vector<long long>> seen;
    for (int kind : kinds) {
        for (int attempt = 0; attempt < 50; ++attempt) {
            SequencePuzzle p = make(rng, kind);
            p.kind = kind;
            if (usable(p) && seen.insert(p.shown).second) {
                set.push_back(p);
                break;
            }
        }
    }
    while (static_cast<int>(set.size()) < count)
        set.push_back(generateSequence(rng));
    return set;
}

int hardSequenceKindCount()
{
    return kHardKinds;
}

SequencePuzzle generateHardSequence(Random& rng, int kind)
{
    for (;;) {
        SequencePuzzle p = makeHard(rng, kind);
        if (usable(p)) {
            p.kind = kHardKindBase + kind;
            return p;
        }
    }
}

std::vector<SequencePuzzle> generateHardSequenceSet(Random& rng, int count)
{
    std::vector<int> kinds;
    while (static_cast<int>(kinds.size()) < count) {
        std::vector<int> round;
        for (int k = 0; k < kHardKinds; ++k)
            round.push_back(k);
        rng.shuffle(round.begin(), round.end());
        for (int k : round)
            if (static_cast<int>(kinds.size()) < count)
                kinds.push_back(k);
    }
    std::vector<SequencePuzzle> set;
    std::set<std::vector<long long>> seen;
    for (int kind : kinds) {
        for (int attempt = 0;; ++attempt) {
            SequencePuzzle p = generateHardSequence(rng, kind);
            if (seen.insert(p.shown).second || attempt >= 50) {
                set.push_back(p);
                break;
            }
        }
    }
    return set;
}

} // namespace qp
