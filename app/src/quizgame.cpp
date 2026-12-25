#include "quizgame.h"

#include "mistakedeck.h"
#include "topiclog.h"

#include "quantcore/answer_check.hpp"
#include "quantcore/counting.hpp"
#include "quantcore/probability.hpp"
#include "quantcore/sequences.hpp"

#include <QVariantMap>

#include <cmath>

namespace {
const QString kMinus = QStringLiteral("−");

QString number(long long v)
{
    return v < 0 ? kMinus + QString::number(-v) : QString::number(v);
}

QString decimal(double v)
{
    QString s = QString::number(std::abs(v), 'f', std::abs(v) >= 100 ? 1 : std::abs(v) >= 10 ? 2 : 3);
    if (s.contains(QLatin1Char('.'))) {
        while (s.endsWith(QLatin1Char('0')))
            s.chop(1);
        if (s.endsWith(QLatin1Char('.')))
            s.chop(1);
    }
    return v < 0 ? kMinus + s : s;
}

constexpr int kSequenceCount = 20;
constexpr int kHardSequenceCount = 15;
constexpr int kProbabilityCount = 12;
constexpr int kCountingCount = 15;
} // namespace

QuizGame::QuizGame(QObject* parent)
    : TimedGame(parent)
{
    setDurationSeconds(10 * 60);
}

void QuizGame::setKind(const QString& kind)
{
    if (kind == kind_ || running())
        return;
    kind_ = kind;
    setDurationSeconds(isProbability() || isCounting() ? 8 * 60 : 10 * 60);
    emit kindChanged();
}

int QuizGame::total() const
{
    return isProbability() ? kProbabilityCount : isCounting() ? kCountingCount
           : isHardSequences()                    ? kHardSequenceCount
                                                  : kSequenceCount;
}

QString QuizGame::question() const
{
    return results_.size() < items_.size() ? items_[results_.size()].text : QString();
}

QString QuizGame::topic() const
{
    return results_.size() < items_.size() ? items_[results_.size()].topic : QString();
}

bool QuizGame::percent() const
{
    return results_.size() < items_.size() && items_[results_.size()].percent;
}

int QuizGame::count(Grade g) const
{
    int n = 0;
    for (const Result& r : results_)
        n += r.grade == g ? 1 : 0;
    return n;
}

int QuizGame::score() const
{
    return isProbability() ? 2 * correct() + close() : correct();
}

void QuizGame::start()
{
    items_.clear();
    if (isProbability()) {
        for (const qp::ProbabilityQuestion& q : qp::generateProbabilitySet(rng_, kProbabilityCount)) {
            Item it;
            it.text = QString::fromStdString(q.text);
            it.topic = QString::fromStdString(q.topic);
            it.answer = q.answer;
            it.percent = q.percent;
            it.tight = q.tight;
            it.loose = q.loose;
            it.answerText = decimal(q.answer) + (q.percent ? QStringLiteral("%") : QString());
            it.explanation = QString::fromStdString(q.explanation);
            it.drill = qp::drillFromProbability(q);
            items_.push_back(it);
        }
    } else if (isCounting()) {
        for (const qp::CountingQuestion& q : qp::generateCountingPaper(rng_, kCountingCount)) {
            Item it;
            it.text = QString::fromStdString(q.text);
            it.topic = QString::fromStdString(qp::countingKindName(q.kind));
            it.answer = static_cast<double>(q.answer);
            it.answerText = QString::fromStdString(qp::formatCount(q.answer));
            it.explanation = QString::fromStdString(q.explanation);
            it.drill = qp::drillFromCounting(q);
            items_.push_back(it);
        }
    } else {
        const auto set = isHardSequences() ? qp::generateHardSequenceSet(rng_, kHardSequenceCount)
                                           : qp::generateSequenceSet(rng_, kSequenceCount);
        for (const qp::SequencePuzzle& p : set) {
            Item it;
            QStringList terms;
            for (long long v : p.shown)
                terms << number(v);
            it.text = terms.join(QStringLiteral(",  ")) + QStringLiteral(",  ?");
            it.topic = p.difficulty > 2 ? QStringLiteral("Harder")
                       : p.difficulty > 1 ? QStringLiteral("Hard")
                                          : QStringLiteral("Medium");
            it.answer = static_cast<double>(p.answer);
            it.answerText = number(p.answer);
            it.explanation = QString::fromStdString(p.rule);
            it.drill = qp::drillFromSequence(p);
            items_.push_back(it);
        }
    }
    results_.clear();
    input_.clear();
    emit inputChanged();
    emit progressChanged();
    beginClock();
}

