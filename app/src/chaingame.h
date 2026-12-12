#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include "quantcore/chain.hpp"
#include "quantcore/random.hpp"

#include <vector>

// Chain Arithmetic: twelve chains, each a start number and then one operation at a time ("show"); then the
// result is typed ("answer"). A wrong or skipped answer shows the chain with its running totals ("reveal")
// until Continue. Score: right answers out of 12.
class ChainGame : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    Q_PROPERTY(bool finished READ finished NOTIFY finishedChanged)
    Q_PROPERTY(QString phase READ phase NOTIFY progressChanged)
    Q_PROPERTY(int index READ index NOTIFY progressChanged)
    Q_PROPERTY(int total READ total CONSTANT)
    Q_PROPERTY(int tier READ tier NOTIFY progressChanged)
    // −1 while the start number shows, then 0-based; stepCount once the chain has run.
    Q_PROPERTY(int stepIndex READ stepIndex NOTIFY progressChanged)
    Q_PROPERTY(int stepCount READ stepCount NOTIFY progressChanged)
    // The start number or the step on screen; empty in the gap between steps.
    Q_PROPERTY(QString showText READ showText NOTIFY progressChanged)
    Q_PROPERTY(int paceMs READ paceMs WRITE setPaceMs NOTIFY paceMsChanged)
    Q_PROPERTY(QString input READ input NOTIFY inputChanged)
    Q_PROPERTY(int correct READ correct NOTIFY progressChanged)
    Q_PROPERTY(int wrong READ wrong NOTIFY progressChanged)
    Q_PROPERTY(int skipped READ skipped NOTIFY progressChanged)
    Q_PROPERTY(int score READ correct NOTIFY progressChanged)
    // The chain just answered: { number, tier, start, steps: [{ text, value }], answer, given, grade }
    Q_PROPERTY(QVariantMap last READ last NOTIFY progressChanged)
    Q_PROPERTY(QVariantList review READ review NOTIFY progressChanged)

public:
    explicit ChainGame(QObject* parent = nullptr);

    bool running() const { return running_; }
    bool finished() const { return finished_; }
    QString phase() const { return phase_; }
    int index() const { return index_; }
    int total() const { return kChains; }
    int tier() const;
    int stepIndex() const { return stepIndex_; }
    int stepCount() const;
    QString showText() const;
    int paceMs() const { return paceMs_; }
    void setPaceMs(int ms);
    QString input() const { return input_; }
    int correct() const;
    int wrong() const;
    int skipped() const;
    QVariantMap last() const;
    QVariantList review() const;

    Q_INVOKABLE void start();
    // Ends the game now; the chains answered so far count.
    Q_INVOKABLE void stop();
    Q_INVOKABLE void reset();
    // Digits, "back" or "clear".
    Q_INVOKABLE void pressKey(const QString& key);
    Q_INVOKABLE void submit();
    Q_INVOKABLE void skip();
    // After a reveal: the next chain, or the results.
    Q_INVOKABLE void next();

signals:
    void runningChanged();
    void finishedChanged();
    void progressChanged();
    void inputChanged();
    void paceMsChanged();
    void answered(const QString& grade);
    void gameOver();

private:
    static constexpr int kChains = 12;
    static constexpr int kGapMs = 120;
    static constexpr int kLeadInMs = 600;

    enum class Grade { Correct, Wrong, Skipped };
    struct Result {
        Grade grade = Grade::Skipped;
        QString given;
    };

    void beginChain();
    void advance();
    void record(Grade grade);
    void finish();
    int count(Grade g) const;
    QVariantMap describe(std::size_t i) const;

    qp::Random rng_;
    QTimer timer_;
    std::vector<qp::ChainPuzzle> chains_;
    std::vector<Result> results_;
    bool running_ = false;
    bool finished_ = false;
    bool showing_ = false;
    bool shownStart_ = false;
    QString phase_ = QStringLiteral("show");
    int index_ = 0;
    int stepIndex_ = -1;
    int paceMs_ = 1000;
    QString input_;
};
