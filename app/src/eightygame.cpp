#include "eightygame.h"

#include "mistakedeck.h"

#include "quantcore/drill.hpp"

#include <QSettings>

EightyGame::EightyGame(QObject* parent)
    : TimedGame(parent)
{
    setDurationSeconds(8 * 60);
    negativeMarking_ = QSettings().value(QStringLiteral("eighty/negativeMarking"), true).toBool();
}

void EightyGame::setNegativeMarking(bool on)
{
    if (on == negativeMarking_ || running())
        return;
    negativeMarking_ = on;
    QSettings().setValue(QStringLiteral("eighty/negativeMarking"), on);
    emit negativeMarkingChanged();
}

void EightyGame::saveMistake(const QString& topic, const QString& prompt, const QStringList& options,
                             int correct, int given)
{
    if (!running() || options.size() != 5 || correct < 0 || correct >= options.size()
        || given < 0 || given >= options.size() || given == correct)
        return;
    qp::DrillItem item;
    item.game = "eighty";
    item.section = "80 in 8";
    item.topic = topic.toStdString();
    item.prompt = prompt.toStdString();
    item.kind = qp::DrillKind::Choice;
    for (const auto& option : options)
        item.choices.push_back(option.toStdString());
    item.correct = correct;
    item.answer = item.choices[correct];
    MistakeDeck::instance()->add(item, options.at(given), QStringLiteral("game"));
}
