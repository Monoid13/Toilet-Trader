#include "quantcore/quantmaths.hpp"

#include "superscript.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <stdexcept>

namespace qp {
namespace {

// Up to `places` decimals, trailing zeros dropped, − for negatives.
std::string num(double value, int places = 3)
{
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.*f", places, std::abs(value));
    std::string s = buf;
    if (s.find('.') != std::string::npos) {
        while (s.back() == '0')
            s.pop_back();
        if (s.back() == '.')
            s.pop_back();
    }
    return value < 0 && s != "0" ? "−" + s : s;
}

std::string tenth(int n) { return num(n / 10.0, 1); }

std::string triple(double a, double b, double c)
{
    return "(" + num(a) + ", " + num(b) + ", " + num(c) + ")";
}

// Vectors whose length is a whole number, so projections and distances come out clean.
struct Vec { int x, y, z, length; };
Vec cleanVector(Random& rng)
{
    static const std::vector<Vec> base{{1, 2, 2, 3}, {2, 3, 6, 7}, {1, 4, 8, 9}, {2, 4, 4, 6}, {2, 6, 9, 11}, {0, 3, 4, 5}};
    Vec v = rng.pick(base);
    std::vector<int> c{v.x, v.y, v.z};
    rng.shuffle(c.begin(), c.end());
    return {c[0], c[1], c[2], v.length};
}

std::string plane(int a, int b, int c, int d)
{
    std::string s;
    const int co[] = {a, b, c};
    const char* names[] = {"x", "y", "z"};
    for (int i = 0; i < 3; ++i)
        if (co[i] != 0)
            s += (s.empty() ? "" : " + ") + (co[i] == 1 ? std::string() : num(co[i])) + names[i];
    return s + " = " + num(d);
}

} // namespace

QuantArea quantKindArea(QuantKind kind)
{
    return kind < QuantKind::Determinant ? QuantArea::Statistics
           : kind < QuantKind::LargestValue ? QuantArea::LinearAlgebra
                                            : QuantArea::Calculus;
}

const char* quantAreaName(QuantArea area)
{
    switch (area) {
    case QuantArea::Statistics: return "Statistics";
    case QuantArea::LinearAlgebra: return "Linear algebra";
    case QuantArea::Calculus: break;
    }
    return "Calculus";
}

std::vector<QuantKind> quantKindsOf(QuantArea area)
{
    std::vector<QuantKind> kinds;
    for (int k = 0; k < kQuantKinds; ++k)
        if (quantKindArea(static_cast<QuantKind>(k)) == area)
            kinds.push_back(static_cast<QuantKind>(k));
    return kinds;
}

QuantQuestion generateQuantQuestion(Random& rng, QuantKind kind)
{
    QuantQuestion q;
    q.kind = kind;
    switch (kind) {
    case QuantKind::TwoSlopes: {
        const int r = rng.uniformInt(3, 9);
        // The slopes multiply to r² (in hundredths); both must be short decimals.
        int b1 = 0;
        do
            b1 = rng.uniformInt(2, 40);
        while (r * r * 100 % b1 != 0 || b1 == r || b1 == 10);
        const double first = b1 / 10.0, second = r * r / 10.0 / b1;
        q.params = {first, second};
        q.prompt = "Regressing y on x gives a slope of " + num(first) + ". Regressing x on y gives a slope of "
                   + num(second) + ". What is the correlation of x and y?";
        q.answer = r / 10.0;
        q.working = "The slopes are ρ·SD(y)/SD(x) and ρ·SD(x)/SD(y). The SDs cancel when you multiply, so ρ² = "
                    + num(first) + " × " + num(second) + " = " + num(r * r / 100.0)
                    + ". Both slopes are positive, so ρ = " + num(q.answer) + ".";
        break;
    }
    case QuantKind::CopiedData: {
        const int root = rng.uniformInt(2, 5), t = rng.uniformInt(11, 29);
        const int k = root * root;
        q.params = {t / 10.0, static_cast<double>(k)};
        q.prompt = "A regression on thousands of rows gives a slope with a t-statistic of " + tenth(t)
                   + ". By mistake every row is copied, so each appears " + std::to_string(k)
                   + " times. About what t-statistic does the software now report?";
        q.answer = root * t / 10.0;
        q.working = "The slope does not change, but the software thinks there is " + std::to_string(k)
                    + " times as much data, so the standard error shrinks by √" + std::to_string(k) + " = "
                    + std::to_string(root) + ". The t-statistic becomes " + tenth(t) + " × " + std::to_string(root)
                    + " = " + num(q.answer) + ", with no new information.";
        break;
    }
    case QuantKind::LowestCorrelation: {
        int a = rng.uniformInt(5, 9), b = rng.uniformInt(5, 9);
        q.params = {a / 10.0, b / 10.0};
        const double root = std::sqrt((100.0 - a * a) * (100.0 - b * b)) / 100.0;
        q.prompt = "X and Y have correlation " + tenth(a) + ". Y and Z have correlation " + tenth(b)
                   + ". What is the lowest possible correlation of X and Z?";
        q.answer = a * b / 100.0 - root;
        q.working = "Think of correlations as cosines of angles. X and Z are furthest apart when the two angles add up: "
                    "cos(α + β) = ab − √((1 − a²)(1 − b²)) = " + num(a * b / 100.0) + " − " + num(root) + " = "
                    + num(q.answer) + ".";
        break;
    }
    case QuantKind::SumAndDifference: {
        int s = rng.uniformInt(1, 6), t = rng.uniformInt(1, 6);
        while (t == s)
            t = rng.uniformInt(1, 6);
        q.params = {static_cast<double>(s), static_cast<double>(t)};
        q.prompt = "X and Y are independent with standard deviations " + std::to_string(s) + " and " + std::to_string(t)
                   + ". What is the correlation of X + Y and X − Y?";
        q.answer = static_cast<double>(s * s - t * t) / (s * s + t * t);
        q.working = "Cov(X + Y, X − Y) = Var(X) − Var(Y) = " + num(s * s - t * t) + ". Both the sum and the difference have variance "
                    + num(s * s + t * t) + ". The correlation is " + num(s * s - t * t) + "/" + num(s * s + t * t) + " = "
                    + num(q.answer) + ".";
        break;
    }
    case QuantKind::LeastVariance: {
        int s1, s2, rho;
        double top, bottom;
        do {
            s1 = 5 * rng.uniformInt(2, 8);
            s2 = 5 * rng.uniformInt(2, 8);
            rho = rng.uniformInt(-5, 5);
            top = s2 * s2 - rho / 10.0 * s1 * s2;
            bottom = s1 * s1 + s2 * s2 - 2 * rho / 10.0 * s1 * s2;
        } while (s1 == s2 || top / bottom < 0.05 || top / bottom > 0.95);
        q.params = {static_cast<double>(s1), static_cast<double>(s2), rho / 10.0};
        q.prompt = "Asset A has volatility " + std::to_string(s1) + "% and asset B " + std::to_string(s2)
                   + "%. Their correlation is " + tenth(rho) + ". What percentage of your money goes in A for the lowest-risk mix of the two?";
        q.percent = true;
        q.answer = 100 * top / bottom;
        q.working = "The weight in A is (σB² − ρσAσB) / (σA² + σB² − 2ρσAσB) = " + num(top) + " / " + num(bottom) + " = "
                    + num(q.answer, 1) + "%.";
        break;
    }
    case QuantKind::NoisyInput: {
        const int b = rng.uniformInt(2, 12), s = rng.uniformInt(2, 5), n = rng.uniformInt(1, s);
        q.params = {static_cast<double>(b), static_cast<double>(s), static_cast<double>(n)};
        q.prompt = "The true slope of y on x is " + std::to_string(b) + ", and x has standard deviation " + std::to_string(s)
                   + ". You only see x plus independent noise of standard deviation " + std::to_string(n)
                   + ". With lots of data, what slope does your regression find?";
        q.answer = static_cast<double>(b * s * s) / (s * s + n * n);
        q.working = "Noise in the input leaves the covariance alone but inflates the variance of what you see from "
                    + num(s * s) + " to " + num(s * s + n * n) + ". The slope shrinks to " + num(b) + " × " + num(s * s)
                    + "/" + num(s * s + n * n) + " = " + num(q.answer) + ".";
        break;
    }
    case QuantKind::UniformOrder: {
        const int n = rng.uniformInt(3, 9);
        const int which = rng.uniformInt(0, 2); // the highest, the second highest, the lowest
        const int k = which == 0 ? n : which == 1 ? n - 1 : 1;
        const int length = 10 * rng.uniformInt(1, 12);
        q.params = {static_cast<double>(n), static_cast<double>(length), static_cast<double>(k)};
        q.prompt = std::to_string(n) + " numbers are drawn uniformly at random between 0 and " + std::to_string(length)
                   + ". What is the expected value of the " + (which == 0 ? "highest" : which == 1 ? "second highest" : "lowest") + "?";
        q.answer = static_cast<double>(length * k) / (n + 1);
        q.working = std::to_string(n) + " random points cut the interval into " + std::to_string(n + 1)
                    + " gaps with the same average length, and " + std::to_string(k) + (k == 1 ? " lies" : " lie") + " below this point: "
                    + num(length) + " × " + std::to_string(k) + "/" + std::to_string(n + 1) + " = " + num(q.answer) + ".";
        break;
    }
    case QuantKind::BestGuessNormal: {
        const int sx = rng.uniformInt(2, 12), sy = rng.uniformInt(2, 10);
        const int mx = rng.uniformInt(10, 90), my = rng.uniformInt(10, 90);
        int rho = 0;
        while (rho == 0)
            rho = rng.uniformInt(-8, 8);
        const int z = rng.chance(0.5) ? rng.uniformInt(1, 2) : -rng.uniformInt(1, 2);
        const int y = my + z * sy;
        q.params = {double(mx), double(sx), double(my), double(sy), rho / 10.0, double(y)};
        q.prompt = "X and Y are jointly normal. X has mean " + num(mx) + " and SD " + num(sx) + ", Y has mean " + num(my)
                   + " and SD " + num(sy) + ", and their correlation is " + tenth(rho) + ". You learn that Y = " + num(y)
                   + ". What is the expected value of X?";
        q.answer = mx + rho / 10.0 * z * sx;
        q.working = "Y is " + num(std::abs(z)) + (std::abs(z) == 1 ? " SD " : " SDs ") + (z > 0 ? "above" : "below")
                    + " its mean. X is expected to move by ρ times as many of its own SDs: " + num(mx) + " + (" + tenth(rho)
                    + ") × (" + num(z) + ") × " + num(sx) + " = " + num(q.answer) + ".";
        break;
    }
    case QuantKind::RandomSum: {
        static const std::vector<int> dice{4, 6, 8, 10, 12, 20};
        const int s = rng.pick(dice);
        q.params = {static_cast<double>(s)};
        const double mean = (s + 1) / 2.0, var = (s * s - 1) / 12.0;
        q.prompt = "Roll a fair " + std::to_string(s) + "-sided die and flip that many fair coins. What is the variance of the number of heads?";
        q.answer = mean / 4 + var / 4;
        q.working = "Split the variance by the roll N. On average the coins add E[N] × ¼ = " + num(mean / 4)
                    + ". The expected heads, N/2, vary too: Var(N) × ¼ = " + num(var / 4) + ". Together: " + num(q.answer) + ".";
        break;
    }
    case QuantKind::HighestSerial: {
        const int k = rng.uniformInt(3, 9);
        const int m = k * rng.uniformInt(8, 40);
        q.params = {static_cast<double>(k), static_cast<double>(m)};
        q.prompt = "Tickets are numbered 1, 2, 3 and so on. You see " + std::to_string(k)
                   + " tickets at random and the highest is " + std::to_string(m)
                   + ". What is the standard unbiased estimate of how many tickets there are?";
        q.answer = m + m / k - 1;
        q.working = "The average gap below each ticket you saw is about the gap above the highest one. That gives m + m/k − 1 = "
                    + num(m) + " + " + num(m / k) + " − 1 = " + num(q.answer) + ".";
        break;
    }
    case QuantKind::TwoStreams: {
        const int a = rng.uniformInt(2, 12), k = rng.uniformInt(2, 3);
        int b = rng.uniformInt(2, 12);
        while (b == a)
            b = rng.uniformInt(2, 12);
        q.params = {double(a), double(b), double(k)};
        q.prompt = "Buy orders arrive at random at " + std::to_string(a) + " a minute and sell orders, independently, at "
                   + std::to_string(b) + " a minute. What is the chance the next " + (k == 2 ? "two" : "three") + " orders are all buys?";
        q.percent = true;
        const double p = static_cast<double>(a) / (a + b);
        q.answer = 100 * std::pow(p, k);
        q.working = "Whatever the timing, each order is a buy with chance " + num(a) + "/" + num(a + b)
                    + ", independently. (" + num(a) + "/" + num(a + b) + ")^" + std::to_string(k) + " = " + num(q.answer, 1) + "%.";
        break;
    }
    case QuantKind::ProductVariance: {
        const int m1 = rng.uniformInt(0, 6), s1 = rng.uniformInt(1, 4), m2 = rng.uniformInt(1, 6), s2 = rng.uniformInt(1, 4);
        q.params = {double(m1), double(s1), double(m2), double(s2)};
        q.prompt = "X and Y are independent. X has mean " + num(m1) + " and SD " + num(s1) + ". Y has mean " + num(m2)
                   + " and SD " + num(s2) + ". What is the variance of XY?";
        const int ex2 = s1 * s1 + m1 * m1, ey2 = s2 * s2 + m2 * m2, mean = m1 * m2;
        q.answer = ex2 * ey2 - mean * mean;
        q.working = "E[X^2] = " + num(s1 * s1) + " + " + num(m1 * m1) + " = " + num(ex2) + " and E[Y^2] = " + num(s2 * s2) + " + "
                    + num(m2 * m2) + " = " + num(ey2) + ". Var(XY) = E[X^2]E[Y^2] − (E[X]E[Y])^2 = " + num(ex2 * ey2) + " − "
                    + num(mean * mean) + " = " + num(q.answer) + ".";
        break;
    }
    case QuantKind::FirstFailure: {
        const int a = rng.uniformInt(2, 24);
        int b = rng.uniformInt(2, 24);
        while (b == a)
            b = rng.uniformInt(2, 24);
        q.params = {double(a), double(b)};
        q.prompt = "Two servers fail independently, each at a constant rate. On average the first lasts " + num(a)
                   + " days and the second " + num(b) + " days. What is the expected number of days until one of them fails?";
        q.answer = static_cast<double>(a * b) / (a + b);
        q.working = "Failure rates add: 1/" + num(a) + " + 1/" + num(b) + " a day. The expected wait is one over that: "
                    + num(a * b) + "/" + num(a + b) + " = " + num(q.answer) + ".";
        break;
    }
    case QuantKind::ManyAssets: {
        static const std::vector<int> counts{2, 4, 5, 10, 20, 50};
        const int n = rng.pick(counts), vol = 5 * rng.uniformInt(2, 8), rho = rng.uniformInt(1, 6);
        q.params = {double(n), double(vol), rho / 10.0};
        q.prompt = "You split your money equally between " + num(n) + " stocks. Each has volatility " + num(vol)
                   + "% and every pair has correlation " + tenth(rho) + ". What is the portfolio's volatility, in %?";
        q.percent = true;
        const double share = rho / 10.0 + (1 - rho / 10.0) / n;
        q.answer = vol * std::sqrt(share);
        q.working = "The variance is σ² × (ρ + (1 − ρ)/n) = σ² × " + num(share) + ". The volatility is " + num(vol) + "% × √"
                    + num(share) + " = " + num(q.answer, 1) + "%. However many stocks you add, it never falls below σ√ρ = "
                    + num(vol * std::sqrt(rho / 10.0), 1) + "%.";
        break;
    }
    case QuantKind::Determinant: {
        int m[9];
        int det = 0;
        do {
            for (int& x : m)
                x = rng.uniformInt(-3, 5);
            m[rng.uniformInt(0, 2)] = 0; // a zero in the top row keeps it doable by hand
            det = m[0] * (m[4] * m[8] - m[5] * m[7]) - m[1] * (m[3] * m[8] - m[5] * m[6]) + m[2] * (m[3] * m[7] - m[4] * m[6]);
        } while (det == 0 || std::abs(det) > 60);
        q.params.assign(m, m + 9);
        q.prompt = "What is the determinant of the 3 by 3 matrix with rows " + triple(m[0], m[1], m[2]) + ", "
                   + triple(m[3], m[4], m[5]) + " and " + triple(m[6], m[7], m[8]) + "?";
        q.answer = det;
        const int c0 = m[4] * m[8] - m[5] * m[7], c1 = m[3] * m[8] - m[5] * m[6], c2 = m[3] * m[7] - m[4] * m[6];
        q.working = "Expand along the top row: " + num(m[0]) + " × (" + num(c0) + ") − (" + num(m[1]) + ") × (" + num(c1) + ") + ("
                    + num(m[2]) + ") × (" + num(c2) + ") = " + num(det) + ".";
        break;
    }
    case QuantKind::LargestEigenvalue: {
        // Eigenvalues p > q, with b·c = (a − p)(p − d), so all four entries are whole.
        int p, r, a, d, b, c;
        for (;;) {
            p = rng.uniformInt(2, 9);
            r = rng.uniformInt(-4, p - 1);
            a = rng.uniformInt(r - 3, p + 3);
            d = p + r - a;
            const int bc = a * d - p * r;
            if (bc == 0 || std::abs(bc) > 24)
                continue;
            b = rng.uniformInt(1, std::abs(bc));
            if (bc % b != 0)
                continue;
            c = bc / b;
            if (std::max(std::abs(b), std::abs(c)) <= 9)
                break;
        }
        q.params = {double(a), double(b), double(c), double(d)};
        q.prompt = "What is the largest eigenvalue of the 2 by 2 matrix with rows (" + num(a) + ", " + num(b) + ") and ("
                   + num(c) + ", " + num(d) + ")?";
        q.answer = p;
        q.working = "The eigenvalues add to the trace, " + num(a + d) + ", and multiply to the determinant, " + num(a * d - b * c)
                    + ". They are " + num(p) + " and " + num(r) + ".";
        break;
    }
    case QuantKind::FromEigenvalues: {
        const int p = rng.uniformInt(1, 5), r = rng.uniformInt(-4, 6), s = rng.uniformInt(2, 7);
        const int e2 = r == 0 ? 1 : r;
        const bool trace = rng.chance(0.5);
        q.params = {double(p), double(e2), double(s), trace ? 1.0 : 0.0};
        q.prompt = "A 3 by 3 matrix A has eigenvalues " + num(p) + ", " + num(e2) + " and " + num(s) + ". What is "
                   + (trace ? "the trace of A^2?" : "the determinant of 2A?");
        if (trace) {
            q.answer = p * p + e2 * e2 + s * s;
            q.working = "Squaring A squares its eigenvalues, and the trace is their sum: " + num(p * p) + " + " + num(e2 * e2)
                        + " + " + num(s * s) + " = " + num(q.answer) + ".";
        } else {
            q.answer = 8 * p * e2 * s;
            q.working = "Doubling A doubles each of its three eigenvalues, and the determinant is their product: 2^3 × "
                        + num(p * e2 * s) + " = " + num(q.answer) + ".";
        }
        break;
    }
    case QuantKind::SharedCorrelation: {
        static const std::vector<int> counts{3, 5, 6, 9, 11, 21, 26, 41, 51, 101};
        const int n = rng.pick(counts);
        q.params = {double(n)};
        q.prompt = num(n) + " variables all have the same correlation with each other. What is the lowest that correlation can be?";
        q.answer = -1.0 / (n - 1);
        q.working = "Give each variable variance 1. Their sum has variance n + n(n − 1)ρ, which cannot be negative. So ρ ≥ −1/(n − 1) = −1/"
                    + num(n - 1) + " = " + num(q.answer) + ".";
        break;
    }
    case QuantKind::Projection: {
        const Vec v = cleanVector(rng);
        int a, b, c, dot;
        do {
            a = rng.uniformInt(-4, 9);
            b = rng.uniformInt(-4, 9);
            c = rng.uniformInt(-4, 9);
            dot = a * v.x + b * v.y + c * v.z;
        } while (dot <= 0 || dot % v.length != 0 || dot / v.length < 2
                 || a * a + b * b + c * c == dot / v.length * (dot / v.length)); // not already along it
        q.params = {double(a), double(b), double(c), double(v.x), double(v.y), double(v.z)};
        q.prompt = "How long is the projection of the vector " + triple(a, b, c) + " onto " + triple(v.x, v.y, v.z) + "?";
        q.answer = dot / v.length;
        q.working = "Divide the dot product, " + num(dot) + ", by the length of the vector you project onto, " + num(v.length)
                    + ": " + num(q.answer) + ".";
        break;
    }
    case QuantKind::PlaneDistance: {
        const Vec v = cleanVector(rng);
        const int d = rng.uniformInt(5, 60);
        q.params = {double(v.x), double(v.y), double(v.z), double(d)};
        q.prompt = "What is the shortest distance from the origin to the plane " + plane(v.x, v.y, v.z, d) + "?";
        q.answer = static_cast<double>(d) / v.length;
        q.working = "The shortest path runs along the normal " + triple(v.x, v.y, v.z) + ", which has length " + num(v.length)
                    + ". The distance is " + num(d) + "/" + num(v.length) + " = " + num(q.answer) + ".";
        break;
    }
    case QuantKind::LargestValue: {
        const int c = rng.uniformInt(2, 12);
        q.params = {double(c)};
        q.prompt = "What is the largest value of x^2(" + num(c) + " − x) for x between 0 and " + num(c) + "?";
        q.answer = 4.0 * c * c * c / 27;
        q.working = "The derivative " + num(2 * c) + "x − 3x^2 is zero at x = " + num(2 * c) + "/3. There the value is 4 × " + num(c) + "^3/27 = "
                    + num(q.answer) + ".";
        break;
    }
    case QuantKind::GammaIntegral: {
        const int n = rng.uniformInt(1, 5), a = rng.uniformInt(1, 3);
        q.params = {double(n), double(a)};
        long long factorial = 1;
        for (int i = 2; i <= n; ++i)
            factorial *= i;
        const std::string rate = a == 1 ? "" : num(a);
        q.prompt = "Integrate " + std::string(n == 1 ? "x" : "x^" + num(n)) + " · exp(−" + rate + "x) from x = 0 to infinity.";
        q.answer = static_cast<double>(factorial) / std::pow(a, n + 1);
        q.working = "Integrating by parts " + (n == 1 ? std::string("once") : num(n) + " times") + " gives n!/a^(n+1) with n = " + num(n) + " and a = " + num(a) + ": "
                    + num(static_cast<double>(factorial)) + "/" + num(std::pow(a, n + 1)) + " = " + num(q.answer) + ".";
        break;
    }
    case QuantKind::WeightedSeries: {
        const int m = rng.uniformInt(2, 11);
        q.params = {double(m)};
        q.prompt = "What does 1/" + num(m) + " + 2/" + num(m) + "^2 + 3/" + num(m) + "^3 + 4/" + num(m) + "^4 + … add up to?";
        q.answer = static_cast<double>(m) / ((m - 1) * (m - 1));
        q.working = "Call it S. Then S − S/" + num(m) + " = 1/" + num(m) + " + 1/" + num(m) + "^2 + … = 1/" + num(m - 1)
                    + ". So S = " + num(m) + "/" + num(m - 1) + "^2 = " + num(q.answer) + ".";
        break;
    }
    case QuantKind::SecondDerivative: {
        const int a = rng.uniformInt(2, 5), b = rng.uniformInt(1, 6), c = rng.uniformInt(1, 7);
        q.params = {double(a), double(b), double(c)};
        q.prompt = "f(x) = (" + (b == 1 ? std::string() : num(b)) + "x + " + num(c) + ") · exp(" + num(a) + "x). What is the second derivative at x = 0?";
        q.answer = a * a * c + 2 * a * b;
        q.working = "By the product rule the second derivative at 0 is a^2c + 2ab with a = " + num(a) + ", b = " + num(b) + ", c = " + num(c)
                    + ": " + num(a * a * c) + " + " + num(2 * a * b) + " = " + num(q.answer) + ".";
        break;
    }
    case QuantKind::AverageValue: {
        const int n = rng.uniformInt(2, 4), b = rng.uniformInt(2, n == 2 ? 12 : n == 3 ? 6 : 4);
        q.params = {double(b), double(n)};
        q.prompt = "X is uniform between 0 and " + num(b) + ". What is the expected value of X^" + num(n) + "?";
        q.answer = std::pow(b, n) / (n + 1);
        q.working = "Average x^" + num(n) + " over the interval: " + num(b) + "^" + num(n) + "/" + num(n + 1) + " = " + num(q.answer) + ".";
        break;
    }
    }
    q.prompt = withSuperscripts(q.prompt);
    q.working = withSuperscripts(q.working);
    // Two decimals of rounding always scores in full; small answers need three figures.
    const double size = std::abs(q.answer);
    q.tight = q.percent ? 0.1 : size < 0.1 && kind != QuantKind::LowestCorrelation ? 0.0006 : std::max(0.0051, 0.002 * size);
    q.loose = q.percent ? 1.0 : std::max(3 * q.tight, 0.02 * size);
    if (!q.percent && std::abs(q.answer - std::round(q.answer)) < 1e-9)
        q.loose = q.tight; // a whole-number answer is right or wrong
    return q;
}

std::vector<QuantQuestion> generateQuantSet(Random& rng, std::vector<QuantKind> kinds, int count)
{
    if (kinds.empty())
        throw std::invalid_argument("generateQuantSet needs at least one kind");
    std::vector<QuantQuestion> set;
    while (static_cast<int>(set.size()) < count) {
        rng.shuffle(kinds.begin(), kinds.end());
        for (QuantKind k : kinds) {
            if (static_cast<int>(set.size()) == count)
                break;
            set.push_back(generateQuantQuestion(rng, k));
        }
    }
    return set;
}

} // namespace qp
