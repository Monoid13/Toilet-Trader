#pragma once

#include "quantcore/random.hpp"

#include <string>
#include <vector>

namespace qp {

// Size Up: 40 pairs of expressions in 2 minutes. Tap the larger one. +1 for a right answer, −1 for a wrong one.
// The values are never equal: pairs 1–14 differ by 10% to 60%, 15–28 by 3% to 30% and 29–40 by 0.5% to 20%.
constexpr int kSizeUpPairs = 40;
constexpr int kSizeUpSeconds = 120;

// What an expression is, and what its args mean:
//   Product        {a, b}            a × b
//   TripleProduct  {a, b, c}         a × b × c
//   Fraction       {p, q}            p/q
//   FractionOf     {p, q, n}         p/q of n
//   Decimal        {scaled, places}  scaled ÷ 10^places, e.g. {74, 2} is 0.74 and {2, 0} is 2
//   PercentOf      {tenths, n}       (tenths ÷ 10)% of n, e.g. {125, 640} is 12.5% of 640
//   Quotient       {a, b}            a ÷ b
//   Power          {base, exp}       base to the power exp, shown with a superscript (2¹⁰)
//   SquareRoot     {x}               √x
//   CubeRoot       {x}               ∛x
//   Factorial      {n}               n!
//   Growth         {hundredths, n}   (hundredths ÷ 100)ⁿ, e.g. {110, 7} is 1.1⁷
enum class SizeForm { Product, TripleProduct, Fraction, FractionOf, Decimal, PercentOf, Quotient, Power, SquareRoot,
                      CubeRoot, Factorial, Growth };
constexpr int kSizeForms = 12;

struct SizeExpr {
    SizeForm form{};
    std::vector<long long> args;
    std::string text;  // as shown, at most 14 characters
    double value = 0;  // for display; the order is decided on logarithms
};

struct SizePair {
    int tier = 1;              // 1, 2 or 3
    SizeExpr a, b;             // shown left and right
    bool leftBigger = false;
    double ratio = 1;          // larger ÷ smaller
    std::string working;       // "2⁶⁰ ≈ 1.153 × 10¹⁸; 10¹⁸ = 1 × 10¹⁸"
};

// The smallest ratio allowed in a tier: 1.10, 1.03 or 1.005.
double sizeUpMinRatio(int tier);

// `count` pairs: the first 35% tier 1, the next 35% tier 2 and the rest tier 3 (14/14/12 for 40). Each tier mixes
// its families evenly. About half have the left side bigger, and never more than four in a row on one side.
std::vector<SizePair> generateSizeUpPairs(Random& rng, int count = kSizeUpPairs);

// The text and value of an expression from its form and args.
SizeExpr makeSizeExpr(SizeForm form, std::vector<long long> args);

} // namespace qp
