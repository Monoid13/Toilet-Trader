#include "quantcore/battery.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <utility>

namespace qp {

const char* batteryPartName(BatteryPart part)
{
    switch (part) {
    case BatteryPart::Target: return "Target";
    case BatteryPart::Code: return "Code Match";
    case BatteryPart::Figure: return "Hidden Figure";
    case BatteryPart::Balloon: return "Balloon";
    case BatteryPart::Window: return "Window";
    }
    return "";
}

int batteryPartSeconds(BatteryPart part)
{
    switch (part) {
    case BatteryPart::Target: return 120;
    case BatteryPart::Code: return 75;
    case BatteryPart::Figure: return 120;
    case BatteryPart::Balloon: return 90;
    case BatteryPart::Window: return 45;
    }
    return 60;
}

// ---- Target ----

std::optional<int> targetCombine(int a, int b, char op)
{
    switch (op) {
    case '+': return a + b;
    case '-': return a - b >= 0 ? std::optional<int>(a - b) : std::nullopt;
    case '*': return a * b;
    case '/': return b != 0 && a % b == 0 ? std::optional<int>(a / b) : std::nullopt;
    default: return std::nullopt;
    }
}

namespace {

struct Term {
    int value;
    std::string text;
    bool compound; // needs brackets inside another step
};

const char* symbol(char op)
{
    switch (op) {
    case '+': return " + ";
    case '-': return " \xE2\x88\x92 ";
    case '*': return " \xC3\x97 ";
    default: return " \xC3\xB7 ";
    }
}

std::string wrap(const Term& t)
{
    return t.compound ? "(" + t.text + ")" : t.text;
}

// Every value reachable from these terms using all of them, with one expression for each.
void reach(const std::vector<Term>& terms, std::map<int, std::string>& out, int wanted, bool& found)
{
    if (found)
        return;
    if (terms.size() == 1) {
        if (wanted < 0 || terms[0].value == wanted) {
            out.emplace(terms[0].value, terms[0].text);
            if (wanted >= 0)
                found = true;
        }
        return;
    }
    for (std::size_t i = 0; i < terms.size(); ++i)
        for (std::size_t j = 0; j < terms.size(); ++j) {
            if (i == j)
                continue;
            std::vector<Term> rest;
            for (std::size_t k = 0; k < terms.size(); ++k)
                if (k != i && k != j)
                    rest.push_back(terms[k]);
            for (char op : {'+', '-', '*', '/'}) {
                // + and × don't care about order: try each pair once.
                if ((op == '+' || op == '*') && j < i)
                    continue;
                const auto v = targetCombine(terms[i].value, terms[j].value, op);
                if (!v || *v > 10000)
                    continue;
                rest.push_back({*v, wrap(terms[i]) + symbol(op) + wrap(terms[j]), true});
                reach(rest, out, wanted, found);
                rest.pop_back();
                if (found)
                    return;
            }
        }
}

std::vector<Term> asTerms(const std::vector<int>& numbers)
{
    std::vector<Term> terms;
    for (int n : numbers)
        terms.push_back({n, std::to_string(n), false});
    return terms;
}

} // namespace

std::optional<std::string> solveTarget(const std::vector<int>& numbers, int target)
{
    if (numbers.empty())
        return std::nullopt;
    std::map<int, std::string> out;
    bool found = false;
    reach(asTerms(numbers), out, target, found);
    const auto it = out.find(target);
    if (it == out.end())
        return std::nullopt;
    return it->second + " = " + std::to_string(target);
}

TargetPuzzle generateTargetPuzzle(Random& rng)
{
    for (;;) {
        TargetPuzzle p;
        for (int& n : p.numbers)
            n = rng.uniformInt(1, 12);
        const std::vector<int> numbers(p.numbers.begin(), p.numbers.end());
        std::map<int, std::string> all;
        bool found = false;
        reach(asTerms(numbers), all, -1, found);
        const int sum = numbers[0] + numbers[1] + numbers[2] + numbers[3];
        std::vector<int> targets;
        for (const auto& entry : all)
            if (entry.first >= 10 && entry.first <= 99 && entry.first != sum)
                targets.push_back(entry.first);
        if (targets.empty())
            continue;
        p.target = rng.pick(targets);
        p.solution = all.at(p.target) + " = " + std::to_string(p.target);
        return p;
    }
}

// ---- Code Match ----

namespace {

const std::string kCodeAlphabet = "ABCDEFGHJKLMNPQRSTUVWXYZ0123456789";

char lookAlike(Random& rng, char c)
{
    static const std::vector<std::pair<char, std::string>> twins = {
        {'S', "58"}, {'5', "S6"}, {'B', "8R"}, {'8', "B3"}, {'O', "0QD"}, {'0', "OD8"}, {'Z', "27"}, {'2', "Z7"},
        {'G', "6C"}, {'6', "G8"}, {'E', "FB"}, {'F', "EP"}, {'P', "RF"}, {'R', "PB"}, {'M', "NW"}, {'N', "MH"},
        {'U', "VW"}, {'V', "UY"}, {'W', "VM"}, {'Q', "O0"}, {'C', "GO"}, {'D', "0O"}, {'1', "7L"}, {'7', "1T"},
        {'T', "7Y"}, {'Y', "VT"}, {'K', "XH"}, {'X', "KY"}, {'H', "NK"}, {'A', "4R"}, {'4', "A9"}, {'9', "4G"},
        {'3', "8E"}, {'J', "U1"}, {'L', "1E"},
    };
    for (const auto& t : twins)
        if (t.first == c)
            return t.second[static_cast<std::size_t>(rng.uniformInt(0, static_cast<int>(t.second.size()) - 1))];
    return c == 'A' ? 'R' : 'A';
}

} // namespace

CodeItem generateCodeItem(Random& rng)
{
    CodeItem item;
    std::string code;
    for (int i = 0; i < 8; ++i) {
        if (i == 3) {
            code += '-';
            continue;
        }
        code += kCodeAlphabet[static_cast<std::size_t>(rng.uniformInt(0, static_cast<int>(kCodeAlphabet.size()) - 1))];
    }
    item.code = code;
    std::set<std::string> seen{code};
    std::vector<std::string> choices{code};
    while (choices.size() < 4) {
        std::string copy = code;
        int pos = rng.uniformInt(0, 7);
        if (pos == 3)
            continue;
        if (rng.chance(0.65)) {
            copy[static_cast<std::size_t>(pos)] = lookAlike(rng, copy[static_cast<std::size_t>(pos)]);
        } else {
            // Swap with the next character in the same block.
            const int next = pos + 1;
            if (next == 3 || next > 7)
                continue;
            std::swap(copy[static_cast<std::size_t>(pos)], copy[static_cast<std::size_t>(next)]);
        }
        if (seen.insert(copy).second)
            choices.push_back(copy);
    }
    rng.shuffle(choices.begin(), choices.end());
    item.choices = choices;
    item.correct = static_cast<int>(std::find(choices.begin(), choices.end(), code) - choices.begin());
    return item;
}

// ---- Hidden Figure ----

int figureMatches(const BatteryFigure& a, const BatteryFigure& b)
{
    return (a.shape == b.shape ? 1 : 0) + (a.colour == b.colour ? 1 : 0) + (a.fill == b.fill ? 1 : 0);
}

BatteryFigure randomFigure(Random& rng)
{
    BatteryFigure f;
    f.shape = rng.uniformInt(0, kFigureShapes - 1);
    f.colour = rng.uniformInt(0, kFigureColours - 1);
    f.fill = rng.uniformInt(0, kFigureFills - 1);
    return f;
}

int figurePoints(int guesses)
{
    return guesses <= 0 ? 0 : std::max(1, 7 - guesses);
}

// ---- Balloon ----

std::vector<int> generateBurstPoints(Random& rng, int count)
{
    std::vector<int> points;
    for (int i = 0; i < count; ++i)
        points.push_back(rng.uniformInt(1, kBalloonMaxBurst));
    return points;
}

// ---- Window ----

double windowSide(int level)
{
    return std::max(0.035, 0.32 * std::pow(0.9, std::max(0, level)));
}

int batteryPartScore(BatteryPart part, double raw)
{
    double score = 0.0;
    switch (part) {
    case BatteryPart::Target: score = 12.5 * raw; break;
    case BatteryPart::Code: score = 4.0 * raw; break;
    case BatteryPart::Figure: score = 100.0 * raw / 24.0; break;
    case BatteryPart::Balloon: score = 100.0 * raw / 64.0; break;
    case BatteryPart::Window: score = 2.5 * raw; break;
    }
    return static_cast<int>(std::lround(std::max(0.0, std::min(100.0, score))));
}

} // namespace qp
