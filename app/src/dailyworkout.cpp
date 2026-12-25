#include "dailyworkout.h"

#include "dailyprogress.h"
#include "dayclock.h"
#include "mistakedeck.h"
#include "topiclog.h"

#include "quantcore/workout.hpp"

DailyWorkout::DailyWorkout(QObject* parent)
    : DrillRunner(parent)
{
}

QVariantList DailyWorkout::sections() const
{
    QVariantList list;
    for (const qp::WorkoutSection& s : qp::workoutSections())
        list << QVariantMap{{QStringLiteral("name"), QString::fromUtf8(s.name)}, {QStringLiteral("count"), s.count}};
    return list;
}

int DailyWorkout::sectionOf(int i, int* position)
{
    const auto& sections = qp::workoutSections();
    int start = 0;
    for (std::size_t s = 0; s < sections.size(); ++s) {
        if (i < start + sections[s].count) {
            if (position)
                *position = i - start;
            return static_cast<int>(s);
        }
        start += sections[s].count;
    }
    if (position)
        *position = sections.back().count - 1;
    return static_cast<int>(sections.size()) - 1;
}

int DailyWorkout::sectionIndex() const
{
    return sectionOf(std::min(index(), total() - 1));
}

QString DailyWorkout::sectionPosition() const
{
    int position = 0;
    const int s = sectionOf(std::min(index(), total() - 1), &position);
    return QStringLiteral("%1 / %2").arg(position + 1).arg(qp::workoutSections()[static_cast<std::size_t>(s)].count);
}

void DailyWorkout::startDaily(bool scored)
{
    DailyProgress::instance()->clear();
    loadToday(scored);
}

void DailyWorkout::loadToday(bool scored)
{
    mode_ = QStringLiteral("daily");
    date_ = localToday();
    saves_ = scored;
    const std::vector<qp::DrillItem> drills = qp::generateWorkout(dayNumberOr(date_, localDayNumber()));
    paper_ = QString::fromStdString(qp::paperKey(drills));
    loadDrills(drills);
}

bool DailyWorkout::resumeDaily()
{
    const DailyProgress* progress = DailyProgress::instance();
    if (progress->done(localToday()) == 0)
        return false;
    loadToday(true);
    restore(progress->results(), progress->elapsed());
    return true;
}

void DailyWorkout::startPractice()
{
    mode_ = QStringLiteral("practice");
    date_ = localToday();
    saves_ = false;
    loadDrills(qp::generateWorkout(rng_));
}

QVariantList DailyWorkout::breakdown() const
{
    const auto& sections = qp::workoutSections();
    QVariantList list;
    int start = 0;
    for (const qp::WorkoutSection& s : sections) {
        double points = 0.0;
        int right = 0, closeCount = 0, wrongCount = 0, skippedCount = 0;
        for (int i = start; i < start + s.count && i < static_cast<int>(results().size()); ++i) {
            const qp::DrillGrade g = results()[static_cast<std::size_t>(i)].grade;
            points += qp::drillPoints(g);
            right += g == qp::DrillGrade::Correct ? 1 : 0;
            closeCount += g == qp::DrillGrade::Close ? 1 : 0;
            wrongCount += g == qp::DrillGrade::Wrong ? 1 : 0;
            skippedCount += g == qp::DrillGrade::Skipped ? 1 : 0;
        }
        list << QVariantMap{
            {QStringLiteral("name"), QString::fromUtf8(s.name)},
            {QStringLiteral("points"), points},
            {QStringLiteral("max"), s.count},
            {QStringLiteral("correct"), right},
            {QStringLiteral("close"), closeCount},
            {QStringLiteral("wrong"), wrongCount},
            {QStringLiteral("skipped"), skippedCount},
        };
        start += s.count;
    }
    return list;
}

QVariantMap DailyWorkout::sectionScores() const
{
    QVariantMap map;
    const auto& sections = qp::workoutSections();
    const QVariantList rows = breakdown();
    for (std::size_t s = 0; s < sections.size() && s < static_cast<std::size_t>(rows.size()); ++s)
        map[QString::fromUtf8(sections[s].game)] = rows.at(static_cast<int>(s)).toMap().value(QStringLiteral("points"));
    return map;
}

void DailyWorkout::onGraded(std::size_t i, qp::DrillGrade grade, const QString& given)
{
    if (grade == qp::DrillGrade::Wrong)
        MistakeDeck::instance()->add(items()[i].drill, given, QStringLiteral("daily"));
    if (saves_ && results().size() < items().size()) {
        TopicLog::instance()->flush(); // in step with the saved answers
        DailyProgress::instance()->save(date_, paper_, elapsedSeconds(), results());
    }
}

void DailyWorkout::onGameOver()
{
    if (saves_)
        DailyProgress::instance()->clear();
}
