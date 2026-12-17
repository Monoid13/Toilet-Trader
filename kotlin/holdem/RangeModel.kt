package holdem

// Bayesian hand-range estimation from public actions. Bots and the coach read opponents only through
// this model: never through hidden cards.
typealias Strengths = FloatArray // -1 = invalid combo

private fun soft(pct: Double, width: Double, s: Double = 0.03): Double {
    val v = (width - pct) / (s * maxOf(0.4, width / 0.2) + 0.006) + 0.5
    return if (v <= 0) 0.0 else if (v >= 1) 1.0 else v
}

private val suitedPlayable: FloatArray by lazy {
    val a = FloatArray(NUM_CLASSES)
    for (c in R.classes) {
        if (c.type == ClassType.Suited && (c.hi == 12 || c.hi - c.lo <= 2)) a[c.index] = 1f
        if (c.type == ClassType.Pair) a[c.index] = 0.6f
    }
    a
}

private val posFactors = mapOf("UTG" to 0.55, "UTG+1" to 0.62, "UTG+2" to 0.7, "LJ" to 0.8, "HJ" to 0.95, "CO" to 1.25, "BTN" to 1.9,
    "SB" to 1.4, "BB" to 0.7)

fun posFactor(p: String) = posFactors[p] ?: 1.0

// Strength of each combo of a range on a board, in [0,1] relative to the range (draws get credit).
fun computeStrengths(w: Range, board: List<Int>, dead: List<Int> = emptyList()): Strengths {
    val out = FloatArray(NUM_COMBOS) { -1f }
    val d = R
    val blocked = BooleanArray(52)
    for (c in board) blocked[c] = true
    for (c in dead) blocked[c] = true
    if (board.size < 3) {
        for (k in 0 until NUM_COMBOS)
            if (w[k] > 0 && !blocked[d.c1[k]] && !blocked[d.c2[k]]) out[k] = 1f - d.percentile[d.comboClass[k]]
        return out
    }
    val n = board.size
    val buf = IntArray(7)
    for (i in 0 until n) buf[2 + i] = board[i]
    val idxList = ArrayList<Int>()
    val scores = IntArray(NUM_COMBOS)
    var total = 0.0
    for (k in 0 until NUM_COMBOS) {
        if (w[k] <= 0 || blocked[d.c1[k]] || blocked[d.c2[k]]) continue
        buf[0] = d.c1[k]
        buf[1] = d.c2[k]
        scores[k] = evaluate(buf, n + 2)
        idxList.add(k)
        total += w[k]
    }
    if (idxList.isEmpty()) return out
    val idx = idxList.toIntArray()
    cppSort(idx) { a, b -> scores[a] < scores[b] }
    var cum = 0.0
    var i = 0
    while (i < idx.size) {
        var j = i
        var groupW = 0.0
        while (j < idx.size && scores[idx[j]] == scores[idx[i]]) groupW += w[idx[j++]]
        val pct = ((cum + groupW / 2) / total).toFloat()
        for (t in i until j) out[idx[t]] = pct
        cum += groupW
        i = j
    }
    if (n < 5) {
        val t = EvalTables
        val bs = IntArray(4)
        var bm = 0
        for (c in board) {
            bs[c and 3]++
            bm = bm or (1 shl (c shr 2))
        }
        for (k in idx) {
            val a = d.c1[k]
            val b = d.c2[k]
            var draw = 0.0
            if (categoryOf(scores[k]) < FLUSH) {
                val sa = a and 3
                val sb = b and 3
                val same = if (sa == sb) 1 else 0
                val fa = bs[sa] + 1 + same
                val fb = bs[sb] + 1 + same
                if (fa == 4 || fb == 4) draw = if (n == 3) 0.62 else 0.5
            }
            val m = bm or (1 shl (a shr 2)) or (1 shl (b shr 2))
            if (t.straightHigh[m] < 0) {
                var outs = 0
                for (r in 0 until 13) {
                    if (m and (1 shl r) != 0) continue
                    if (t.straightHigh[m or (1 shl r)] >= 0 && t.straightHigh[bm or (1 shl r)] < 0) outs++
                }
                val sd = if (outs >= 2) (if (n == 3) 0.56 else 0.45) else if (outs == 1) (if (n == 3) 0.33 else 0.25) else 0.0
                draw = if (draw > 0 && sd > 0) minOf(0.85, draw + sd * 0.45) else maxOf(draw, sd)
            }
            if (draw > 0) {
                val made = out[k].toDouble()
                out[k] = (if (made > draw) minOf(1.0, made + draw * 0.15) else minOf(1.0, draw + made * 0.15)).toFloat()
            }
        }
    }
    return out
}

