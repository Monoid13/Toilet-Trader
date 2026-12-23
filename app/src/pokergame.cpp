#include "pokergame.h"

#include "pokerdata.h"

#include "app/controller.hpp"
#include "bots/profiles.hpp"
#include "coach/coach.hpp"
#include "core/handinfo.hpp"

#include <QColor>

#include <algorithm>
#include <cmath>

using pokerqt::str;

namespace {

QString actionKind(hl::Act a)
{
    switch (a) {
    case hl::Act::Fold:
        return QStringLiteral("fold");
    case hl::Act::Check:
    case hl::Act::Call:
        return QStringLiteral("call");
    case hl::Act::Bet:
    case hl::Act::Raise:
    case hl::Act::AllIn:
        return QStringLiteral("raise");
    default:
        return {};
    }
}

QString hudLine(const hl::StatsBook& s, const std::string& id)
{
    const hl::PlayerStats& p = s.peek(id);
    if (!p.hands)
        return QStringLiteral("no reads yet");
    auto pct = [&](const char* k) {
        const auto r = s.raw(id, k);
        return r.pct ? QString::number(std::lround(*r.pct * 100)) : QStringLiteral("–");
    };
    const auto af = s.af(id);
    const QString afs = !af ? QStringLiteral("–") : std::isinf(*af) ? QStringLiteral("∞") : QString::number(*af, 'f', 1);
    return pct("vpip") + "/" + pct("pfr") + "/" + afs + " · " + QString::number(p.hands) + "h";
}

} // namespace

PokerGame::PokerGame(QObject* parent)
    : QObject(parent)
{
    PokerData* d = PokerData::instance();
    ctrl_ = std::make_unique<hl::GameController>(d->settingsData, d->progress, d->history, d->stats);
    timer_.setInterval(33);
    connect(&timer_, &QTimer::timeout, this, &PokerGame::tick);
    clock_.start();
}

PokerGame::~PokerGame()
{
    if (ctrl_)
        ctrl_->saveStats();
}

void PokerGame::setActive(bool active)
{
    if (active == timer_.isActive())
        return;
    if (active) {
        if (!ctrl_->table)
            newGame();
        timer_.start();
    } else {
        timer_.stop();
        PokerData::instance()->progress.save();
    }
    emit activeChanged();
}

void PokerGame::setAmount(int amount)
{
    if (ctrl_->table && ctrl_->st.awaitingHero) {
        const hl::Legal l = ctrl_->table->legal();
        amount = std::clamp(amount, l.minTo, std::max(l.minTo, l.maxTo));
    }
    if (amount == amount_)
        return;
    amount_ = amount;
    emit amountChanged();
    refresh();
}

void PokerGame::tick()
{
    ctrl_->update(clock_.elapsed() + clockOffset_);
    refresh();
}

void PokerGame::refresh()
{
    QVariantMap next = buildState();
    if (next != state_) {
        state_ = next;
        emit stateChanged();
    }
}

std::string PokerGame::decisionKey() const
{
    const auto& t = ctrl_->table;
    if (!t || !t->hasHand)
        return {};
    return std::to_string(t->hand.id) + ":" + std::to_string(t->hand.log.size());
}

void PokerGame::newGame()
{
    ctrl_->newGame();
    hintShown_ = false;
    PokerData::instance()->notifyChanged();
    tick();
}

void PokerGame::deal()
{
    if (ctrl_->st.handOver || !ctrl_->table->hasHand)
        ctrl_->deal();
    tick();
}

void PokerGame::fold()
{
    if (!ctrl_->st.awaitingHero)
        return;
    if (ctrl_->table->legal().canCheck)
        return; // never fold when checking is free
    ctrl_->heroAct({hl::Act::Fold, 0});
    PokerData::instance()->notifyChanged();
    tick();
}

void PokerGame::checkOrCall()
{
    if (!ctrl_->st.awaitingHero)
        return;
    const hl::Legal l = ctrl_->table->legal();
    ctrl_->heroAct({l.toCall > 0 ? hl::Act::Call : hl::Act::Check, 0});
    PokerData::instance()->notifyChanged();
    tick();
}

void PokerGame::betOrRaise()
{
    if (!ctrl_->st.awaitingHero)
        return;
    const hl::Legal l = ctrl_->table->legal();
    if (!(l.canBet || l.canRaise))
        return;
    ctrl_->heroAct({l.canBet ? hl::Act::Bet : hl::Act::Raise, std::clamp(amount_, l.minTo, l.maxTo)});
    PokerData::instance()->notifyChanged();
    tick();
}

