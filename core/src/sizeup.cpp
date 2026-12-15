#include "quantcore/sizeup.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <set>
#include <stdexcept>
#include <utility>

namespace qp {

namespace {

const std::string kTimes = "\xC3\x97";       // ×
const std::string kDivide = "\xC3\xB7";      // ÷
const std::string kRoot = "\xE2\x88\x9A";    // √
const std::string kCubeRoot = "\xE2\x88\x9B"; // ∛
const std::string kApprox = "\xE2\x89\x88";  // ≈

std::string sup(long long n)
{
    static const char* const digits[10] = {"\xE2\x81\xB0", "\xC2\xB9", "\xC2\xB2", "\xC2\xB3", "\xE2\x81\xB4",
                                           "\xE2\x81\xB5", "\xE2\x81\xB6", "\xE2\x81\xB7", "\xE2\x81\xB8",
                                           "\xE2\x81\xB9"};
    std::string out;
    for (char c : std::to_string(n))
        out += digits[c - '0'];
    return out;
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

std::string str(long long v)
{
    return std::to_string(v);
}

// scaled ÷ 10^places as a decimal, without trailing zeros: (74, 2) -> "0.74", (20, 1) -> "2".
std::string decimalText(long long scaled, long long places)
{
    while (places > 0 && scaled % 10 == 0) {
        scaled /= 10;
        --places;
    }
    std::string digits = str(scaled);
    if (places == 0)
        return digits;
    while (static_cast<long long>(digits.size()) <= places)
        digits.insert(digits.begin(), '0');
    return digits.substr(0, digits.size() - static_cast<std::size_t>(places)) + "."
           + digits.substr(digits.size() - static_cast<std::size_t>(places));
}

// Natural log of an expression's value.
long double logValue(SizeForm form, const std::vector<long long>& a)
{
    auto ln = [](long long v) { return std::log(static_cast<long double>(v)); };
    switch (form) {
    case SizeForm::Product:
        return ln(a[0]) + ln(a[1]);
    case SizeForm::TripleProduct:
        return ln(a[0]) + ln(a[1]) + ln(a[2]);
    case SizeForm::Fraction:
        return ln(a[0]) - ln(a[1]);
    case SizeForm::FractionOf:
        return ln(a[0]) - ln(a[1]) + ln(a[2]);
    case SizeForm::Decimal:
        return ln(a[0]) - static_cast<long double>(a[1]) * std::log(10.0L);
    case SizeForm::PercentOf:
        return ln(a[0]) + ln(a[1]) - std::log(1000.0L);
    case SizeForm::Quotient:
        return ln(a[0]) - ln(a[1]);
    case SizeForm::Power:
        return static_cast<long double>(a[1]) * ln(a[0]);
    case SizeForm::SquareRoot:
        return ln(a[0]) / 2;
    case SizeForm::CubeRoot:
        return ln(a[0]) / 3;
    case SizeForm::Factorial: {
        long double s = 0;
        for (long long k = 2; k <= a[0]; ++k)
            s += ln(k);
        return s;
    }
    case SizeForm::Growth:
        return static_cast<long double>(a[1]) * (ln(a[0]) - std::log(100.0L));
    }
    return 0;
}

std::string withCommas(long long v)
{
    std::string digits = str(v < 0 ? -v : v);
    for (int i = static_cast<int>(digits.size()) - 3; i > 0; i -= 3)
        digits.insert(static_cast<std::size_t>(i), ",");
    return (v < 0 ? "-" : "") + digits;
}

// A value for the working: whole numbers in full below ten million, big numbers as a × 10ⁿ, the rest to four
// significant figures.
std::string valueText(double v, bool* exact)
{
    *exact = false;
    if (v >= 1e7) {
        int e = static_cast<int>(std::floor(std::log10(v)));
        double m = v / std::pow(10.0, e);
        if (m >= 9.9995) { // would print as 10.000
            m /= 10;
            ++e;
        }
        char buf[32];
        std::snprintf(buf, sizeof buf, "%.3f", m);
        return std::string(buf) + " " + kTimes + " 10" + sup(e);
    }
    if (std::floor(v) == v) {
        *exact = true;
        return withCommas(static_cast<long long>(v));
    }
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.4g", v);
    *exact = std::strtod(buf, nullptr) == v;
    return buf;
}

std::string describe(const SizeExpr& e)
{
    if (e.form == SizeForm::Decimal)
        return e.text;
    bool exact = false;
    const std::string v = valueText(e.value, &exact);
    if (v == e.text)
        return e.text;
    return e.text + (exact ? " = " : " " + kApprox + " ") + v;
}

double maxRatio(int tier)
{
    return tier == 1 ? 1.6 : tier == 2 ? 1.3 : 1.2;
}

using Maker = std::function<std::pair<SizeExpr, SizeExpr>(Random&)>;

long long pickCoprimeNumerator(Random& rng, long long q)
{
    for (;;) {
        const long long p = rng.uniformLong(1, q - 1);
        if (gcdOf(p, q) == 1)
            return p;
    }
}

bool isPerfectPower(long long x, int k)
{
    const long long r = std::llround(std::pow(static_cast<double>(x), 1.0 / k));
    for (long long c = std::max(1LL, r - 1); c <= r + 1; ++c) {
        long long p = 1;
        for (int i = 0; i < k; ++i)
            p *= c;
        if (p == x)
            return true;
    }
    return false;
}

// A one-decimal number near target × r or target ÷ r with r in [lo, hi].
SizeExpr nearDecimal(Random& rng, double target, double lo, double hi)
{
    const double r = rng.uniformReal(lo, hi);
    const double v = rng.chance(0.5) ? target * r : target / r;
    return makeSizeExpr(SizeForm::Decimal, {std::max(1LL, std::llround(v * 10)), 1});
}

std::vector<Maker> familiesFor(int tier)
{
    std::vector<Maker> f;
    if (tier == 1) {
        f.push_back([](Random& rng) { // two-digit products
            return std::make_pair(makeSizeExpr(SizeForm::Product, {rng.uniformLong(11, 49), rng.uniformLong(11, 49)}),
                                  makeSizeExpr(SizeForm::Product, {rng.uniformLong(11, 49), rng.uniformLong(11, 49)}));
        });
        f.push_back([](Random& rng) { // a fraction against a decimal
            const long long q = rng.uniformLong(3, 12);
            return std::make_pair(makeSizeExpr(SizeForm::Fraction, {pickCoprimeNumerator(rng, q), q}),
                                  makeSizeExpr(SizeForm::Decimal, {rng.uniformLong(5, 95), 2}));
        });
        f.push_back([](Random& rng) { // percentages of numbers
            return std::make_pair(
                makeSizeExpr(SizeForm::PercentOf, {50 * rng.uniformLong(1, 19), 10 * rng.uniformLong(2, 20)}),
                makeSizeExpr(SizeForm::PercentOf, {50 * rng.uniformLong(1, 19), 10 * rng.uniformLong(2, 20)}));
        });
        f.push_back([](Random& rng) { // simple quotients
            return std::make_pair(makeSizeExpr(SizeForm::Quotient, {rng.uniformLong(30, 300), rng.uniformLong(3, 12)}),
                                  makeSizeExpr(SizeForm::Quotient, {rng.uniformLong(30, 300), rng.uniformLong(3, 12)}));
        });
    } else if (tier == 2) {
        f.push_back([](Random& rng) { // small powers with different bases
            auto power = [&rng](long long avoidBase) {
                for (;;) {
                    const long long b = rng.uniformLong(2, 9), e = rng.uniformLong(2, 12);
                    const double v = std::pow(static_cast<double>(b), static_cast<double>(e));
                    if (b != avoidBase && v >= 50 && v <= 2e6)
                        return makeSizeExpr(SizeForm::Power, {b, e});
                }
            };
            const SizeExpr x = power(0);
            return std::make_pair(x, power(x.args[0]));
        });
        f.push_back([](Random& rng) { // a square root against a decimal
            long long x = 0;
            do
                x = rng.uniformLong(11, 199);
            while (isPerfectPower(x, 2));
            return std::make_pair(makeSizeExpr(SizeForm::SquareRoot, {x}),
                                  nearDecimal(rng, std::sqrt(static_cast<double>(x)), 1.03, 1.12));
        });
        f.push_back([](Random& rng) { // a cube root against a decimal
            long long x = 0;
            do
                x = rng.uniformLong(10, 400);
            while (isPerfectPower(x, 3));
            return std::make_pair(makeSizeExpr(SizeForm::CubeRoot, {x}),
                                  nearDecimal(rng, std::cbrt(static_cast<double>(x)), 1.03, 1.12));
        });
        f.push_back([](Random& rng) { // a percentage against a fraction of a number
            const long long q = rng.uniformLong(3, 12);
            const long long p = pickCoprimeNumerator(rng, q);
            const long long n = q * rng.uniformLong(std::max(2LL, 80 / q), 960 / q);
            return std::make_pair(
                makeSizeExpr(SizeForm::PercentOf, {25 * rng.uniformLong(2, 36), 40 * rng.uniformLong(2, 24)}),
                makeSizeExpr(SizeForm::FractionOf, {p, q, n}));
        });
        f.push_back([](Random& rng) { // a near-square product against a square
            const long long m = rng.uniformLong(15, 95), d = rng.uniformLong(1, 9);
            const long long k = m + rng.uniformLong(-3, 3);
            return std::make_pair(makeSizeExpr(SizeForm::Product, {m - d, m + d}), makeSizeExpr(SizeForm::Power, {k, 2}));
        });
    } else {
        f.push_back([](Random& rng) { // a factorial against a power
            const long long n = rng.uniformLong(6, 14);
            static const long long bases[] = {2, 3, 5, 6, 7, 10};
            const long long b = bases[rng.uniformInt(0, 5)];
            const SizeExpr x = makeSizeExpr(SizeForm::Factorial, {n});
            const long long e = std::max(2LL, std::llround(std::log(x.value) / std::log(static_cast<double>(b)))
                                                  + rng.uniformLong(-1, 1));
            return std::make_pair(x, makeSizeExpr(SizeForm::Power, {b, e}));
        });
        f.push_back([](Random& rng) { // big powers
            static const long long bases[] = {2, 3, 5, 6, 7, 10, 11, 12};
            long long b1 = 0, e1 = 0;
            do {
                b1 = bases[rng.uniformInt(0, 7)];
                e1 = rng.uniformLong(9, 80);
            } while (e1 * std::log10(static_cast<double>(b1)) < 9 || e1 * std::log10(static_cast<double>(b1)) > 24);
            long long b2 = b1;
            while (b2 == b1)
                b2 = bases[rng.uniformInt(0, 7)];
            const double l1 = e1 * std::log(static_cast<double>(b1));
            const long long e2 = std::max(2LL, std::llround(l1 / std::log(static_cast<double>(b2))) + rng.uniformLong(-1, 1));
            return std::make_pair(makeSizeExpr(SizeForm::Power, {b1, e1}), makeSizeExpr(SizeForm::Power, {b2, e2}));
        });
        f.push_back([](Random& rng) { // a fraction against a decimal very close to it
            const long long q = rng.uniformLong(7, 29);
            const long long p = pickCoprimeNumerator(rng, q);
            const long long d = std::llround(100.0 * static_cast<double>(p) / static_cast<double>(q)) + rng.uniformLong(-2, 2);
            return std::make_pair(makeSizeExpr(SizeForm::Fraction, {p, q}),
                                  makeSizeExpr(SizeForm::Decimal, {std::max(1LL, std::min(99LL, d)), 2}));
        });
        f.push_back([](Random& rng) { // compound growth against a round number
            static const long long rates[] = {103, 104, 105, 106, 107, 108, 110, 112, 115, 120, 125, 150};
            const long long h = rates[rng.uniformInt(0, 11)];
            const long long n = rng.uniformLong(3, 20);
            const SizeExpr x = makeSizeExpr(SizeForm::Growth, {h, n});
            const long long halves = std::max(2LL, std::llround(x.value * 2) + rng.uniformLong(-1, 1));
            return std::make_pair(x, makeSizeExpr(SizeForm::Decimal, {halves * 5, 1}));
        });
        f.push_back([](Random& rng) { // products of three numbers
            const SizeExpr x = makeSizeExpr(SizeForm::TripleProduct,
                                            {rng.uniformLong(4, 29), rng.uniformLong(4, 29), rng.uniformLong(4, 29)});
            const long long d = rng.uniformLong(4, 29), e = rng.uniformLong(4, 29);
            const long long f3 = std::llround(x.value / static_cast<double>(d * e)) + rng.uniformLong(-1, 1);
            return std::make_pair(x, makeSizeExpr(SizeForm::TripleProduct, {d, e, std::max(2LL, f3)}));
        });
    }
    return f;
}

} // namespace

SizeExpr makeSizeExpr(SizeForm form, std::vector<long long> args)
{
    SizeExpr e;
    e.form = form;
    e.args = std::move(args);
    const auto& a = e.args;
    const std::string t = " " + kTimes + " ";
    switch (form) {
    case SizeForm::Product:
        e.text = str(a[0]) + t + str(a[1]);
        break;
    case SizeForm::TripleProduct:
        e.text = str(a[0]) + t + str(a[1]) + t + str(a[2]);
        break;
    case SizeForm::Fraction:
        e.text = str(a[0]) + "/" + str(a[1]);
        break;
    case SizeForm::FractionOf:
        e.text = str(a[0]) + "/" + str(a[1]) + " of " + str(a[2]);
        break;
    case SizeForm::Decimal:
        e.text = decimalText(a[0], a[1]);
        break;
    case SizeForm::PercentOf:
        e.text = decimalText(a[0], 1) + "% of " + str(a[1]);
        break;
    case SizeForm::Quotient:
        e.text = str(a[0]) + " " + kDivide + " " + str(a[1]);
        break;
    case SizeForm::Power:
        e.text = str(a[0]) + sup(a[1]);
        break;
    case SizeForm::SquareRoot:
        e.text = kRoot + str(a[0]);
        break;
    case SizeForm::CubeRoot:
        e.text = kCubeRoot + str(a[0]);
        break;
    case SizeForm::Factorial:
        e.text = str(a[0]) + "!";
        break;
    case SizeForm::Growth:
        e.text = decimalText(a[0], 2) + sup(a[1]);
        break;
    }
    e.value = static_cast<double>(std::exp(logValue(form, e.args)));
    // Whole numbers come out of exp() a hair off; snap them back so the working shows them exactly.
    if (std::fabs(e.value - std::round(e.value)) < 1e-9 * std::max(1.0, e.value) && e.value < 1e15)
        e.value = std::round(e.value);
    return e;
}

double sizeUpMinRatio(int tier)
{
    return tier == 1 ? 1.10 : tier == 2 ? 1.03 : 1.005;
}

std::vector<SizePair> generateSizeUpPairs(Random& rng, int count)
{
    std::vector<SizePair> pairs;
    if (count <= 0)
        return pairs;
    const int n1 = static_cast<int>(std::lround(count * 0.35));
    const int n2 = std::min(count - n1, n1);
    const int sizes[3] = {n1, n2, count - n1 - n2};

    int leftCount = 0, rightCount = 0, run = 0;
    bool lastLeft = false;
    std::set<std::string> used; // no pair twice in a game, either way round
    for (int tier = 1; tier <= 3; ++tier) {
        const std::vector<Maker> families = familiesFor(tier);
        std::vector<int> order(families.size());
        for (std::size_t i = 0; i < order.size(); ++i)
            order[i] = static_cast<int>(i);
        rng.shuffle(order.begin(), order.end());
        std::vector<int> plan;
        for (int i = 0; i < sizes[tier - 1]; ++i)
            plan.push_back(order[static_cast<std::size_t>(i) % order.size()]);
        rng.shuffle(plan.begin(), plan.end());

        const long double minLog = std::log(static_cast<long double>(sizeUpMinRatio(tier))) + 1e-9L;
        const long double maxLog = std::log(static_cast<long double>(maxRatio(tier)));
        for (int fam : plan) {
            SizePair p;
            p.tier = tier;
            bool found = false;
            for (int attempt = 0; attempt < 5000 && !found; ++attempt) {
                auto xy = families[static_cast<std::size_t>(fam)](rng);
                if (xy.first.text == xy.second.text || xy.first.text.empty())
                    continue;
                const long double lx = logValue(xy.first.form, xy.first.args);
                const long double ly = logValue(xy.second.form, xy.second.args);
                const long double gap = lx > ly ? lx - ly : ly - lx;
                if (gap < minLog || gap > maxLog)
                    continue;
                const std::string key = std::min(xy.first.text, xy.second.text) + "|" + std::max(xy.first.text, xy.second.text);
                if (!used.insert(key).second)
                    continue;
                // The bigger one goes on the side the balance rule picks.
                SizeExpr big = lx > ly ? xy.first : xy.second;
                SizeExpr small = lx > ly ? xy.second : xy.first;
                bool left = rng.chance(0.5);
                if (run >= 4)
                    left = !lastLeft;
                else if (leftCount - rightCount >= 4)
                    left = false;
                else if (rightCount - leftCount >= 4)
                    left = true;
                p.a = left ? big : small;
                p.b = left ? small : big;
                p.leftBigger = left;
                p.ratio = static_cast<double>(std::exp(gap));
                p.working = describe(p.a) + ";  " + describe(p.b);
                run = (pairs.empty() || left != lastLeft) ? 1 : run + 1;
                lastLeft = left;
                (left ? leftCount : rightCount)++;
                found = true;
            }
            if (!found)
                throw std::runtime_error("Size Up: no pair found");
            pairs.push_back(p);
        }
    }
    return pairs;
}

} // namespace qp
