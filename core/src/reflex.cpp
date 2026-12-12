#include "quantcore/reflex.hpp"

#include <algorithm>
#include <cmath>

namespace qp {

std::string ArrowTrial::text() const
{
    const char flank = flanksLeft ? '<' : '>';
    const char centre = centreLeft ? '<' : '>';
    return std::string(2, flank) + centre + std::string(2, flank);
}

std::vector<ArrowTrial> generateArrowTrials(Random& rng, int count)
{
    std::vector<ArrowTrial> trials;
    int redRun = 0;
    for (int i = 0; i < count; ++i) {
        ArrowTrial t;
        t.centreLeft = rng.chance(0.5);
        t.flanksLeft = rng.chance(0.5) ? t.centreLeft : !t.centreLeft;
        t.red = redRun < 3 && rng.chance(1.0 / 3.0);
        redRun = t.red ? redRun + 1 : 0;
        trials.push_back(t);
    }
    return trials;
}

int reactionDelayMs(Random& rng)
{
    return rng.uniformInt(1500, 5000);
}

int reactionPoints(double averageMs)
{
    if (!(averageMs > 0.0))
        return 0;
    const double points = 100.0 - (averageMs - 200.0) / 3.0;
    return static_cast<int>(std::lround(std::max(0.0, std::min(100.0, points))));
}

} // namespace qp
