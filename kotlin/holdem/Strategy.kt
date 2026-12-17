package holdem

import java.util.TreeMap
import java.util.TreeSet
import kotlin.math.exp
import kotlin.math.pow

// Decision core shared by the bots and the coach.
// Preflop: position-aware charts, range-vs-range thresholds and EV for stack-committing spots.
// Postflop: equity vs estimated ranges, fold equity from observed tendencies, EV per action.
class Option(
    var type: Act = Act.Fold, var amount: Int = 0, var w: Double = 0.0, var ev: Double = 0.0, var hasEv: Boolean = false,
    var foldAll: Double = -1.0, var eqCalled: Double = -1.0,
) {
    fun copy() = Option(type, amount, w, ev, hasEv, foldAll, eqCalled)
}

class PreflopCtx {
    var raises = 0; var limpers = 0; var callersAfterRaise = 0; var openerSeat = -1; var threeBettorSeat = -1
    var lastRaiserSeat = -1; var lastRaiseTo = 0; var iRaised = false
}

class PreflopMeta {
    var hand = ""; var position = ""
    var pct = 1.0; var effBB = 100.0; var width = -1.0; var equity = -1.0; var needed = -1.0
    var inChart = false
    var ctx = PreflopCtx()
}

class PreflopResult {
    var options = listOf<Option>()
    val notes = mutableListOf<String>()
    val meta = PreflopMeta()
    var evBased = false
}

class PostflopResult {
    val options = mutableListOf<Option>()
    var equity = 0.0; var perceived = 0.0; var real = 1.0; var needed = 0.0; var percNoise = 0.0; var adapt = 1.0
    var ip = false
    var numOpp = 0; var iterations = 700; var maxReach = 0
    var view = View()
    val oppSeats = mutableListOf<Int>()
    val ranges = mutableListOf<Range>()
    val strengths = mutableListOf<Strengths>()
    var stats: StatsBook? = null
}

fun isAggressive(a: Act) = a == Act.Bet || a == Act.Raise
fun streetIndex(s: Street) = s.ordinal

private val bluff3betSet: ClassSet by lazy { parseRange("A5s-A2s, K9s-K6s, Q9s, J9s, T9s, T8s, 98s, 97s, 87s, 86s, 76s, 75s, 65s, 54s") }
private val speculativeSet: ClassSet by lazy { parseRange("22-99, A2s-A9s, KTs-K9s, QTs, Q9s, JTs, J9s, T9s, T8s, 98s, 87s, 76s, 65s, 54s") }

private val shoveBases = mapOf("UTG" to 0.12, "UTG+1" to 0.13, "UTG+2" to 0.14, "LJ" to 0.16, "HJ" to 0.19, "CO" to 0.25, "BTN" to 0.36,
    "SB" to 0.48, "BB" to 0.5)

private fun shoveBase(pos: String, n: Int): Double = if (n == 2) 0.62 else shoveBases[pos] ?: 0.2

private fun orderKey(p: ViewPlayer, n: Int) = if (p.orderFromButton == 0) n else p.orderFromButton

private fun sizeTo(v: View, to: Double): Int {
    var t = lround(to).toInt()
    if (t >= (v.me.stack + v.me.bet) * 0.42) t = v.legal.maxTo
    return maxOf(v.legal.minTo, minOf(v.legal.maxTo, t))
}

private fun opt(a: Act, amount: Int, w: Double) = Option(type = a, amount = amount, w = w)

fun liveOpponents(v: View): List<ViewPlayer> = v.players.filter { it.seat != v.me.seat && !it.folded }

fun isInPosition(v: View, vsSeat: Int = -1): Boolean {
    val meKey = orderKey(v.me, v.numPlayers)
    for (o in liveOpponents(v)) if ((vsSeat < 0 || o.seat == vsSeat) && orderKey(o, v.numPlayers) > meKey) return false
    return true
}

fun effectiveStack(v: View): Int {
    val mine = v.me.stack + v.me.bet
    var other = 0
    for (o in liveOpponents(v)) other = maxOf(other, o.stack + o.bet)
    return minOf(mine, other)
}

