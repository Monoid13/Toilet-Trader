#include "positiongame.h"

#include <QStringList>

#include <algorithm>

#include <optional>

namespace {
const QString kMinus = QStringLiteral("−");

QString money(long long v)
{
    return QString::fromStdString(qp::formatPnl(v));
}

QString lots(long long v)
{
    return v > 0 ? QStringLiteral("+") + QString::number(v) : v < 0 ? kMinus + QString::number(-v) : QStringLiteral("0");
}

std::optional<long long> parse(const QString& text)
{
    QString t = text;
    const bool negative = t.startsWith(kMinus);
    if (negative)
        t = t.mid(1);
    if (t.isEmpty())
        return std::nullopt;
    bool ok = false;
    const long long v = t.toLongLong(&ok);
    if (!ok)
        return std::nullopt;
    return negative ? -v : v;
}
} // namespace

PositionGame::PositionGame(QObject* parent)
    : QObject(parent)
{
    timer_.setSingleShot(true);
    connect(&timer_, &QTimer::timeout, this, &PositionGame::advance);
}

int PositionGame::tier() const
{
    return round_ < static_cast<int>(rounds_.size()) ? rounds_[static_cast<std::size_t>(round_)].tier : 1;
}

int PositionGame::fillCount() const
{
    return round_ < static_cast<int>(rounds_.size()) ? static_cast<int>(rounds_[static_cast<std::size_t>(round_)].fills.size()) : 0;
}

QString PositionGame::fillText() const
{
    if (!showing_ || fillIndex_ < 0 || fillIndex_ >= fillCount())
        return QString();
    return QString::fromStdString(rounds_[static_cast<std::size_t>(round_)].fills[static_cast<std::size_t>(fillIndex_)].text);
}

int PositionGame::fillSide() const
{
    if (!showing_ || fillIndex_ < 0 || fillIndex_ >= fillCount())
        return 0;
    return rounds_[static_cast<std::size_t>(round_)].fills[static_cast<std::size_t>(fillIndex_)].side;
}

int PositionGame::mark() const
{
    return round_ < static_cast<int>(rounds_.size()) ? rounds_[static_cast<std::size_t>(round_)].mark : 0;
}

void PositionGame::setPaceMs(int ms)
{
    ms = std::max(500, std::min(5000, ms));
    if (ms == paceMs_)
        return;
    paceMs_ = ms;
    emit paceMsChanged();
}

int PositionGame::score() const
{
    int s = 0;
    for (const Result& r : results_)
        s += (r.positionRight ? 1 : 0) + r.pnlPoints;
    return s;
}

int PositionGame::positionRight() const
{
    int n = 0;
    for (const Result& r : results_)
        n += r.positionRight ? 1 : 0;
    return n;
}

int PositionGame::pnlExact() const
{
    int n = 0;
    for (const Result& r : results_)
        n += r.pnlPoints == 2 ? 1 : 0;
    return n;
}

int PositionGame::pnlClose() const
{
    int n = 0;
    for (const Result& r : results_)
        n += r.pnlPoints == 1 ? 1 : 0;
    return n;
}

void PositionGame::start()
{
    rounds_ = qp::generatePositionGame(rng_, kRounds);
    results_.clear();
    round_ = 0;
    if (finished_) {
        finished_ = false;
        emit finishedChanged();
    }
    if (!running_) {
        running_ = true;
        emit runningChanged();
    }
    beginRound();
}

void PositionGame::beginRound()
{
    phase_ = QStringLiteral("tape");
    fillIndex_ = -1;
    showing_ = false;
    editing_ = QStringLiteral("position");
    positionInput_.clear();
    pnlInput_.clear();
    emit inputChanged();
    emit progressChanged();
    timer_.start(kLeadInMs);
}

void PositionGame::advance()
{
    if (!running_ || phase_ != QLatin1String("tape"))
        return;
    if (showing_) {
        // A short blank between fills, so two identical fills in a row are seen as two.
        showing_ = false;
        emit progressChanged();
        timer_.start(kGapMs);
        return;
    }
    ++fillIndex_;
    if (fillIndex_ >= fillCount()) {
        phase_ = QStringLiteral("answer");
        emit progressChanged();
        return;
    }
    showing_ = true;
    emit progressChanged();
    timer_.start(paceMs_);
}

void PositionGame::stop()
{
    if (!running_)
        return;
    // A round still on its tape or answer is dropped; only answered rounds count.
    finish();
}

