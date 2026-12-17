#pragma once

#include "timedgame.h"

#include <QStringList>

// Qt owns the countdown, the existing preference and the persistent mistake deck.
class EightyGame : public TimedGame {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool negativeMarking READ negativeMarking WRITE setNegativeMarking NOTIFY negativeMarkingChanged)

public:
    explicit EightyGame(QObject* parent = nullptr);

    bool negativeMarking() const { return negativeMarking_; }
    void setNegativeMarking(bool on);
    Q_INVOKABLE void start() { beginClock(); }
    Q_INVOKABLE void saveMistake(const QString& topic, const QString& prompt, const QStringList& options,
                                 int correct, int given);

signals:
    void negativeMarkingChanged();

private:
    bool negativeMarking_ = true;
};
