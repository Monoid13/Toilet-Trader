#include "pokerdrill.h"

#include "pokerdata.h"

#include "core/cards.hpp"
#include "train/drills.hpp"

using pokerqt::str;

namespace {
int kindIndex(const QString& key)
{
    for (int k = 0; k < static_cast<int>(hl::DrillKind::Count); ++k)
        if (str(hl::drillInfo(static_cast<hl::DrillKind>(k)).key) == key)
            return k;
    return 0;
}
} // namespace

PokerDrill::PokerDrill(QObject* parent)
    : QObject(parent)
    , rng_(std::make_unique<hl::Rng>(hl::Rng::fromEntropy()))
{
    next();
}

PokerDrill::~PokerDrill() = default;

void PokerDrill::setKind(const QString& kind)
{
    if (kind == kind_)
        return;
    kind_ = kind;
    emit kindChanged();
    next();
}

void PokerDrill::next()
{
    q_ = std::make_unique<hl::DrillQuestion>(hl::generateDrill(static_cast<hl::DrillKind>(kindIndex(kind_)), *rng_));
    const hl::DrillQuestion& q = *q_;
    QVariantList choices;
    for (int c : q.choices)
        choices << QVariantMap{{"value", c}, {"label", str(q.choiceLabels[std::clamp(c, 0, 2)])}};
    QVariantList hands;
    for (const auto& h : q.hands)
        hands << pokerqt::cards(h);
    QVariantList options;
    for (int o : q.options)
        options << o;
    question_ = {
        {"kind", kind_},
        {"prompt", str(q.prompt)},
        {"heroPos", str(q.heroPos)},
        {"openerPos", str(q.openerPos)},
        {"hand", str(q.hand)},
        {"choices", choices},
        {"hero", pokerqt::cards(q.hero)},
        {"villain", pokerqt::cards(q.villain)},
        {"board", pokerqt::cards(q.board)},
        {"hands", hands},
        {"options", options},
        {"street", str(hl::streetName(q.street))},
        {"decision", q.kind == hl::DrillKind::Flop || q.kind == hl::DrillKind::Turn || q.kind == hl::DrillKind::River},
        {"story", [&q] {
             QStringList lines;
             for (const auto& line : q.story)
                 lines << str(line);
             return lines;
         }()},
        {"pot", q.pot},
        {"toCall", q.toCall},
        {"stack", q.stack},
        {"position", str(q.position)},
    };
    result_.clear();
    emit questionChanged();
    emit resultChanged();
}

void PokerDrill::answer(int value)
{
    if (!q_ || !result_.isEmpty())
        return;
    const hl::DrillResult r = hl::gradeDrill(*q_, value);
    PokerData* data = PokerData::instance();
    const hl::DrillStat& stat = data->progress.recordDrill(hl::drillInfo(q_->kind).key, r.correct, r.score);
    data->progress.save();
    data->notifyChanged();
    QStringList explanation;
    for (const auto& e : r.explanation)
        explanation << str(e);
    result_ = {
        {"answer", value},
        {"correct", r.correct},
        {"score", r.score},
        {"best", r.best},
        {"answerInt", q_->answerInt},
        {"answerPct", q_->answer * 100.0},
        {"explanation", explanation},
        {"streak", stat.streak},
        {"bestStreak", stat.bestStreak},
    };
    emit resultChanged();
}