void PokerGame::rebuy()
{
    ctrl_->rebuyHero();
    tick();
}

void PokerGame::skipToEnd()
{
    const auto& t = ctrl_->table;
    if (!t || !t->hasHand || ctrl_->paused() || !t->hand.p(ctrl_->heroSeat).folded)
        return;
    // Runs the table's clock ahead; the bots make the same decisions they would have made in real time.
    for (int guard = 0; guard < 2000 && !ctrl_->st.handOver; ++guard) {
        clockOffset_ += 1000;
        ctrl_->update(clock_.elapsed() + clockOffset_);
    }
    refresh();
}

void PokerGame::togglePause()
{
    ctrl_->togglePause();
    tick();
}

void PokerGame::showHint()
{
    if (!ctrl_->st.awaitingHero)
        return;
    hintShown_ = true;
    hintKey_ = decisionKey();
    refresh();
    emit stateChanged();
}

QVariantMap PokerGame::buildState()
{
    hl::GameController& c = *ctrl_;
    const hl::Settings& settings = PokerData::instance()->settingsData;
    const hl::StatsBook& stats = PokerData::instance()->stats;
    QVariantMap s;
    if (!c.table || !c.table->hasHand) {
        s["ready"] = false;
        s["heroBusted"] = c.st.heroBusted;
        return s;
    }
    const hl::Table& t = *c.table;
    const hl::Hand& h = t.hand;
    const std::string key = decisionKey();
    if (hintShown_ && key != hintKey_)
        hintShown_ = false;

    int shownBoard = static_cast<int>(h.board.size());
    if (h.finished)
        shownBoard = std::min(shownBoard, c.st.revealCount);
    std::vector<int> board(h.board.begin(), h.board.begin() + shownBoard);

    s["ready"] = true;
    s["handId"] = h.id;
    s["street"] = str(hl::streetName(h.street));
    s["board"] = pokerqt::cards(board);
    s["pot"] = t.potTotal();
    // Chips already in the middle; the bets still in front of the players are on the seats.
    s["potCenter"] = h.finished ? t.potTotal() : h.pot;
    // Main pot and side pots, once somebody is all-in for less. While betting goes on, a level only counts
    // as a side pot when an all-in player is capped there, and chips nobody has matched yet are left out.
    QVariantList pots;
    if (h.finished) {
        if (h.results.pots.size() > 1)
            for (const auto& p : h.results.pots)
                pots << p.amount;
    } else {
        const auto levels = t.buildPots();
        int amount = 0;
        for (std::size_t i = 0; i < levels.size(); ++i) {
            if (levels[i].eligible.size() > 1)
                amount += levels[i].amount;
            bool capped = i + 1 == levels.size();
            if (!capped)
                for (int seat : levels[i].eligible) {
                    const auto& next = levels[i + 1].eligible;
                    if (std::find(next.begin(), next.end(), seat) == next.end() && h.p(seat).allIn)
                        capped = true;
                }
            if (capped && amount > 0) {
                pots << amount;
                amount = 0;
            }
        }
        if (pots.size() < 2)
            pots.clear();
    }
    s["pots"] = pots;
    // The five cards that won, lit up at the showdown.
    std::vector<int> winning;
    if (c.st.handOver && !h.results.uncontested)
        for (const auto& sd : h.results.showdown)
            if (auto it = h.results.winnings.find(sd.seat); it != h.results.winnings.end() && it->second > 0)
                winning.insert(winning.end(), sd.bestCards.begin(), sd.bestCards.end());
    s["winCards"] = pokerqt::cards(winning);
    s["blinds"] = QStringLiteral("%1/%2").arg(h.sb).arg(h.bb) + (h.ante ? QStringLiteral(" ante %1").arg(h.ante) : QString());
    s["bb"] = h.bb;
    s["mode"] = str(settings.mode);
    s["level"] = c.st.level + 1;
    s["paused"] = c.paused();
    s["handOver"] = c.st.handOver;
    s["heroBusted"] = c.st.heroBusted;
    s["startingStack"] = c.startingStack;
    s["gameOver"] = QVariantMap{{"active", c.st.gameOver.active}, {"won", c.st.gameOver.won},
                                {"place", c.st.gameOver.place}, {"of", c.st.gameOver.of}};
    s["beginner"] = settings.beginnerMode;

    std::map<int, const hl::ShowdownHand*> shown;
    if (h.finished && !h.results.uncontested)
        for (const auto& sd : h.results.showdown)
            shown[sd.seat] = &sd;

    QVariantList seats;
    for (int seat = 0; seat < t.numSeats; ++seat) {
        const hl::SeatPlayer& sp = t.seats[seat];
        if (!sp.occupied)
            continue;
        const hl::HandPlayer& hp = h.p(seat);
        const bool hero = seat == c.heroSeat;
        QVariantMap m;
        m["seat"] = seat;
        m["hero"] = hero;
        m["name"] = str(sp.name);
        m["inHand"] = hp.inHand;
        m["stack"] = hp.inHand ? hp.stack : sp.stack;
        m["bet"] = hp.inHand ? hp.bet : 0;
        m["folded"] = hp.folded;
        m["allIn"] = hp.allIn;
        m["out"] = sp.sittingOut || (!hp.inHand && sp.stack <= 0);
        m["position"] = str(hp.position);
        m["button"] = seat == h.buttonSeat;
        const bool reveal = hero || shown.count(seat) || (settings.showAllCards && hp.inHand);
        m["cards"] = hp.inHand && !(hp.folded && !hero) ? (reveal ? QVariant(pokerqt::cards({hp.hole[0], hp.hole[1]}))
                                                                  : QVariant(QStringList{"??", "??"}))
                                                       : QVariant(QStringList());
        // Not before the last card is out: it would give the runout away.
        m["handName"] = c.st.handOver && shown.count(seat) ? str(shown[seat]->handName) : QString();
        auto win = h.results.winnings.find(seat);
        m["won"] = c.st.handOver && win != h.results.winnings.end() ? win->second : 0;
        auto eq = c.st.allInEquity.find(seat);
        m["equity"] = eq == c.st.allInEquity.end() || !settings.allInEquity ? -1.0 : eq->second;
        auto flash = c.st.flashes.find(seat);
        m["flash"] = flash == c.st.flashes.end() ? QString() : str(flash->second);
        auto chat = c.st.chats.find(seat);
        m["chat"] = chat == c.st.chats.end() ? QString() : str(chat->second.text);
        const bool thinking = c.st.thinkingSeat == seat;
        m["thinking"] = thinking;
        m["thinkProgress"] = thinking && c.st.thinkUntil > c.st.thinkFrom
            ? std::clamp((c.now() - c.st.thinkFrom) / (c.st.thinkUntil - c.st.thinkFrom), 0.0, 1.0) : 0.0;
        m["toAct"] = !h.finished && h.actor == seat;
        auto bot = c.bots.find(seat);
        if (bot != c.bots.end()) {
            m["color"] = QColor::fromRgb(bot->second.color).name();
            m["profile"] = settings.revealProfiles ? str(hl::profile(bot->second.profileKey).label) : QString();
            m["hud"] = settings.showHud ? hudLine(stats, sp.id) : QString();
        }
        seats << m;
    }
    s["seats"] = seats;
    s["thinkingName"] = c.st.thinkingSeat >= 0 ? str(t.seats[c.st.thinkingSeat].name) : QString();

    const hl::HandPlayer& heroHp = h.p(c.heroSeat);
    s["heroHand"] = heroHp.inHand ? str(hl::analyzeHand({heroHp.hole[0], heroHp.hole[1]}, board).name) : QString();
    s["heroFolded"] = heroHp.inHand && heroHp.folded && !h.finished;

    QStringList log;
    const int start = std::max(0, static_cast<int>(c.st.log.size()) - 40);
    for (int i = start; i < static_cast<int>(c.st.log.size()); ++i)
        log << str(c.st.log[i]);
    s["log"] = log;

    // ---- Your decision ----
    const bool awaiting = c.st.awaitingHero && c.st.spot && !c.paused();
    s["awaitingHero"] = awaiting;
    if (awaiting) {
        const hl::Legal l = t.legal();
        const hl::Spot& sp = *c.st.spot;
        if (key != amountKey_ || amount_ < l.minTo || amount_ > l.maxTo) {
            amountKey_ = key;
            int a;
            if (h.street == hl::Street::Preflop)
                a = h.raiseCount == 0 ? static_cast<int>(std::lround(2.5 * h.bb)) : l.currentBet * 3;
            else if (l.canBet)
                a = l.myBet + static_cast<int>(std::lround(0.5 * l.pot));
            else
                a = static_cast<int>(std::lround(l.currentBet * 2.5));
            if (settings.beginnerMode && settings.showSuggestion
                && (sp.recommended.type == hl::Act::Bet || sp.recommended.type == hl::Act::Raise))
                a = sp.recommended.amount;
            amount_ = std::clamp(a, l.minTo, std::max(l.minTo, l.maxTo));
            emit amountChanged();
        }
        s["legal"] = QVariantMap{{"toCall", l.toCall}, {"canCheck", l.canCheck}, {"canCall", l.canCall},
                                 {"canBet", l.canBet}, {"canRaise", l.canRaise}, {"minTo", l.minTo},
                                 {"maxTo", l.maxTo}, {"pot", l.pot}, {"stack", l.stack},
                                 {"step", std::max(1, h.bb)}};

        std::vector<std::pair<QString, int>> presets;
        if (h.street == hl::Street::Preflop) {
            if (h.raiseCount == 0) {
                presets = {{"2.5bb", int(std::lround(2.5 * h.bb))}, {"3bb", 3 * h.bb}, {"4bb", 4 * h.bb}};
            } else {
                presets = {{"3x", l.currentBet * 3}, {"4x", l.currentBet * 4}};
            }
            presets.push_back({"Pot", l.currentBet + l.pot + l.toCall});
        } else if (l.canBet) {
            presets = {{"⅓", l.myBet + int(std::lround(0.33 * l.pot))}, {"½", l.myBet + int(std::lround(0.5 * l.pot))},
                       {"⅔", l.myBet + int(std::lround(0.66 * l.pot))}, {"Pot", l.myBet + l.pot}};
        } else {
            presets = {{"2.5x", int(std::lround(l.currentBet * 2.5))}, {"Pot", l.currentBet + l.pot + l.toCall}};
        }
        presets.push_back({"All-in", l.maxTo});
        QVariantList p;
        for (const auto& [label, v] : presets)
            p << QVariantMap{{"label", label}, {"value", std::clamp(v, l.minTo, std::max(l.minTo, l.maxTo))}};
        s["presets"] = p;

        const hl::PlainAdvice adv = hl::beginnerAdvice(sp);
        QStringList reasons;
        for (const auto& r : adv.reasons)
            reasons << str(r);
        s["advice"] = QVariantMap{
            {"level", adv.level},
            {"strength", str(adv.strengthWord)},
            {"handLine", str(adv.handLine)},
            {"suggestion", str(adv.suggestion)},
            {"reasons", reasons},
            {"equity", sp.equity},
            {"needed", sp.needed},
            {"preflop", sp.isPreflop},
            {"recommended", actionKind(sp.recommended.type)},
            {"recommendedLabel", str(sp.recommendedLabel)},
            {"show", (settings.beginnerMode && settings.showSuggestion) || hintShown_},
        };
    } else if (heroHp.inHand) {
        std::vector<int> b = board;
        const hl::HandAnalysis ha = hl::analyzeHand({heroHp.hole[0], heroHp.hole[1]}, b);
        s["heroHandLine"] = "You have " + str(ha.name)
            + (ha.detail.empty() || b.empty() ? QString() : " (" + str(ha.detail) + ")") + ".";
    }

    // ---- The coach's verdict on your last decision ----
    if (c.st.lastGrade && settings.coachMode != "off") {
        const hl::Grade& g = *c.st.lastGrade;
        if (settings.coachMode == "all" || static_cast<int>(g.grade) >= static_cast<int>(hl::GradeLevel::Inaccuracy)) {
            QStringList lines;
            for (const auto& l : g.lines)
                lines << str(l);
            s["grade"] = QVariantMap{
                {"level", static_cast<int>(g.grade)},
                {"label", str(hl::gradeLabel(g.grade))},
                {"symbol", str(hl::gradeSymbol(g.grade))},
                {"summary", str(hl::plainSummary(g))},
                {"heroLabel", str(g.heroLabel)},
                {"bestLabel", str(g.bestLabel)},
                {"evLossBB", g.hasEvLoss ? g.evLossBB : 0.0},
                {"street", str(hl::streetName(g.street))},
                {"lines", lines},
            };
        }
    }
    return s;
}
