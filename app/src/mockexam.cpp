#include "mockexam.h"

#include "mistakedeck.h"

#include <QDateTime>
#include <QRandomGenerator>

#include <algorithm>

MockExam::MockExam(QObject* parent)
    : DrillRunner(parent)
    , rng_(QRandomGenerator::global()->generate64())
{
    timer_.setSingleShot(true);
    connect(&timer_, &QTimer::timeout, this, &MockExam::refreshClock);
}

void MockExam::setKey(const QString& key)
{
    if (key == key_)
        return;
    key_ = key;
    exam_ = qp::findMockExam(key.toStdString());
    describeSections();
    emit keyChanged();
}

void MockExam::describeSections()
{
    sections_.clear();
    for (std::size_t i = 0; exam_ && i < exam_->sections.size(); ++i) {
        const qp::MockSection& s = exam_->sections[i];
        // Papers differ, but not in the kinds of answer they ask for: read those off one.
        bool rounded = false, exact = false;
        for (const qp::DrillItem& d : qp::mockSectionPaper(rng_, exam_->key, static_cast<int>(i)))
            if (d.kind == qp::DrillKind::Estimate)
                (d.tight > 0 ? rounded : exact) = true;
        sections_ << QVariantMap{
            {QStringLiteral("name"), QString::fromStdString(s.name)},
            {QStringLiteral("count"), s.count},
            {QStringLiteral("seconds"), s.seconds},
            {QStringLiteral("sharesClock"), s.seconds == 0 && exam_->seconds() > 0},
            {QStringLiteral("soloSeconds"), soloSeconds(i)},
            {QStringLiteral("perQuestion"), s.perQuestion},
            {QStringLiteral("negative"), s.negative},
            {QStringLiteral("rounded"), rounded},
            {QStringLiteral("exact"), exact},
        };
    }
}

int MockExam::soloSeconds(std::size_t section) const
{
    const qp::MockSection& s = exam_->sections[section];
    // A section that shares a clock gets its share of it by question count.
    if (s.seconds == 0)
        return exam_->seconds() * s.count / exam_->count();
    // And so does the section that lends the clock.
    if (section + 1 < exam_->sections.size() && exam_->sections[section + 1].seconds == 0)
        return s.seconds * s.count / (s.count + exam_->sections[section + 1].count);
    return s.seconds;
}

int MockExam::current() const
{
    int p = 0;
    while (p + 1 < static_cast<int>(played_.size()) && played_[static_cast<std::size_t>(p + 1)].first <= index())
        ++p;
    return p;
}

const qp::MockSection& MockExam::sectionAt(int played) const
{
    return exam_->sections[static_cast<std::size_t>(played_[static_cast<std::size_t>(played)].section)];
}

int MockExam::lengthOf(int played) const
{
    const std::size_t p = static_cast<std::size_t>(played);
    return (p + 1 < played_.size() ? played_[p + 1].first : total()) - played_[p].first;
}

int MockExam::sectionIndex() const
{
    return played_.empty() ? 0 : played_[static_cast<std::size_t>(current())].section;
}

int MockExam::sectionPosition() const
{
    return played_.empty() ? 1 : index() - played_[static_cast<std::size_t>(current())].first + 1;
}

double MockExam::netOf(int first, int count) const
{
    double points = 0.0;
    for (int i = first; i < first + count && i < static_cast<int>(results().size()); ++i) {
        const qp::DrillGrade grade = results()[static_cast<std::size_t>(i)].grade;
        points += qp::drillPoints(grade);
        int p = 0;
        while (p + 1 < static_cast<int>(played_.size()) && played_[static_cast<std::size_t>(p + 1)].first <= i)
            ++p;
        if (grade == qp::DrillGrade::Wrong && sectionAt(p).negative)
            points -= 1.0;
    }
    return points;
}

double MockExam::net() const
{
    return netOf(0, total());
}

QVariantList MockExam::breakdown() const
{
    QVariantList list;
    for (int p = 0; p < static_cast<int>(played_.size()); ++p) {
        const Played& s = played_[static_cast<std::size_t>(p)];
        int counts[4] = {};
        for (int i = s.first; i < s.first + lengthOf(p) && i < static_cast<int>(results().size()); ++i)
            ++counts[static_cast<int>(results()[static_cast<std::size_t>(i)].grade)];
        list << QVariantMap{
            {QStringLiteral("name"), QString::fromStdString(sectionAt(p).name)},
            {QStringLiteral("net"), netOf(s.first, lengthOf(p))},
            {QStringLiteral("max"), lengthOf(p)},
            {QStringLiteral("correct"), counts[static_cast<int>(qp::DrillGrade::Correct)]},
            {QStringLiteral("close"), counts[static_cast<int>(qp::DrillGrade::Close)]},
            {QStringLiteral("wrong"), counts[static_cast<int>(qp::DrillGrade::Wrong)]},
            {QStringLiteral("skipped"), counts[static_cast<int>(qp::DrillGrade::Skipped)]},
            {QStringLiteral("seconds"), s.seconds},
        };
    }
    return list;
}

