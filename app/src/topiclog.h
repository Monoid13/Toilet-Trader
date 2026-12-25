#pragma once

#include "quantcore/skills.hpp"

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <map>
#include <vector>

class QQmlEngine;
class QJSEngine;

// How the latest questions on each topic went, whatever game they came up in: what Weak Spots goes by.
// Saved in skills.json in the app data folder, up to 20 answers a topic, oldest first (g: 1 right, 0.5 close, 0 not):
// { "format": "quantprep-skills", "version": 1, "topics": { "eighty|Fractions": [{ "g": 1, "d": "2026-12-25" }] } }
class TopicLog : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(int revision READ revision NOTIFY changed)

public:
    static TopicLog* instance();
    static TopicLog* create(QQmlEngine*, QJSEngine*);

    int revision() const { return revision_; }

    // Notes one answer (a skip counts as not right). Kept in memory until flush(), so a round saves once.
    void add(const qp::DrillItem& item, qp::DrillGrade grade);
    Q_INVOKABLE void flush();

    // The weakest topics, weakest first: [{ game, topic, right, total, saved }]. While too few topics have been played
    // for a verdict, the ones with the most saved mistakes fill the list; those have `saved` above 0 and no counts.
    Q_INVOKABLE QVariantList weakest(int limit) const;
    Q_INVOKABLE void clear();
    // Reads the log from disk again (after a backup is restored).
    void reload();

signals:
    void changed();

private:
    struct Entry {
        double points = 0.0;
        QString date;
    };

    explicit TopicLog(QObject* parent = nullptr);
    QString filePath() const;
    void load();
    void touch();

    // By "game|topic". Topics this version doesn't know are kept, and left out of the ranking.
    std::map<QString, std::vector<Entry>> topics_;
    bool unsaved_ = false;
    int revision_ = 0;
};
