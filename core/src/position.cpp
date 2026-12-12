#include "quantcore/position.hpp"

#include <cstdlib>
#include <string>

namespace qp {

namespace {
const std::string kMinusSign = "\xE2\x88\x92"; // −
const std::string kTimes = " \xC3\x97 ";       // ×

std::string commas(long long v)
{
    const std::string digits = std::to_string(v < 0 ? -v : v);
    std::string out;
    const int n = static_cast<int>(digits.size());
    for (int i = 0; i < n; ++i) {
        if (i > 0 && (n - i) % 3 == 0)
            out += ',';
        out += digits[static_cast<std::size_t>(i)];
    }
    return out;
}

std::string signedLots(long long v)
{
    return v > 0 ? "+" + std::to_string(v) : v < 0 ? kMinusSign + std::to_string(-v) : "0";
}

std::string dollars(long long v)
{
    return "$" + commas(v);
}

void replaceAll(std::string& s, const std::string& from, const std::string& to)
{
    for (std::size_t at = s.find(from); at != std::string::npos; at = s.find(from, at + to.size()))
        s.replace(at, from.size(), to);
}
} // namespace

int positionPhrasingSide(int phrasing)
{
    // Even phrasings buy, odd ones sell.
    return phrasing % 2 == 0 ? 1 : -1;
}

const char* positionPhrasingTemplate(int phrasing)
{
    switch (phrasing) {
    case 0: return "You buy {q} @ {p}";
    case 1: return "You sell {q} @ {p}";
    case 2: return "You lift the {p} offer for {q}";
    case 3: return "You hit the {p} bid for {q}";
    case 4: return "Your {p} bid is hit for {q}";
    case 5: return "Your {p} offer is lifted for {q}";
    case 6: return "You're given on {q} at {p}";
    case 7: return "You're taken on {q} at {p}";
    default: return "";
    }
}

std::string positionFillText(int phrasing, int qty, int price)
{
    std::string s = positionPhrasingTemplate(phrasing);
    replaceAll(s, "{q}", std::to_string(qty));
    replaceAll(s, "{p}", std::to_string(price));
    return s;
}

int positionRoundTier(int index, int rounds)
{
    // Three eighths at tier 1, three at tier 2, the rest at tier 3.
    const int t1 = (rounds * 3) / 8;
    const int t2 = (rounds * 6) / 8;
    return index < t1 ? 1 : index < t2 ? 2 : 3;
}

PositionRound generatePositionRound(Random& rng, int tier)
{
    const int fillCount = tier <= 1 ? 5 : tier == 2 ? 7 : 9;
    const int firstPhrasing = tier <= 2 ? 0 : 2;
    const int lastPhrasing = tier <= 1 ? 1 : tier == 2 ? 5 : 7;
    const int maxQty = tier <= 1 ? 5 : tier == 2 ? 9 : 20;

    PositionRound result;
    for (int attempt = 0; attempt < 20; ++attempt) {
        result = PositionRound();
        result.tier = tier;
        int price = rng.uniformInt(95, 105);
        for (int i = 0; i < fillCount; ++i) {
            PositionFill f;
            price += rng.uniformInt(-2, 2);
            f.price = price;
            f.phrasing = rng.uniformInt(firstPhrasing, lastPhrasing);
            f.qty = rng.uniformInt(1, maxQty);
            f.side = positionPhrasingSide(f.phrasing);
            f.text = positionFillText(f.phrasing, f.qty, f.price);
            result.position += f.side * f.qty;
            result.cash -= static_cast<long long>(f.side) * f.qty * f.price;
            result.fills.push_back(f);
        }
        result.mark = price + rng.uniformInt(-3, 3);
        result.pnl = static_cast<long long>(result.position) * result.mark + result.cash;
        const bool flat = result.position == 0 && tier <= 1;
        if (!flat && std::abs(result.position) <= 40)
            break;
    }

    long long boughtQty = 0, boughtCost = 0, soldQty = 0, soldCash = 0;
    for (const PositionFill& f : result.fills) {
        if (f.side > 0) {
            boughtQty += f.qty;
            boughtCost += static_cast<long long>(f.qty) * f.price;
        } else {
            soldQty += f.qty;
            soldCash += static_cast<long long>(f.qty) * f.price;
        }
    }
    std::string e;
    if (boughtQty > 0)
        e += "Bought " + std::to_string(boughtQty) + " for " + dollars(boughtCost);
    if (soldQty > 0)
        e += std::string(e.empty() ? "Sold " : ", sold ") + std::to_string(soldQty) + " for " + dollars(soldCash);
    e += ": position " + signedLots(result.position) + ", cash " + formatPnl(result.cash) + ". At "
         + std::to_string(result.mark) + ": " + signedLots(result.position) + kTimes + std::to_string(result.mark)
         + (result.cash < 0 ? " " + kMinusSign + " " : " + ") + dollars(result.cash < 0 ? -result.cash : result.cash)
         + " = " + formatPnl(result.pnl) + ".";
    result.explanation = e;
    return result;
}

std::vector<PositionRound> generatePositionGame(Random& rng, int rounds)
{
    std::vector<PositionRound> game;
    for (int i = 0; i < rounds; ++i)
        game.push_back(generatePositionRound(rng, positionRoundTier(i, rounds)));
    return game;
}

int gradePositionPnl(long long exact, long long given)
{
    const long long diff = given > exact ? given - exact : exact - given;
    if (diff == 0)
        return 2;
    const long long size = exact < 0 ? -exact : exact;
    return diff <= 2 || diff * 100 <= size * 5 ? 1 : 0;
}

std::string formatPnl(long long value)
{
    if (value == 0)
        return "$0";
    return (value > 0 ? "+" : kMinusSign) + dollars(value);
}

} // namespace qp
