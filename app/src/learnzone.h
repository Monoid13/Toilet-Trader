#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// The Learning Zone's notes (quantcore/learn.hpp) for QML: modules, lessons and search. Read progress is kept
// by the pages in StatsStore under "learn-read:<lesson id>".
class LearnZone : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(int lessonCount READ lessonCount CONSTANT)

public:
    explicit LearnZone(QObject* parent = nullptr);

    int lessonCount() const;

    // [{ id, title, glyph, summary, lessons: [{ id, title, summary, minutes, number }] }]
    Q_INVOKABLE QVariantList modules() const;
    // One module as above, or an empty map.
    Q_INVOKABLE QVariantMap module(const QString& id) const;
    // { id, title, summary, minutes, module, moduleTitle, moduleGlyph, number, count, position, total,
    //   prevId, prevTitle, nextId, nextTitle, body: [{ type, text }], examples: [{ id, title, problem,
    //   solution, answer }], traps: [..], practise: [game keys] }, or an empty map.
    Q_INVOKABLE QVariantMap lesson(const QString& id) const;
    // Every lesson id in course order.
    Q_INVOKABLE QStringList lessonIds() const;
    // [{ id, title, moduleTitle, snippet }]
    Q_INVOKABLE QVariantList search(const QString& query) const;
};
