#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <memory>
#include <string>

namespace hl {
class GameController;
}

// A live Hold'em table against bots, with the coach. Wraps hl::GameController and drives it from a
// timer; the whole table is published to QML as one `state` map that changes as the hand plays out.
class PokerGame : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QVariantMap state READ state NOTIFY stateChanged)
    // Bet / raise-to amount picked by the sizing controls. Reset to a sensible size at every decision.
    Q_PROPERTY(int amount READ amount WRITE setAmount NOTIFY amountChanged)
    Q_PROPERTY(bool hintShown READ hintShown NOTIFY stateChanged)
    // Run the game loop only while the table is on screen.
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)

public:
    explicit PokerGame(QObject* parent = nullptr);
    ~PokerGame() override;

    QVariantMap state() const { return state_; }
    int amount() const { return amount_; }
    void setAmount(int amount);
    bool hintShown() const { return hintShown_; }
    bool active() const { return timer_.isActive(); }
    void setActive(bool active);

    Q_INVOKABLE void newGame();
    Q_INVOKABLE void deal();
    Q_INVOKABLE void fold();
    Q_INVOKABLE void checkOrCall();
    Q_INVOKABLE void betOrRaise();
    Q_INVOKABLE void rebuy();
    // After you fold: plays the rest of the hand at once and shows the result.
    Q_INVOKABLE void skipToEnd();
    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void showHint();

signals:
    void stateChanged();
    void amountChanged();
    void activeChanged();

private:
    void tick();
    void refresh();
    QVariantMap buildState();
    std::string decisionKey() const;

    std::unique_ptr<hl::GameController> ctrl_;
    QTimer timer_;
    QElapsedTimer clock_;
    double clockOffset_ = 0.0;
    QVariantMap state_;
    int amount_ = 0;
    std::string amountKey_;
    bool hintShown_ = false;
    std::string hintKey_;
};
