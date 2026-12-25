#pragma once

#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// Quant Maths: the statistics, linear algebra and calculus that research and trading interviews ask for, one step
// past Stats Sprint. Every answer is a number to type; decimals and fractions both work.
//
// The kinds, and what their params mean:
// Statistics:
//   TwoSlopes          {b1, b2}          y on x has slope b1, x on y has slope b2: their correlation
//   CopiedData         {t, k}            a slope's t-statistic is t; every row is copied to make k of it: the new one
//   LowestCorrelation  {a, b}            corr(X, Y) = a, corr(Y, Z) = b: the lowest corr(X, Z)
//   SumAndDifference   {s, t}            independent X and Y with SDs s and t: corr(X + Y, X − Y)
//   LeastVariance      {s1, s2, rho}     the weight (%) in the first of two assets for the least variance
//   NoisyInput         {b, s, n}         true slope b, x has SD s and is measured with noise of SD n: slope found
//   UniformOrder       {n, L, k}         n uniform points on 0 to L: the expected k-th smallest
//   BestGuessNormal    {mx, sx, my, sy, rho, y}  jointly normal X and Y: E[X | Y = y]
//   RandomSum          {s}               roll an s-sided die, flip that many coins: the variance of the heads
//   HighestSerial      {k, m}            k serial numbers seen, the highest m: the unbiased estimate of the total
//   TwoStreams         {a, b, k}         Poisson streams at rates a and b: chance (%) the next k are all from the first
//   ProductVariance    {m1, s1, m2, s2}  independent X and Y: Var(XY)
//   FirstFailure       {a, b}            exponential lifetimes with means a and b: the expected first failure
//   ManyAssets         {n, vol, rho}     n assets, equal weights, every pair with correlation rho: volatility (%)
// Linear algebra:
//   Determinant        {9 entries}       a 3 by 3 determinant, by rows
//   LargestEigenvalue  {a, b, c, d}      of the 2 by 2 matrix with rows (a, b) and (c, d)
//   FromEigenvalues    {p, q, r, ask}    A has these eigenvalues: det(2A) (ask 0) or the trace of A² (ask 1)
//   SharedCorrelation  {n}               n variables, every pair with the same correlation: the lowest it can be
//   Projection         {a, b, c, d, e, f} the length of the projection of (a, b, c) onto (d, e, f)
//   PlaneDistance      {a, b, c, d}      from the origin to the plane ax + by + cz = d
// Calculus:
//   LargestValue       {c}               the largest x²(c − x) for x from 0 to c
//   GammaIntegral      {n, a}            the integral of xⁿ e^(−ax) from 0 to infinity
//   WeightedSeries     {m}               1/m + 2/m² + 3/m³ + ...
//   SecondDerivative   {a, b, c}         f(x) = (bx + c) e^(ax): f''(0)
//   AverageValue       {b, n}            the average of xⁿ over 0 to b
enum class QuantKind {
    TwoSlopes, CopiedData, LowestCorrelation, SumAndDifference, LeastVariance, NoisyInput, UniformOrder,
    BestGuessNormal, RandomSum, HighestSerial, TwoStreams, ProductVariance, FirstFailure, ManyAssets,
    Determinant, LargestEigenvalue, FromEigenvalues, SharedCorrelation, Projection, PlaneDistance,
    LargestValue, GammaIntegral, WeightedSeries, SecondDerivative, AverageValue
};
constexpr int kQuantKinds = 25;

// "Statistics", "Linear algebra" or "Calculus".
enum class QuantArea { Statistics, LinearAlgebra, Calculus };
QuantArea quantKindArea(QuantKind kind);
const char* quantAreaName(QuantArea area);
std::vector<QuantKind> quantKindsOf(QuantArea area);

struct QuantQuestion {
    QuantKind kind{};
    std::vector<double> params; // as listed above, so a test can work out the answer another way
    std::string prompt;
    double answer = 0.0;
    bool percent = false;       // typed as a percentage
    double tight = 0.0;         // within this: full marks (rounding to two decimals is always enough)
    double loose = 0.0;         // within this: half marks
    std::string working;
};

QuantQuestion generateQuantQuestion(Random& rng, QuantKind kind);
// `count` questions of these kinds in random order, no kind repeated until every one has been used.
std::vector<QuantQuestion> generateQuantSet(Random& rng, std::vector<QuantKind> kinds, int count);

} // namespace qp
