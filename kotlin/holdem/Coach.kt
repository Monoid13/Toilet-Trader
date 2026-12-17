package holdem

import java.util.TreeMap
import kotlin.math.abs

// The coach analyses your spot with the same information you have (public actions + your cards),
// recommends an action and grades what you did by estimated EV loss.
enum class GradeLevel { Best, Good, Inaccuracy, Mistake, Blunder }

fun gradeLabel(g: GradeLevel) = listOf("Best", "Good", "Inaccuracy", "Mistake", "Blunder")[g.ordinal]
fun gradeSymbol(g: GradeLevel) = listOf("*", "ok", "?!", "?", "??")[g.ordinal]
fun gradeScore(g: GradeLevel) = doubleArrayOf(1.0, 0.85, 0.5, 0.2, 0.0)[g.ordinal]

class LeakTag(val key: String, val label: String, val tip: String)

val leakTags = listOf(
    LeakTag("preflop-too-loose", "Playing too many hands preflop", "Tighten up, especially out of position. The Opening ranges screen shows which hands to open from each seat."),
    LeakTag("preflop-too-tight", "Folding playable hands preflop", "You pass up profitable opens and defends. Late position and the big blind can play much wider."),
    LeakTag("open-limp", "Open-limping", "Entering the pot with a call forfeits the initiative. Raise or fold when first in."),
    LeakTag("passive-preflop", "Flatting hands that should 3-bet", "Premium hands make more money as a 3-bet; build the pot when you are ahead."),
    LeakTag("loose-call", "Calling without the right price", "Compare your equity with the pot odds before calling. The panel shows the equity you need."),
    LeakTag("overfold", "Folding too often vs bets", "If you fold more than the bet size implies, opponents profit by bluffing you. Bots will notice."),
    LeakTag("missed-value", "Missing value bets", "When worse hands will call, bet. Checking strong hands lets opponents realise equity for free."),
    LeakTag("missed-bluff", "Missing good bluffs", "Weak hands that cannot win at showdown are often the best bluffs when villain folds enough."),
    LeakTag("bad-bluff", "Bluffing in bad spots", "Bluff when villain's range is weak or capped and they fold often. Avoid bluffing calling stations."),
    LeakTag("passive", "Calling where raising is better", "Strong hands and good semi-bluffs often prefer raising for value and fold equity."),
    LeakTag("sizing", "Suboptimal bet sizing", "Size up with strong hands vs sticky players, size down for thin value and cheap bluffs."),
    LeakTag("bad-allin", "Poor all-in decisions", "In all-in spots compare equity vs the opponent's range with the price you are getting."),
)

fun leakTag(key: String) = leakTags.firstOrNull { it.key == key }

class OppRangeInfo(val seat: Int, val name: String, val width: Double)

class Spot {
    var view = View()
    var info = HandAnalysis()
    var pot = 0; var toCall = 0; var cardsToCome = 0
    var needed = 0.0; var spr = 0.0; var equity = 0.0; var bestEV = 0.0
    var ip = false; var isPreflop = true
    val oppRanges = mutableListOf<OppRangeInfo>()
    var preflop = PreflopResult()
    var postflop = PostflopResult()
    var recommended = Action()
    var recommendedLabel = ""
    val mix = mutableListOf<Pair<String, Double>>()
}

class Grade {
    var grade = GradeLevel.Good
    var hasEvLoss = false
    var evLoss = 0.0; var evLossBB = 0.0
    var heroLabel = ""; var bestLabel = ""
    var street = Street.Preflop
    val lines = mutableListOf<String>()
    val tags = mutableListOf<String>()
    var equity = 0.0; var needed = 0.0
}

// Plain-language guidance for beginners (no jargon).
class PlainAdvice {
    var level = 0
    var strengthWord = ""
    var handLine = ""
    var suggestion = ""
    val reasons = mutableListOf<String>()
}

fun fmtPct(x: Double, digits: Int = 0) = pctStr(x, digits)

fun fmtChips(x: Double): String {
    val v = lround(x)
    return (if (v >= 0) "+" else "\u2212") + abs(v).toString()
}

private val namedSizes = listOf(0.25 to "1/4 pot", 0.33 to "1/3 pot", 0.5 to "1/2 pot", 0.66 to "2/3 pot", 0.75 to "3/4 pot", 1.0 to "pot",
    1.5 to "1.5x pot", 2.0 to "2x pot")