void QuizGame::pressKey(const QString& key)
{
    if (!running())
        return;
    if (key == QLatin1String("back")) {
        input_.chop(1);
    } else if (key == QLatin1String("clear")) {
        input_.clear();
    } else if (key == QLatin1String("-")) {
        input_ = input_.startsWith(kMinus) ? input_.mid(1) : kMinus + input_;
    } else if (key == QLatin1String(".")) {
        // One point in each part of a fraction.
        const QString part = input_.section(QLatin1Char('/'), -1);
        if (part.contains(QLatin1Char('.')))
            return;
        input_ += (part.isEmpty() || part == kMinus) ? QStringLiteral("0.") : QStringLiteral(".");
    } else if (key == QLatin1String("/")) {
        // Probability answers can be fractions; a sequence's next term is a whole number.
        if (!isProbability() || input_.isEmpty() || !input_.back().isDigit() || input_.contains(QLatin1Char('/')))
            return;
        input_ += key;
    } else if (key.size() == 1 && key.at(0).isDigit()) {
        if (input_.size() >= 12)
            return;
        input_ += key;
    } else {
        return;
    }
    emit inputChanged();
}

void QuizGame::submit()
{
    if (!running() || input_.isEmpty() || input_ == kMinus || input_.endsWith(QLatin1Char('/'))
        || results_.size() >= items_.size())
        return;
    const Item& it = items_[results_.size()];
    // Graded as the review deck will grade it: a percentage may be typed as a fraction.
    Grade grade = Grade::Wrong;
    switch (qp::gradeTyped(it.drill, input_.toStdString())) {
    case qp::DrillGrade::Correct: grade = Grade::Correct; break;
    case qp::DrillGrade::Close: grade = Grade::Close; break;
    default: break;
    }
    const QString given = input_ + (it.percent && !input_.contains(QLatin1Char('/')) ? QStringLiteral("%") : QString());
    if (grade == Grade::Wrong)
        MistakeDeck::instance()->add(it.drill, given, QStringLiteral("game"));
    record(grade, given);
}

void QuizGame::skip()
{
    if (!running() || results_.size() >= items_.size())
        return;
    record(Grade::Skipped, QString());
}

void QuizGame::record(Grade grade, const QString& given)
{
    TopicLog::instance()->add(items_[results_.size()].drill,
                              grade == Grade::Correct ? qp::DrillGrade::Correct
                              : grade == Grade::Close ? qp::DrillGrade::Close
                              : grade == Grade::Wrong ? qp::DrillGrade::Wrong
                                                      : qp::DrillGrade::Skipped);
    results_.push_back({grade, given});
    input_.clear();
    emit inputChanged();
    emit progressChanged();
    emit answered(describe(results_.size() - 1).value(QStringLiteral("grade")).toString());
    if (results_.size() >= items_.size())
        endGame();
}

QVariantMap QuizGame::describe(std::size_t i) const
{
    static const char* names[] = {"correct", "close", "wrong", "skipped"};
    const Item& it = items_[i];
    const Result& r = results_[i];
    return {
        {QStringLiteral("text"), it.text},
        {QStringLiteral("topic"), it.topic},
        {QStringLiteral("answer"), it.answerText},
        {QStringLiteral("given"), r.given},
        {QStringLiteral("grade"), QString::fromLatin1(names[static_cast<int>(r.grade)])},
        {QStringLiteral("explanation"), it.explanation},
    };
}

QVariantList QuizGame::review() const
{
    QVariantList list;
    for (std::size_t i = 0; i < results_.size(); ++i)
        list << describe(i);
    return list;
}

QVariantMap QuizGame::last() const
{
    return results_.empty() ? QVariantMap() : describe(results_.size() - 1);
}
