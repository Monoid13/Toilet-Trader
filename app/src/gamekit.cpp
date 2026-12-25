#include "gamekit.h"

#include "mistakedeck.h"
#include "topiclog.h"

#include "quantcore/battery.hpp"
#include "quantcore/challenge.hpp"
#include "quantcore/mock.hpp"
#include "quantcore/fairprice.hpp"
#include "quantcore/fermi.hpp"
#include "quantcore/intervals.hpp"
#include "quantcore/likelihood.hpp"
#include "quantcore/reflex.hpp"
#include "quantcore/sizeup.hpp"
#include "quantcore/switching.hpp"
#include "quantcore/tower.hpp"
#include "quantcore/wholenumbers.hpp"

#include <QRandomGenerator>
#include <QStringList>

#include <algorithm>
#include <cmath>

namespace {

QVariantList towers(const qp::TowerState& state)
{
    QVariantList list;
    for (const auto& tower : state.towers) {
        QVariantList floors;
        for (int f : tower)
            floors << f;
        list << QVariant(floors);
    }
    return list;
}

QString text(const std::string& s)
{
    return QString::fromStdString(s);
}

} // namespace

QVariantMap GameKit::mockPlan(const QString& key) const
{
    const qp::MockExam* exam = qp::findMockExam(key.toStdString());
    if (!exam)
        return {};
    QStringList names;
    for (const auto& s : exam->sections)
        names << text(s.name);
    return {{"count", exam->count()}, {"seconds", exam->seconds()}, {"sections", names}, {"interview", exam->interview}};
}

QVariantList GameKit::challengePaper(const QString& mode)
{
    QVariantList list;
    paper_.clear();
    for (const auto& q : qp::challengePaper(rng_, mode.toStdString())) {
        paper_.push_back(qp::drillFromChallenge(q, mode.toStdString()));
        QStringList choices;
        for (const auto& choice : q.choices)
            choices << text(choice);
        list << QVariantMap{{"kind", text(q.kind)}, {"level", text(q.level)}, {"prompt", text(q.prompt)},
                            {"choices", choices}, {"correct", q.correct}, {"working", text(q.working)}};
    }
    return list;
}

GameKit::GameKit(QObject* parent)
    : QObject(parent)
    , rng_(QRandomGenerator::global()->generate64())
{
}

QVariantList GameKit::towerGame()
{
    QVariantList levels;
    for (const qp::TowerLevel& level : qp::generateTowerGame(rng_))
        levels << QVariantMap{
            {QStringLiteral("start"), towers(level.start)},
            {QStringLiteral("target"), towers(level.target)},
            {QStringLiteral("floors"), level.floors},
            {QStringLiteral("minMoves"), level.minMoves},
            {QStringLiteral("seconds"), level.seconds},
        };
    return levels;
}

int GameKit::towerPoints(bool solved, int moves, int minMoves, double secondsLeft, int seconds) const
{
    return qp::towerLevelPoints(solved, moves, minMoves, secondsLeft, seconds);
}

int GameKit::towerCapacity() const
{
    return qp::kTowerCapacity;
}

QVariantList GameKit::likelihoodGame()
{
    QVariantList rounds;
    for (const qp::LikelihoodRound& round : qp::generateLikelihoodGame(rng_)) {
        QVariantList events, ranking;
        for (const qp::LikelihoodEvent& e : round.events)
            events << QVariantMap{
                {QStringLiteral("text"), text(e.text)},
                {QStringLiteral("probability"), e.probability},
                {QStringLiteral("working"), text(e.working)},
            };
        for (int i : round.ranking)
            ranking << i;
        rounds << QVariantMap{
            {QStringLiteral("tier"), round.tier},
            {QStringLiteral("events"), events},
            {QStringLiteral("ranking"), ranking},
        };
    }
    return rounds;
}

QVariantList GameKit::intervalPaper()
{
    QVariantList paper;
    for (const qp::IntervalQuestion& q : qp::generateIntervalPaper(rng_)) {
        QVariantList dots, grid;
        for (double v : q.dots)
            dots << v;
        for (int v : q.grid)
            grid << v;
        QString truth = formatNumber(q.truth);
        if (!q.unit.empty())
            truth += text(q.unit);
        paper << QVariantMap{
            {QStringLiteral("kind"), static_cast<int>(q.kind)},
            {QStringLiteral("kindName"), QString::fromLatin1(qp::intervalKindName(q.kind))},
            {QStringLiteral("prompt"), text(q.prompt)},
            {QStringLiteral("unit"), text(q.unit)},
            {QStringLiteral("truth"), q.truth},
            {QStringLiteral("truthText"), truth},
            {QStringLiteral("working"), text(q.working)},
            {QStringLiteral("dots"), dots},
            {QStringLiteral("grid"), grid},
        };
    }
    return paper;
}