fun sizeName(f: Double): String {
    var best = namedSizes[0]
    for (n in namedSizes) if (abs(n.first - f) < abs(best.first - f)) best = n
    if (abs(best.first - f) < 0.06) return best.second
    return lround(f * 100).toInt().toString() + "% pot"
}

fun actionLabel(t: Act, amount: Int, v: View): String = when (t) {
    Act.Fold -> "Fold"
    Act.Check -> "Check"
    Act.Call -> "Call " + (if (amount != 0) amount else v.legal.toCall)
    Act.Bet, Act.Raise, Act.AllIn -> when {
        t == Act.AllIn || amount >= v.legal.maxTo -> "All-in"
        t == Act.Bet && v.potTotal > 0 -> "Bet $amount (" + sizeName((amount - v.me.bet).toDouble() / v.potTotal) + ")"
        else -> "Raise to $amount"
    }
    else -> actName(t)
}

private fun norm(a: Act) = if (a == Act.Bet) Act.Raise else a

fun analyzeSpot(t: Table, seat: Int, tracker: RangeTracker, rng: Rng, iterations: Int = 1600): Spot {
    val s = Spot()
    s.view = buildView(t, seat)
    val v = s.view
    s.info = analyzeHand(listOf(v.hole[0], v.hole[1]), v.board)
    s.pot = v.potTotal
    s.toCall = v.legal.toCall
    s.needed = if (s.toCall > 0) s.toCall.toDouble() / (s.pot + s.toCall) else 0.0
    s.spr = effectiveStack(v).toDouble() / maxOf(1, s.pot)
    s.ip = isInPosition(v)
    s.cardsToCome = if (v.street == Street.Flop) 2 else if (v.street == Street.Turn) 1 else 0
    s.isPreflop = v.street == Street.Preflop
    for (o in liveOpponents(v)) s.oppRanges.add(OppRangeInfo(o.seat, o.name, tracker.width(o.seat)))
    val coach = coachProfile
    if (s.isPreflop) {
        s.preflop = preflopStrategy(v, tracker, coach, rng, iterations)
        if (s.preflop.meta.equity >= 0) s.equity = s.preflop.meta.equity
        else {
            val os = liveOpponents(v).map { Opponent(range = tracker.range(it.seat)) }
            s.equity = calcEquity(v.hole, emptyList(), os, 1000, rng).equity
        }
        var best = s.preflop.options[0]
        for (o in s.preflop.options) if (o.w > best.w) best = o
        s.recommended = Action(best.type, best.amount)
        s.recommendedLabel = actionLabel(best.type, best.amount, v)
        for (o in s.preflop.options) if (o.w > 0.04) s.mix.add(actionLabel(o.type, o.amount, v) to o.w)
    } else {
        s.postflop = postflopOptions(v, tracker, coach, rng, iterations)
        s.equity = s.postflop.equity
        var best = s.postflop.options[0]
        for (o in s.postflop.options) if (o.ev > best.ev) best = o
        s.recommended = Action(best.type, best.amount)
        s.recommendedLabel = actionLabel(best.type, best.amount, v)
        s.bestEV = best.ev
    }
    return s
}

