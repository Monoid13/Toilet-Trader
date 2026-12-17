#pragma once

#include "timedgame.h"

#include <algorithm>

// A monotonic clock for Kotlin simulations, independent of render frame rate.
class FrameClock : public TimedGame {
    Q_OBJECT
    QML_ELEMENT

public:
    explicit FrameClock(QObject* parent = nullptr) : TimedGame(parent)
    {
        timer_.setTimerType(Qt::PreciseTimer);
        connect(&timer_, &QTimer::timeout, this, [this] {
            emit frame(std::min(0.1, previous_.restart() / 1000.0));
        });
        connect(this, &TimedGame::runningChanged, this, [this] {
            if (!running())
                timer_.stop();
        });
    }

    Q_INVOKABLE void start()
    {
        beginClock();
        previous_.start();
        timer_.start(33);
    }

signals:
    void frame(double seconds);

private:
    QElapsedTimer previous_;
    QTimer timer_;
};