fun preflopContext(v: View): PreflopCtx {
    val c = PreflopCtx()
    c.lastRaiseTo = v.bb
    for (e in v.log) {
        if (e.street != Street.Preflop || e.blind || e.type == Act.Uncalled) continue
        if (e.type == Act.Raise) {
            c.raises++
            c.lastRaiserSeat = e.seat
            c.lastRaiseTo = e.to
            c.callersAfterRaise = 0
            if (c.raises == 1) c.openerSeat = e.seat
            if (c.raises == 2) c.threeBettorSeat = e.seat
            if (e.seat == v.me.seat) c.iRaised = true
        } else if (e.type == Act.Call) {
            if (c.raises == 0) c.limpers++ else c.callersAfterRaise++
        }
    }
    return c
}

fun chooseWeights(input: List<Option>, prof: Profile, pot: Double, tilt: Double = 0.0): List<Option> {
    val options = input.map { it.copy() }
    val skill = clampd(prof.skill * (1 - tilt * 0.4), 0.05, 1.0)
    val tau = (0.012 + (1 - skill) * 0.2) * (1 + tilt)
    fun cat(o: Option) = if (isAggressive(o.type)) 3 else o.type.ordinal
    val u = DoubleArray(options.size)
    for (i in options.indices) {
        val o = options[i]
        var x = o.ev / maxOf(1.0, pot)
        if (o.type == Act.Call) x += prof.callBias
        if (o.type == Act.Fold) x += prof.foldBias
        if (isAggressive(o.type)) x += prof.aggression + tilt * 0.08
        u[i] = x
    }
    val catU = TreeMap<Int, Double>()
    for (i in options.indices) {
        val c = cat(options[i])
        val cur = catU[c]
        if (cur == null || u[i] > cur) catU[c] = u[i]
    }
    var m = -1e18
    for (x in catU.values) m = maxOf(m, x)
    val catEx = TreeMap<Int, Double>()
    var catSum = 0.0
    for ((k, x) in catU) {
        val e = exp((x - m) / tau)
        catEx[k] = e
        catSum += e
    }
    val sizeTau = tau * 0.6
    val inner = TreeMap<Int, Double>()
    for (i in options.indices) {
        val c = cat(options[i])
        inner[c] = (inner[c] ?: 0.0) + exp((u[i] - catU.getValue(c)) / sizeTau)
    }
    for (i in options.indices) {
        val c = cat(options[i])
        options[i].w = (catEx.getValue(c) / catSum) * (exp((u[i] - catU.getValue(c)) / sizeTau) / inner.getValue(c))
    }
    return options
}

fun realization(s: Street, ip: Boolean, nOpp: Int): Double {
    if (s == Street.River) return 1.0
    val base = if (s == Street.Flop) (if (ip) 0.97 else 0.86) else (if (ip) 0.99 else 0.92)
    return clampd(base - 0.04 * (nOpp - 1), 0.6, 1.0)
}

