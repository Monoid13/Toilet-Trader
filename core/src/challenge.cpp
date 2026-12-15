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
    const int radius = std::max(3, total / 5);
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

ChallengeQuestion routes(Random& rng)
{
    ChallengeQuestion q;
    q.kind = "Route Count";
    const int w = rng.uniformInt(2, 5), h = rng.uniformInt(2, 5);
    const int x = rng.uniformInt(1, w - 1), y = rng.uniformInt(1, h - 1);
    const bool avoid = rng.chance(0.5);
    q.prompt = "Walk " + to_string(w) + " steps east and " + to_string(h)
               + " north in any order from (0, 0). How many paths "
               + (avoid ? "avoid" : "visit") + " (" + to_string(x) + ", " + to_string(y)
               + ")? East increases x and north increases y.";
    const int first = choose(x + y, x), second = choose(w + h - x - y, w - x);
    const int total = choose(w + h, w);
    q.working = "Choose which steps go east on each leg. There are " + to_string(first)
                + " ways to reach the point and " + to_string(second) + " to finish from there, giving "
                + to_string(first * second) + " paths through it.";
    if (avoid)
        q.working += " Subtract these from all " + to_string(total) + " paths.";
    choices(rng, q, avoid ? total - first * second : first * second, total, false);
    return q;
}

ChallengeQuestion samples(Random& rng)
{
    ChallengeQuestion q;
    q.kind = "Sample Space";
    const int n = rng.uniformInt(2, 3);
    const int red = rng.uniformInt(n, 8), blue = rng.uniformInt(n, 8);
    const int k = rng.uniformInt(0, n);
    q.prompt = "From " + to_string(red) + " red and " + to_string(blue) + " blue tiles, draw "
               + to_string(n) + " uniformly without replacement. What is the probability of exactly "
               + to_string(k) + " red?";
    const int a = choose(red, k), b = choose(blue, n - k), total = choose(red + blue, n);
    q.working = "Ignore order. Choose " + to_string(k) + " red in " + to_string(a)
                + " ways and " + to_string(n - k) + " blue in " + to_string(b)
                + " ways. That gives " + to_string(a * b) + " of " + to_string(total) + " subsets.";
    choices(rng, q, a * b, total, true);
    return q;
}

ChallengeQuestion logic(Random& rng)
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
    const int target = rng.uniformInt(0, 3);
    q.prompt = "Four runners finish without ties. " + clues[0] + " " + clues[1] + " " + clues[2]
               + " Who finishes in position " + to_string(target + 1) + "?";
    q.choices = {"A", "B", "C", "D"};
    q.correct = order[target] - 'A';
    q.working = "Link the gaps using the shared letters. From first to last: ";
    for (char c : order)
        q.working += std::string(1, c) + (c == order.back() ? "." : " → ");
    return q;
}

} // namespace

std::vector<ChallengeQuestion> challengePaper(Random& rng, const std::string& mode)
{
    using Generator = ChallengeQuestion (*)(Random&);
    Generator first, second;
    if (mode == "imc") {
        first = routes;
        second = logic;
    } else if (mode == "sig") {
        first = samples;
        second = routes;
    } else if (mode == "drw") {
        first = logic;
        second = samples;
    } else if (mode == "routes" || mode == "logic" || mode == "samples") {
        first = second = mode == "routes" ? routes : mode == "logic" ? logic : samples;
    } else {
        return {};
    }
    std::vector<ChallengeQuestion> paper;
    std::set<std::string> seen;
    while (paper.size() < 10) {
        auto q = (paper.size() < 5 ? first : second)(rng);
        if (seen.insert(q.prompt).second)
            paper.push_back(std::move(q));
    }
    return paper;
}

} // namespace qp
