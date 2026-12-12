#include "chaingame.h"

#include <algorithm>

ChainGame::ChainGame(QObject* parent)
    : QObject(parent)
{
    timer_.setSingleShot(true);
    connect(&timer_, &QTimer::timeout, this, &ChainGame::advance);
}

int ChainGame::tier() const
{
    return index_ < static_cast<int>(chains_.size()) ? chains_[static_cast<std::size_t>(index_)].tier : 1;
}

int ChainGame::stepCount() const
{
    return index_ < static_cast<int>(chains_.size()) ? static_cast<int>(chains_[static_cast<std::size_t>(index_)].steps.size()) : 0;
}

QString ChainGame::showText() const
{
    if (!showing_ || index_ >= static_cast<int>(chains_.size()))
        return QString();
    const qp::ChainPuzzle& c = chains_[static_cast<std::size_t>(index_)];
    if (stepIndex_ < 0)
        return QString::number(c.start);
    if (stepIndex_ < static_cast<int>(c.steps.size()))
        return QString::fromStdString(c.steps[static_cast<std::size_t>(stepIndex_)].text);
    return QString();
}

void ChainGame::setPaceMs(int ms)
{
    ms = std::max(400, std::min(4000, ms));
    if (ms == paceMs_)
        return;
    paceMs_ = ms;
    emit paceMsChanged();
}

int ChainGame::count(Grade g) const
{
    int n = 0;
    for (const Result& r : results_)
        n += r.grade == g ? 1 : 0;
    return n;
}

int ChainGame::correct() const { return count(Grade::Correct); }
int ChainGame::wrong() const { return count(Grade::Wrong); }
int ChainGame::skipped() const { return count(Grade::Skipped); }

void ChainGame::start()
{
    chains_ = qp::generateChainGame(rng_, kChains);
    results_.clear();
    index_ = 0;
    if (finished_) {
        finished_ = false;
        emit finishedChanged();
    }
    if (!running_) {
        running_ = true;
        emit runningChanged();
    }
    beginChain();
}

void ChainGame::beginChain()
{
    phase_ = QStringLiteral("show");
    stepIndex_ = -1;
    showing_ = false;
    shownStart_ = false;
    input_.clear();
    emit inputChanged();
    emit progressChanged();
    timer_.start(kLeadInMs);
}

void ChainGame::advance()
{
    if (!running_ || phase_ != QLatin1String("show"))
        return;
    if (showing_) {
        // A short blank between steps, so two steps in a row never blur into one.
        showing_ = false;
        emit progressChanged();
        timer_.start(kGapMs);
        return;
    }
    // The first showing is the start number (stepIndex −1); each later one is the next step.
    if (shownStart_)
        ++stepIndex_;
    shownStart_ = true;
    if (stepIndex_ >= stepCount()) {
        phase_ = QStringLiteral("answer");
        emit progressChanged();
        return;
    }
    showing_ = true;
    emit progressChanged();
    timer_.start(paceMs_);
}

void ChainGame::stop()
{
    if (!running_)
        return;
    // A chain still showing or unanswered is dropped.
    finish();
}

void ChainGame::finish()
{
    timer_.stop();
    showing_ = false;
    running_ = false;
    finished_ = true;
    emit runningChanged();
    emit finishedChanged();
    emit progressChanged();
    emit gameOver();
}

void ChainGame::reset()
{
    timer_.stop();
    showing_ = false;
    chains_.clear();
    results_.clear();
    index_ = 0;
    phase_ = QStringLiteral("show");
    if (running_) {
        running_ = false;
        emit runningChanged();
    }
    if (finished_) {
        finished_ = false;
        emit finishedChanged();
    }
    emit progressChanged();
}

void ChainGame::pressKey(const QString& key)
{
    if (!running_ || phase_ != QLatin1String("answer"))
        return;
    if (key == QLatin1String("back")) {
        input_.chop(1);
    } else if (key == QLatin1String("clear")) {
        input_.clear();
    } else if (key.size() == 1 && key.at(0).isDigit()) {
        if (input_.size() >= 4)
            return;
        input_ += key;
    } else {
        return;
    }
    emit inputChanged();
}

void ChainGame::submit()
{
    if (!running_ || phase_ != QLatin1String("answer") || input_.isEmpty())
        return;
    const int answer = chains_[static_cast<std::size_t>(index_)].answer;
    record(input_.toInt() == answer ? Grade::Correct : Grade::Wrong);
}

void ChainGame::skip()
{
    if (!running_ || phase_ != QLatin1String("answer"))
        return;
    record(Grade::Skipped);
}

void ChainGame::record(Grade grade)
{
    results_.push_back({grade, grade == Grade::Skipped ? QString() : input_});
    input_.clear();
    emit inputChanged();
    emit answered(grade == Grade::Correct ? QStringLiteral("correct") : grade == Grade::Wrong ? QStringLiteral("wrong") : QStringLiteral("skipped"));
    if (grade == Grade::Correct) {
        // Straight on to the next chain.
        phase_ = QStringLiteral("reveal");
        next();
        return;
    }
    phase_ = QStringLiteral("reveal");
    emit progressChanged();
}

void ChainGame::next()
{
    if (!running_ || phase_ != QLatin1String("reveal"))
        return;
    if (index_ + 1 >= static_cast<int>(chains_.size())) {
        finish();
        return;
    }
    ++index_;
    beginChain();
}

QVariantMap ChainGame::describe(std::size_t i) const
{
    static const char* names[] = {"correct", "wrong", "skipped"};
    const qp::ChainPuzzle& c = chains_[i];
    const Result& r = results_[i];
    QVariantList steps;
    for (const qp::ChainStep& s : c.steps)
        steps << QVariantMap{{QStringLiteral("text"), QString::fromStdString(s.text)}, {QStringLiteral("value"), s.value}};
    return {
        {QStringLiteral("number"), static_cast<int>(i) + 1},
        {QStringLiteral("tier"), c.tier},
        {QStringLiteral("start"), c.start},
        {QStringLiteral("steps"), steps},
        {QStringLiteral("answer"), c.answer},
        {QStringLiteral("given"), r.given},
        {QStringLiteral("grade"), QString::fromLatin1(names[static_cast<int>(r.grade)])},
    };
}

QVariantMap ChainGame::last() const
{
    return results_.empty() ? QVariantMap() : describe(results_.size() - 1);
}

QVariantList ChainGame::review() const
{
    QVariantList list;
    for (std::size_t i = 0; i < results_.size(); ++i)
        list << describe(i);
    return list;
}