fun gradeDecision(spot: Spot, action: Action): Grade {
    val v = spot.view
    val bb = v.bb
    val p = v.potTotal.toDouble()
    val g = Grade()
    g.street = v.street
    g.equity = spot.equity
    g.needed = spot.needed
    g.bestLabel = spot.recommendedLabel
    var heroType = action.type
    var heroAmount = action.amount
    if (heroType == Act.AllIn) {
        if (v.legal.canBet || v.legal.canRaise) {
            heroType = if (v.legal.canBet) Act.Bet else Act.Raise
            heroAmount = v.legal.maxTo
        } else heroType = if (v.legal.toCall > 0) Act.Call else Act.Check
    }
    if (heroType == Act.Call && v.legal.toCall == 0) heroType = Act.Check
    g.heroLabel = actionLabel(heroType, if (heroType == Act.Call) v.legal.toCall else heroAmount, v)
    val hn = norm(heroType)

    val info = spot.info
    var handLine = if (info.detail.isEmpty()) info.name else info.name + " - " + info.detail
    if (info.draws.description.isNotEmpty()) handLine += " + " + info.draws.text()
    g.lines.add("Your hand: $handLine.")

    if (spot.isPreflop) {
        val st = spot.preflop
        g.lines.addAll(st.notes)
        val byType = TreeMap<Act, Double>()
        for (o in st.options) byType[norm(o.type)] = (byType[norm(o.type)] ?: 0.0) + o.w
        if (hn == Act.Check && !byType.containsKey(Act.Check)) byType[Act.Check] = byType.getOrPut(Act.Call) { 0.0 }
        val wHero = byType[hn] ?: 0.0
        var bestType = Act.Fold
        var bestW = -1.0
        for ((t, w) in byType) if (w > bestW) {
            bestW = w
            bestType = t
        }
        if (st.evBased) {
            val evs = TreeMap<Act, Double>()
            for (o in st.options) evs[norm(o.type)] = o.ev
            var bestEV = -1e18
            for (e in evs.values) bestEV = maxOf(bestEV, e)
            val heroEV = evs[hn] ?: evs.getOrPut(Act.Call) { 0.0 }
            g.hasEvLoss = true
            g.evLoss = maxOf(0.0, bestEV - heroEV)
            var line = "EV (relative to folding):"
            for ((t, e) in evs) line += " " + actName(t) + " " + fmtChips(e) + ";"
            g.lines.add(line)
        }
        g.grade = if (wHero >= 0.45 || wHero >= bestW - 0.08) (if (hn == bestType) GradeLevel.Best else GradeLevel.Good)
        else if (wHero >= 0.18) GradeLevel.Good
        else if (wHero >= 0.05) GradeLevel.Inaccuracy
        else GradeLevel.Mistake
        val hp = st.meta.pct
        if (hn == Act.Fold && hp <= 0.035 && v.legal.toCall < (v.me.stack + v.me.bet) * 0.5) g.grade = GradeLevel.Blunder
        if (hn != Act.Fold && hn != Act.Check && hp > 0.8 && bestType == Act.Fold && st.meta.ctx.raises >= 1) g.grade = GradeLevel.Blunder
        if (g.hasEvLoss && g.grade != GradeLevel.Best) {
            val lossBB = g.evLoss / bb
            g.grade = if (lossBB < 0.5) GradeLevel.Good else if (lossBB < 2) GradeLevel.Inaccuracy else if (lossBB < 6) GradeLevel.Mistake else GradeLevel.Blunder
            if (st.evBased) g.tags.add("bad-allin")
        }
        if (g.grade != GradeLevel.Best && g.grade != GradeLevel.Good) {
            val ctx = st.meta.ctx
            if (hn == Act.Fold) g.tags.add("preflop-too-tight")
            else if (hn == Act.Call && ctx.raises == 0 && v.me.position != "BB" && v.me.position != "SB") g.tags.add("open-limp")
            else if (hn == Act.Call && bestType == Act.Raise) g.tags.add("passive-preflop")
            else if (bestType == Act.Fold) g.tags.add("preflop-too-loose")
        }
        var mix = "Coach strategy: "
        for (i in spot.mix.indices) mix += (if (i != 0) " / " else "") + spot.mix[i].first + " " + fmtPct(spot.mix[i].second)
        g.lines.add("$mix.")
    } else {
        val res = spot.postflop
        val opts = res.options
        var best = opts[0]
        for (o in opts) if (o.ev > best.ev) best = o
        var heroOpt = Option()
        var found = false
        if (hn == Act.Raise) {
            for (o in opts) if (norm(o.type) == Act.Raise && o.amount == minOf(heroAmount, v.legal.maxTo)) {
                heroOpt = o
                found = true
            }
            if (!found) {
                val rng = Rng(heroAmount.toLong() * 7919 + v.handId)
                heroOpt = evalAmount(res, heroAmount, rng)
            }
        } else {
            for (o in opts) if (norm(o.type) == hn) {
                heroOpt = o
                found = true
            }
            if (!found) heroOpt = opts[0]
        }
        g.hasEvLoss = true
        g.evLoss = maxOf(0.0, best.ev - heroOpt.ev)
        val rel = g.evLoss / maxOf(p, 4.0 * bb)
        val lossBB = g.evLoss / bb
        val sameType = norm(best.type) == hn
        val sameSize = !sameType || hn != Act.Raise || abs(best.amount - heroAmount) <= maxOf(bb.toDouble(), best.amount * 0.15)
        g.grade = if (sameType && sameSize) GradeLevel.Best
        else if (rel < 0.04 || lossBB < 0.35) GradeLevel.Good
        else if (rel < 0.14) GradeLevel.Inaccuracy
        else if (rel < 0.35) GradeLevel.Mistake
        else GradeLevel.Blunder

        g.lines.add("Equity vs " + (if (spot.oppRanges.size > 1) "their estimated ranges: " else "the estimated range: ") + fmtPct(res.equity) +
            (if (spot.cardsToCome != 0) "." else " (river: no more cards)."))
        if (v.legal.toCall > 0) {
            var l = "Pot odds: call " + v.legal.toCall + " to win " + p.toInt() + " -> you need " + fmtPct(spot.needed) + " equity"
            if (res.real < 0.95) l += " (out of position you realise only ~" + fmtPct(res.real) + " of it)"
            g.lines.add("$l.")
        }
        if (spot.cardsToCome != 0 && info.outs.drawOuts > 0) {
            var l = "Draw: " + info.outs.drawOuts + " outs to a straight/flush = " + fmtPct(outsToEquity(info.outs.drawOuts, 1)) + " next card"
            if (spot.cardsToCome == 2) l += ", " + fmtPct(outsToEquity(info.outs.drawOuts, 2)) + " by the river (rule of 2 and 4)"
            g.lines.add("$l.")
        }
        val order = IntArray(opts.size) { it }
        cppSort(order) { a, b -> opts[a].ev > opts[b].ev }
        var evl = "EV estimates (chips, vs folding): "
        for (i in 0 until minOf(order.size, 4)) {
            val o = opts[order[i]]
            evl += (if (i != 0) " / " else "") + actionLabel(o.type, o.amount, v) + " " + fmtChips(o.ev)
        }
        g.lines.add("$evl.")
        if (norm(best.type) == Act.Raise) {
            val add = best.amount - v.me.bet
            g.lines.add("Best: " + actionLabel(best.type, best.amount, v) + " - villain folds ~" + fmtPct(best.foldAll) + "; when called you have ~" +
                fmtPct(best.eqCalled) + ". A pure bluff needs " + fmtPct(add / (p + add)) + " folds to break even.")
        } else g.lines.add("Best: " + actionLabel(best.type, best.amount, v) + ".")

        if (g.grade != GradeLevel.Best && g.grade != GradeLevel.Good) {
            val bt = norm(best.type)
            if (hn == Act.Fold && (bt == Act.Call || bt == Act.Raise)) g.tags.add("overfold")
            else if (hn == Act.Call && bt == Act.Fold) g.tags.add("loose-call")
            else if (hn == Act.Check && bt == Act.Raise) g.tags.add(if (best.eqCalled >= 0.5) "missed-value" else "missed-bluff")
            else if (hn == Act.Raise && bt == Act.Raise) g.tags.add("sizing")
            else if (hn == Act.Call && bt == Act.Raise) g.tags.add(if (best.eqCalled >= 0.5) "passive" else "missed-bluff")
            else if (hn == Act.Raise) g.tags.add("bad-bluff")
        }
        for (t in g.tags) {
            if (t == "overfold") g.lines.add("Folding gives up a profitable call: the price is good enough for your equity.")
            if (t == "loose-call") g.lines.add("Calling loses money long-term: your equity is below the price you are getting.")
            if (t == "missed-value") g.lines.add("You checked a hand that is ahead of villain's calling range: bet for value.")
        }
    }
    g.evLossBB = g.evLoss / bb
    return g
}