// Keep the strongest q fraction of a range's weight mass.
fun truncateTop(w: Range, s: Strengths, q: Double): Range {
    val out = FloatArray(NUM_COMBOS)
    if (q >= 0.999) {
        for (k in 0 until NUM_COMBOS) if (s[k] >= 0) out[k] = w[k]
        return out
    }
    val idxList = ArrayList<Int>()
    var total = 0.0
    for (k in 0 until NUM_COMBOS)
        if (s[k] >= 0 && w[k] > 0) {
            idxList.add(k)
            total += w[k]
        }
    val idx = idxList.toIntArray()
    cppSort(idx) { a, b -> s[a] > s[b] }
    val target = maxOf(q, 0.02) * total
    var cum = 0.0
    for (k in idx) {
        if (cum >= target) break
        val take = minOf(w[k].toDouble(), target - cum)
        out[k] = take.toFloat()
        cum += take
    }
    return out
}

class RangeTracker(h: Hand, val stats: StatsBook) {
    private val ranges = HashMap<Int, Range>()
    private val version = HashMap<Int, Int>()
    private val cache = HashMap<String, Strengths>()

    init {
        for (seat in h.order) {
            ranges[seat] = fullRange(1f)
            version[seat] = 0
        }
    }

    fun range(seat: Int): Range = ranges.getValue(seat)
    fun width(seat: Int) = comboWidth(ranges.getValue(seat))

    fun strengths(seat: Int, board: List<Int>, dead: List<Int> = emptyList()): Strengths {
        val key = StringBuilder().append(seat).append('|').append(version[seat] ?: 0).append('|')
        for (c in board) key.append(c).append(',')
        key.append('|')
        for (c in dead) key.append(c).append(',')
        val ks = key.toString()
        cache[ks]?.let { return it }
        if (cache.size > 64) cache.clear()
        val s = computeStrengths(ranges.getOrPut(seat) { FloatArray(NUM_COMBOS) }, board, dead)
        cache[ks] = s
        return s
    }

    private fun normalize(seat: Int, max: Float) {
        val r = ranges.getValue(seat)
        if (max <= 1e-9f) r.fill(0.2f)
        else if (max < 0.5f) {
            val inv = 1f / max
            for (i in r.indices) r[i] *= inv
        }
        version[seat] = (version[seat] ?: 0) + 1
    }

    private fun multiplyClass(seat: Int, l: FloatArray) {
        val r = ranges.getValue(seat)
        var max = 0f
        for (k in 0 until NUM_COMBOS) {
            r[k] *= l[R.comboClass[k]]
            max = maxOf(max, r[k])
        }
        normalize(seat, max)
    }

    fun observe(e: LogEntry, h: Hand) {
        if (e.blind || e.type == Act.Uncalled || e.type == Act.Fold) return
        if (!ranges.containsKey(e.seat)) return
        if (e.street == Street.Preflop) observePreflop(e, h) else observePostflop(e, h)
    }

