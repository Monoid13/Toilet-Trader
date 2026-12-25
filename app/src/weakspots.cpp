#include "weakspots.h"

#include "mistakedeck.h"

#include <QRandomGenerator>

WeakSpots::WeakSpots(QObject* parent)
    : DrillRunner(parent)
    , rng_(QRandomGenerator::global()->generate64())
{
}

bool WeakSpots::start(const QVariantList& topics)
{
    std::vector<qp::Topic> chosen;
    for (const QVariant& v : topics) {
        const QVariantMap map = v.toMap();
        if (chosen.size() < static_cast<std::size_t>(qp::kWeakTopics))
            chosen.push_back({map.value(QStringLiteral("game")).toString().toStdString(),
                               map.value(QStringLiteral("topic")).toString().toStdString()});
    }
    const std::vector<qp::DrillItem> set = qp::weakSet(rng_, chosen);
    if (set.empty())
        return false;
    topics_ = std::move(chosen);
    loadDrills(set);
    return true;
}

QVariantList WeakSpots::breakdown() const
{
    QVariantList list;
    for (const qp::Topic& t : topics_) {
        int right = 0, total = 0;
        for (std::size_t i = 0; i < items().size(); ++i) {
            if (!(qp::Topic{items()[i].drill.game, items()[i].drill.topic} == t))
                continue;
            ++total;
            right += i < results().size() && results()[i].grade == qp::DrillGrade::Correct ? 1 : 0;
        }
        if (total > 0)
            list << QVariantMap{
                {QStringLiteral("game"), QString::fromStdString(t.game)},
                {QStringLiteral("topic"), QString::fromStdString(t.topic)},
                {QStringLiteral("right"), right},
                {QStringLiteral("total"), total},
            };
    }
    return list;
}

void WeakSpots::onGraded(std::size_t i, qp::DrillGrade grade, const QString& given)
{
    if (grade == qp::DrillGrade::Wrong)
        MistakeDeck::instance()->add(items()[i].drill, given, QStringLiteral("game"));
}