// ---------- beginner helpers ----------

fun plainAction(t: Act) = when (t) {
    Act.Fold -> "give up this hand"
    Act.Check -> "pass for free"
    Act.Call -> "match the bet"
    Act.Bet -> "put chips in first"
    Act.Raise -> "bet more than them"
    Act.AllIn -> "bet all your chips"
    else -> ""
}

private fun lowerFirst(s: String) = if (s.isEmpty()) s else s[0].lowercaseChar() + s.substring(1)

private val strengthWords = listOf("Weak", "So-so", "Decent", "Strong", "Very strong")

fun beginnerAdvice(spot: Spot): PlainAdvice {
    val a = PlainAdvice()
    val v = spot.view
    if (spot.isPreflop) {
        val p = spot.preflop.meta.pct
        a.level = if (p <= 0.05) 4 else if (p <= 0.15) 3 else if (p <= 0.35) 2 else if (p <= 0.6) 1 else 0
    } else {
        val e = spot.equity
        a.level = if (e >= 0.85) 4 else if (e >= 0.65) 3 else if (e >= 0.45) 2 else if (e >= 0.25) 1 else 0
    }
    a.strengthWord = strengthWords[a.level]
    val info = spot.info
    a.handLine = "You have " + (if (spot.isPreflop) info.name else lowerFirst(info.name)) +
        (if (info.detail.isEmpty() || spot.isPreflop) "" else " (" + info.detail + ")") + "."
    if (info.detail == "pair on board" || info.detail == "playing the board")
        a.handLine += " Careful: that comes from the shared cards, so every player has it too - your own cards add little."

    val t = spot.recommended.type
    val allIn = (t == Act.Bet || t == Act.Raise) && spot.recommended.amount >= v.legal.maxTo
    var label = actionLabel(t, spot.recommended.amount, v)
    val paren = label.indexOf(" (")
    if (paren >= 0) label = label.substring(0, paren)
    a.suggestion = label + " - " + plainAction(if (allIn) Act.AllIn else t)

    if (spot.isPreflop) {
        a.reasons.add(info.name + " is in the top " + fmtPct(spot.preflop.meta.pct) + " of starting hands.")
        val raises = spot.preflop.meta.ctx.raises
        when (t) {
            Act.Fold -> a.reasons.add(if (raises != 0) "Someone has already raised, so you need a better hand to play."
                else "Starting with weak cards loses chips over time - waiting for a better hand is fine.")
            Act.Raise -> a.reasons.add(if (raises != 0) "Your hand is strong enough to raise again."
                else "Good hands play best with a raise: it builds the pot and can win it straight away.")
            Act.Call -> a.reasons.add("Your hand is worth seeing the flop for this price.")
            Act.Check -> a.reasons.add("You are in the big blind and nobody raised, so you see the flop for free.")
            else -> {}
        }
        if (v.me.position == "BTN" || v.me.position == "CO") a.reasons.add("You act late in this hand (good position), so you can play a few more hands.")
        else if (v.me.position == "UTG" || v.me.position == "UTG+1" || v.me.position == "LJ")
            a.reasons.add("You act early, so many players still act after you - play only good hands.")
    } else {
        a.reasons.add("You win about " + fmtPct(spot.equity) + " of the time against the hands your opponents are likely to have.")
        if (v.legal.toCall > 0)
            a.reasons.add("It costs " + v.legal.toCall + " to stay in. That is worth it if you win at least " + fmtPct(spot.needed) + " of the time.")
        if (spot.cardsToCome != 0 && info.outs.drawOuts > 0)
            a.reasons.add(info.outs.drawOuts.toString() + " cards can complete your " + (if (info.draws.description.isEmpty()) "draw" else info.draws.description.first()) +
                " (about " + fmtPct(outsToEquity(info.outs.drawOuts, spot.cardsToCome)) + (if (spot.cardsToCome == 2) " by the river)." else " on the river)."))
        when (t) {
            Act.Fold -> a.reasons.add("You are probably behind and the price is too high: folding saves chips.")
            Act.Call -> a.reasons.add("Your chance of winning is good enough for the price.")
            Act.Check -> a.reasons.add(if (a.level >= 3) "Checking can trap opponents into betting." else "Your hand is not strong enough to bet, and checking is free.")
            else -> for (o in spot.postflop.options)
                if (o.type == t && o.amount == spot.recommended.amount) {
                    if (o.eqCalled >= 0.5) a.reasons.add("Worse hands will pay you off: bet to win more.")
                    else a.reasons.add("This is a bluff: opponents fold often enough (about " + fmtPct(o.foldAll) + ") to make it profitable.")
                }
        }
    }
    return a
}

