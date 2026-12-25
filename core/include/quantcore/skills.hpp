#pragma once

#include "quantcore/drill.hpp"
#include "quantcore/random.hpp"

#include <optional>
#include <string>
#include <vector>

namespace qp {

// Weak Spots: the topics answered worst lately, and practice made from them alone.

// A topic is one kind of question within a game, named as DrillItem names them ("eighty", "Fractions").
struct Topic {
    std::string game;
    std::string topic;

    friend bool operator==(const Topic& a, const Topic& b) { return a.game == b.game && a.topic == b.topic; }
    friend bool operator<(const Topic& a, const Topic& b)
    {
        return a.game != b.game ? a.game < b.game : a.topic < b.topic;
    }
};

// Every topic that can be practiced on its own, game by game. Fermi facts are too few for that.
const std::vector<Topic>& practiceTopics();
bool isPracticeTopic(const Topic& topic);
// A new question on this topic; nothing for one that is not listed.
std::optional<DrillItem> generateForTopic(Random& rng, const Topic& topic);

// Only this many of the latest answers count, and a topic needs a few before it can be called weak.
constexpr int kTopicResults = 20;
constexpr int kTopicMinResults = 4;
constexpr double kWeakBelow = 0.8;

struct TopicHistory {
    Topic topic;
    std::vector<DrillGrade> grades; // oldest first
};

struct WeakTopic {
    Topic topic;
    int right = 0; // fully right, out of `total`
    int total = 0;
    double score = 0.0;
};

// (points + 1.5) / (answers + 3) over the latest answers, a close answer being worth half: a few answers alone
// never look as bad, or as good, as many.
double topicScore(const TopicHistory& history);
// The practice topics with enough answers and a score below kWeakBelow, weakest first; of equal ones the one with
// more answers, then by name.
std::vector<WeakTopic> rankTopics(const std::vector<TopicHistory>& history);

constexpr int kWeakQuestions = 10;
constexpr int kWeakTopics = 3;
// Ten different questions from the first three of these topics: 4, 3 and 3, or 5 and 5 from two, in mixed order.
// One topic alone can give fewer: a few topics only have five to eight different questions.
std::vector<DrillItem> weakSet(Random& rng, const std::vector<Topic>& topics);

} // namespace qp
