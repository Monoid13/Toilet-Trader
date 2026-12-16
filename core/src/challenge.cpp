#include "quantcore/challenge.hpp"

#include "quantcore/eighty.hpp"
#include "quantcore/sequences.hpp"

#include <algorithm>
#include <numeric>
#include <set>
#include <stdexcept>
#include <utility>

namespace qp {
namespace {

using std::to_string;

int choose(int n, int k)
{
    if (k < 0 || k > n)
        return 0;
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

// Prefer plausible mistakes (a missed step, wrong denominator, etc.). Fill any
// gaps with nearby counts. Equal counts always reduce to equal probabilities.
void choices(Random& rng, ChallengeQuestion& q, int answer, int total, bool probability,
             std::vector<int> preferred = {})
{
    if (answer <= 0 || answer >= total || total < 5)
        throw std::logic_error("Invalid challenge answer range");
    // Pick the answer's rank as well as its button. Picking only common
    // errors made the largest fraction correct in most complement questions.
    const int lower = rng.uniformInt(std::max(0, 3 - (total - 1 - answer)), std::min(3, answer - 1));
    int below = lower, above = 3 - lower;
    std::vector<int> counts;
    auto offer = [&](int value) {
        if (value <= 0 || value >= total || value == answer)
            return;
        int& quota = value < answer ? below : above;
        if (quota && std::find(counts.begin(), counts.end(), value) == counts.end()) {
            counts.push_back(value);
            --quota;
        }
    };
    rng.shuffle(preferred.begin(), preferred.end());
    for (int value : preferred)
        offer(value);
    const int radius = std::clamp(total / 5, 3, 12);
    const int lo = std::max(1, answer - radius);
    const int hi = std::min(total - 1, answer + radius);
    if (counts.size() < 3) {
        std::vector<int> nearby;
        for (int i = lo; i <= hi; ++i)
            nearby.push_back(i);
        rng.shuffle(nearby.begin(), nearby.end());
        for (int value : nearby)
            offer(value);
    }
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
    const int minimum = slot == 0 ? 2 : slot < 3 ? 3 : 4;
    const int maximum = slot < 3 ? 4 : 5;
    const int w = rng.uniformInt(minimum, maximum), h = rng.uniformInt(minimum, maximum);
    const bool dual = slot == 4;
    const int x = rng.uniformInt(1 + dx, w - (dual ? 2 : 1));
    const int y = rng.uniformInt(1 + dy, h - (dual ? 2 : 1));
    const bool avoid = slot == 1 || slot == 3;
    q.prompt = "Walk " + to_string(w) + " steps east and " + to_string(h)
               + " north from (0, 0). ";
    if (fixed) {
        q.prompt += dx ? "Start east. " : "Start north. ";
        q.working = dx ? "Start counting at (1, 0). " : "Start counting at (0, 1). ";
    }
    q.prompt += std::string("How many paths ") + (avoid ? "avoid" : "visit") + " (" + to_string(x) + ", " + to_string(y) + ")";
    const int first = choose(x + y - dx - dy, x - dx), second = choose(w + h - x - y, w - x);
    const int total = choose(w + h - dx - dy, w - dx);
    q.working += "Choose the east steps on each leg. Pick " + to_string(x - dx) + " of "
                 + to_string(x + y - dx - dy) + " before the point and " + to_string(w - x)
                 + " of " + to_string(w + h - x - y) + " after it. That gives " + to_string(first)
                 + " × " + to_string(second) + " = " + to_string(first * second) + " paths through it.";
    int answer = first * second;
    std::vector<int> mistakes{first + second, total - first * second};
    if (dual) {
        const int u = rng.uniformInt(x + 1, w - 1), v = rng.uniformInt(y + 1, h - 1);
        q.prompt += " and avoid (" + to_string(u) + ", " + to_string(v) + ")";
        const int between = choose(u - x + v - y, u - x), last = choose(w - u + h - v, w - u);
        const int both = first * between * last;
        mistakes = {both, first * second, first * (second - last), first * (second - between)};
        answer -= both;
        q.working += " Of these, " + to_string(first) + " × " + to_string(between) + " × "
                     + to_string(last) + " = " + to_string(both)
                     + " also visit the forbidden point. Subtract them to leave " + to_string(answer) + ".";
    } else if (avoid) {
        mistakes = {first * second, total - first - second, total - second, total - first};
        answer = total - answer;
        q.working += " Subtract these from the " + to_string(total) + " possible paths to get "
                     + to_string(answer) + ".";
    }
    q.prompt += "? East increases x and north increases y.";
    choices(rng, q, answer, total, false, mistakes);
    return q;
}

ChallengeQuestion samples(Random& rng, int slot)
{
    ChallengeQuestion q;
    q.kind = "Sample Space";
    const int n = slot == 0 ? 2 : slot < 3 ? 3 : 4;
    const int red = rng.uniformInt(n, 8), blue = rng.uniformInt(n, 8);
    const bool conditional = slot == 4;
    const int k = slot == 0 ? rng.uniformInt(0, n) : rng.uniformInt(1, n - 1);
    const char* rule = slot == 1 ? "at least" : slot == 2 ? "at most" : slot == 3 ? "anything except" : "exactly";
    q.prompt = "From " + to_string(red) + " red and " + to_string(blue) + " blue tiles, draw "
               + to_string(n) + " uniformly without replacement. ";
    int total = choose(red + blue, n);
    if (conditional) {
        q.prompt += "Given at least one tile is red, what is the probability of ";
        const int allBlue = choose(blue, n);
        q.working = "There are " + to_string(total) + " unordered draws. Remove the "
                    + to_string(allBlue) + " all-blue draws from the denominator. ";
        total -= allBlue;
    } else {
        q.prompt += "What is the probability of ";
    }
    q.prompt += std::string(rule) + " " + to_string(k) + " red?";
    const int lo = slot == 2 ? 0 : k, hi = slot == 1 ? n : k;
    int hits = 0;
    q.working += "Count red choices × blue choices, ignoring order. ";
    for (int i = lo; i <= hi; ++i) {
        const int a = choose(red, i), b = choose(blue, n - i);
        q.working += to_string(i) + " red and " + to_string(n - i) + " blue gives " + to_string(a) + " × " + to_string(b)
                     + " = " + to_string(a * b) + ". ";
        hits += a * b;
    }
    if (slot == 3) {
        q.working += "Exclude these from all subsets. ";
        hits = total - hits;
    }
    q.working += "Probability = " + to_string(hits) + " / " + to_string(total);
    if (std::gcd(hits, total) > 1)
        q.working += " = " + fraction(hits, total);
    q.working += ".";
    const int exact = choose(red, k) * choose(blue, n - k);
    choices(rng, q, hits, total, true, {total - hits, exact, total - exact, hits - exact,
                                       choose(red, k + 1) * choose(blue, n - k - 1)});
    return q;
}

// Offer four equally spaced estimates. Keep the exact value well away from
// midpoints, and allow any answer rank without an impossible alternative.
bool nearest(Random& rng, ChallengeQuestion& q, int numerator, int denominator,
             int lo, int hi, int step, const std::string& unit)
{
    const int scale = step * denominator;
    const int rounded = (numerator + scale / 2) / scale * step;
    const int error = std::abs(numerator - rounded * denominator);
    if (rounded - 3 * step <= lo || rounded + 3 * step >= hi
        || error == 0 || 3 * error > scale)
        return false;
    const int rank = rng.uniformInt(0, 3);
    for (int i = 0; i < 4; ++i)
        q.choices.push_back(to_string(rounded + (i - rank) * step) + unit);
    rng.shuffle(q.choices.begin(), q.choices.end());
    const std::string answer = to_string(rounded) + unit;
    q.correct = static_cast<int>(std::find(q.choices.begin(), q.choices.end(), answer) - q.choices.begin());
    const int tenths = (10 * numerator + denominator / 2) / denominator;
    q.working += "That is about " + to_string(tenths / 10) + "." + to_string(tenths % 10) + unit
                 + ". The closest choice is " + answer + ".";
    return true;
}

ChallengeQuestion estimateDraw(Random& rng, int slot)
{
    const bool three = slot == 3;
    const int n = three ? 3 : 2;
    ChallengeQuestion q;
    q.kind = "Sample Space";
    do {
        const int red = rng.uniformInt(2, 11), blue = rng.uniformInt(3, 11);
        const int all = choose(red + blue, n);
        const int none = choose(blue, n);
        const int twoRed = choose(red, 2) * blue;
        const int allRed = choose(red, 3);
        const int hits = three ? twoRed + allRed : all - none;
        q.prompt = "From " + to_string(red) + " red and " + to_string(blue) + " blue tiles, draw "
                   + to_string(n) + " uniformly without replacement. Which percentage is closest to the chance of "
                   + (three ? "at least 2 red?" : "at least 1 red?");
        q.working = three
            ? "Count " + to_string(choose(red, 2)) + " red pairs × " + to_string(blue) + " blue choices, then add "
              + to_string(allRed) + " all-red triples. "
            : "Exclude the " + to_string(none) + " all-blue pairs from " + to_string(all) + " possible pairs. ";
        q.working += "Convert " + to_string(hits) + "/" + to_string(all) + " to a percentage. ";
        if (nearest(rng, q, 100 * hits, all, 0, 100, 5, "%"))
            return q;
    } while (true);
}

ChallengeQuestion estimateMean(Random& rng, int slot)
{
    ChallengeQuestion q;
    q.kind = "Data Shift";
    const bool three = slot == 3;
    do {
        const int a = rng.uniformInt(9, 39), b = rng.uniformInt(9, 39);
        const int c = three ? rng.uniformInt(8, 24) : 0;
        const int low = rng.uniformInt(18, 39), high = rng.uniformInt(76, 97);
        const int middle = rng.uniformInt(40, 75);
        if (std::abs(a - b) < 5)
            continue;
        const int total = a * low + b * high + c * middle;
        const int count = a + b + c;
        q.prompt = to_string(a) + " readings average " + to_string(low) + ", " + to_string(b) + " average "
                   + to_string(high) + (three ? ", and " + to_string(c) + " average " + to_string(middle) : "")
                   + ". Which estimate is closest to the overall mean?";
        q.working = "Weight each mean by its group size. (" + to_string(a) + " × " + to_string(low)
                    + " + " + to_string(b) + " × " + to_string(high)
                    + (three ? " + " + to_string(c) + " × " + to_string(middle) : "")
                    + ") ÷ " + to_string(count) + " = " + to_string(total) + "/" + to_string(count) + ". ";
        if (nearest(rng, q, total, count, low, high, three ? 3 : 5, ""))
            return q;
    } while (true);
}

ChallengeQuestion logic(Random& rng, int slot)
{
    ChallengeQuestion q;
    q.kind = "Logic Line";
    const int count = slot < 3 ? 4 : slot + 2;
    std::string order = std::string("ABCDEF").substr(0, count);
    rng.shuffle(order.begin(), order.end());
    // Each clue links consecutive members of a chain. Harder chains
    // double back without a single gap spanning the whole finishing order.
    std::vector<int> pos(count);
    std::iota(pos.begin(), pos.end(), 0);
    if (slot > 0) {
        const int limit = count / 2;
        // Pick the requested rank or gap first so chain shape cannot bias it.
        const int gap = slot == 3 ? rng.uniformInt(1, 4) : 0;
        if (!gap)
            std::swap(pos.front(), pos[rng.uniformInt(0, count - 1)]);
        do {
            rng.shuffle(pos.begin() + (gap ? 0 : 1), pos.end());
        } while (std::adjacent_find(pos.begin(), pos.end(), [limit](int a, int b) {
                     return std::abs(a - b) > limit;
                 }) != pos.end()
                 || std::is_sorted(pos.begin(), pos.end()) || std::is_sorted(pos.rbegin(), pos.rend())
                 || (gap && std::abs(pos.front() - pos.back()) != gap));
    }
    std::vector<std::string> clues;
    for (int i = 1; i < count; ++i) {
        int a = pos[i], b = pos[i - 1];
        if (rng.chance(0.5))
            std::swap(a, b);
        const int gap = std::abs(a - b);
        clues.push_back(std::string(1, order[a]) + " is " + to_string(gap)
                        + (gap == 1 ? " place " : " places ") + (a < b ? "before " : "after ") + order[b] + ".");
    }
    rng.shuffle(clues.begin(), clues.end());
    const int target = pos.front();
    q.prompt = to_string(count) + " runners finish without ties.";
    for (const auto& clue : clues)
        q.prompt += " " + clue;
    if (slot == 1 || slot == 4) {
        q.prompt += std::string(" What is the finishing position of ") + order[target] + "?";
        std::vector<int> ranks;
        for (int i = 0; i < count; ++i)
            if (i != target)
                ranks.push_back(i);
        rng.shuffle(ranks.begin(), ranks.end());
        ranks.resize(3);
        ranks.push_back(target);
        std::sort(ranks.begin(), ranks.end());
        for (int i : ranks) {
            if (i == target)
                q.correct = static_cast<int>(q.choices.size());
            q.choices.push_back(to_string(i + 1));
        }
    } else if (slot == 3) {
        q.prompt += std::string(" How many runners finish between ") + order[target] + " and " + order[pos.back()] + "?";
        q.choices = {"0", "1", "2", "3"};
        q.correct = std::abs(target - pos.back()) - 1;
    } else {
        const int index = slot == 2 ? target : rng.uniformInt(0, 3);
        if (slot == 2)
            q.prompt += " Counting from last as 1, who is number " + to_string(count - index) + "?";
        else
            q.prompt += " Who finishes in position " + to_string(index + 1) + "?";
        q.choices = {"A", "B", "C", "D"};
        q.correct = order[index] - 'A';
    }
    q.working = std::string("Set ") + order[pos[0]] + " to 0. Add for later and subtract for earlier to get";
    for (int i = 1; i < count; ++i) {
        const int diff = pos[i] - pos[0];
        q.working += std::string(i == 1 ? " " : ", ") + order[pos[i]] + " " + (diff > 0 ? "+" : "") + to_string(diff);
    }
    q.working += ". From first to last: ";
    for (char c : order)
        q.working += std::string(1, c) + (c == order.back() ? "." : " → ");
    if (slot == 3)
        q.working += " Subtract one from the gap of " + to_string(q.correct + 1) + " to exclude the endpoints.";
    if (slot == 2)
        q.working += " Count from the right to get " + q.choices[q.correct] + ".";
    return q;
}

ChallengeQuestion maths(Random& rng, int slot)
{
    ChallengeQuestion q;
    q.kind = "Exact Maths";
    if (slot >= 3) {
        // Use friendly fractions: one tenth, fifth, quarter or half.
        const int divisors[] = {10, 5, 4, 2};
        const int divisor = divisors[rng.uniformInt(0, 3)];
        const int part = rng.uniformInt(6, 18);
        const int extra = slot == 4 ? rng.uniformInt(3, 14) : 0;
        const int answer = part * divisor;
        q.prompt = "After a " + to_string(100 / divisor) + "% increase"
                   + (extra ? " followed by adding " + to_string(extra) : "")
                   + ", the result is " + to_string(answer + part + extra) + ". Original value?";
        q.working = extra ? "Subtract " + to_string(extra) + " to get " + to_string(answer + part) + ". " : "";
        q.working += "The increase adds one part to " + to_string(divisor) + " equal parts. Divide "
                     + to_string(answer + part) + " by " + to_string(divisor + 1) + " to get " + to_string(part)
                     + " per part. The original was " + to_string(answer) + ".";
        choices(rng, q, answer, answer + 100, false,
                {answer - divisor, answer + divisor, answer - 2 * divisor, answer + 2 * divisor,
                 answer - 3 * divisor, answer + 3 * divisor,
                 (part + extra) * divisor});
        return q;
    }
    if (slot == 2) {
        const int pct = rng.uniformInt(2, 8) * 5, units = rng.uniformInt(6, 16);
        const int extra = rng.uniformInt(5, 24);
        const int part = pct / 5 * units;
        q.prompt = to_string(pct) + "% of " + to_string(20 * units) + ", plus " + to_string(extra) + " = ?";
        q.working = "Divide by 20 to get 5%: " + to_string(units) + ". Multiply by " + to_string(pct / 5)
                    + " to get " + to_string(part) + ". Add " + to_string(extra) + " for " + to_string(part + extra) + ".";
        choices(rng, q, part + extra, part + extra + 20, false);
        return q;
    }
    const int a = slot == 0 ? rng.uniformInt(5, 11) : rng.uniformInt(12, 29);
    const int b = rng.uniformInt(4, 9), delta = rng.uniformInt(3, slot == 0 ? 9 : 21);
    const bool add = rng.chance(0.5);
    const int answer = a * b + (add ? delta : -delta);
    q.prompt = to_string(a) + " × " + to_string(b) + (add ? " + " : " − ") + to_string(delta) + " = ?";
    const int base = slot == 0 ? 5 : a / 10 * 10;
    q.working = to_string(a) + " × " + to_string(b);
    if (a != base && slot > 0)
        q.working += " = " + to_string(base * b) + " + " + to_string((a - base) * b);
    q.working += " = " + to_string(a * b) + (add ? ". Add " : ". Subtract ") + to_string(delta)
                 + " to get " + to_string(answer) + ".";
    choices(rng, q, answer, answer + 20, false);
    return q;
}

ChallengeQuestion pattern(Random& rng, int slot)
{
    ChallengeQuestion q;
    q.kind = "Number Pattern";
    if (slot >= 3) {
        const int growth = rng.uniformInt(1, 3);
        const int a = rng.uniformInt(2, 6), b = rng.uniformInt(2, 6);
        const bool nextOdd = rng.chance(0.5);
        int odd = rng.uniformInt(4, 16), even = rng.uniformInt(86, 99);
        q.prompt = "Odd positions rise, even ones fall. Each step size grows by "
                   + (slot == 3 ? to_string(growth) : std::string("a constant")) + ". Next?\n";
        for (int i = 0; i < 3; ++i) {
            q.prompt += (i ? ", " : "") + to_string(odd) + ", " + to_string(even);
            odd += a + i * growth;
            even -= b + i * growth;
        }
        if (!nextOdd)
            q.prompt += ", " + to_string(odd);
        const int answer = nextOdd ? odd : even;
        const int step = nextOdd ? a : b;
        const int last = nextOdd ? odd - step - 2 * growth : even + step + 2 * growth;
        q.working = std::string(nextOdd ? "Odd positions rise" : "Even positions fall") + " by " + to_string(step)
                    + ", then " + to_string(step + growth) + ", then " + to_string(step + 2 * growth)
                    + ". So " + to_string(last) + (nextOdd ? " + " : " − ") + to_string(step + 2 * growth)
                    + " = " + to_string(answer) + ".";
        choices(rng, q, answer, answer + 12, false,
                {answer - growth, answer + growth, answer - 2 * growth, answer + 2 * growth,
                 answer - 3 * growth, answer + 3 * growth});
        return q;
    }
    if (slot == 2) {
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
    int a = rng.uniformInt(slot == 0 ? 3 : 11, slot == 0 ? 8 : 18), b = -rng.uniformInt(2, slot == 0 ? 6 : 10);
    if (a == -b)
        ++a;
    if (rng.chance(0.5))
        std::swap(a, b);
    int value = rng.uniformInt(32, 90);
    q.prompt = "Two fixed steps alternate. What comes next?\n" + to_string(value);
    const int steps = slot == 0 ? 4 : 5;
    for (int i = 0; i < steps; ++i) {
        value += i % 2 ? b : a;
        q.prompt += ", " + to_string(value);
    }
    const int next = steps % 2 ? b : a;
    const int answer = value + next;
    q.working = "The differences repeat in pairs: " + to_string(a) + ", " + to_string(b)
                + ". Change " + to_string(value) + " by " + to_string(next) + " to get " + to_string(answer) + ".";
    choices(rng, q, answer, answer + 12, false);
    return q;
}

ChallengeQuestion trace(Random& rng, int slot)
{
    ChallengeQuestion q;
    q.kind = "Code Trace";
    if (slot >= 3) {
        // Coprime step counts keep the cycle length exactly four or five.
        const int period = slot + 1;
        const int scale = rng.uniformInt(2, 5);
        const int rise = slot == 3 ? (rng.chance(0.5) ? 1 : 3) : (rng.chance(0.5) ? 2 : 3);
        const int add = rise * scale, sub = (period - rise) * scale;
        const int threshold = rng.uniformInt(19, 36);
        int value = rng.uniformInt(threshold - sub, threshold + add - 1);
        const int rounds = rng.uniformInt(3 * period, 9 * period - 1);
        q.prompt = "Start at " + to_string(value) + ". Repeat " + to_string(rounds)
                   + " times: if below " + to_string(threshold) + ", add " + to_string(add) + ". Otherwise subtract "
                   + to_string(sub) + ". What is the final value?";
        std::vector<int> cycle;
        q.working = "One cycle: " + to_string(value);
        for (int i = 0; i < period; ++i) {
            cycle.push_back(value);
            value += value < threshold ? add : -sub;
            q.working += " → " + to_string(value);
        }
        const int answer = cycle[rounds % period];
        q.working += ". After " + to_string(rounds / period) + " full cycles, advance "
                     + to_string(rounds % period) + " more to reach " + to_string(answer) + ".";
        // Every alternative is a reachable state, one of the other steps in the cycle.
        if (cycle.size() == 5) {
            int remove = rng.uniformInt(0, 3);
            if (remove >= rounds % period)
                ++remove;
            cycle.erase(cycle.begin() + remove);
        }
        rng.shuffle(cycle.begin(), cycle.end());
        for (int state : cycle) {
            if (state == answer)
                q.correct = static_cast<int>(q.choices.size());
            q.choices.push_back(to_string(state));
        }
        return q;
    }
    if (slot == 1) {
        const int threshold = rng.uniformInt(12, 28), add = rng.uniformInt(3, 9), sub = rng.uniformInt(4, 10);
        int value = rng.uniformInt(threshold - sub, threshold + add - 1);
        const int rounds = rng.uniformInt(4, 5);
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
    int x = rng.uniformInt(4, slot == 0 ? 12 : 19);
    const int n = slot == 0 ? 2 : 5, add = 2 * rng.uniformInt(1, 3);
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
    const int count = rng.uniformInt(4, slot == 0 ? 6 : 10), mean = rng.uniformInt(30, 80);
    const int delta = rng.uniformInt(1, slot == 0 ? 3 : 6) * (rng.chance(0.5) ? 1 : -1);
    if (slot >= 3) {
        const int oldValue = rng.uniformInt(41, 70);
        const int change = mean + (count + 1) * delta > 14 ? delta : -delta;
        const int correction = rng.uniformInt(3, 14) * (change > 0 ? -1 : 1);
        const int replacement = oldValue + correction;
        const int omitted = mean + (count + 1) * change - correction;
        const int finalMean = mean + change;
        q.prompt = "The mean of " + to_string(count) + " readings is " + to_string(mean) + ". Replace "
                   + to_string(oldValue) + " with " + to_string(replacement)
                   + (slot == 3 ? " and add a reading of " + to_string(omitted) + ". New mean?"
                                : " and add a reading to get a mean of " + to_string(finalMean) + ". What reading was added?");
        const int answer = slot == 3 ? finalMean : omitted;
        const int corrected = count * mean + correction;
        q.working = "Corrected total: " + to_string(count * mean) + " − " + to_string(oldValue) + " + "
                    + to_string(replacement) + " = " + to_string(corrected) + ". ";
        if (slot == 3)
            q.working += "Add " + to_string(omitted) + " and divide by " + to_string(count + 1) + " to get " + to_string(answer) + ".";
        else
            q.working += "The new total is " + to_string(count + 1) + " × " + to_string(finalMean) + " = "
                         + to_string(corrected + omitted) + ". The difference is " + to_string(answer) + ".";
        const int gap = slot == 3 ? 1 : std::abs(correction);
        choices(rng, q, answer, answer + 32, false,
                {answer + gap, answer - gap, answer + 2 * gap, answer - 2 * gap, answer + 1, answer - 1});
        return q;
    }
    if (slot == 2) {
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
    const int oldValue = slot == 0 ? 50 : rng.uniformInt(70, 104), newValue = oldValue + count * delta;
    q.prompt = "The mean of " + to_string(count) + " readings is " + to_string(mean)
               + ". One reading was recorded as " + to_string(oldValue) + " but should be "
               + to_string(newValue) + ". What is the corrected mean?";
    q.working = "The total changes by " + to_string(newValue - oldValue) + ". Divide by "
                + to_string(count) + " to get the change in the mean: " + to_string(delta)
                + ". The new mean is " + to_string(mean + delta) + ".";
    choices(rng, q, mean + delta, mean + delta + 12, false);
    return q;
}

ChallengeQuestion algorithms(Random& rng, int slot)
{
    ChallengeQuestion q;
    q.kind = "Algorithms";
    const int n = 6 + slot;
    auto list = [](const std::vector<int>& values) {
        std::string text;
        for (int x : values)
            text += (text.empty() ? "" : ", ") + to_string(x);
        return "[" + text + "]";
    };

    // Reject trivial instances such as a single matching pair or a maximum
    // subarray consisting of the entire input.
    for (;;) {
        std::vector<int> a(n), trace;
        for (int& x : a)
            x = slot == 2 || slot == 4 ? rng.uniformInt(-4, 5) : rng.uniformInt(1, 9);
        int answer = 0;
        q.prompt = list(a) + "\n";
        if (slot == 0) {
            const int width = rng.uniformInt(2, 3);
            q.prompt += "What is the largest sum of exactly " + to_string(width) + " consecutive entries?";
            int sum = std::accumulate(a.begin(), a.begin() + width, 0);
            trace.push_back(sum);
            for (int i = width; i < n; ++i) {
                sum += a[i] - a[i - width];
                trace.push_back(sum);
            }
            answer = *std::max_element(trace.begin(), trace.end());
            q.working = "Subtract the outgoing entry and add the incoming one. Window sums are " + list(trace) + ".";
        } else if (slot == 1) {
            const int target = rng.uniformInt(7, 13);
            q.prompt += "How many pairs of indices i < j have entries that sum to " + to_string(target)
                        + "? Count repeated values at different indices separately.";
            std::vector<int> seen(14);
            for (int x : a) {
                const int matches = target > x ? seen[target - x] : 0;
                trace.push_back(matches);
                answer += matches;
                ++seen[x];
            }
            q.working = "For each entry x, count earlier copies of " + to_string(target)
                        + " − x. The counts are " + list(trace) + ". Add them once each.";
        } else if (slot == 2) {
            q.prompt += "What is the largest sum of a nonempty contiguous block of any length?";
            int bestEnding = 0;
            for (int x : a) {
                bestEnding = x + std::max(0, bestEnding);
                trace.push_back(bestEnding);
            }
            answer = *std::max_element(trace.begin(), trace.end());
            if (answer <= *std::max_element(a.begin(), a.end()) || answer == std::accumulate(a.begin(), a.end(), 0))
                continue;
            q.working = "Drop a negative running sum before adding the next entry. The best sums ending at each "
                        "position are " + list(trace) + ". Take the largest.";
        } else if (slot == 3) {
            q.prompt += "How long is the longest strictly increasing subsequence? You may skip entries but keep their order.";
            std::vector<int> tails;
            for (int x : a) {
                auto it = std::lower_bound(tails.begin(), tails.end(), x);
                trace.push_back(static_cast<int>(it - tails.begin()) + 1);
                if (it == tails.end())
                    tails.push_back(x);
                else
                    *it = x;
            }
            answer = static_cast<int>(tails.size());
            q.working = "At each entry, add 1 to the best length ending at a smaller earlier entry, starting "
                        "at 1 if none exists. The lengths are " + list(trace) + ". Take the largest.";
        } else {
            const int target = rng.uniformInt(0, 5);
            q.prompt += "How many nonempty contiguous blocks sum to " + to_string(target)
                        + "? Count overlaps and different starting positions separately.";
            // Prefix sums lie in [-4n, 5n]. Leave room for subtracting the target.
            const int offset = 4 * n + target;
            std::vector<int> seen(offset + 5 * n + 1);
            int sum = 0;
            ++seen[offset];
            trace.push_back(0);
            for (int x : a) {
                sum += x;
                answer += seen[offset + sum - target];
                ++seen[offset + sum];
                trace.push_back(sum);
            }
            q.working = "Include the empty prefix. Running totals are " + list(trace)
                        + ". For each total s, count earlier totals equal to s − " + to_string(target)
                        + ". Every matching pair gives one block.";
        }
        if (answer < 3)
            continue;
        q.working += " Answer: " + to_string(answer) + ".";
        const int limit = slot == 3 ? n + 1 : answer + 8;
        choices(rng, q, answer, limit, false, {answer - 1, answer + 1, answer - 2, answer + 2});
        return q;
    }
}

ChallengeQuestion inference(Random& rng, int slot)
{
    ChallengeQuestion q;
    q.kind = "Inference";
    // Use tenths so every percentage converts to a small whole-number count.
    const auto pct = [](int n) { return to_string(10 * n) + "%"; };
    const int a = rng.uniformInt(6, 9), b = rng.uniformInt(1, 4);
    if (slot == 0) {
        const int batches = rng.uniformInt(3, 24), rate = rng.chance(0.5) ? a : b;
        const int expected = batches * rate;
        q.prompt = "Each of " + to_string(10 * batches) + " requests has a " + pct(rate)
                   + " chance of a reply. How many replies do you expect?";
        q.working = "Expect " + to_string(rate) + " replies per ten requests. Multiply by "
                    + to_string(batches) + " to get " + to_string(expected) + ".";
        choices(rng, q, expected, 10 * batches, false, {expected - rate, expected + rate, 10 * batches - expected});
    } else if (slot == 1) {
        const int x = rng.uniformInt(2, 8), y = rng.uniformInt(9, 16);
        const int passed = x * a + y * b, total = 10 * (x + y);
        q.prompt = "Group A has " + to_string(10 * x) + " students and group B has " + to_string(10 * y)
                   + ". In A, " + pct(a) + " passed. In B, " + pct(b) + " passed. What fraction of all students passed?";
        q.working = "Pool the counts: " + to_string(x * a) + " from A plus " + to_string(y * b)
                    + " from B out of " + to_string(total) + " students gives " + fraction(passed, total) + ".";
        choices(rng, q, passed, total, true, {x * a, y * b, y * a + x * b, total - passed});
    } else if (slot == 2) {
        const bool one = rng.chance(0.5);
        const int onlyA = a * (10 - b), onlyB = b * (10 - a), both = a * b;
        const int answer = onlyA + onlyB + (one ? 0 : both);
        q.prompt = "Two independent sensors trigger with probabilities " + pct(a) + " and " + pct(b)
                   + ". What is the probability that " + (one ? "exactly one triggers?" : "at least one triggers?");
        q.working = "Per 100 trials, expect " + to_string(onlyA) + " with only A, " + to_string(onlyB)
                    + " with only B and " + to_string(both) + " with both. "
                    + (one ? "Exclude" : "Include") + " the overlap to get " + fraction(answer, 100) + ".";
        choices(rng, q, answer, 100, true, {both, onlyA, onlyB, onlyA + onlyB, onlyA + onlyB + both, 100 - answer});
    } else {
        const int prior = rng.uniformInt(1, 6);
        const bool twice = slot == 4;
        const bool flag = rng.chance(0.5);
        q.prompt = pct(prior) + " of messages are spam. A filter flags " + pct(a) + " of spam and " + pct(b)
                   + " of other messages. ";
        if (twice)
            q.prompt += "Two such filters act independently given the true class. ";
        q.prompt += std::string("What is the probability of spam given ")
                    + (twice ? (flag ? "two flags?" : "a flag then no flag?") : (flag ? "a flag?" : "no flag?"));
        const int spam = prior * (twice ? a : 1);
        const int other = (10 - prior) * (twice ? b : 1);
        const int hit = spam * (flag ? a : 10 - a), miss = other * (flag ? b : 10 - b);
        q.working = "Start with " + to_string(10 * prior) + " spam and " + to_string(100 - 10 * prior) + " other messages per 100. ";
        if (twice)
            q.working += "The first flag leaves " + to_string(spam) + " spam and " + to_string(other) + " others on average. ";
        q.working += "Weight these groups by " + pct(flag ? a : 10 - a) + " and " + pct(flag ? b : 10 - b)
                     + ". The resulting ratio is " + to_string(hit) + " to " + to_string(miss)
                     + ", so the spam share is " + fraction(hit, hit + miss) + ".";
        choices(rng, q, hit, hit + miss, true, {miss, prior * a, (10 - prior) * b});
    }
    return q;
}

enum class Skill { Routes, Draw, Logic, Maths, Pattern, Trace, Shift, Probability,
                   Algorithms, Inference, Arithmetic, Sequences, Estimates, None };

struct Paper {
    const char* key;
    ChallengePlan plan;
    Skill first, second = Skill::None;
};

// Counts and clocks describe the practice formats documented in the README.
// Keep the catalogue, the question generator and the UI on the same plan.
const Paper* findPaper(const std::string& mode)
{
    using S = Skill;
    static constexpr Paper papers[] = {
        {"routes", {10, 0, 180}, S::Routes}, {"samples", {10, 0, 180}, S::Draw},
        {"logic", {10, 0, 180}, S::Logic}, {"maths", {10, 0, 180}, S::Maths},
        {"pattern", {10, 0, 180}, S::Pattern}, {"trace", {10, 0, 180}, S::Trace},
        {"shift", {10, 0, 180}, S::Shift},
        {"imc", {8, 7, 900}, S::Logic, S::Maths},
        {"sig", {10, 7, 3600, 0, true}, S::Probability, S::Routes},
        {"drw", {3, 3, 2700, 0, true}, S::Logic, S::Probability},
        {"optiver", {26, 0, 1500}, S::Sequences},
        {"jane", {4, 4, 0, 0, true}, S::Probability, S::Logic},
        {"citadel", {5, 5, 2700, 0, true}, S::Probability, S::Shift},
        {"hrt", {5, 5, 0, 0, true}, S::Algorithms, S::Trace},
        {"jump", {4, 4, 0, 0, true}, S::Inference, S::Algorithms},
        {"twosigma", {5, 5, 0, 0, true}, S::Shift, S::Algorithms},
        {"akuna", {30, 30, 1680}, S::Sequences, S::Probability},
        {"flow", {75, 0, 600}, S::Arithmetic},
        {"maven", {50, 20, 300, 600}, S::Arithmetic, S::Probability},
        {"xtx", {5, 5, 0, 0, true}, S::Shift, S::Inference},
        {"fiverings", {5, 5, 300, 0, true}, S::Estimates, S::Maths},
        {"deshaw", {4, 4, 0, 0, true}, S::Logic, S::Inference}
    };
    for (const auto& p : papers)
        if (p.key == mode)
            return &p;
    return nullptr;
}

ChallengeQuestion arithmeticItem(Random& rng, const EightyQuestion& item)
{
    ChallengeQuestion q;
    q.kind = "Arithmetic";
    q.prompt = item.text;
    q.level = eightyCategoryName(item.category);
    int omit = rng.uniformInt(0, 3);
    if (omit >= item.correct)
        ++omit;
    for (int j = 0; j < 5; ++j) {
        if (j == omit)
            continue;
        if (j == item.correct)
            q.correct = static_cast<int>(q.choices.size());
        q.choices.push_back(formatEightyNumber(item.choices[j]));
    }
    q.working = item.text + " = " + formatEightyNumber(item.answer);
    return q;
}

ChallengeQuestion sequenceItem(Random& rng, const SequencePuzzle& item)
{
    ChallengeQuestion q;
    q.kind = "Sequences";
    q.level = item.difficulty == 1 ? "Core" : "Stretch";
    for (auto n : item.shown)
        q.prompt += to_string(n) + ", ";
    q.prompt += "?";
    q.working = item.rule;
    // Include negative terms and zero. Use the last step and nearby offsets.
    const auto lastStep = std::abs(item.shown.back() - item.shown[item.shown.size() - 2]);
    std::vector<long long> gaps{1, 2, 3, 5, 7, 10, std::max(4LL, lastStep)};
    rng.shuffle(gaps.begin(), gaps.end());
    q.correct = rng.uniformInt(0, 3);
    const int below = rng.uniformInt(0, 3);
    std::set<long long> used{item.answer};
    int i = 0;
    for (auto gap : gaps) {
        const auto value = item.answer + (i < below ? -gap : gap);
        if (used.insert(value).second) {
            q.choices.push_back(to_string(value));
            if (++i == 3)
                break;
        }
    }
    rng.shuffle(q.choices.begin(), q.choices.end());
    q.choices.insert(q.choices.begin() + q.correct, to_string(item.answer));
    return q;
}

ChallengeQuestion reason(Random& rng, Skill skill, int slot, int index, bool drill)
{
    const bool estimate = drill && (index == 5 || index == 8);
    switch (skill) {
    case Skill::Routes: return routes(rng, slot);
    case Skill::Draw: return estimate ? estimateDraw(rng, slot) : samples(rng, slot);
    case Skill::Logic: return logic(rng, slot);
    case Skill::Maths: return maths(rng, slot);
    case Skill::Pattern: return pattern(rng, slot);
    case Skill::Trace: return trace(rng, slot);
    case Skill::Shift: return estimate ? estimateMean(rng, slot) : shift(rng, slot);
    case Skill::Probability: return index % 2 ? inference(rng, slot) : samples(rng, slot);
    case Skill::Algorithms: return algorithms(rng, slot);
    case Skill::Inference: return inference(rng, slot);
    case Skill::Estimates: return index % 2 ? estimateDraw(rng, slot >= 3 ? 3 : 2) : estimateMean(rng, slot >= 3 ? 3 : 2);
    default: throw std::logic_error("Unexpected reasoning skill");
    }
}

} // namespace

ChallengePlan challengePlan(const std::string& mode)
{
    const auto* paper = findPaper(mode);
    return paper ? paper->plan : ChallengePlan{};
}

std::vector<ChallengeQuestion> challengePaper(Random& rng, const std::string& mode)
{
    const auto* spec = findPaper(mode);
    if (!spec)
        return {};
    const auto plan = spec->plan;
    std::vector<ChallengeQuestion> paper;
    paper.reserve(plan.size());
    std::set<std::string> seen;
    const bool drill = spec->second == Skill::None && plan.firstCount == 10;
    constexpr int drillSlots[] = {0, 0, 1, 2, 1, 2, 3, 4, 3, 4};
    for (int section = 0; section < 2; ++section) {
        const int count = section ? plan.secondCount : plan.firstCount;
        const auto skill = section ? spec->second : spec->first;
        if (skill == Skill::Arithmetic) {
            for (auto item : generateEightyPaper(rng, count)) {
                while (!seen.insert(item.text).second)
                    item = generateEightyQuestion(rng, item.category);
                paper.push_back(arithmeticItem(rng, item));
            }
        } else if (skill == Skill::Sequences) {
            for (const auto& item : generateSequenceSet(rng, count))
                paper.push_back(sequenceItem(rng, item));
        } else {
            for (int i = 0; i < count; ++i) {
                // Longer screens spread questions across all five templates.
                // Short interview sets move directly into multi-step work.
                const int slot = drill ? drillSlots[i] : count < 5 ? 5 - count + i : i * 5 / count;
                ChallengeQuestion q;
                do {
                    q = reason(rng, skill, slot, i, drill);
                } while (!seen.insert(q.prompt).second);
                q.level = slot == 0 ? "Warm-up" : slot < 3 ? "Core" : "Stretch";
                paper.push_back(std::move(q));
            }
        }
    }
    return paper;
}

} // namespace qp
