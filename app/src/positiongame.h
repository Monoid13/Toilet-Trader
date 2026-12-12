#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include "quantcore/position.hpp"
#include "quantcore/random.hpp"

#include <vector>

// Position Tracker: eight rounds of fills shown one at a time ("tape"), then the net position and the P&L at the
// mark are typed ("answer"), then the working is shown ("reveal"). Position right scores 1; the P&L scores 2 when
// exact and 1 when close. No clock: the tape sets the pace.
class PositionGame : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    Q_PROPERTY(bool finished READ finished NOTIFY finishedChanged)
    Q_PROPERTY(QString phase READ phase NOTIFY progressChanged)
    Q_PROPERTY(int round READ round NOTIFY progressChanged)
    Q_PROPERTY(int rounds READ rounds CONSTANT)
    Q_PROPERTY(int tier READ tier NOTIFY progressChanged)
    // 0-based; −1 before the first fill.
    Q_PROPERTY(int fillIndex READ fillIndex NOTIFY progressChanged)
    Q_PROPERTY(int fillCount READ fillCount NOTIFY progressChanged)
    // The fill on screen; empty in the short gap between fills.
    Q_PROPERTY(QString fillText READ fillText NOTIFY progressChanged)
    // +1 buy, −1 sell, 0 in a gap.
    Q_PROPERTY(int fillSide READ fillSide NOTIFY progressChanged)
    Q_PROPERTY(int mark READ mark NOTIFY progressChanged)
    // Milliseconds each fill stays up.
    Q_PROPERTY(int paceMs READ paceMs WRITE setPaceMs NOTIFY paceMsChanged)
    // "position" or "pnl": the field the keys type into.
    Q_PROPERTY(QString editing READ editing NOTIFY inputChanged)
    Q_PROPERTY(QString positionInput READ positionInput NOTIFY inputChanged)
    Q_PROPERTY(QString pnlInput READ pnlInput NOTIFY inputChanged)
    Q_PROPERTY(int score READ score NOTIFY progressChanged)
    Q_PROPERTY(int maxScore READ maxScore CONSTANT)
    Q_PROPERTY(int positionRight READ positionRight NOTIFY progressChanged)
    Q_PROPERTY(int pnlExact READ pnlExact NOTIFY progressChanged)
    Q_PROPERTY(int pnlClose READ pnlClose NOTIFY progressChanged)
    // The round just answered: { round, tier, tape: [{ text, side, position, cash }], mark, position, pnl,
    // givenPosition, givenPnl, positionRight, pnlPoints, points, explanation }
    Q_PROPERTY(QVariantMap last READ last NOTIFY progressChanged)
    // Every answered round, in the same form.
    Q_PROPERTY(QVariantList review READ review NOTIFY progressChanged)

public:
    explicit PositionGame(QObject* parent = nullptr);

    bool running() const { return running_; }
    bool finished() const { return finished_; }
    QString phase() const { return phase_; }
    int round() const { return round_; }
    int rounds() const { return kRounds; }
    int tier() const;
    int fillIndex() const { return fillIndex_; }
    int fillCount() const;
    QString fillText() const;
    int fillSide() const;
    int mark() const;
    int paceMs() const { return paceMs_; }
    void setPaceMs(int ms);
    QString editing() const { return editing_; }
    QString positionInput() const { return positionInput_; }
    QString pnlInput() const { return pnlInput_; }
    int score() const;
    int maxScore() const { return 3 * kRounds; }
    int positionRight() const;
    int pnlExact() const;
    int pnlClose() const;
    QVariantMap last() const;
    QVariantList review() const;

    Q_INVOKABLE void start();
    // Ends the game now and scores the rounds answered so far.
    Q_INVOKABLE void stop();
    // Back to the set-up screen without a result.
    Q_INVOKABLE void reset();
    // Digits, "back", "clear", or "-" (toggles the sign), into the field being edited.
    Q_INVOKABLE void pressKey(const QString& key);
    Q_INVOKABLE void setEditing(const QString& field);
    // On the position field moves to the P&L; on the P&L submits.
    Q_INVOKABLE void enter();
    Q_INVOKABLE void submit();
    // After the reveal: the next round, or the results.
    Q_INVOKABLE void next();

signals:
    void runningChanged();
    void finishedChanged();
    void progressChanged();
    void inputChanged();
    void paceMsChanged();
    void gameOver();

private:
    static constexpr int kRounds = 8;
    static constexpr int kGapMs = 150;
    static constexpr int kLeadInMs = 700;

    struct Result {
        QString givenPosition;
        QString givenPnl;
        bool positionRight = false;
        int pnlPoints = 0;
    };

    void beginRound();
    void advance();
    void finish();
    QVariantMap describe(std::size_t i) const;

    qp::Random rng_;
    QTimer timer_;
    std::vector<qp::PositionRound> rounds_;
    std::vector<Result> results_;
    bool running_ = false;
    bool finished_ = false;
    bool showing_ = false;
    QString phase_ = QStringLiteral("tape");
    int round_ = 0;
    int fillIndex_ = -1;
    int paceMs_ = 2000;
    QString editing_ = QStringLiteral("position");
    QString positionInput_;
    QString pnlInput_;
};
