#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include "quantcore/random.hpp"

// Native data sources used by the practice pages. Kotlin owns the assessment
// plans, paper assembly, attention trials and scoring for the migrated pages.
class GameKit : public QObject {
    Q_OBJECT
    QML_ELEMENT

public:
    explicit GameKit(QObject* parent = nullptr);

    // ---- Tower ----
    // [{ start: [[floor...] x3], target: [[...] x3], floors, minMoves, seconds }], floors bottom first.
    Q_INVOKABLE QVariantList towerGame();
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

    // One stream per page, shared with the two native template banks.
    Q_INVOKABLE int drawInt(int lo, int hi) { return rng_.uniformInt(lo, hi); }
    Q_INVOKABLE bool drawChance(double probability) { return rng_.chance(probability); }
    Q_INVOKABLE QVariantList arithmeticItems(int count);
    Q_INVOKABLE QVariantMap extraArithmetic(int category);
    Q_INVOKABLE QVariantList seriesItems(int count);

private:
    qp::Random rng_;
};
