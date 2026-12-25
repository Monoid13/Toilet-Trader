#pragma once

#include "drillrunner.h"

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

#include <vector>

class QQmlEngine;
class QJSEngine;

// Today's Daily Workout, half done: saved after every answer so that it can be carried on later the same day.
// Kept in daily.json in the app data folder:
// { "format": "quantprep-daily", "version": 1, "date", "paper" (see qp::paperKey), "elapsed" (seconds),
//   "results": [{ grade, givenIndex, given }] }
class DailyProgress : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(int revision READ revision NOTIFY changed)

public:
    static DailyProgress* instance();
    static DailyProgress* create(QQmlEngine*, QJSEngine*);

    int revision() const { return revision_; }

    // Questions already done in the workout of `date`, 0 when there is nothing to carry on.
    Q_INVOKABLE int done(const QString& date) const;
    // Forgets the saved workout and deletes its file.
    Q_INVOKABLE void clear();

    void save(const QString& date, const QString& paper, double elapsed, const std::vector<DrillRunner::Result>& results);
    const std::vector<DrillRunner::Result>& results() const { return results_; }
    double elapsed() const { return elapsed_; }
    // Reads the file again (after a backup is restored). A workout from another day, or one this version of the app
    // would ask differently, is deleted.
    void reload();

signals:
    void changed();

private:
    explicit DailyProgress(QObject* parent = nullptr);
    QString filePath() const;
    void load();
    void touch();

    QString date_;
    double elapsed_ = 0.0;
    std::vector<DrillRunner::Result> results_;
    int revision_ = 0;
};