void PositionGame::finish()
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

void PositionGame::reset()
{
    timer_.stop();
    showing_ = false;
    rounds_.clear();
    results_.clear();
    round_ = 0;
    phase_ = QStringLiteral("tape");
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

void PositionGame::pressKey(const QString& key)
{
    if (!running_ || phase_ != QLatin1String("answer"))
        return;
    QString& field = editing_ == QLatin1String("pnl") ? pnlInput_ : positionInput_;
    if (key == QLatin1String("back")) {
        field.chop(1);
    } else if (key == QLatin1String("clear")) {
        field.clear();
    } else if (key == QLatin1String("-")) {
        field = field.startsWith(kMinus) ? field.mid(1) : kMinus + field;
    } else if (key.size() == 1 && key.at(0).isDigit()) {
        if (field.size() >= 7)
            return;
        field += key;
    } else {
        return;
    }
    emit inputChanged();
}

void PositionGame::setEditing(const QString& field)
{
    const QString f = field == QLatin1String("pnl") ? QStringLiteral("pnl") : QStringLiteral("position");
    if (f == editing_)
        return;
    editing_ = f;
    emit inputChanged();
}

void PositionGame::enter()
{
    if (!running_ || phase_ != QLatin1String("answer"))
        return;
    if (editing_ == QLatin1String("position"))
        setEditing(QStringLiteral("pnl"));
    else
        submit();
}

void PositionGame::submit()
{
    if (!running_ || phase_ != QLatin1String("answer") || round_ >= static_cast<int>(rounds_.size()))
        return;
    const qp::PositionRound& r = rounds_[static_cast<std::size_t>(round_)];
    Result res;
    res.givenPosition = positionInput_;
    res.givenPnl = pnlInput_;
    const auto pos = parse(positionInput_);
    const auto pnl = parse(pnlInput_);
    res.positionRight = pos && *pos == r.position;
    res.pnlPoints = pnl ? qp::gradePositionPnl(r.pnl, *pnl) : 0;
    results_.push_back(res);
    phase_ = QStringLiteral("reveal");
    emit progressChanged();
}

void PositionGame::next()
{
    if (!running_ || phase_ != QLatin1String("reveal"))
        return;
    if (round_ + 1 >= static_cast<int>(rounds_.size())) {
        round_ = static_cast<int>(rounds_.size());
        finish();
        return;
    }
    ++round_;
    beginRound();
}

QVariantMap PositionGame::describe(std::size_t i) const
{
    const qp::PositionRound& r = rounds_[i];
    const Result& res = results_[i];
    QVariantList tape;
    long long position = 0, cash = 0;
    for (const qp::PositionFill& f : r.fills) {
        position += f.side * f.qty;
        cash -= static_cast<long long>(f.side) * f.qty * f.price;
        tape << QVariantMap{
            {QStringLiteral("text"), QString::fromStdString(f.text)},
            {QStringLiteral("side"), f.side},
            {QStringLiteral("position"), lots(position)},
            {QStringLiteral("cash"), money(cash)},
        };
    }
    return {
        {QStringLiteral("round"), static_cast<int>(i) + 1},
        {QStringLiteral("tier"), r.tier},
        {QStringLiteral("tape"), tape},
        {QStringLiteral("mark"), r.mark},
        {QStringLiteral("position"), lots(r.position)},
        {QStringLiteral("pnl"), money(r.pnl)},
        {QStringLiteral("givenPosition"), res.givenPosition},
        {QStringLiteral("givenPnl"), res.givenPnl.isEmpty() ? QString() : (res.givenPnl.startsWith(kMinus) ? kMinus + QStringLiteral("$") + res.givenPnl.mid(1) : QStringLiteral("$") + res.givenPnl)},
        {QStringLiteral("positionRight"), res.positionRight},
        {QStringLiteral("pnlPoints"), res.pnlPoints},
        {QStringLiteral("points"), (res.positionRight ? 1 : 0) + res.pnlPoints},
        {QStringLiteral("explanation"), QString::fromStdString(r.explanation)},
    };
}

QVariantMap PositionGame::last() const
{
    return results_.empty() ? QVariantMap() : describe(results_.size() - 1);
}

QVariantList PositionGame::review() const
{
    QVariantList list;
    for (std::size_t i = 0; i < results_.size(); ++i)
        list << describe(i);
    return list;
}
