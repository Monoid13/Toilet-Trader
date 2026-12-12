#include "quantcore/intervals.hpp"

#include "quantcore/fermi.hpp"
#include "quantcore/likelihood.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace qp {

namespace {

const char* const kTimes = "\xC3\x97";  // ×
const char* const kDivide = "\xC3\xB7"; // ÷
const char* const kApprox = "\xE2\x89\x88"; // ≈
const char* const kMinus = "\xE2\x88\x92"; // −

std::string str(long long v)
{
    return formatFull(static_cast<double>(v));
}

// Up to four significant figures, with thousands separators.
std::string sig(double v)
{
    if (v == 0.0)
        return "0";
    const int digits = static_cast<int>(std::floor(std::log10(std::abs(v)))) + 1;
    const int decimals = std::max(0, 4 - digits);
    const double factor = std::pow(10.0, decimals);
    return formatFull(std::round(v * factor) / factor);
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

double harmonic(int n)
{
    double h = 0.0;
    for (int i = 1; i <= n; ++i)
        h += 1.0 / i;
    return h;
}

IntervalQuestion chance(Random& rng)
{
    IntervalQuestion q;
    q.kind = IntervalKind::Chance;
    for (;;) {
        const LikelihoodEvent e = generateLikelihoodEvent(rng, rng.uniformInt(0, likelihoodFamilyCount() - 1));
        // Keep the chance readable as a percentage: between 0.5% and 99%.
        if (e.probability < 0.005 || e.probability > 0.99)
            continue;
        q.prompt = e.text;
        q.unit = "%";
        q.truth = 100.0 * e.probability;
        q.working = e.working;
        return q;
    }
}

IntervalQuestion expectation(Random& rng)
{
    IntervalQuestion q;
    q.kind = IntervalKind::Expectation;
    switch (rng.uniformInt(0, 5)) {
    case 0: { // coupon collector
        static const int sizes[] = {4, 5, 6, 8, 10, 12, 20};
        const int n = sizes[rng.uniformInt(0, 6)];
        q.truth = n * harmonic(n);
        q.prompt = n == 6 ? "Expected rolls of a die until every face has come up"
                          : "Expected draws, with replacement, to collect all " + std::to_string(n)
                                + " different coupons";
        q.working = std::to_string(n) + " " + kTimes + " (1 + 1/2 + \xE2\x80\xA6 + 1/" + std::to_string(n) + ") "
                    + kApprox + " " + sig(q.truth);
        return q;
    }
    case 1: { // the highest of k dice
        const int k = rng.uniformInt(2, 6);
        double e = 0.0;
        for (int m = 1; m <= 6; ++m)
            e += 1.0 - std::pow((m - 1) / 6.0, k);
        q.truth = e;
        q.prompt = "Expected highest number when rolling " + std::to_string(k) + " dice";
        q.working = "Sum over m = 1 to 6 of P(max " + std::string("\xE2\x89\xA5") + " m) = 1 " + kMinus + " ((m "
                    + kMinus + " 1)/6)" + superscript(k) + " " + kApprox + " " + sig(e);
        return q;
    }
    case 2: { // a run of k heads
        const int k = rng.uniformInt(2, 7);
        q.truth = std::pow(2.0, k + 1) - 2.0;
        q.prompt = "Expected coin flips until " + std::to_string(k) + " heads in a row";
        q.working = "2" + superscript(k + 1) + " " + kMinus + " 2 = " + sig(q.truth);
        return q;
    }
    case 3: { // distinct faces in n rolls
        const int n = rng.uniformInt(3, 12);
        q.truth = 6.0 * (1.0 - std::pow(5.0 / 6.0, n));
        q.prompt = "Expected number of different faces seen in " + std::to_string(n) + " rolls of a die";
        q.working = "6 " + std::string(kTimes) + " (1 " + kMinus + " (5/6)" + superscript(n) + ") " + kApprox
                    + " " + sig(q.truth);
        return q;
    }
    case 4: { // the lowest of k dice
        const int k = rng.uniformInt(2, 5);
        double e = 0.0;
        for (int m = 1; m <= 6; ++m)
            e += std::pow((7 - m) / 6.0, k);
        q.truth = e;
        q.prompt = "Expected lowest number when rolling " + std::to_string(k) + " dice";
        q.working = "Sum over m = 1 to 6 of P(min " + std::string("\xE2\x89\xA5") + " m) = ((7 " + kMinus
                    + " m)/6)" + superscript(k) + " " + kApprox + " " + sig(e);
        return q;
    }
    default: { // empty boxes
        const int m = rng.uniformInt(5, 20), n = rng.uniformInt(5, 30);
        q.truth = m * std::pow(1.0 - 1.0 / m, n);
        q.prompt = std::to_string(n) + " balls are dropped at random into " + std::to_string(m)
                   + " boxes. Expected number of empty boxes";
        q.working = std::to_string(m) + " " + kTimes + " (1 " + kMinus + " 1/" + std::to_string(m) + ")"
                    + superscript(n) + " " + kApprox + " " + sig(q.truth);
        return q;
    }
    }
}

IntervalQuestion arithmetic(Random& rng)
{
    IntervalQuestion q;
    q.kind = IntervalKind::Arithmetic;
    switch (rng.uniformInt(0, 5)) {
    case 0: {
        const long long a = rng.uniformInt(1200, 9899), b = rng.uniformInt(120, 989);
        q.truth = static_cast<double>(a * b);
        q.prompt = str(a) + " " + kTimes + " " + str(b);
        q.working = str(a) + " " + kTimes + " " + str(b) + " = " + str(a * b);
        return q;
    }
    case 1: {
        const long long a = rng.uniformInt(10000, 98999), b = rng.uniformInt(13, 97);
        q.truth = static_cast<double>(a) / b;
        q.prompt = str(a) + " " + kDivide + " " + str(b);
        q.working = str(a) + " " + kDivide + " " + str(b) + " " + kApprox + " " + sig(q.truth);
        return q;
    }
    case 2: {
        const int rate = rng.uniformInt(3, 12), years = rng.uniformInt(8, 30);
        const double base = 1.0 + rate / 100.0;
        q.truth = std::pow(base, years);
        char buf[16];
        std::snprintf(buf, sizeof buf, "%.2f", base);
        q.prompt = std::string(buf) + superscript(years);
        q.working = "Rule of 72: doubles every " + sig(72.0 / rate) + " years, so about 2 to the power "
                    + sig(years * rate / 72.0) + "; exactly " + sig(q.truth);
        return q;
    }
    case 3: {
        long long n = 0;
        for (;;) {
            n = rng.uniformInt(10000, 999999);
            const long long r = static_cast<long long>(std::llround(std::sqrt(static_cast<double>(n))));
            if (r * r != n)
                break;
        }
        q.truth = std::sqrt(static_cast<double>(n));
        q.prompt = "\xE2\x88\x9A" + str(n);
        q.working = "\xE2\x88\x9A" + str(n) + " " + kApprox + " " + sig(q.truth);
        return q;
    }
    case 4: {
        const int pct = rng.uniformInt(11, 89);
        const long long a = rng.uniformInt(1200, 98000);
        q.truth = pct / 100.0 * a;
        q.prompt = std::to_string(pct) + "% of " + str(a);
        q.working = "0." + std::to_string(pct) + " " + kTimes + " " + str(a) + " = " + sig(q.truth);
        return q;
    }
    default: {
        const long long a = rng.uniformInt(13, 98), b = rng.uniformInt(13, 98), c = rng.uniformInt(13, 98);
        q.truth = static_cast<double>(a * b * c);
        q.prompt = str(a) + " " + kTimes + " " + str(b) + " " + kTimes + " " + str(c);
        q.working = str(a) + " " + kTimes + " " + str(b) + " = " + str(a * b) + "; " + kTimes + " " + str(c)
                    + " = " + str(a * b * c);
        return q;
    }
    }
}

IntervalQuestion dots(Random& rng)
{
    IntervalQuestion q;
    q.kind = IntervalKind::Dots;
    const int n = rng.uniformInt(30, 220);
    // Spread the dots out so they don't overlap: each at least this far from the others where possible.
    const double gap = 0.55 / std::sqrt(static_cast<double>(n));
    std::vector<double> xy;
    int placed = 0;
    for (int attempt = 0; placed < n; ++attempt) {
        const double x = rng.uniformReal(0.03, 0.97), y = rng.uniformReal(0.03, 0.97);
        bool clear = true;
        if (attempt < 200000)
            for (int i = 0; i < placed && clear; ++i) {
                const double dx = xy[static_cast<std::size_t>(2 * i)] - x;
                const double dy = xy[static_cast<std::size_t>(2 * i + 1)] - y;
                clear = dx * dx + dy * dy >= gap * gap;
            }
        if (!clear)
            continue;
        xy.push_back(x);
        xy.push_back(y);
        ++placed;
    }
    q.dots = std::move(xy);
    q.truth = n;
    q.prompt = "How many dots?";
    q.working = std::to_string(n) + " dots. Count one patch and scale up by how many patches fill the square.";
    return q;
}

IntervalQuestion grid(Random& rng)
{
    IntervalQuestion q;
    q.kind = IntervalKind::Grid;
    const bool big = rng.chance(0.5);
    const int centre = big ? rng.uniformInt(300, 700) : rng.uniformInt(30, 70);
    const int spread = big ? rng.uniformInt(100, 280) : rng.uniformInt(10, 28);
    long long sum = 0;
    for (int i = 0; i < kIntervalGridSize; ++i) {
        const int v = rng.uniformInt(std::max(1, centre - spread), centre + spread);
        q.grid.push_back(v);
        sum += v;
    }
    q.truth = static_cast<double>(sum) / kIntervalGridSize;
    q.prompt = "The average of these 48 numbers";
    q.working = "They add up to " + str(sum) + "; " + str(sum) + " " + kDivide + " 48 " + kApprox + " "
                + sig(q.truth) + ". Guess a middle value, then adjust by row.";
    return q;
}

} // namespace

const char* intervalKindName(IntervalKind kind)
{
    switch (kind) {
    case IntervalKind::Chance: return "Chance";
    case IntervalKind::Expectation: return "Expected value";
    case IntervalKind::Arithmetic: return "Arithmetic";
    case IntervalKind::Dots: return "Dots";
    case IntervalKind::Grid: return "Average";
    }
    return "";
}

IntervalQuestion generateIntervalQuestion(Random& rng, IntervalKind kind)
{
    switch (kind) {
    case IntervalKind::Chance: return chance(rng);
    case IntervalKind::Expectation: return expectation(rng);
    case IntervalKind::Arithmetic: return arithmetic(rng);
    case IntervalKind::Dots: return dots(rng);
    case IntervalKind::Grid: return grid(rng);
    }
    return chance(rng);
}

std::vector<IntervalQuestion> generateIntervalPaper(Random& rng)
{
    std::vector<IntervalKind> kinds;
    for (int i = 0; i < 4; ++i) {
        kinds.push_back(IntervalKind::Chance);
        kinds.push_back(IntervalKind::Expectation);
        kinds.push_back(IntervalKind::Arithmetic);
    }
    for (int i = 0; i < 3; ++i) {
        kinds.push_back(IntervalKind::Dots);
        kinds.push_back(IntervalKind::Grid);
    }
    rng.shuffle(kinds.begin(), kinds.end());
    std::vector<IntervalQuestion> paper;
    for (IntervalKind kind : kinds) {
        for (;;) {
            IntervalQuestion q = generateIntervalQuestion(rng, kind);
            const bool repeat = std::any_of(paper.begin(), paper.end(),
                                            [&](const IntervalQuestion& p) { return p.prompt == q.prompt && q.kind != IntervalKind::Dots && q.kind != IntervalKind::Grid; });
            if (!repeat) {
                paper.push_back(std::move(q));
                break;
            }
        }
    }
    return paper;
}

int scoreInterval(double lower, double upper, double truth)
{
    if (lower > upper)
        std::swap(lower, upper);
    // A hair of slack so a bound typed as the rounded truth (14.7 for 14.7000...01) still counts.
    const double slack = 1e-9 * std::abs(truth);
    if (!(lower > 0.0) || !std::isfinite(upper) || truth < lower - slack || truth > upper + slack)
        return 0;
    return static_cast<int>(std::lround(100.0 * lower / upper));
}

} // namespace qp
