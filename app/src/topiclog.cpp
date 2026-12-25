#include "topiclog.h"

#include "dayclock.h"
#include "mistakedeck.h"
#include "persist.h"

#include <QCoreApplication>
#include <QDir>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlEngine>
#include <QStandardPaths>

#include <algorithm>

namespace {
const QString kFormat = QStringLiteral("quantprep-skills");
constexpr int kVersion = 1;

QString keyOf(const qp::Topic& topic)
{
    return QString::fromStdString(topic.game) + QLatin1Char('|') + QString::fromStdString(topic.topic);
}

qp::Topic topicOf(const QString& key)
{
    return {key.section(QLatin1Char('|'), 0, 0).toStdString(), key.section(QLatin1Char('|'), 1).toStdString()};
}

qp::DrillGrade gradeOf(double points)
{
    return points >= 1.0 ? qp::DrillGrade::Correct : points > 0.0 ? qp::DrillGrade::Close : qp::DrillGrade::Wrong;
}
} // namespace

TopicLog* TopicLog::instance()
{
    static TopicLog* log = new TopicLog;
    return log;
}

TopicLog* TopicLog::create(QQmlEngine*, QJSEngine*)
{
    TopicLog* log = instance();
    QQmlEngine::setObjectOwnership(log, QQmlEngine::CppOwnership);
    return log;
}

TopicLog::TopicLog(QObject* parent)
    : QObject(parent)
{
    load();
    // The list of weak topics can also come from the mistake deck.
    connect(MistakeDeck::instance(), &MistakeDeck::changed, this, &TopicLog::touch);
    // A phone can close the app without another word once it is in the background.
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state != Qt::ApplicationActive)
            flush();
    });
    connect(qApp, &QCoreApplication::aboutToQuit, this, &TopicLog::flush);
}

QString TopicLog::filePath() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + QStringLiteral("/skills.json");
}

void TopicLog::load()
{
    topics_.clear();
    unsaved_ = false;
    const persist::ReadResult read = persist::readJson(filePath(), [](const QJsonDocument& doc) {
        return doc.isObject() && doc.object().value(QStringLiteral("format")).toString() == kFormat;
    });
    if (read.status != persist::ReadStatus::Ok)
        return;
    const QJsonObject topics = read.doc.object().value(QStringLiteral("topics")).toObject();
    for (auto it = topics.begin(); it != topics.end(); ++it) {
        std::vector<Entry> entries;
        for (const QJsonValue& v : it.value().toArray())
            entries.push_back({v.toObject().value(QStringLiteral("g")).toDouble(), v.toObject().value(QStringLiteral("d")).toString()});
        if (!entries.empty())
            topics_[it.key()] = entries;
    }
}

void TopicLog::flush()
{
    if (!unsaved_)
        return;
    unsaved_ = false;
    QJsonObject topics;
    for (const auto& [key, entries] : topics_) {
        QJsonArray list;
        for (const Entry& e : entries)
            list.append(QJsonObject{{QStringLiteral("g"), e.points}, {QStringLiteral("d"), e.date}});
        topics[key] = list;
    }
    persist::writeJson(filePath(), QJsonDocument(QJsonObject{{QStringLiteral("format"), kFormat},
                                                             {QStringLiteral("version"), kVersion},
                                                             {QStringLiteral("topics"), topics}}).toJson(QJsonDocument::Compact));
    touch();
}

void TopicLog::touch()
{
    ++revision_;
    emit changed();
}

void TopicLog::add(const qp::DrillItem& item, qp::DrillGrade grade)
{
    const qp::Topic topic{item.game, item.topic};
    if (!qp::isPracticeTopic(topic))
        return;
    std::vector<Entry>& entries = topics_[keyOf(topic)];
    entries.push_back({qp::drillPoints(grade), localToday()});
    if (entries.size() > qp::kTopicResults)
        entries.erase(entries.begin(), entries.end() - qp::kTopicResults);
    unsaved_ = true;
}

QVariantList TopicLog::weakest(int limit) const
{
    std::vector<qp::TopicHistory> history;
    for (const auto& [key, entries] : topics_) {
        qp::TopicHistory h{topicOf(key), {}};
        for (const Entry& e : entries)
            h.grades.push_back(gradeOf(e.points));
        history.push_back(std::move(h));
    }
    QVariantList list;
    const auto append = [&list](const qp::Topic& topic, int right, int total, int saved) {
        list << QVariantMap{
            {QStringLiteral("game"), QString::fromStdString(topic.game)},
            {QStringLiteral("topic"), QString::fromStdString(topic.topic)},
            {QStringLiteral("right"), right},
            {QStringLiteral("total"), total},
            {QStringLiteral("saved"), saved},
        };
    };
    for (const qp::WeakTopic& w : qp::rankTopics(history))
        if (list.size() < limit)
            append(w.topic, w.right, w.total, 0);
    for (const auto& [topic, count] : MistakeDeck::instance()->topicCounts()) {
        if (list.size() >= limit)
            break;
        // With enough answers the log has the say, weak or not.
        const auto played = topics_.find(keyOf(topic));
        if (qp::isPracticeTopic(topic) && (played == topics_.end() || played->second.size() < qp::kTopicMinResults))
            append(topic, 0, 0, count);
    }
    return list;
}

void TopicLog::clear()
{
    topics_.clear();
    unsaved_ = true;
    flush();
}

void TopicLog::reload()
{
    load();
    touch();
}
