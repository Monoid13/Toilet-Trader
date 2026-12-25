#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include "quantcore/drill.hpp"
#include "quantcore/random.hpp"

#include <vector>

// The generators and scoring rules of the assessment-style games (Tower, Likelihood List, Intervals, Battery,
// Arrow Game, Reaction Time, Size Up, Fair Price, Whole Numbers, Two Rules and Look Back), handed to QML as plain
// lists and maps. The pages run the play itself: these games are about taps and timing, which QML's timers and
// handlers already do.
class GameKit : public QObject {
    Q_OBJECT
    QML_ELEMENT

public:
    explicit GameKit(QObject* parent = nullptr);

    // ---- Tower ----
    // [{ start: [[floor...] x3], target: [[...] x3], floors, minMoves, seconds }], floors bottom first.
    Q_INVOKABLE QVariantList towerGame();
    Q_INVOKABLE int towerPoints(bool solved, int moves, int minMoves, double secondsLeft, int seconds) const;
    Q_INVOKABLE int towerCapacity() const;

    // ---- Likelihood List ----
    // [{ tier, events: [{ text, probability, working }], ranking: [indices, most likely first] }]
    Q_INVOKABLE QVariantList likelihoodGame();

    // ---- Intervals ----
    // [{ kind, kindName, prompt, unit, truth, truthText, working, dots: [x, y, ...], grid: [48 numbers] }]
    Q_INVOKABLE QVariantList intervalPaper();
    Q_INVOKABLE int intervalScore(double lower, double upper, double truth) const;
    // A bound typed as "2.5k", "1,200" or "0.4"; -1 when it can't be read.
    Q_INVOKABLE double parseBound(const QString& text) const;
    Q_INVOKABLE QString formatNumber(double value) const;

    // ---- Battery ----
    Q_INVOKABLE QVariantMap targetPuzzle();
    // a op b with op "+", "-", "*" or "/"; -1 when not allowed (a fraction or below zero).
    Q_INVOKABLE int targetCombine(int a, int b, const QString& op) const;
    Q_INVOKABLE QVariantMap codeItem();
    // { shape, colour, fill }
    Q_INVOKABLE QVariantMap hiddenFigure();
    Q_INVOKABLE int figurePoints(int guesses) const;
    Q_INVOKABLE QVariantList burstPoints();
    Q_INVOKABLE double windowSide(int level) const;
    // A random point for the window's centre, kept inside the area: { x, y } in 0..1.
    Q_INVOKABLE QVariantMap windowSpot(double side);
    // Part 0-4: Target, Code Match, Hidden Figure, Balloon, Window.
    Q_INVOKABLE int batteryScore(int part, double raw) const;
    Q_INVOKABLE int batterySeconds(int part) const;
    Q_INVOKABLE QString batteryName(int part) const;

    // ---- Arrow Game and Reaction Time ----
    // [{ centreLeft, flanksLeft, red, answerLeft }]
    Q_INVOKABLE QVariantList arrowTrials(int count);
    Q_INVOKABLE int reactionDelay();
    Q_INVOKABLE int reactionPoints(double averageMs) const;

    // ---- Size Up ----
    // [{ tier, leftText, rightText, leftBigger, working }]
    Q_INVOKABLE QVariantList sizeUpPairs();
    Q_INVOKABLE int sizeUpSeconds() const;

    // ---- Fair Price ----
    // [{ tier, kind, kindName, prompt, choices: [text], correct, fair, working, mistakes: [text] }]
    Q_INVOKABLE QVariantList fairPricePaper();
    Q_INVOKABLE int fairPriceSeconds() const;

    // ---- Whole Numbers ----
    // [{ tier, kind, kindName, prompt, answer, working }]
    Q_INVOKABLE QVariantList wholeNumbersPaper();
    Q_INVOKABLE int wholeNumbersSeconds() const;

    // ---- Mock assessments ----
    // { count, seconds, sections: [names], interview }; MockExam plays them.
    Q_INVOKABLE QVariantMap mockPlan(const QString& key) const;

    // ---- Reasoning games: ten questions in three minutes ----
    // [{ kind, level, prompt, choices: [text], correct, working }]
    Q_INVOKABLE QVariantList challengePaper(const QString& mode);

    // Tells the mistake deck and Weak Spots how question `index` of the last Fair Price, Whole Numbers or reasoning
    // paper went: the choice tapped or the number typed. Neither (−1 and "") is a skip.
    // The page calls TopicLog.flush() when the round is over.
    Q_INVOKABLE void answered(int index, int choice, const QString& typed = QString());

    // ---- Two Rules ----
    // [{ digit, rule, switched, answerLeft, incongruent }]
    Q_INVOKABLE QVariantList switchTrials(int phase, int count);
    Q_INVOKABLE int twoRulesSeconds() const;

    // ---- Look Back ----
    // [{ n, letters: [text], target: [bool], lure: [bool] }]
    Q_INVOKABLE QVariantList lookBackBlocks();
    Q_INVOKABLE int lookBackScore(int hits, int falseAlarms, int targets) const;

private:
    qp::Random rng_;
    std::vector<qp::DrillItem> paper_;
};