private fun allInDecision(v: View, tracker: RangeTracker?, prof: Profile, rng: Rng, iterations: Int, res: PreflopResult): PreflopResult {
    val p = v.potTotal.toDouble()
    val opps = liveOpponents(v)
    val os = opps.map { Opponent(range = tracker?.range(it.seat)) }
    val eq = calcEquity(v.hole, emptyList(), os, iterations, rng).equity
    val callAmt = v.legal.toCall
    val real = if (callAmt >= v.me.stack) 1.0 else 0.9
    val options = mutableListOf<Option>()
    options.add(opt(Act.Fold, 0, 0.0).also { it.hasEv = true })
    options.add(opt(Act.Call, callAmt, 0.0).also {
        it.ev = eq * real * (p + callAmt) - callAmt
        it.hasEv = true
    })
    if (v.legal.canRaise) {
        val to = v.legal.maxTo
        val add = to - v.me.bet
        val ctx = res.meta.ctx
        val contFrac = if (ctx.raises >= 3) 0.7 else if (ctx.raises == 2) 0.5 else 0.4
        var foldAll = 1.0
        var potCalled = p + add
        val called = mutableListOf<Opponent>()
        for (o in opps) {
            if (o.allIn) {
                foldAll = 0.0
                called.add(Opponent(range = tracker?.range(o.seat)))
                continue
            }
            val fo = if (o.seat == ctx.lastRaiserSeat) 1 - contFrac else 0.92
            foldAll *= fo
            var r: Range? = null
            if (tracker != null) {
                val s = tracker.strengths(o.seat, emptyList(), listOf(v.hole[0], v.hole[1]))
                r = truncateTop(tracker.range(o.seat), s, 1 - fo)
            }
            called.add(Opponent(range = r))
            potCalled += (1 - fo) * (minOf(o.stack + o.bet, to) - o.bet)
        }
        val eqC = calcEquity(v.hole, emptyList(), called, (iterations * 0.7).toInt(), rng).equity
        options.add(opt(Act.Raise, to, 0.0).also {
            it.ev = foldAll * p + (1 - foldAll) * (eqC * potCalled - add)
            it.hasEv = true
        })
    }
    val needed = callAmt.toDouble() / (p + callAmt)
    res.meta.equity = eq
    res.meta.needed = needed
    res.notes.add("Big decision: " + res.meta.hand + " has ~" + pctStr(eq) + " equity vs the estimated range(s); calling needs " + pctStr(needed) + ".")
    res.options = chooseWeights(options, prof, p, 0.0)
    res.evBased = true
    return res
}

