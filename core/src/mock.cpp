#include "quantcore/mock.hpp"

#include <algorithm>
#include <functional>
#include <iterator>

namespace qp {
namespace {

using Paper = std::vector<DrillItem>;

// Adds the item unless the paper already has one with this prompt.
bool add(Paper& paper, DrillItem item)
{
    for (const DrillItem& other : paper)
        if (other.prompt == item.prompt)
            return false;
    paper.push_back(std::move(item));
    return true;
}

// `count` items from the kinds in random order, using every kind once before any comes back.
template <class Kind, class Make>
void addKinds(Random& rng, Paper& paper, std::vector<Kind> kinds, int count, Make make)
{
    const std::size_t target = paper.size() + static_cast<std::size_t>(count);
    while (paper.size() < target) {
        rng.shuffle(kinds.begin(), kinds.end());
        for (const Kind& kind : kinds)
            if (paper.size() < target)
                add(paper, make(kind));
    }
}

std::vector<int> range(int first, int last)
{
    std::vector<int> v;
    for (int i = first; i <= last; ++i)
        v.push_back(i);
    return v;
}

// ---- The banks ----

void addProbability(Random& rng, Paper& paper, const std::vector<int>& kinds, int count)
{
    addKinds(rng, paper, kinds, count, [&](int k) { return drillFromProbability(generateProbabilityQuestion(rng, k)); });
}
// The standard problems: dice, cards, urns, Bayes, expected values. All have exact answers.
void addStandard(Random& rng, Paper& paper, int count) { addProbability(rng, paper, range(0, 19), count); }
// Interview problems with an exact answer and an idea in them.
void addInterview(Random& rng, Paper& paper, int count) { addProbability(rng, paper, range(40, 51), count); }
void addRoughOdds(Random& rng, Paper& paper, int count) { addProbability(rng, paper, range(20, 39), count); }

void addCounting(Random& rng, Paper& paper, int lowTier, int highTier, int count)
{
    std::vector<CountingKind> kinds;
    for (int k = 0; k < kCountingKindCount; ++k) {
        const int tier = countingKindTier(static_cast<CountingKind>(k));
        if (tier >= lowTier && tier <= highTier)
            kinds.push_back(static_cast<CountingKind>(k));
    }
    addKinds(rng, paper, kinds, count, [&](CountingKind k) { return drillFromCounting(generateCountingQuestion(rng, k)); });
}

void addQuant(Random& rng, Paper& paper, QuantArea area, int count)
{
    addKinds(rng, paper, quantKindsOf(area), count, [&](QuantKind k) { return drillFromQuant(generateQuantQuestion(rng, k)); });
}
// The regression and correlation questions that data roles lean on, then the rest of the statistics.
void addDataStatistics(Random& rng, Paper& paper, int regression, int other)
{
    static const std::vector<QuantKind> first{QuantKind::TwoSlopes, QuantKind::CopiedData, QuantKind::LowestCorrelation,
                                              QuantKind::SumAndDifference, QuantKind::NoisyInput, QuantKind::BestGuessNormal};
    std::vector<QuantKind> rest;
    for (QuantKind k : quantKindsOf(QuantArea::Statistics))
        if (std::find(first.begin(), first.end(), k) == first.end())
            rest.push_back(k);
    const auto make = [&](QuantKind k) { return drillFromQuant(generateQuantQuestion(rng, k)); };
    addKinds(rng, paper, first, regression, make);
    addKinds(rng, paper, rest, other, make);
}

void addBets(Random& rng, Paper& paper, int lowTier, int highTier, int count)
{
    std::vector<FairKind> kinds;
    for (int k = 0; k < kFairKinds; ++k) {
        const int tier = fairKindTier(static_cast<FairKind>(k));
        if (tier >= lowTier && tier <= highTier)
            kinds.push_back(static_cast<FairKind>(k));
    }
    addKinds(rng, paper, kinds, count, [&](FairKind k) { return drillFromFairBet(generateFairBet(rng, k)); });
}

void addSequences(Random& rng, Paper& paper, int normal, int hard)
{
    for (const SequencePuzzle& p : generateSequenceSet(rng, normal))
        while (!add(paper, drillFromSequence(p)))
            add(paper, drillFromSequence(generateSequence(rng)));
    const std::size_t target = static_cast<std::size_t>(normal + hard);
    for (const SequencePuzzle& p : hard > 0 ? generateHardSequenceSet(rng, hard) : std::vector<SequencePuzzle>{})
        add(paper, drillFromSequence(p));
    while (paper.size() < target)
        add(paper, drillFromSequence(generateSequence(rng)));
}

void addArithmetic(Random& rng, Paper& paper, int count, bool typed)
{
    const std::size_t target = paper.size() + static_cast<std::size_t>(count);
    while (paper.size() < target)
        for (const EightyQuestion& q : generateEightyPaper(rng, static_cast<int>(target - paper.size())))
            add(paper, typed ? drillTyped(q) : drillFromEighty(q));
}

void addEstimates(Random& rng, Paper& paper, int count)
{
    // Tier 1 and 2: sums you can do to within 5% in a minute.
    std::vector<EstimationKind> kinds;
    for (int k = 0; k < kEstimationKindCount; ++k)
        if (estimationKindTier(static_cast<EstimationKind>(k)) < 3)
            kinds.push_back(static_cast<EstimationKind>(k));
    addKinds(rng, paper, kinds, count, [&](EstimationKind k) { return drillFromEstimation(generateEstimationProblem(rng, k)); });
}

void addReasoning(Random& rng, Paper& paper, const std::string& skill, int count)
{
    for (int i = 0; i < count; ++i) {
        // Short sets start past the warm-ups.
        const int slot = count < 5 ? 5 - count + i : i * 5 / count;
        while (!add(paper, drillFromChallenge(challengeQuestion(rng, skill, slot)))) {
        }
    }
}

// Mixes topics up without leaving the hardest questions for a random place: the first `warm` stay in front.
void mix(Random& rng, Paper& paper, int warm = 0)
{
    rng.shuffle(paper.begin() + warm, paper.end());
}

// ---- The exams ----

struct Entry {
    MockExam exam;
    std::vector<std::function<void(Random&, Paper&)>> make; // one per section
};

const std::vector<Entry>& entries()
{
    constexpr int kMinute = 60;
    static const std::vector<Entry> list{
        {{"optiver", {{"Beat the Odds", 15, 1350, true, true}, {"Number Logic", 26, 1500, false, true}, {"80 in 8", 80, 480, false, true}}, false},
         {[](Random& rng, Paper& p) { addStandard(rng, p, 5); addBets(rng, p, 1, 3, 5); addRoughOdds(rng, p, 5); mix(rng, p); },
          [](Random& rng, Paper& p) { addSequences(rng, p, 18, 8); },
          [](Random& rng, Paper& p) { addArithmetic(rng, p, 80, false); }}},
        {{"sig", {{"Maths test", 17, 60 * kMinute}}, false},
         {[](Random& rng, Paper& p) {
              addStandard(rng, p, 5);
              addCounting(rng, p, 2, 3, 3);
              addInterview(rng, p, 5);
              addQuant(rng, p, QuantArea::Statistics, 3);
              addReasoning(rng, p, "logic", 1);
              mix(rng, p, 5);
          }}},
        {{"imc", {{"Maths and patterns", 15, 30 * kMinute}}, false},
         {[](Random& rng, Paper& p) {
              addSequences(rng, p, 5, 0);
              addStandard(rng, p, 6);
              addBets(rng, p, 1, 2, 2);
              addCounting(rng, p, 1, 2, 2);
              mix(rng, p);
          }}},
        {{"akuna", {{"Sequences", 30, 28 * kMinute}, {"Bets", 30, 0}}, false},
         {[](Random& rng, Paper& p) { addSequences(rng, p, 30, 0); },
          [](Random& rng, Paper& p) { addBets(rng, p, 1, 2, 30); }}},
        {{"flow", {{"Arithmetic", 75, 10 * kMinute, false, true}, {"Sequences", 26, 25 * kMinute, false, true}}, false},
         {[](Random& rng, Paper& p) { addArithmetic(rng, p, 75, false); },
          [](Random& rng, Paper& p) { addSequences(rng, p, 20, 6); }}},
        {{"maven", {{"Probability", 20, 10 * kMinute}, {"Mental maths", 50, 5 * kMinute}, {"Sequences", 30, 6 * kMinute}}, false},
         {[](Random& rng, Paper& p) { addStandard(rng, p, 20); },
          [](Random& rng, Paper& p) { addArithmetic(rng, p, 50, true); },
          [](Random& rng, Paper& p) { addSequences(rng, p, 30, 0); }}},
        {{"fiverings", {{"Speed maths", 17, 17 * kMinute, true}}, false},
         {[](Random& rng, Paper& p) {
              addEstimates(rng, p, 9);
              addStandard(rng, p, 4);
              addCounting(rng, p, 1, 2, 2);
              addArithmetic(rng, p, 2, true);
              mix(rng, p);
          }}},
        {{"drw", {{"Maths challenge", 6, 45 * kMinute}}, false},
         {[](Random& rng, Paper& p) {
              addProbability(rng, p, {4, 46}, 1); // a random walk
              addInterview(rng, p, 2);
              addQuant(rng, p, QuantArea::Statistics, 1);
              addQuant(rng, p, QuantArea::LinearAlgebra, 1);
              addQuant(rng, p, QuantArea::Calculus, 1);
          }}},
        {{"citadel", {{"Probability and statistics", 15, 30 * kMinute}}, false},
         {[](Random& rng, Paper& p) {
              addStandard(rng, p, 5);
              addInterview(rng, p, 4);
              addQuant(rng, p, QuantArea::Statistics, 4);
              addCounting(rng, p, 2, 3, 2);
              mix(rng, p, 3);
          }}},
        {{"xtx", {{"Maths test", 20, 60 * kMinute}}, false},
         {[](Random& rng, Paper& p) {
              addStandard(rng, p, 4);
              addInterview(rng, p, 4);
              addQuant(rng, p, QuantArea::LinearAlgebra, 4);
              addQuant(rng, p, QuantArea::Calculus, 3);
              addReasoning(rng, p, "algorithms", 3);
              addReasoning(rng, p, "logic", 2);
              mix(rng, p);
          }}},
        {{"twosigma", {{"Statistics", 8, 40 * kMinute}, {"Probability", 5, 20 * kMinute}}, false},
         {[](Random& rng, Paper& p) { addDataStatistics(rng, p, 4, 4); mix(rng, p); },
          [](Random& rng, Paper& p) { addStandard(rng, p, 2); addInterview(rng, p, 3); }}},
        {{"jane", {{"Trading interview", 5, 45 * kMinute}}, true},
         {[](Random& rng, Paper& p) { addBets(rng, p, 2, 2, 1); addInterview(rng, p, 2); addBets(rng, p, 3, 3, 2); }}},
        {{"hrt", {{"Probability", 5, 25 * kMinute}, {"Algorithms", 5, 20 * kMinute}}, true},
         {[](Random& rng, Paper& p) { addStandard(rng, p, 2); addInterview(rng, p, 3); },
          [](Random& rng, Paper& p) { addReasoning(rng, p, "algorithms", 4); addReasoning(rng, p, "trace", 1); }}},
        {{"jump", {{"Technical interview", 7, 45 * kMinute}}, true},
         {[](Random& rng, Paper& p) {
              addStandard(rng, p, 1);
              addInterview(rng, p, 3);
              addQuant(rng, p, QuantArea::Statistics, 2);
              addReasoning(rng, p, "algorithms", 1);
          }}},
        {{"deshaw", {{"Technical interview", 6, 45 * kMinute}}, true},
         {[](Random& rng, Paper& p) {
              addStandard(rng, p, 1);
              addInterview(rng, p, 3);
              addQuant(rng, p, QuantArea::Statistics, 2);
          }}},
        {{"quantmaths", {{"Statistics", 4, 0}, {"Linear algebra", 3, 0}, {"Calculus", 3, 0}}, true},
         {[](Random& rng, Paper& p) { addQuant(rng, p, QuantArea::Statistics, 4); },
          [](Random& rng, Paper& p) { addQuant(rng, p, QuantArea::LinearAlgebra, 3); },
          [](Random& rng, Paper& p) { addQuant(rng, p, QuantArea::Calculus, 3); }}},
    };
    return list;
}

const Entry* find(const std::string& key)
{
    for (const Entry& e : entries())
        if (e.exam.key == key)
            return &e;
    return nullptr;
}

} // namespace

int MockExam::count() const
{
    int n = 0;
    for (const MockSection& s : sections)
        n += s.count;
    return n;
}

int MockExam::seconds() const
{
    int n = 0;
    for (const MockSection& s : sections)
        n += s.seconds;
    return n;
}

const std::vector<MockExam>& mockExams()
{
    static const std::vector<MockExam> list = [] {
        std::vector<MockExam> exams;
        for (const Entry& e : entries())
            exams.push_back(e.exam);
        return exams;
    }();
    return list;
}

const MockExam* findMockExam(const std::string& key)
{
    const Entry* e = find(key);
    return e ? &e->exam : nullptr;
}

std::vector<DrillItem> mockSectionPaper(Random& rng, const std::string& key, int section)
{
    const Entry* e = find(key);
    if (!e || section < 0 || section >= static_cast<int>(e->make.size()))
        return {};
    Paper paper;
    e->make[static_cast<std::size_t>(section)](rng, paper);
    return paper;
}

std::vector<DrillItem> mockPaper(Random& rng, const std::string& key)
{
    const Entry* e = find(key);
    Paper paper;
    for (std::size_t s = 0; e && s < e->make.size(); ++s) {
        Paper part = mockSectionPaper(rng, key, static_cast<int>(s));
        paper.insert(paper.end(), std::make_move_iterator(part.begin()), std::make_move_iterator(part.end()));
    }
    return paper;
}

} // namespace qp