int GameKit::intervalScore(double lower, double upper, double truth) const
{
    return qp::scoreInterval(lower, upper, truth);
}

double GameKit::parseBound(const QString& value) const
{
    const auto parsed = qp::parseQuantity(value.trimmed().toStdString());
    return parsed ? *parsed : -1.0;
}

QString GameKit::formatNumber(double value) const
{
    // Four significant figures, in full with separators: 37.24, 1,234, 0.4167.
    if (value <= 0.0)
        return QStringLiteral("0");
    const int digits = static_cast<int>(std::floor(std::log10(value))) + 1;
    const int decimals = std::max(0, 4 - digits);
    const double factor = std::pow(10.0, decimals);
    return text(qp::formatFull(std::round(value * factor) / factor));
}

QVariantMap GameKit::targetPuzzle()
{
    const qp::TargetPuzzle p = qp::generateTargetPuzzle(rng_);
    QVariantList numbers;
    for (int n : p.numbers)
        numbers << n;
    return {
        {QStringLiteral("numbers"), numbers},
        {QStringLiteral("target"), p.target},
        {QStringLiteral("solution"), text(p.solution)},
    };
}

int GameKit::targetCombine(int a, int b, const QString& op) const
{
    if (op.size() != 1)
        return -1;
    const auto v = qp::targetCombine(a, b, op.at(0).toLatin1());
    return v ? *v : -1;
}

QVariantMap GameKit::codeItem()
{
    const qp::CodeItem item = qp::generateCodeItem(rng_);
    QVariantList choices;
    for (const std::string& c : item.choices)
        choices << text(c);
    return {
        {QStringLiteral("code"), text(item.code)},
        {QStringLiteral("choices"), choices},
        {QStringLiteral("correct"), item.correct},
    };
}

QVariantMap GameKit::hiddenFigure()
{
    const qp::BatteryFigure f = qp::randomFigure(rng_);
    return {
        {QStringLiteral("shape"), f.shape},
        {QStringLiteral("colour"), f.colour},
        {QStringLiteral("fill"), f.fill},
    };
}

int GameKit::figurePoints(int guesses) const
{
    return qp::figurePoints(guesses);
}

QVariantList GameKit::burstPoints()
{
    QVariantList list;
    for (int b : qp::generateBurstPoints(rng_))
        list << b;
    return list;
}

double GameKit::windowSide(int level) const
{
    return qp::windowSide(level);
}

QVariantMap GameKit::windowSpot(double side)
{
    const double half = std::max(0.0, std::min(0.5, side / 2.0));
    return {
        {QStringLiteral("x"), rng_.uniformReal(half, 1.0 - half)},
        {QStringLiteral("y"), rng_.uniformReal(half, 1.0 - half)},
    };
}

int GameKit::batteryScore(int part, double raw) const
{
    if (part < 0 || part >= qp::kBatteryParts)
        return 0;
    return qp::batteryPartScore(static_cast<qp::BatteryPart>(part), raw);
}

int GameKit::batterySeconds(int part) const
{
    if (part < 0 || part >= qp::kBatteryParts)
        return 0;
    return qp::batteryPartSeconds(static_cast<qp::BatteryPart>(part));
}

QString GameKit::batteryName(int part) const
{
    if (part < 0 || part >= qp::kBatteryParts)
        return {};
    return QString::fromLatin1(qp::batteryPartName(static_cast<qp::BatteryPart>(part)));
}

QVariantList GameKit::arrowTrials(int count)
{
    QVariantList list;
    for (const qp::ArrowTrial& t : qp::generateArrowTrials(rng_, count))
        list << QVariantMap{
            {QStringLiteral("centreLeft"), t.centreLeft},
            {QStringLiteral("flanksLeft"), t.flanksLeft},
            {QStringLiteral("red"), t.red},
            {QStringLiteral("answerLeft"), t.answerLeft()},
        };
    return list;
}

int GameKit::reactionDelay()
{
    return qp::reactionDelayMs(rng_);
}

int GameKit::reactionPoints(double averageMs) const
{
    return qp::reactionPoints(averageMs);
}

QVariantList GameKit::sizeUpPairs()
{
    QVariantList list;
    for (const qp::SizePair& p : qp::generateSizeUpPairs(rng_))
        list << QVariantMap{
            {QStringLiteral("tier"), p.tier},
            {QStringLiteral("leftText"), text(p.a.text)},
            {QStringLiteral("rightText"), text(p.b.text)},
            {QStringLiteral("leftBigger"), p.leftBigger},
            {QStringLiteral("working"), text(p.working)},
        };
    return list;
}