fun preflopStrategy(v: View, tracker: RangeTracker?, prof: Profile, rng: Rng, iterations: Int = 500, tilt: Double = 0.0): PreflopResult {
    val legal = v.legal
    val bb = v.bb
    val cls = classOf(v.hole[0], v.hole[1])
    val hc = R.classes[cls]
    val pct = R.percentile[cls].toDouble()
    val res = PreflopResult()
    val ctx = preflopContext(v)
    val n = v.numPlayers
    val loose = prof.looseness * (1 + tilt * 0.5)
    val effBB = effectiveStack(v).toDouble() / bb
    val pot = v.potTotal.toDouble()
    res.meta.hand = hc.name
    res.meta.pct = pct
    res.meta.position = v.me.position
    res.meta.effBB = effBB
    res.meta.ctx = ctx
    val canRaise = legal.canRaise
    fun raiseOpt(to: Double, w: Double) = opt(Act.Raise, sizeTo(v, to), w)

    val myTotal = v.me.stack + v.me.bet
    val committing = legal.toCall > 0 && (legal.toCall >= myTotal * 0.3 || (ctx.raises >= 1 && effBB <= 16) || ctx.raises >= 3)
    if (committing) return allInDecision(v, tracker, prof, rng, iterations, res)

    if (ctx.raises == 0) {
        if (v.me.position == "BB" && legal.toCall == 0) {
            val w = clampd(0.1 * loose * (1 + prof.aggression * 3), 0.03, 0.4)
            val pr = if (canRaise) softIn(pct, w) else 0.0
            res.meta.width = w
            res.notes.add("Option in the big blind: raise the top ~" + pctStr(w) + " vs limpers, otherwise check.")
            res.options = listOf(raiseOpt(bb * (3.5 + ctx.limpers), pr), opt(Act.Check, 0, 1 - pr))
            return res
        }
        var key = rfiKey(v.me.position, n)
        if (key.isEmpty()) key = v.me.position
        if (effBB <= 13) {
            var w = clampd(shoveBase(v.me.position, n) * (10.0 / maxOf(effBB, 1.0)).pow(0.7) * loose, 0.04, 0.95)
            if (ctx.limpers != 0) w *= 0.7
            val ps = softIn(pct, w)
            res.meta.width = w
            res.notes.add("Short stack (" + fixed(effBB, 1) + "bb): push/fold. Shove the top ~" + pctStr(w) + " from " + v.me.position + ".")
            res.options = listOf(opt(Act.Raise, legal.maxTo, ps), opt(Act.Fold, 0, 1 - ps))
            return res
        }
        val set = rfiSet(key)
        val width = if (set != null) rfiWidth(key) else 0.2
        val inChart = if (set != null) set[cls] else pct <= width
        val pRaise0: Double
        var w = width
        if (ctx.limpers > 0) {
            w = width * 0.75 * loose
            pRaise0 = softIn(pct, w)
            res.notes.add(ctx.limpers.toString() + " limper(s): isolate with a tighter range (~" + pctStr(w) + ").")
        } else if (loose <= 1)
            pRaise0 = if (inChart) softIn(pct, maxOf(width * loose * 1.25, 0.02)) else 0.0
        else
            pRaise0 = if (inChart) 1.0 else softIn(pct, width * loose)
        var pRaise = pRaise0
        if (prof.pfrMult > 0 && prof.pfrMult < 1) pRaise *= softIn(pct, width * prof.pfrMult * 1.4)
        res.meta.width = w
        res.meta.inChart = inChart
        if (ctx.limpers == 0)
            res.notes.add(hc.name + " is " + (if (inChart) "" else "not ") + "in the standard " + (if (key == "HU") "heads-up button" else v.me.position) +
                " opening range (~" + pctStr(width) + " of hands).")
        var pLimp = 0.0
        if (prof.limp > 0) {
            val lw = clampd(width * loose * 1.7, 0.0, 0.95)
            pLimp = (1 - pRaise) * softIn(pct, lw) * prof.limp
        } else if (ctx.limpers > 0 && speculativeSet[cls] && isInPosition(v))
            pLimp = (1 - pRaise) * 0.6
        else if (v.me.position == "SB" && n > 2 && speculativeSet[cls] && prof.skill < 0.9)
            pLimp = (1 - pRaise) * 0.3
        val openBB = if (prof.openSize > 0) prof.openSize else if (v.me.position == "SB") 3.0 else if (n == 2) 2.5 else 2.3
        res.options = listOf(raiseOpt(bb * (openBB + ctx.limpers), if (canRaise) pRaise else 0.0),
            opt(Act.Call, legal.toCall, pLimp + (if (canRaise) 0.0 else pRaise)),
            opt(Act.Fold, 0, maxOf(0.0, 1 - pRaise - pLimp)))
        return res
    }

    if (ctx.raises == 1) {
        val opener = v.player(ctx.openerSeat)!!
        val w = if (tracker != null) clampd(tracker.width(ctx.openerSeat), 0.02, 1.0) else rfiWidth(opener.position)
        val ip = isInPosition(v, ctx.openerSeat)
        val price = legal.toCall / (pot + legal.toCall)
        val isBB = v.me.position == "BB"
        val isSB = v.me.position == "SB"
        val v3 = clampd(w * 0.22, 0.028, 0.11) * prof.threeBetMult * (1 + tilt * 0.4)
        var cont = if (isBB) w * (1 + 1.3 * (1 - w) * (1 - w)) * clampd((0.27 / price).pow(0.6), 0.5, 1.6)
        else if (isSB) w * 0.55
        else w * (if (ip) 0.65 else 0.5)
        cont *= 0.85.pow(ctx.callersAfterRaise)
        if (effBB < 25) cont *= 0.7
        cont = clampd(cont * loose * (1 + prof.callBias * 4), 0.01, 0.95)
        val pVal = softIn(pct, v3)
        var pBluff = 0.0
        if (bluff3betSet[cls] && pct > v3) pBluff = prof.bluff3bet * (if (ip || isBB || isSB) 1.0 else 0.5) * (if (w > 0.2) 1.0 else 0.35)
        var p3 = if (canRaise) pVal + (1 - pVal) * pBluff else 0.0
        var pCall = (1 - p3) * softIn(pct, cont)
        if (isSB && prof.skill >= 0.7) {
            val shift = pCall * 0.6 * (if (pct < cont * 0.6) 1.0 else 0.3)
            pCall -= shift
            if (canRaise) p3 += shift
        }
        res.notes.add(opener.position + " opened; estimated range ~" + pctStr(w) + " of hands.")
        res.notes.add("3-bet for value with the top ~" + pctStr(v3, 1) + ", continue with ~" + pctStr(cont) +
            (if (isBB) " (the big blind gets a discount)." else "."))
        if (pBluff > 0) res.notes.add(hc.name + " has good blockers/playability for an occasional 3-bet bluff.")
        val mult = if (ip) 3.0 else 3.8
        val to = ctx.lastRaiseTo * mult + ctx.callersAfterRaise * ctx.lastRaiseTo
        res.options = listOf(raiseOpt(if (effBB < 25) legal.maxTo.toDouble() else to, p3), opt(Act.Call, legal.toCall, pCall),
            opt(Act.Fold, 0, maxOf(0.0, 1 - p3 - pCall)))
        return res
    }

    // facing a 3-bet, not yet stack-committing
    val tbSeat = ctx.lastRaiserSeat
    val w3 = if (tracker != null) clampd(tracker.width(tbSeat), 0.01, 1.0) else 0.08
    val ip = isInPosition(v, tbSeat)
    val myOpenW = if (ctx.iRaised && tracker != null) tracker.width(v.me.seat) else 0.1
    val v4 = clampd(w3 * 0.28, 0.018, 0.05) * prof.threeBetMult
    val callW = if (ctx.iRaised) maxOf(w3 * (if (ip) 1.5 else 1.1), myOpenW * (if (ip) 0.35 else 0.28)) else clampd(w3 * 0.6, 0.015, 0.06)
    val pVal = softIn(pct, v4)
    val pBluff = if (canRaise && (hc.name == "A5s" || hc.name == "A4s" || hc.name == "A3s")) prof.bluff3bet * 0.5 else 0.0
    val p4 = if (canRaise) pVal + (1 - pVal) * pBluff else 0.0
    val pCall = (1 - p4) * softIn(pct, clampd(callW * loose * (1 + prof.callBias * 3), 0.01, 0.6))
    res.notes.add("Facing a 3-bet from a ~" + pctStr(w3) + " range: 4-bet the top ~" + pctStr(v4, 1) + ", call ~" + pctStr(callW) + ".")
    val to = ctx.lastRaiseTo * (if (ip) 2.3 else 2.6)
    res.options = listOf(raiseOpt(to, p4), opt(Act.Call, legal.toCall, pCall), opt(Act.Fold, 0, maxOf(0.0, 1 - p4 - pCall)))
    return res
}