void MockExam::start(int part)
{
    if (!exam_)
        return;
    clearClock();
    played_.clear();
    unreached_.clear();
    part_ = part;
    paused_ = false;
    std::vector<RunnerItem> items;
    for (int s = 0; s < static_cast<int>(exam_->sections.size()); ++s) {
        if (part >= 0 && s != part)
            continue;
        played_.push_back({s, static_cast<int>(items.size()), 0.0});
        for (const qp::DrillItem& d : qp::mockSectionPaper(rng_, exam_->key, s)) {
            RunnerItem it;
            it.drill = d;
            items.push_back(it);
        }
    }
    waiting_ = false;
    load(std::move(items));
    beginSection();
}

void MockExam::beginSection()
{
    if (!running() || played_.empty())
        return;
    waiting_ = false;
    since_ = QDateTime::currentMSecsSinceEpoch();
    const qp::MockSection& s = sectionAt(current());
    int seconds = part_ >= 0 ? soloSeconds(static_cast<std::size_t>(part_)) : s.seconds;
    if (s.perQuestion)
        seconds /= s.count;
    if (seconds > 0)
        startClock(seconds);
    else
        clearClock();
    emit progressChanged();
}

int MockExam::clockEnd() const
{
    if (sectionAt(current()).perQuestion)
        return index() + 1;
    std::size_t p = static_cast<std::size_t>(current()) + 1;
    while (p < played_.size() && sectionAt(static_cast<int>(p)).seconds == 0)
        ++p;
    return p < played_.size() ? played_[p].first : total();
}

void MockExam::leaveTo(int index)
{
    addTime();
    for (int i = this->index(); i < index; ++i)
        unreached_.push_back(i);
    skipTo(index);
}

void MockExam::endSection()
{
    if (!running() || waiting_)
        return;
    const int before = current();
    leaveTo(played_[static_cast<std::size_t>(before)].first + lengthOf(before));
    if (running())
        moved(before);
}

void MockExam::moved(int before)
{
    const int now = current();
    const qp::MockSection& s = sectionAt(now);
    if (now != before && (s.seconds > 0 || exam_->seconds() == 0)) {
        if (exam_->seconds() == 0)
            return; // untimed sections run straight on
        clearClock();
        waiting_ = true;
        emit progressChanged();
    } else if (s.perQuestion) {
        startClock(s.seconds / s.count);
        if (paused_)
            stopClock();
    }
}

bool MockExam::mayAnswer()
{
    if (waiting_ || paused_)
        return false;
    if (clockTotal_ > 0 && QDateTime::currentMSecsSinceEpoch() >= deadline_) {
        expire();
        return false;
    }
    return true;
}

void MockExam::addTime()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (!played_.empty() && index() <= total())
        played_[static_cast<std::size_t>(current())].seconds += static_cast<double>(now - since_) / 1000.0;
    since_ = now;
}

void MockExam::onGraded(std::size_t i, qp::DrillGrade grade, const QString& given)
{
    int before = 0;
    while (before + 1 < static_cast<int>(played_.size())
           && played_[static_cast<std::size_t>(before + 1)].first <= static_cast<int>(i))
        ++before;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    played_[static_cast<std::size_t>(before)].seconds += static_cast<double>(now - since_) / 1000.0;
    since_ = now;
    if (grade == qp::DrillGrade::Wrong)
        MistakeDeck::instance()->add(items()[i].drill, given, QStringLiteral("mock"));
    if (static_cast<int>(i) + 1 < total())
        moved(before);
}

void MockExam::onGameOver()
{
    clearClock();
    waiting_ = false;
    // Questions after the last one answered were cut off by End or the clock.
    for (int i = index(); i < total(); ++i)
        unreached_.push_back(i);
    emit progressChanged();
}

bool MockExam::wasReached(int index) const
{
    return std::find(unreached_.begin(), unreached_.end(), index) == unreached_.end();
}

void MockExam::setPaused(bool paused)
{
    if (paused == paused_)
        return;
    paused_ = paused;
    if (!running())
        return;
    if (paused) {
        stopClock();
    } else {
        since_ = QDateTime::currentMSecsSinceEpoch();
        if (clockTotal_ > 0) {
            deadline_ = since_ + pausedLeft_;
            refreshClock();
        }
    }
}

void MockExam::startClock(int seconds)
{
    clockTotal_ = seconds;
    pausedLeft_ = seconds * 1000LL;
    deadline_ = QDateTime::currentMSecsSinceEpoch() + pausedLeft_;
    refreshClock();
}

void MockExam::stopClock()
{
    if (clockTotal_ > 0)
        pausedLeft_ = std::max<qint64>(0, deadline_ - QDateTime::currentMSecsSinceEpoch());
    timer_.stop();
}

void MockExam::clearClock()
{
    timer_.stop();
    clockTotal_ = 0;
    clockLeft_ = 0;
    emit clockChanged();
}

void MockExam::refreshClock()
{
    if (!running() || waiting_ || paused_ || clockTotal_ == 0)
        return;
    const qint64 left = std::max<qint64>(0, deadline_ - QDateTime::currentMSecsSinceEpoch());
    clockLeft_ = static_cast<int>((left + 999) / 1000);
    emit clockChanged();
    if (left == 0) {
        expire();
        return;
    }
    // Wake when the displayed second changes.
    timer_.start(static_cast<int>(left % 1000 ? left % 1000 : 1000));
}

void MockExam::expire()
{
    const int before = current();
    timer_.stop();
    leaveTo(clockEnd());
    if (running())
        moved(before);
}
