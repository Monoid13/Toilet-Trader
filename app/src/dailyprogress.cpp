#include "dailyprogress.h"

#include "dayclock.h"
#include "persist.h"

#include "quantcore/workout.hpp"

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlEngine>
#include <QStandardPaths>

#include <algorithm>
#include <optional>

namespace {
const QString kFormat = QStringLiteral("quantprep-daily");
constexpr int kVersion = 1;

std::optional<qp::DrillGrade> gradeNamed(const QString& name)
{
    for (qp::DrillGrade g : {qp::DrillGrade::Correct, qp::DrillGrade::Close, qp::DrillGrade::Wrong, qp::DrillGrade::Skipped})
        if (DrillRunner::gradeName(g) == name)
            return g;
    return std::nullopt;
}
} // namespace

DailyProgress* DailyProgress::instance()
{
    static DailyProgress* progress = new DailyProgress;
    return progress;
}

DailyProgress* DailyProgress::create(QQmlEngine*, QJSEngine*)
{
    DailyProgress* progress = instance();
    QQmlEngine::setObjectOwnership(progress, QQmlEngine::CppOwnership);
    return progress;
}

DailyProgress::DailyProgress(QObject* parent)
    : QObject(parent)
{
    load();
}

QString DailyProgress::filePath() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + QStringLiteral("/daily.json");
}

void DailyProgress::load()
{
    date_.clear();
    elapsed_ = 0.0;
    results_.clear();
    const persist::ReadResult read = persist::readJson(filePath(), [](const QJsonDocument& doc) {
        return doc.isObject() && doc.object().value(QStringLiteral("format")).toString() == kFormat;
    });
    if (read.status != persist::ReadStatus::Ok)
        return;
    const QJsonObject root = read.doc.object();
    const QString today = localToday();
    bool usable = root.value(QStringLiteral("date")).toString() == today;
    if (usable) {
        const std::vector<qp::DrillItem> paper = qp::generateWorkout(localDayNumber());
        const QJsonArray saved = root.value(QStringLiteral("results")).toArray();
        usable = root.value(QStringLiteral("paper")).toString().toStdString() == qp::paperKey(paper) && !saved.isEmpty()
                 && saved.size() < static_cast<int>(paper.size());
        for (int i = 0; usable && i < saved.size(); ++i) {
            const QJsonObject r = saved.at(i).toObject();
            const auto grade = gradeNamed(r.value(QStringLiteral("grade")).toString());
            const int given = r.value(QStringLiteral("givenIndex")).toInt(-1);
            usable = grade && given >= -1 && given < static_cast<int>(paper[static_cast<std::size_t>(i)].choices.size());
            if (usable)
                results_.push_back({*grade, given, r.value(QStringLiteral("given")).toString()});
        }
    }
    if (!usable) {
        results_.clear();
        persist::removeJson(filePath());
        return;
    }
    date_ = today;
    elapsed_ = std::max(0.0, root.value(QStringLiteral("elapsed")).toDouble());
}

void DailyProgress::touch()
{
    ++revision_;
    emit changed();
}

int DailyProgress::done(const QString& date) const
{
    return date == date_ ? static_cast<int>(results_.size()) : 0;
}

void DailyProgress::save(const QString& date, const QString& paper, double elapsed, const std::vector<DrillRunner::Result>& results)
{
    date_ = date;
    elapsed_ = elapsed;
    results_ = results;
    QJsonArray list;
    for (const DrillRunner::Result& r : results)
        list.append(QJsonObject{{QStringLiteral("grade"), DrillRunner::gradeName(r.grade)},
                                {QStringLiteral("givenIndex"), r.givenIndex},
                                {QStringLiteral("given"), r.given}});
    persist::writeJson(filePath(), QJsonDocument(QJsonObject{{QStringLiteral("format"), kFormat},
                                                             {QStringLiteral("version"), kVersion},
                                                             {QStringLiteral("date"), date},
                                                             {QStringLiteral("paper"), paper},
                                                             {QStringLiteral("elapsed"), elapsed},
                                                             {QStringLiteral("results"), list}}).toJson(QJsonDocument::Compact));
    touch();
}

void DailyProgress::clear()
{
    if (results_.empty())
        return;
    date_.clear();
    elapsed_ = 0.0;
    results_.clear();
    persist::removeJson(filePath());
    touch();
}

void DailyProgress::reload()
{
    load();
    touch();
}