fun evalAmount(c: PostflopResult, toRaw: Int, rng: Rng): Option {
    val v = c.view
    val legal = v.legal
    val p = v.potTotal.toDouble()
    var to = minOf(toRaw, minOf(legal.maxTo, c.maxReach))
    to = maxOf(to, minOf(legal.minTo, legal.maxTo))
    val add = to - v.me.bet
    var foldAll = 1.0
    var callerAdd = 0.0
    var callerProb = 0.0
    var anyAllIn = false
    val called = mutableListOf<Opponent>()
    for (i in c.oppSeats.indices) {
        val o = v.player(c.oppSeats[i])!!
        if (o.allIn) {
            anyAllIn = true
            called.add(Opponent(range = c.ranges[i]))
            continue
        }
        val facing = to - o.bet
        var f = facing / (p + facing)
        val observed = c.stats?.let { it.rate(o.id, "foldToBet") / 0.42 } ?: 1.0
        f *= 1 + (clampd(observed, 0.3, 2.2) - 1) * c.adapt
        if (v.streetAggressor[streetIndex(v.street)] == o.seat) f *= 0.8
        if (v.street == Street.River) f *= 1.08
        // Even vs huge overbets players keep the top of their range; the cap rises only slowly with size.
        f = clampd(f, 0.02, clampd(0.86 + 0.03 * (facing / maxOf(1.0, p)), 0.9, 0.97))
        foldAll *= f
        called.add(Opponent(range = truncateTop(c.ranges[i], c.strengths[i], 1 - f)))
        callerAdd += (1 - f) * minOf(facing, o.stack)
        callerProb += 1 - f
    }
    if (anyAllIn) foldAll = 0.0
    val eqCalled = calcEquity(v.hole, v.board, called, (c.iterations * 0.6).toInt(), rng).equity
    val eqC = clampd(eqCalled + c.percNoise, 0.0, 1.0)
    val condCallers = if (foldAll < 1) maxOf(1.0, callerProb / (1 - foldAll)) else 1.0
    val avgCallerAdd = if (callerProb > 0) callerAdd / callerProb else 0.0
    val potCalled = p + add + condCallers * avgCallerAdd
    val r = if (to >= legal.maxTo || v.street == Street.River) 1.0 else minOf(1.0, c.real + 0.05)
    var canBeRaised = false
    if (to < legal.maxTo)
        for (s in c.oppSeats) {
            val o = v.player(s)!!
            if (!o.allIn && o.stack > to - o.bet) canBeRaised = true
        }
    val raiseRisk = if (canBeRaised && eqC < 0.55) 0.14 * (1 - foldAll) * (if (v.street == Street.River) 0.7 else 1.0) else 0.0
    val showdownPart = eqC * r * potCalled - add
    return Option(type = if (legal.canBet) Act.Bet else Act.Raise, amount = to,
        ev = foldAll * p + (1 - foldAll) * ((1 - raiseRisk) * showdownPart + raiseRisk * -add), hasEv = true, foldAll = foldAll, eqCalled = eqC)
}

