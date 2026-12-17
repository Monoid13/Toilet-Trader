package holdem

import kotlin.math.ln1p

// Bot decision-making: the strategy core plus human-like behaviour: mixed strategies, tilt,
// bet-sizing tells, rounding to "human" amounts and realistic think time.
class BotMemory(var tilt: Double = 0.0) {
    fun afterHand(netBB: Double, badBeat: Boolean, prof: Profile) {
        tilt *= 0.88
        val resist = prof.tiltResist
        if (badBeat) tilt += 0.45 * (1 - resist)
        if (netBB < -25) tilt += minOf(0.4, (-netBB / 100) * (1 - resist))
        if (netBB > 30) tilt *= 0.7
        tilt = clampd(tilt, 0.0, 1.0)
    }
}

class Decision(val action: Action, val thinkMs: Int = 500, val chat: String = "")

fun sampleOption(options: List<Option>, rng: Rng): Option {
    var total = 0.0
    for (o in options) total += maxOf(0.0, o.w)
    if (total <= 0) return options.last()
    var x = rng.next() * total
    for (o in options) {
        x -= maxOf(0.0, o.w)
        if (x <= 0) return o
    }
    return options.last()
}

fun humanRound(amount: Double, bb: Int, rng: Rng, skill: Double): Int {
    var a = amount * (1 + (rng.next() - 0.5) * 0.12 * (1.2 - skill))
    val unit = if (a < 10 * bb) maxOf(1.0, bb / 2.0) else if (a < 40 * bb) bb.toDouble() else if (a < 150 * bb) bb * 5.0 else bb * 10.0
    a = cround(a / unit) * unit
    return maxOf(1, lround(a).toInt())
}

fun randomChat(kind: String, rng: Rng): String {
    val lines = chatLines(kind)
    if (lines.isEmpty()) return ""
    return lines[rng.below(lines.size)]
}

private fun thinkTime(v: View, a: Action, difficulty: Double, strength: Double, prof: Profile, rng: Rng): Int {
    val potBB = v.potTotal.toDouble() / v.bb
    var ms = if (v.street == Street.Preflop) 450.0 else 800.0
    ms += difficulty * 2200
    ms += ln1p(potBB) * 220
    if (v.street == Street.River) ms += 500
    if (a.type == Act.Fold && v.street == Street.Preflop && difficulty < 0.2) ms = 250 + rng.next() * 400
    if (isAggressive(a.type) && a.amount >= v.legal.maxTo) ms += 900
    if (strength > 0.85 && rng.next() < prof.hollywood) ms += 1500 + rng.next() * 2000
    ms *= 0.7 + rng.next() * 0.7
    return clampd(ms, 200.0, 9000.0).toInt()
}

private fun difficultyOf(opts: List<Option>): Double {
    val ws = opts.map { it.w }.sortedDescending()
    return 1 - (ws[0] - (if (ws.size > 1) ws[1] else 0.0))
}

fun decideBot(t: Table, seat: Int, prof: Profile, mem: BotMemory?, tracker: RangeTracker, rng: Rng, iterationsScale: Double = 1.0): Decision {
    val v = buildView(t, seat)
    val legal = v.legal
    val tilt = mem?.tilt ?: 0.0
    val iterations = ((300 + prof.skill * 900) * iterationsScale).toInt()
    val p = v.potTotal.toDouble()
    var choice: Option
    var difficulty = 0.3
    val strength: Double

    if (v.street == Street.Preflop) {
        val s = preflopStrategy(v, tracker, prof, rng, iterations, tilt)
        choice = sampleOption(s.options, rng)
        difficulty = difficultyOf(s.options)
        strength = 1 - s.meta.pct
    } else {
        val r = postflopOptions(v, tracker, prof, rng, iterations, tilt)
        strength = r.equity
        var chosen: Option? = null
        if (legal.toCall == 0 && r.equity > 0.85 && rng.next() < prof.trap) {
            for (o in r.options) if (o.type == Act.Check) chosen = o
        }
        if (chosen != null) choice = chosen
        else {
            val weighted = chooseWeights(r.options, prof, p, tilt)
            if (prof.sizingTell) {
                val aggr = weighted.filter { isAggressive(it.type) }.toMutableList()
                val aggrW = aggr.sumOf { it.w }
                if (aggr.size > 1 && aggrW > 0) {
                    aggr.sortBy { it.amount }
                    val n = aggr.size
                    val pick = if (r.equity > 0.72) aggr[minOf(n - 1, (n * 0.75).toInt())] else if (r.equity < 0.4) aggr[0] else aggr[n / 3]
                    for (o in aggr) o.w = if (o === pick) aggrW else 0.0
                }
            }
            choice = sampleOption(weighted, rng)
            difficulty = difficultyOf(weighted)
        }
    }

    var action = Action(choice.type, 0)
    if (isAggressive(choice.type)) {
        var amt = choice.amount
        if (amt < legal.maxTo) amt = humanRound(amt.toDouble(), v.bb, rng, prof.skill)
        amt = maxOf(legal.minTo, minOf(legal.maxTo, amt))
        if (amt >= legal.maxTo * 0.93) amt = legal.maxTo
        action = Action(if (legal.canBet) Act.Bet else Act.Raise, amt)
        if (!legal.canBet && !legal.canRaise) action = Action(if (legal.toCall > 0) Act.Call else Act.Check, 0)
    } else if (choice.type == Act.Call)
        action = Action(if (legal.toCall > 0) Act.Call else Act.Check, 0)
    else if (choice.type == Act.Check && legal.toCall > 0)
        action = Action(Act.Fold, 0)
    else if (choice.type == Act.Fold && legal.toCall == 0)
        action = Action(Act.Check, 0)

    val think = thinkTime(v, action, difficulty, strength, prof, rng)
    val chat = if (tilt > 0.5 && isAggressive(action.type) && rng.next() < 0.15) randomChat("tiltPlay", rng) else ""
    return Decision(action, think, chat)
}