fun plainSummary(g: Grade): String {
    var better = lowerFirst(g.bestLabel)
    val paren = better.indexOf(" (")
    if (paren >= 0) better = better.substring(0, paren)
    var why = ""
    for (t in g.tags) {
        why = when (t) {
            "overfold" -> " You had a good enough chance to win for the price."
            "loose-call" -> " The price was too high for your chance of winning."
            "missed-value" -> " Your hand was strong - betting makes worse hands pay you."
            "missed-bluff" -> " A bet would have made better hands fold often enough."
            "bad-bluff" -> " Your opponents were unlikely to fold here."
            "preflop-too-loose" -> " This starting hand is too weak to play from here."
            "preflop-too-tight" -> " This starting hand is good enough to play from here."
            "open-limp" -> " When nobody has bet yet, raise or fold instead of just calling."
            "passive-preflop", "passive" -> " A strong hand makes more money by raising."
            "sizing" -> " The bet size made a difference."
            "bad-allin" -> " Your chance of winning did not justify the all-in price."
            else -> why
        }
    }
    return when (g.grade) {
        GradeLevel.Best -> "Great move!"
        GradeLevel.Good -> "Good move."
        GradeLevel.Inaccuracy -> "Okay, but $better was slightly better.$why"
        GradeLevel.Mistake -> "Mistake: $better was better.$why"
        else -> "Big mistake: $better was much better.$why"
    }
}
