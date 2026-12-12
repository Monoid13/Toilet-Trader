#include "gamekit.h"

#include "quantcore/battery.hpp"
#include "quantcore/fermi.hpp"
#include "quantcore/intervals.hpp"
#include "quantcore/likelihood.hpp"
#include "quantcore/reflex.hpp"
#include "quantcore/tower.hpp"

#include <QRandomGenerator>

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
