#pragma once

#include <QJsonObject>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// Persists per-game score history in the app data directory.
class StatsStore : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    // The local date (ISO), checked every minute and when the app comes back, so screens move on at midnight.
    Q_PROPERTY(QString today READ today NOTIFY todayChanged)

public:
    explicit StatsStore(QObject* parent = nullptr);

    // Read marks of Learn's lessons are kept here as well, under "learn-read:<lesson>".
    static bool isLessonMark(const QString& key);

    int revision() const { return revision_; }
    QString today() const { return today_; }

    // Returns true when the score is a new personal best.
    Q_INVOKABLE bool record(const QString& game, double score, const QVariantMap& details = {});
    Q_INVOKABLE bool hasScores(const QString& game) const;
    Q_INVOKABLE double best(const QString& game) const;
    Q_INVOKABLE double average(const QString& game, int lastN = 10) const;
    Q_INVOKABLE int plays(const QString& game) const;
    Q_INVOKABLE QVariantList recentScores(const QString& game, int limit = 30) const;
    // The latest games, newest first: [{ score, at ("12 Dec, 14:05" local time), details }]
    Q_INVOKABLE QVariantList history(const QString& game, int limit = 5) const;
    // Erases one game's scores, or every score (lessons stay marked as read).
    Q_INVOKABLE void clear(const QString& game = QString());
    // Reads the scores from disk again (after a backup is restored).
    Q_INVOKABLE void reload();

    // Whether a Daily Workout was recorded for `date` (ISO).
    Q_INVOKABLE bool hasDaily(const QString& date) const;
    // { streak, bestStreak, days, doneToday, todayScore, week: [{ label, date, done, today }] } (the week ends today)
    Q_INVOKABLE QVariantMap dailySummary(const QString& today = QString()) const;

signals:
    void changed();
    void todayChanged();

private:
    QString filePath() const;
    void load();
    void save() const;
    void refreshToday();
    // Versions before 1.25 kept every Zetamac round under "zetamac". Moves the ones played with custom settings to
    // "zetamac-custom", also when an old backup brings some back. False when there was nothing to move.
    bool separateCustomZetamac();

    QJsonObject games_;
    int revision_ = 0;
    QString today_;
    QTimer dayTimer_;
};