fun postflopOptions(v: View, tracker: RangeTracker, prof: Profile, rng: Rng, iterations: Int = 700, tilt: Double = 0.0): PostflopResult {
    val res = PostflopResult()
    res.view = v
    res.iterations = iterations
    res.stats = tracker.stats
    val legal = v.legal
    val p = v.potTotal.toDouble()
    val opps = liveOpponents(v)
    res.ip = isInPosition(v)
    val dead = listOf(v.hole[0], v.hole[1])
    for (o in opps) {
        res.oppSeats.add(o.seat)
        res.ranges.add(tracker.range(o.seat).copyOf())
        res.strengths.add(tracker.strengths(o.seat, v.board, dead))
        res.maxReach = maxOf(res.maxReach, o.stack + o.bet)
    }
    val skill = prof.skill
    val noiseScale = (1 - skill) * 0.07 + tilt * 0.03
    if (noiseScale > 0.001) {
        var u = 0.0
        for (i in 0 until 4) u += rng.next()
        res.percNoise = (u - 2) * 0.866 * noiseScale
    }
    val os = res.ranges.map { Opponent(range = it) }
    res.equity = calcEquity(v.hole, v.board, os, iterations, rng).equity
    res.perceived = clampd(res.equity + res.percNoise + (if (res.equity > 0.35) prof.overvalue else 0.0), 0.0, 1.0)
    res.real = realization(v.street, res.ip, opps.size)
    res.numOpp = opps.size
    res.needed = if (legal.toCall > 0) legal.toCall / (p + legal.toCall) else 0.0
    res.adapt = prof.adapt

    if (legal.toCall == 0) {
        res.options.add(Option(type = Act.Check, ev = res.perceived * res.real * p, hasEv = true))
    } else {
        res.options.add(Option(type = Act.Fold, hasEv = true))
        val r = if (legal.toCall >= v.me.stack || v.street == Street.River) 1.0 else res.real
        res.options.add(Option(type = Act.Call, amount = legal.toCall, ev = res.perceived * r * (p + legal.toCall) - legal.toCall, hasEv = true))
    }
    if (legal.canBet || legal.canRaise) {
        val amounts = TreeSet<Int>()
        if (legal.canBet) {
            val fr = mutableListOf(0.33, 0.5, 0.75, 1.0)
            if (v.street == Street.River && skill >= 0.7) fr.add(1.5)
            for (f in fr) amounts.add(lround(v.me.bet + f * p).toInt())
        } else {
            amounts.add(lround(legal.currentBet * 2.5).toInt())
            amounts.add(lround(legal.currentBet + (p + legal.toCall)).toInt())
        }
        val spr = (v.me.stack + v.me.bet) / maxOf(1.0, p)
        val shoveAdd = legal.maxTo - v.me.bet
        if (spr < 3 || shoveAdd <= 2 * (p + legal.toCall)) amounts.add(legal.maxTo)
        val seen = HashSet<Int>()
        for (a in amounts) {
            val o = evalAmount(res, a, rng)
            if (o.amount in seen) continue
            seen.add(o.amount)
            res.options.add(o)
        }
    }
    return res
}
