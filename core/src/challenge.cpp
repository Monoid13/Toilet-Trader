#include "quantcore/challenge.hpp"

#include <algorithm>
#include <numeric>
#include <set>
#include <utility>

namespace qp {
namespace {

using std::to_string;

int choose(int n, int k)
{
    int ways = 1;
    for (int j = 1; j <= k; ++j)
        ways = ways * (n - j + 1) / j;
    return ways;
}

std::string fraction(int n, int d)
{
    const int g = std::gcd(n, d);
    return to_string(n / g) + "/" + to_string(d / g);
}

// Draw distractors from both sides of the correct count. For probabilities,
// all four use the same underlying sample space before simplification.
void choices(Random& rng, ChallengeQuestion& q, int answer, int total, bool probability)
{
    const int radius = std::clamp(total / 5, 3, 12);
    const int lo = std::max(1, answer - radius);
    const int hi = std::min(total - 1, answer + radius);
    std::vector<int> counts;
    for (int i = lo; i <= hi; ++i)
        if (i != answer)
            counts.push_back(i);
    rng.shuffle(counts.begin(), counts.end());
    counts.resize(3);
    q.correct = rng.uniformInt(0, 3);
    counts.insert(counts.begin() + q.correct, answer);
    for (int count : counts)
        q.choices.push_back(probability ? fraction(count, total) : to_string(count));
}

ChallengeQuestion routes(Random& rng, int slot)
{
    ChallengeQuestion q;
    q.kind = "Route Count";
    // Fixing the first step leaves at least a 2 by 3 rectangle. Its paths
    // still give enough distinct counts for four positive options.
    const bool fixed = slot == 2 || slot == 3;
    const int dx = fixed && rng.chance(0.5) ? 1 : 0, dy = fixed ? 1 - dx : 0;
    const int w = rng.uniformInt(fixed ? 3 : 2, 5), h = rng.uniformInt(fixed ? 3 : 2, 5);
    const int x = rng.uniformInt(1, w - 1), y = rng.uniformInt(1, h - 1);
    const bool avoid = slot == 1 || slot == 3 || (slot == 4 && rng.chance(0.5));
    q.prompt = "Walk " + to_string(w) + " steps east and " + to_string(h)
               + " north from (0, 0). ";
    if (fixed) {
        q.prompt += dx ? "Start east. " : "Start north. ";
        q.working = dx ? "Start counting at (1, 0). " : "Start counting at (0, 1). ";
    }
    q.prompt += std::string("How many paths ") + (avoid ? "avoid" : "visit") + " (" + to_string(x) + ", " + to_string(y)
               + ")? East increases x and north increases y.";
    const int first = choose(x + y - dx - dy, x - dx), second = choose(w + h - x - y, w - x);
    const int total = choose(w + h - dx - dy, w - dx);
    q.working += "Choose the east steps on each leg. Pick " + to_string(x - dx) + " of "
                 + to_string(x + y - dx - dy) + " before the point and " + to_string(w - x)
                 + " of " + to_string(w + h - x - y) + " after it. That gives " + to_string(first)
                 + " × " + to_string(second) + " = " + to_string(first * second) + " paths through it.";
    if (avoid)
        q.working += " Subtract these from the " + to_string(total) + " possible paths to get "
                     + to_string(total - first * second) + ".";
    choices(rng, q, avoid ? total - first * second : first * second, total, false);
    return q;
}

ChallengeQuestion samples(Random& rng, int slot)
{
    ChallengeQuestion q;
    q.kind = "Sample Space";
    const int n = rng.uniformInt(2, 3);
    const int red = rng.uniformInt(n, 8), blue = rng.uniformInt(n, 8);
    const int k = slot == 1 || slot == 2 ? rng.uniformInt(1, n - 1) : rng.uniformInt(0, n);
    const char* rule = slot == 1 ? "at least" : slot == 2 ? "at most" : slot == 3 ? "anything except" : "exactly";
    q.prompt = "From " + to_string(red) + " red and " + to_string(blue) + " blue tiles, draw "
               + to_string(n) + " uniformly without replacement. What is the probability of " + rule + " "
               + to_string(k) + " red?";
    const int total = choose(red + blue, n);
    const int lo = slot == 2 ? 0 : k, hi = slot == 1 ? n : k;
    int hits = 0;
    q.working = "Count red choices × blue choices, ignoring order. ";
    for (int i = lo; i <= hi; ++i) {
        const int a = choose(red, i), b = choose(blue, n - i);
        q.working += to_string(i) + " red: " + to_string(a) + " × " + to_string(b)
                     + " = " + to_string(a * b) + ". ";
        hits += a * b;
    }
    if (slot == 3) {
        q.working += "Exclude these from all subsets. ";
        hits = total - hits;
    }
    q.working += to_string(hits) + " of " + to_string(total) + " subsets qualify.";
    choices(rng, q, hits, total, true);
    return q;
}

ChallengeQuestion logic(Random& rng, int slot)
{
    ChallengeQuestion q;
    q.kind = "Logic Line";
    std::string order = "ABCD";
    rng.shuffle(order.begin(), order.end());
    // Connect each new letter to one already placed. Relative displacements
    // then determine all four positions up to a single translation.
    std::vector<int> pos{0, 1, 2, 3};
    rng.shuffle(pos.begin(), pos.end());
    std::vector<std::string> clues;
    for (int i = 1; i <= 3; ++i) {
        int a = pos[i], b = pos[rng.uniformInt(0, i - 1)];
        if (rng.chance(0.5))
            std::swap(a, b);
        const int gap = std::abs(a - b);
        clues.push_back(std::string(1, order[a]) + " is " + to_string(gap)
                        + (gap == 1 ? " place " : " places ") + (a < b ? "before " : "after ") + order[b] + ".");
    }
    rng.shuffle(clues.begin(), clues.end());
    const int target = rng.uniformInt(slot == 3 ? 1 : 0, slot == 2 ? 2 : 3);
    q.prompt = "Four runners finish without ties. " + clues[0] + " " + clues[1] + " " + clues[2];
    if (slot == 1 || slot == 4) {
        q.prompt += std::string(" What is the finishing position of ") + order[target] + "?";
        q.choices = {"1", "2", "3", "4"};
        q.correct = target;
    } else {
        if (slot == 2)
            q.prompt += std::string(" Who finishes immediately before ") + order[target + 1] + "?";
        else if (slot == 3)
            q.prompt += std::string(" Who finishes immediately after ") + order[target - 1] + "?";
        else
            q.prompt += " Who finishes in position " + to_string(target + 1) + "?";
        q.choices = {"A", "B", "C", "D"};
        q.correct = order[target] - 'A';
    }
    q.working = std::string("Use ") + order[pos[0]] + " as the reference. Link the clues to get offsets";
    for (int i = 1; i <= 3; ++i) {
        const int diff = pos[i] - pos[0];
        q.working += std::string(i == 1 ? " " : ", ") + order[pos[i]] + " " + (diff > 0 ? "+" : "") + to_string(diff);
    }
    q.working += ". From first to last: ";
    for (char c : order)
        q.working += std::string(1, c) + (c == order.back() ? "." : " → ");
    return q;
}

ChallengeQuestion maths(Random& rng, int slot)
{
    ChallengeQuestion q;
    q.kind = "Exact Maths";
    if (slot == 1 || (slot > 1 && rng.chance(0.5))) {
        const int pct = rng.uniformInt(2, 9) * 5, units = rng.uniformInt(7, 27);
        const int extra = rng.uniformInt(8, 45);
        const int part = pct / 5 * units;
        q.prompt = to_string(pct) + "% of " + to_string(20 * units) + ", plus " + to_string(extra) + " = ?";
        q.working = "Divide by 20 to get 5%: " + to_string(units) + ". Multiply by " + to_string(pct / 5)
                    + " to get " + to_string(part) + ". Add " + to_string(extra) + " for " + to_string(part + extra) + ".";
        choices(rng, q, part + extra, part + extra + 20, false);
        return q;
    }
    const int a = rng.uniformInt(12, 49), b = rng.uniformInt(4, 16);
    const int delta = rng.uniformInt(7, 38);
    const bool add = rng.chance(0.5);
    const int answer = a * b + (add ? delta : -delta);
    q.prompt = to_string(a) + " × " + to_string(b) + (add ? " + " : " − ") + to_string(delta) + " = ?";
    const int base = a / 10 * 10;
    q.working = "Split " + to_string(a) + " into " + to_string(base) + " and " + to_string(a - base)
                + ". The partial products sum to " + to_string(base * b) + " + " + to_string((a - base) * b)
                + " = " + to_string(a * b) + (add ? ". Add " : ". Subtract ") + to_string(delta) + ".";
    choices(rng, q, answer, answer + 20, false);
    return q;
}

ChallengeQuestion pattern(Random& rng, int slot)
{
    ChallengeQuestion q;
    q.kind = "Number Pattern";
    if (slot == 1 || (slot > 1 && rng.chance(0.5))) {
        const int up = rng.uniformInt(3, 12), down = rng.uniformInt(3, 12);
        int odd = rng.uniformInt(8, 27), even = rng.uniformInt(82, 110);
        const bool nextOdd = rng.chance(0.5);
        q.prompt = "Odd and even positions each have a constant step. What comes next?\n";
        for (int i = 0; i < 3; ++i) {
            q.prompt += (i ? ", " : "") + to_string(odd) + ", " + to_string(even);
            odd += up;
            even -= down;
        }
        if (!nextOdd)
            q.prompt += ", " + to_string(odd);
        const int answer = nextOdd ? odd : even;
        q.working = "Odd positions rise by " + to_string(up) + " and even positions fall by " + to_string(down)
                    + ". The next position is " + (nextOdd ? "odd: " + to_string(odd - up) + " + " + to_string(up)
                                                           : "even: " + to_string(even + down) + " − " + to_string(down))
                    + " = " + to_string(answer) + ".";
        choices(rng, q, answer, answer + 12, false);
        return q;
    }
    int a = rng.uniformInt(5, 18), b = -rng.uniformInt(2, 10);
    if (rng.chance(0.5))
        std::swap(a, b);
    int value = rng.uniformInt(32, 90);
    q.prompt = "Two fixed steps alternate. What comes next?\n" + to_string(value);
    const int steps = rng.uniformInt(4, 5);
    for (int i = 0; i < steps; ++i) {
        value += i % 2 ? b : a;
        q.prompt += ", " + to_string(value);
    }
    const int next = steps % 2 ? b : a;
    const int answer = value + next;
    q.working = "The differences repeat in pairs: " + to_string(a) + ", " + to_string(b)
                + ". Change " + to_string(value) + " by " + to_string(next) + ".";
    choices(rng, q, answer, answer + 12, false);
    return q;
}

ChallengeQuestion trace(Random& rng, int slot)
{
    ChallengeQuestion q;
    q.kind = "Code Trace";
    if (slot == 1 || (slot > 1 && rng.chance(0.5))) {
        const int threshold = rng.uniformInt(12, 28), add = rng.uniformInt(3, 9), sub = rng.uniformInt(4, 10);
        int value = rng.uniformInt(threshold - sub, threshold + add - 1);
        const int rounds = rng.uniformInt(4, 6);
        q.prompt = "Start at " + to_string(value) + ". Repeat " + to_string(rounds)
                   + " times: if below " + to_string(threshold) + ", add " + to_string(add) + ". Otherwise subtract "
                   + to_string(sub) + ". What is the final value?";
        q.working = "Compare before each update. At equality subtract: " + to_string(value);
        for (int i = 0; i < rounds; ++i) {
            value += value < threshold ? add : -sub;
            q.working += " → " + to_string(value);
        }
        choices(rng, q, value, value + 12, false);
        return q;
    }
    int x = rng.uniformInt(4, 19);
    const int n = rng.uniformInt(3, 5), add = rng.uniformInt(1, 6);
    q.prompt = "Set x = " + to_string(x) + ". Repeat " + to_string(n)
               + " times: if x is even, halve it. Otherwise set x to 2 × x + " + to_string(add)
               + ". What is the final x?";
    q.working = "Check parity again after each update: " + to_string(x);
    for (int i = 0; i < n; ++i) {
        x = x % 2 ? 2 * x + add : x / 2;
        q.working += " → " + to_string(x);
    }
    choices(rng, q, x, x + 12, false);
    return q;
}

ChallengeQuestion shift(Random& rng, int slot)
{
    ChallengeQuestion q;
    q.kind = "Data Shift";
    const int count = rng.uniformInt(4, 12), mean = rng.uniformInt(30, 80);
    const int delta = rng.uniformInt(1, 8) * (rng.chance(0.5) ? 1 : -1);
    if (slot == 1 || (slot > 1 && rng.chance(0.5))) {
        const int missing = mean + (count + 1) * std::abs(delta);
        const int answer = mean + std::abs(delta);
        q.prompt = "The mean of " + to_string(count) + " readings is " + to_string(mean)
                   + ". An extra reading of " + to_string(missing) + " was omitted. What is the mean including it?";
        q.working = "The omitted reading is " + to_string(missing - mean) + " above the old mean. Spread the excess over all "
                    + to_string(count + 1) + " readings to raise the mean by " + to_string(answer - mean)
                    + " to " + to_string(answer) + ".";
        choices(rng, q, answer, answer + 12, false);
        return q;
    }
    const int oldValue = rng.uniformInt(100, 116), newValue = oldValue + count * delta;
    q.prompt = "The mean of " + to_string(count) + " readings is " + to_string(mean)
               + ". One reading was recorded as " + to_string(oldValue) + " but should be "
               + to_string(newValue) + ". What is the corrected mean?";
    q.working = "The total changes by " + to_string(newValue - oldValue) + ". Divide by "
                + to_string(count) + " to get the change in the mean: " + to_string(delta) + ".";
    choices(rng, q, mean + delta, mean + delta + 12, false);
    return q;
}

} // namespace

std::vector<ChallengeQuestion> challengePaper(Random& rng, const std::string& mode)
{
    using Generator = ChallengeQuestion (*)(Random&, int);
    struct Plan {
        const char* key;
        Generator first, second;
    };
    static constexpr Plan plans[] = {
        {"routes", routes, routes}, {"samples", samples, samples}, {"logic", logic, logic},
        {"maths", maths, maths}, {"pattern", pattern, pattern}, {"trace", trace, trace}, {"shift", shift, shift},
        {"imc", routes, logic}, {"sig", samples, routes}, {"drw", logic, samples},
        {"optiver", samples, maths}, {"jane", samples, logic}, {"citadel", samples, shift},
        {"hrt", trace, logic}, {"jump", trace, routes}, {"twosigma", shift, samples},
        {"akuna", pattern, maths}, {"flow", maths, pattern}, {"maven", maths, samples},
        {"xtx", shift, trace}, {"fiverings", trace, shift}, {"deshaw", logic, trace}
    };
    const auto plan = std::find_if(std::begin(plans), std::end(plans), [&](const Plan& p) { return p.key == mode; });
    if (plan == std::end(plans))
        return {};
    std::vector<ChallengeQuestion> paper;
    std::set<std::string> seen;
    while (paper.size() < 10) {
        const int slot = static_cast<int>(paper.size() % 5);
        auto q = (paper.size() < 5 ? plan->first : plan->second)(rng, slot);
        if (seen.insert(q.prompt).second)
            paper.push_back(std::move(q));
    }
    // Keep each block's topic and variety, without giving away the template by position.
    rng.shuffle(paper.begin(), paper.begin() + 5);
    rng.shuffle(paper.begin() + 5, paper.end());
    return paper;
}

} // namespace qp
