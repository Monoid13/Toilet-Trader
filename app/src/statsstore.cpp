#include "statsstore.h"

#include "dayclock.h"
#include "persist.h"

#include "quantcore/calendar.hpp"

#include <QDateTime>
#include <QDir>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QStandardPaths>

#include <algorithm>
#include <limits>
#include <vector>

namespace {
constexpr int kMaxEntriesPerGame = 500;
// Daily workouts are kept far longer: the streak and the day count are worked out from them.
constexpr int kMaxDailyEntries = 10000;
}

bool StatsStore::isLessonMark(const QString& key)
{
    return key.startsWith(QLatin1String("learn-read:"));
}

StatsStore::StatsStore(QObject* parent)
    : QObject(parent)
    , today_(localToday())
{
    load();
    dayTimer_.setInterval(60 * 1000);
    connect(&dayTimer_, &QTimer::timeout, this, &StatsStore::refreshToday);
    dayTimer_.start();
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive)
            refreshToday();
    });
}

void StatsStore::refreshToday()
{
    const QString now = localToday();
    if (now == today_)
        return;
    today_ = now;
    emit todayChanged();
}

QString StatsStore::filePath() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + QStringLiteral("/stats.json");
}

void StatsStore::load()
{
    const persist::ReadResult read = persist::readJson(filePath(), [](const QJsonDocument& doc) { return doc.isObject(); });
    games_ = read.doc.object().value(QStringLiteral("games")).toObject();
    if (separateCustomZetamac())
        save();
}

bool StatsStore::separateCustomZetamac()
{
    const QString standardKey = QStringLiteral("zetamac"), customKey = QStringLiteral("zetamac-custom");
    QJsonArray standard;
    std::vector<QJsonObject> custom;
    for (const QJsonValue& v : games_.value(standardKey).toArray()) {
        const QJsonObject entry = v.toObject();
        if (entry.value(QStringLiteral("details")).toObject().value(QStringLiteral("standard")).toBool(true))
            standard.append(v);
        else
            custom.push_back(entry);
    }
    if (custom.empty())
        return false;
    // Rounds already kept apart are newer, unless a clock was changed: go by the time.
    for (const QJsonValue& v : games_.value(customKey).toArray())
        custom.push_back(v.toObject());
    std::stable_sort(custom.begin(), custom.end(), [](const QJsonObject& a, const QJsonObject& b) {
        return a.value(QStringLiteral("at")).toString() < b.value(QStringLiteral("at")).toString();
    });
    QJsonArray entries;
    for (std::size_t i = custom.size() > kMaxEntriesPerGame ? custom.size() - kMaxEntriesPerGame : 0; i < custom.size(); ++i)
        entries.append(custom[i]);
    games_[customKey] = entries;
    if (standard.isEmpty())
        games_.remove(standardKey);
    else
        games_[standardKey] = standard;
    return true;
}

void StatsStore::save() const
{
    QJsonObject root;
    root[QStringLiteral("version")] = 1;
    root[QStringLiteral("games")] = games_;
    persist::writeJson(filePath(), QJsonDocument(root).toJson(QJsonDocument::Compact));
}

bool StatsStore::record(const QString& game, double score, const QVariantMap& details)
{
    const bool newBest = !hasScores(game) || score > best(game);

    QJsonArray entries = games_.value(game).toArray();
    QJsonObject entry;
    entry[QStringLiteral("score")] = score;
    entry[QStringLiteral("at")] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    if (!details.isEmpty())
        entry[QStringLiteral("details")] = QJsonObject::fromVariantMap(details);
    entries.append(entry);
    const int cap = game == QLatin1String("daily") ? kMaxDailyEntries : kMaxEntriesPerGame;
    while (entries.size() > cap)
        entries.removeFirst();
    games_[game] = entries;

    save();
    ++revision_;
    emit changed();
    return newBest;
}

bool StatsStore::hasScores(const QString& game) const
{
    return !games_.value(game).toArray().isEmpty();
}

double StatsStore::best(const QString& game) const
{
    const QJsonArray entries = games_.value(game).toArray();
    if (entries.isEmpty())
        return 0.0;
    double result = -std::numeric_limits<double>::infinity();
    for (const QJsonValue& v : entries)
        result = std::max(result, v.toObject().value(QStringLiteral("score")).toDouble());
    return result;
}

