#include "quantcore/skills.hpp"

#include "quantcore/wholenumbers.hpp"

#include <algorithm>
#include <functional>
#include <map>
#include <set>

namespace qp {

namespace {

struct Source {
    Topic topic;
    std::function<DrillItem(Random&)> make;
};

ArithmeticSettings onlyOperation(char operation)
{
    ArithmeticSettings s;
    s.addition = operation == '+';
    s.subtraction = operation == '-';
    s.multiplication = operation == '*';
    s.division = operation == '/';
    return s;
}

std::vector<Source> buildSources()
{
    std::vector<Source> list;
    const auto add = [&list](const char* game, const std::string& topic, std::function<DrillItem(Random&)> make) {
        list.push_back({{game, topic}, std::move(make)});
    };

    for (const auto& op : {std::make_pair('+', "Addition"), std::make_pair('-', "Subtraction"),
                           std::make_pair('*', "Multiplication"), std::make_pair('/', "Division")})
        add("zetamac", op.second, [settings = onlyOperation(op.first)](Random& rng) {
            return drillFromArithmetic(ArithmeticGenerator(settings).next(rng));
        });
    for (int i = 0; i < kEightyCategoryCount; ++i) {
        const auto c = static_cast<EightyCategory>(i);
        add("eighty", eightyCategoryName(c), [c](Random& rng) { return drillFromEighty(generateEightyQuestion(rng, c)); });
    }
    // The rules decide the difficulty, so draw until one of the right level comes up.
    for (const auto& level : {std::make_pair(1, "Medium"), std::make_pair(2, "Hard")})
        add("sequences", level.second, [difficulty = level.first](Random& rng) {
            SequencePuzzle p = generateSequence(rng);
            for (int tries = 0; tries < 1000 && p.difficulty != difficulty; ++tries)
                p = generateSequence(rng);
            return drillFromSequence(p);
        });
    add("sequences", "Harder", [](Random& rng) {
        return drillFromSequence(generateHardSequence(rng, rng.uniformInt(0, hardSequenceKindCount() - 1)));
    });
    for (int i = 0; i < kEstimationKindCount; ++i) {
        const auto k = static_cast<EstimationKind>(i);
        add("estimates", estimationKindName(k), [k](Random& rng) { return drillFromEstimation(generateEstimationProblem(rng, k)); });
    }
    {
        // Several kinds of question can share a topic; each kind always has the same one.
        Random rng(1);
        std::map<std::string, std::vector<int>> kinds;
        for (int k = 0; k < probabilityKindCount(); ++k)
            kinds[generateProbabilityQuestion(rng, k).topic].push_back(k);
        for (const auto& entry : kinds)
            add("probability", entry.first, [pool = entry.second](Random& r) {
                return drillFromProbability(generateProbabilityQuestion(r, r.pick(pool)));
            });
    }
    for (int i = 0; i < kStatsCategoryCount; ++i) {
        const auto c = static_cast<StatsCategory>(i);
        add("stats", statsCategoryName(c), [c](Random& rng) { return drillFromStats(generateStatsQuestion(rng, c)); });
    }
    for (int i = 0; i < kCountingKindCount; ++i) {
        const auto k = static_cast<CountingKind>(i);
        add("counting", countingKindName(k), [k](Random& rng) { return drillFromCounting(generateCountingQuestion(rng, k)); });
    }
    {
        std::map<std::string, std::vector<QuantKind>> areas;
        for (int i = 0; i < kQuantKinds; ++i)
            areas[quantAreaName(quantKindArea(static_cast<QuantKind>(i)))].push_back(static_cast<QuantKind>(i));
        for (const auto& entry : areas)
            add("quantmaths", entry.first, [pool = entry.second](Random& rng) {
                return drillFromQuant(generateQuantQuestion(rng, rng.pick(pool)));
            });
    }
    for (int i = 0; i < kOptionsCategoryCount; ++i) {
        const auto c = static_cast<OptionsCategory>(i);
        add("options", optionsCategoryName(c), [c](Random& rng) { return drillFromOptions(generateOptionsQuestion(rng, c)); });
    }
    for (int i = 0; i < kBookCategoryCount; ++i) {
        const auto c = static_cast<BookCategory>(i);
        add("orderbook", bookCategoryName(c), [c](Random& rng) { return drillFromBook(generateBookQuestion(rng, c)); });
    }
    for (int i = 0; i < kFairKinds; ++i) {
        const auto k = static_cast<FairKind>(i);
        add("fairprice", fairKindName(k), [k](Random& rng) { return drillFromFairBet(generateFairBet(rng, k)); });
    }
    for (int i = 0; i < kWholeKinds; ++i) {
        const auto k = static_cast<WholeKind>(i);
        add("wholenumbers", wholeKindName(k), [k](Random& rng) { return drillFromWhole(generateWholePuzzle(rng, k)); });
    }
    // Each reasoning drill is one topic.
    for (const char* mode : {"routes", "samples", "logic", "maths", "pattern", "trace", "shift"}) {
        Random rng(1);
        add(mode, challengePaper(rng, mode).front().kind, [mode = std::string(mode)](Random& r) {
            return drillFromChallenge(r.pick(challengePaper(r, mode)), mode);
        });
    }
    // Only in the mock assessments.
    add("algorithms", "Algorithms", [](Random& rng) {
        return drillFromChallenge(challengeQuestion(rng, "algorithms", rng.uniformInt(0, 4)));
    });
    return list;
}

const std::vector<Source>& sources()
{
    static const std::vector<Source> list = buildSources();
    return list;
}

const Source* findSource(const Topic& topic)
{
    for (const Source& s : sources())
        if (s.topic == topic)
            return &s;
    return nullptr;
}

} // namespace

const std::vector<Topic>& practiceTopics()
{
    static const std::vector<Topic> list = [] {
        std::vector<Topic> topics;
        for (const Source& s : sources())
            topics.push_back(s.topic);
        return topics;
    }();
    return list;
}

bool isPracticeTopic(const Topic& topic)
{
    return findSource(topic) != nullptr;
}

std::optional<DrillItem> generateForTopic(Random& rng, const Topic& topic)
{
    const Source* source = findSource(topic);
    if (!source)
        return std::nullopt;
    return source->make(rng);
}

double topicScore(const TopicHistory& history)
{
    const std::size_t n = std::min<std::size_t>(history.grades.size(), kTopicResults);
    double points = 0.0;
    for (std::size_t i = history.grades.size() - n; i < history.grades.size(); ++i)
        points += drillPoints(history.grades[i]);
    return (points + 1.5) / (static_cast<double>(n) + 3.0);
}

std::vector<WeakTopic> rankTopics(const std::vector<TopicHistory>& history)
{
    std::vector<WeakTopic> list;
    for (const TopicHistory& h : history) {
        const int total = static_cast<int>(std::min<std::size_t>(h.grades.size(), kTopicResults));
        const double score = topicScore(h);
        if (total < kTopicMinResults || score >= kWeakBelow || !isPracticeTopic(h.topic))
            continue;
        const int right = static_cast<int>(std::count(h.grades.end() - total, h.grades.end(), DrillGrade::Correct));
        list.push_back({h.topic, right, total, score});
    }
    std::sort(list.begin(), list.end(), [](const WeakTopic& a, const WeakTopic& b) {
        return a.score != b.score ? a.score < b.score : a.total != b.total ? a.total > b.total : a.topic < b.topic;
    });
    return list;
}

std::vector<DrillItem> weakSet(Random& rng, const std::vector<Topic>& topics)
{
    const int used = std::min(static_cast<int>(topics.size()), kWeakTopics);
    std::vector<DrillItem> set;
    std::set<std::string> seen;
    for (int t = 0; t < used; ++t) {
        const int wanted = kWeakQuestions / used + (t < kWeakQuestions % used ? 1 : 0);
        for (int got = 0, tries = 0; got < wanted && tries < 500; ++tries) {
            std::optional<DrillItem> d = generateForTopic(rng, topics[static_cast<std::size_t>(t)]);
            if (!d)
                break;
            if (!seen.insert(drillKey(*d)).second)
                continue;
            set.push_back(std::move(*d));
            ++got;
        }
    }
    rng.shuffle(set.begin(), set.end());
    return set;
}

} // namespace qp
