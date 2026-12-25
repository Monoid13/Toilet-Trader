#pragma once

#include "drillrunner.h"

#include "quantcore/skills.hpp"

// Practice on the weakest topics: ten untimed questions from up to three of them (see quantcore/skills.hpp), or from
// one topic alone. Nothing is scored; the answers count towards their topics like any others.
class WeakSpots : public DrillRunner {
    Q_OBJECT
    QML_ELEMENT

    // Per topic practiced, in the order asked for: [{ game, topic, right, total }]
    Q_PROPERTY(QVariantList breakdown READ breakdown NOTIFY progressChanged)

public:
    explicit WeakSpots(QObject* parent = nullptr);

    QVariantList breakdown() const;

    // Each topic is a map with `game` and `topic`, as TopicLog.weakest() lists them. False when there is nothing to ask.
    Q_INVOKABLE bool start(const QVariantList& topics);

protected:
    void onGraded(std::size_t i, qp::DrillGrade grade, const QString& given) override;

private:
    qp::Random rng_;
    std::vector<qp::Topic> topics_;
};