double StatsStore::average(const QString& game, int lastN) const
{
    const QJsonArray entries = games_.value(game).toArray();
    if (entries.isEmpty())
        return 0.0;
    const int count = std::min<int>(std::max(1, lastN), entries.size());
    double sum = 0.0;
    for (int i = entries.size() - count; i < entries.size(); ++i)
        sum += entries.at(i).toObject().value(QStringLiteral("score")).toDouble();
    return sum / count;
}

int StatsStore::plays(const QString& game) const
{
    return games_.value(game).toArray().size();
}

QVariantList StatsStore::recentScores(const QString& game, int limit) const
{
    const QJsonArray entries = games_.value(game).toArray();
    QVariantList list;
    const int start = std::max<int>(0, entries.size() - std::max(1, limit));
    for (int i = start; i < entries.size(); ++i)
        list << entries.at(i).toObject().value(QStringLiteral("score")).toDouble();
    return list;
}

QVariantList StatsStore::history(const QString& game, int limit) const
{
    const QJsonArray entries = games_.value(game).toArray();
    QVariantList list;
    const int stop = std::max<int>(0, entries.size() - std::max(1, limit));
    for (int i = entries.size() - 1; i >= stop; --i) {
        const QJsonObject entry = entries.at(i).toObject();
        const QDateTime at = QDateTime::fromString(entry.value(QStringLiteral("at")).toString(), Qt::ISODate);
        list << QVariantMap{
            {QStringLiteral("score"), entry.value(QStringLiteral("score")).toDouble()},
            {QStringLiteral("at"), at.isValid() ? at.toLocalTime().toString(QStringLiteral("d MMM, HH:mm")) : QString()},
            {QStringLiteral("details"), entry.value(QStringLiteral("details")).toObject().toVariantMap()},
        };
    }
    return list;
}

void StatsStore::reload()
{
    games_ = QJsonObject();
    load();
    ++revision_;
    emit changed();
}

void StatsStore::clear(const QString& game)
{
    if (game.isEmpty()) {
        for (const QString& key : games_.keys())
            if (!isLessonMark(key))
                games_.remove(key);
    } else {
        games_.remove(game);
    }
    save();
    ++revision_;
    emit changed();
}

bool StatsStore::hasDaily(const QString& date) const
{
    for (const QJsonValue& v : games_.value(QStringLiteral("daily")).toArray())
        if (v.toObject().value(QStringLiteral("details")).toObject().value(QStringLiteral("date")).toString() == date)
            return true;
    return false;
}

QVariantMap StatsStore::dailySummary(const QString& today) const
{
    const int day = dayNumberOr(today, localDayNumber());
    std::vector<int> days;
    double todayScore = 0.0;
    bool scoredToday = false;
    for (const QJsonValue& v : games_.value(QStringLiteral("daily")).toArray()) {
        const QJsonObject entry = v.toObject();
        const auto d = qp::parseIsoDate(entry.value(QStringLiteral("details")).toObject().value(QStringLiteral("date")).toString().toStdString());
        if (!d)
            continue;
        days.push_back(*d);
        if (*d == day && !scoredToday) {
            todayScore = entry.value(QStringLiteral("score")).toDouble();
            scoredToday = true;
        }
    }
    const qp::StreakInfo streak = qp::computeStreak(days, day);
    static const char* letters[] = {"S", "M", "T", "W", "T", "F", "S"};
    QVariantList week;
    for (int d = day - 6; d <= day; ++d)
        week << QVariantMap{
            {QStringLiteral("label"), QString::fromLatin1(letters[qp::weekday(d)])},
            {QStringLiteral("date"), QString::fromStdString(qp::isoDate(d))},
            {QStringLiteral("done"), std::find(days.begin(), days.end(), d) != days.end()},
            {QStringLiteral("today"), d == day},
        };
    return {
        {QStringLiteral("streak"), streak.current},
        {QStringLiteral("bestStreak"), streak.best},
        {QStringLiteral("days"), streak.days},
        {QStringLiteral("doneToday"), streak.doneToday},
        {QStringLiteral("todayScore"), todayScore},
        {QStringLiteral("week"), week},
    };
}
