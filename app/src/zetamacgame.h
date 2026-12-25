#pragma once

#include "timedgame.h"

#include "quantcore/arithmetic.hpp"

#include <QString>
#include <QVariantList>
#include <QVector>

// The arithmetic drill in three modes: Normal and Harder have fixed settings, Custom has the player's own. The
// settings below are always Custom's, whichever mode is on.
class ZetamacGame : public TimedGame {
    Q_OBJECT
    QML_ELEMENT

    // Remembered between visits.
    Q_PROPERTY(Mode mode READ mode WRITE setMode NOTIFY modeChanged)
    Q_PROPERTY(bool addition READ addition WRITE setAddition NOTIFY settingsChanged)
    Q_PROPERTY(bool subtraction READ subtraction WRITE setSubtraction NOTIFY settingsChanged)
    Q_PROPERTY(bool multiplication READ multiplication WRITE setMultiplication NOTIFY settingsChanged)
    Q_PROPERTY(bool division READ division WRITE setDivision NOTIFY settingsChanged)
    Q_PROPERTY(int addLeftMin READ addLeftMin WRITE setAddLeftMin NOTIFY settingsChanged)
    Q_PROPERTY(int addLeftMax READ addLeftMax WRITE setAddLeftMax NOTIFY settingsChanged)
    Q_PROPERTY(int addRightMin READ addRightMin WRITE setAddRightMin NOTIFY settingsChanged)
    Q_PROPERTY(int addRightMax READ addRightMax WRITE setAddRightMax NOTIFY settingsChanged)
    Q_PROPERTY(int mulLeftMin READ mulLeftMin WRITE setMulLeftMin NOTIFY settingsChanged)
    Q_PROPERTY(int mulLeftMax READ mulLeftMax WRITE setMulLeftMax NOTIFY settingsChanged)
    Q_PROPERTY(int mulRightMin READ mulRightMin WRITE setMulRightMin NOTIFY settingsChanged)
    Q_PROPERTY(int mulRightMax READ mulRightMax WRITE setMulRightMax NOTIFY settingsChanged)
    Q_PROPERTY(bool usingDefaults READ usingDefaults NOTIFY settingsChanged)

    Q_PROPERTY(QString problem READ problem NOTIFY problemChanged)
    Q_PROPERTY(QString input READ input WRITE setInput NOTIFY inputChanged)
    Q_PROPERTY(int score READ score NOTIFY scoreChanged)
    // Per-operation results of the last game: [{ op, name, count, avgSeconds }]
    Q_PROPERTY(QVariantList breakdown READ breakdown NOTIFY resultsChanged)
    // The slowest solved problems of the last game: [{ text, answer, seconds }]
    Q_PROPERTY(QVariantList slowest READ slowest NOTIFY resultsChanged)

public:
    // In the order of GameCatalog's `modes`.
    enum Mode { Normal, Harder, Custom };
    Q_ENUM(Mode)

    explicit ZetamacGame(QObject* parent = nullptr);

    Mode mode() const { return mode_; }
    void setMode(Mode mode);
    bool addition() const { return settings_.addition; }
    bool subtraction() const { return settings_.subtraction; }
    bool multiplication() const { return settings_.multiplication; }
    bool division() const { return settings_.division; }
    int addLeftMin() const { return settings_.addLeftMin; }
    int addLeftMax() const { return settings_.addLeftMax; }
    int addRightMin() const { return settings_.addRightMin; }
    int addRightMax() const { return settings_.addRightMax; }
    int mulLeftMin() const { return settings_.mulLeftMin; }
    int mulLeftMax() const { return settings_.mulLeftMax; }
    int mulRightMin() const { return settings_.mulRightMin; }
    int mulRightMax() const { return settings_.mulRightMax; }
    bool usingDefaults() const;

    void setAddition(bool v) { update(settings_.addition, v); }
    void setSubtraction(bool v) { update(settings_.subtraction, v); }
    void setMultiplication(bool v) { update(settings_.multiplication, v); }
    void setDivision(bool v) { update(settings_.division, v); }
    void setAddLeftMin(int v) { update(settings_.addLeftMin, v); }
    void setAddLeftMax(int v) { update(settings_.addLeftMax, v); }
    void setAddRightMin(int v) { update(settings_.addRightMin, v); }
    void setAddRightMax(int v) { update(settings_.addRightMax, v); }
    void setMulLeftMin(int v) { update(settings_.mulLeftMin, v); }
    void setMulLeftMax(int v) { update(settings_.mulLeftMax, v); }
    void setMulRightMin(int v) { update(settings_.mulRightMin, v); }
    void setMulRightMax(int v) { update(settings_.mulRightMax, v); }

    QString problem() const { return problem_; }
    QString input() const { return input_; }
    void setInput(const QString& text);
    int score() const { return score_; }
    QVariantList breakdown() const;
    QVariantList slowest() const;

    Q_INVOKABLE void start();
    Q_INVOKABLE void restoreDefaults();
    Q_INVOKABLE void pressKey(const QString& key);

signals:
    void modeChanged();
    void settingsChanged();
    void problemChanged();
    void inputChanged();
    void scoreChanged();
    void solved();
    void resultsChanged();

private:
    template <typename T>
    void update(T& field, T value)
    {
        if (field == value)
            return;
        field = value;
        emit settingsChanged();
    }
    struct Solved {
        char op = '+';
        QString text;
        long long answer = 0;
        double seconds = 0.0;
    };

    void onGameOver() override { emit resultsChanged(); }
    void nextProblem();
    void loadSettings();
    void saveSettings() const;

    Mode mode_ = Normal;
    qp::ArithmeticSettings settings_; // Custom's; while Custom is on, durationSeconds() has its time
    qp::ArithmeticGenerator generator_;
    long long answer_ = 0;
    char operation_ = '+';
    double problemShownAt_ = 0.0;
    QVector<Solved> solvedProblems_;
    QString problem_;
    QString input_;
    int score_ = 0;
};