    private fun observePreflop(e: LogEntry, h: Hand) {
        val hp = h.p(e.seat)
        val id = hp.id
        val vpip = stats.rate(id, "vpip")
        val pfr = stats.rate(id, "pfr")
        val tb = stats.rate(id, "threeBet")
        val pf = posFactor(hp.position)
        val hu = if (h.order.size == 2) 1.8 else 1.0
        val p = R.percentile
        val sp = suitedPlayable
        val l = FloatArray(NUM_CLASSES)
        val rc = e.raiseCount
        when (e.type) {
            Act.Raise -> {
                var width = if (rc == 0) clampd(pfr * pf * hu, 0.03, 0.9)
                else if (rc == 1) clampd(tb * (if (pf > 1) 1.2 else 0.9) * hu, 0.02, 0.35)
                else clampd(tb * 0.4 * hu, 0.012, 0.1)
                if (e.allIn && e.to >= hp.startStack * 0.9 && rc == 0) width = clampd(width * 1.3, 0.04, 0.9)
                for (i in 0 until NUM_CLASSES) {
                    var w = soft(p[i].toDouble(), width)
                    if (rc >= 1 && p[i] > width) w = maxOf(w, sp[i] * 0.18 * clampd(tb / 0.07, 0.3, 2.0))
                    l[i] = w.toFloat()
                }
            }
            Act.Check -> {
                val top = clampd(pfr * 0.6, 0.03, 0.3)
                for (i in 0 until NUM_CLASSES) l[i] = if (p[i] <= top) 0.35f else 1f
            }
            Act.Call -> {
                val hi: Double
                val lo: Double
                val loW: Double
                if (rc == 0) {
                    hi = clampd(vpip * pf * 1.1 * hu, 0.05, 0.95)
                    lo = clampd(pfr * pf, 0.02, 0.5)
                    loW = 0.3
                } else if (rc == 1) {
                    val isBB = hp.position == "BB"
                    val price = e.toCall.toDouble() / maxOf(1, e.potBefore + e.toCall)
                    val bbBoost = if (isBB) clampd(1.6 - price * 1.5, 1.0, 1.7) else 0.85
                    hi = clampd(vpip * pf * bbBoost * hu, 0.04, 0.9)
                    lo = clampd(tb, 0.015, 0.2)
                    loW = 0.35
                } else {
                    hi = clampd(tb * 1.4 + 0.025, 0.03, 0.22)
                    lo = clampd(tb * 0.3, 0.01, 0.04)
                    loW = 0.45
                }
                for (i in 0 until NUM_CLASSES) l[i] = (soft(p[i].toDouble(), hi) * (if (p[i] <= lo) loW else 1.0)).toFloat()
                if (e.allIn && e.amount >= hp.startStack * 0.5) {
                    val w = clampd(vpip * 0.45, 0.04, 0.5)
                    for (i in 0 until NUM_CLASSES) l[i] = minOf(l[i] + 0.0001, soft(p[i].toDouble(), w)).toFloat()
                }
            }
            else -> return
        }
        multiplyClass(e.seat, l)
    }

    private fun observePostflop(e: LogEntry, h: Hand) {
        val seat = e.seat
        val id = h.p(seat).id
        val board = h.board.subList(0, minOf(h.board.size, boardCardsAt(e.street))).toList()
        val s = strengths(seat, board)
        val r = ranges.getValue(seat)
        val agg = stats.rate(id, "aggFreq")
        val foldVsBet = stats.rate(id, "foldToBet")
        val bluffW = clampd(0.06 + agg * 0.55, 0.06, 0.6)
        val stationW = clampd(0.62 - foldVsBet, 0.04, 0.5)
        val big = e.amount.toDouble() / maxOf(1, e.potBefore) > 0.9 || e.allIn
        var max = 0f
        for (k in 0 until NUM_COMBOS) {
            val st = s[k].toDouble()
            if (st < 0) {
                r[k] = 0f
                continue
            }
            var l = 1.0
            when (e.type) {
                Act.Bet -> l = if (st >= 0.68) 1.0 else if (st >= 0.45) (if (big) 0.18 else 0.38) else bluffW * (if (big) 0.8 else 1.0)
                Act.Raise -> l = if (st >= 0.8) 1.0 else if (st >= 0.6) 0.3 else if (st >= 0.45) 0.12 else bluffW * 0.55
                Act.Call -> {
                    l = if (st >= 0.92) 0.5 else if (st >= 0.35) 1.0 else if (st >= 0.2) 0.25 + stationW * 0.5 else stationW
                    if (e.allIn || big) l *= if (st >= 0.5) 1.0 else 0.4
                }
                Act.Check -> l = if (st >= 0.88) clampd(0.75 - agg, 0.25, 0.6) else 1.0
                else -> {}
            }
            r[k] = (r[k] * l).toFloat()
            max = maxOf(max, r[k])
        }
        normalize(seat, max)
    }
}