int GameKit::sizeUpSeconds() const
{
    return qp::kSizeUpSeconds;
}

QVariantList GameKit::fairPricePaper()
{
    QVariantList paper;
    paper_.clear();
    for (const qp::FairBet& b : qp::generateFairPricePaper(rng_)) {
        paper_.push_back(qp::drillFromFairBet(b));
        QVariantList choices, mistakes;
        for (const qp::Rational& c : b.choices)
            choices << text(qp::formatFairPrice(c));
        for (const std::string& m : b.mistakes)
            mistakes << text(m);
        paper << QVariantMap{
            {QStringLiteral("tier"), b.tier},
            {QStringLiteral("kind"), static_cast<int>(b.kind)},
            {QStringLiteral("kindName"), QString::fromLatin1(qp::fairKindName(b.kind))},
            {QStringLiteral("prompt"), text(b.prompt)},
            {QStringLiteral("choices"), choices},
            {QStringLiteral("correct"), b.correct},
            {QStringLiteral("fair"), text(qp::formatFairPrice(b.fair))},
            {QStringLiteral("working"), text(b.working)},
            {QStringLiteral("mistakes"), mistakes},
        };
    }
    return paper;
}

int GameKit::fairPriceSeconds() const
{
    return qp::kFairPriceSeconds;
}

QVariantList GameKit::wholeNumbersPaper()
{
    QVariantList paper;
    paper_.clear();
    for (const qp::WholePuzzle& w : qp::generateWholeNumbersPaper(rng_)) {
        paper_.push_back(qp::drillFromWhole(w));
        paper << QVariantMap{
            {QStringLiteral("tier"), w.tier},
            {QStringLiteral("kind"), static_cast<int>(w.kind)},
            {QStringLiteral("kindName"), QString::fromLatin1(qp::wholeKindName(w.kind))},
            {QStringLiteral("prompt"), text(w.prompt)},
            {QStringLiteral("answer"), QString::number(w.answer)},
            {QStringLiteral("working"), text(w.working)},
        };
    }
    return paper;
}

int GameKit::wholeNumbersSeconds() const
{
    return qp::kWholeSeconds;
}

void GameKit::answered(int index, int choice, const QString& typed)
{
    if (index < 0 || index >= static_cast<int>(paper_.size()))
        return;
    const qp::DrillItem& d = paper_[static_cast<std::size_t>(index)];
    const bool chosen = choice >= 0 && choice < static_cast<int>(d.choices.size());
    const qp::DrillGrade grade = chosen ? qp::gradeChoice(d, choice)
                                 : typed.isEmpty() ? qp::DrillGrade::Skipped
                                                   : qp::gradeTyped(d, typed.toStdString());
    TopicLog::instance()->add(d, grade);
    if (grade == qp::DrillGrade::Wrong)
        MistakeDeck::instance()->add(d, chosen ? text(d.choices[static_cast<std::size_t>(choice)]) : typed,
                                     QStringLiteral("game"));
}

QVariantList GameKit::switchTrials(int phase, int count)
{
    QVariantList list;
    for (const qp::SwitchTrial& t : qp::generateSwitchTrials(rng_, phase, std::max(0, std::min(count, 2000))))
        list << QVariantMap{
            {QStringLiteral("digit"), t.digit},
            {QStringLiteral("rule"), t.rule},
            {QStringLiteral("switched"), t.switched},
            {QStringLiteral("answerLeft"), t.answerLeft},
            {QStringLiteral("incongruent"), t.incongruent},
        };
    return list;
}

int GameKit::twoRulesSeconds() const
{
    return qp::kTwoRulesSeconds;
}

QVariantList GameKit::lookBackBlocks()
{
    QVariantList blocks;
    for (const qp::BackBlock& b : qp::generateLookBack(rng_)) {
        QVariantList letters, target, lure;
        for (std::size_t i = 0; i < b.letters.size(); ++i) {
            letters << QString::fromLatin1(qp::lookBackLetter(b.letters[i]));
            target << bool(b.target[i]);
            lure << bool(b.lure[i]);
        }
        blocks << QVariantMap{
            {QStringLiteral("n"), b.n},
            {QStringLiteral("letters"), letters},
            {QStringLiteral("target"), target},
            {QStringLiteral("lure"), lure},
        };
    }
    return blocks;
}

int GameKit::lookBackScore(int hits, int falseAlarms, int targets) const
{
    return qp::lookBackScore(hits, falseAlarms, targets);
}
