#include "timedgame.h"

#include "topiclog.h"

#include <algorithm>

TimedGame::TimedGame(QObject* parent)
    : QObject(parent)
{
    ticker_.setInterval(100);
    ticker_.setTimerType(Qt::PreciseTimer);
    connect(&ticker_, &QTimer::timeout, this, &TimedGame::tick);
}

double TimedGame::elapsedSeconds() const
{
    if (running_)
        return clock_.elapsed() / 1000.0;
    return frozenElapsed_;
}

double TimedGame::timeLeft() const
{
    if (!running_ && !finished_)
        return durationSeconds_;
    return std::max(0.0, durationSeconds_ - elapsedSeconds());
}

void TimedGame::setDurationSeconds(int seconds)
{
    seconds = std::clamp(seconds, 5, 3600);
    if (seconds == durationSeconds_ || running_)
        return;
    durationSeconds_ = seconds;
    emit durationSecondsChanged();
    emit timeLeftChanged();
}

void TimedGame::beginClock()
{
    frozenElapsed_ = 0.0;
    setFinished(false);
    clock_.start();
    ticker_.start();
    setRunning(true);
    emit timeLeftChanged();
}

void TimedGame::endGame()
{
    if (!running_)
        return;
    frozenElapsed_ = std::min<double>(clock_.elapsed() / 1000.0, durationSeconds_);
    ticker_.stop();
    setRunning(false);
    setFinished(true);
    emit timeLeftChanged();
    TopicLog::instance()->flush();
    onGameOver();
    emit gameOver();
}

void TimedGame::stop()
{
    endGame();
}

void TimedGame::reset()
{
    TopicLog::instance()->flush();
    ticker_.stop();
    frozenElapsed_ = 0.0;
    setRunning(false);
    setFinished(false);
    emit timeLeftChanged();
}

void TimedGame::tick()
{
    emit timeLeftChanged();
    if (timeLeft() <= 0.0)
        endGame();
}

void TimedGame::setRunning(bool value)
{
    if (running_ == value)
        return;
    running_ = value;
    emit runningChanged();
}

void TimedGame::setFinished(bool value)
{
    if (finished_ == value)
        return;
    finished_ = value;
    emit finishedChanged();
}
