package holdem

// Human-readable hand analysis: relative made-hand strength, draws, outs and board texture.
class DrawInfo(var flushDraw: Boolean = false, var nutFlushDraw: Boolean = false, var backdoorFlush: Boolean = false,
               var oesd: Boolean = false, var gutshot: Boolean = false) {
    val description = mutableListOf<String>()
    fun text() = description.joinToString(", ")
}

class Outs(var drawOuts: Int = 0, var improveOuts: Int = 0, val cards: MutableList<Int> = mutableListOf())

class Texture {
    var valid = false
    var paired = false
    var monotone = false
    var twoTone = false
    var rainbow = false
    var connected = false
    var wetness = 0.0
    var description = ""
}

class HandAnalysis {
    var score = 0
    var category = 0
    var name = ""
    var detail = ""
    var draws = DrawInfo()
    var outs = Outs()
    var texture = Texture()
}

private fun rankMask(cs: List<Int>): Int {
    var m = 0
    for (c in cs) m = m or (1 shl (c shr 2))
    return m
}

fun drawInfo(hole: List<Int>, board: List<Int>): DrawInfo {
    val r = DrawInfo()
    if (board.size < 3 || board.size > 4) return r
    val all = hole + board
    val cur = evaluate(all)
    val t = EvalTables
    for (s in 0 until 4) {
        var hs = 0
        var bs = 0
        val boardRanks = mutableSetOf<Int>()
        var holeTop = false
        for (c in hole) if (c and 3 == s) hs++
        for (c in board) if (c and 3 == s) {
            bs++
            boardRanks.add(c shr 2)
        }
        if (hs == 0) continue
        if (hs + bs == 4 && categoryOf(cur) < FLUSH) {
            r.flushDraw = true
            var top = 12
            while (top in boardRanks) --top
            for (c in hole) if (c and 3 == s && c shr 2 == top) holeTop = true
            r.nutFlushDraw = holeTop
        } else if (hs + bs == 3 && board.size == 3) r.backdoorFlush = true
    }
    val m = rankMask(all)
    val bm = rankMask(board)
    if (t.straightHigh[m] < 0) {
        var outsRanks = 0
        for (rr in 0 until 13) {
            if (m and (1 shl rr) != 0) continue
            if (t.straightHigh[m or (1 shl rr)] >= 0 && t.straightHigh[bm or (1 shl rr)] < 0) outsRanks++
        }
        if (outsRanks >= 2) r.oesd = true else if (outsRanks == 1) r.gutshot = true
    }
    if (r.flushDraw) r.description.add(if (r.nutFlushDraw) "nut flush draw" else "flush draw")
    if (r.oesd) r.description.add("open-ended straight draw") else if (r.gutshot) r.description.add("gutshot")
    if (r.backdoorFlush && !r.flushDraw) r.description.add("backdoor flush draw")
    return r
}

private fun boardOnlyCategory(cards: List<Int>): Int {
    val counts = sortedMapOf<Int, Int>()
    for (c in cards) counts[c shr 2] = (counts[c shr 2] ?: 0) + 1
    val v = counts.values.sortedDescending().toMutableList()
    v.add(0)
    return when {
        v[0] >= 4 -> QUADS
        v[0] == 3 && v[1] >= 2 -> FULL_HOUSE
        v[0] == 3 -> TRIPS
        v[0] == 2 && v[1] == 2 -> TWO_PAIR
        v[0] == 2 -> PAIR
        else -> HIGH_CARD
    }
}

fun countOuts(hole: List<Int>, board: List<Int>, extraDead: List<Int> = emptyList()): Outs {
    val o = Outs()
    if (board.size < 3 || board.size > 4) return o
    val all = hole + board
    val used = BooleanArray(52)
    for (c in all) used[c] = true
    for (c in extraDead) used[c] = true
    val curCat = categoryOf(evaluate(all))
    for (c in 0 until 52) {
        if (used[c]) continue
        val nc = categoryOf(evaluate(all + c))
        val bn = board + c
        val boardCat = if (bn.size >= 5) categoryOf(evaluate(bn)) else boardOnlyCategory(bn)
        if (nc > curCat && nc > boardCat) {
            o.improveOuts++
            if (nc >= STRAIGHT && curCat < STRAIGHT) {
                o.drawOuts++
                o.cards.add(c)
            }
        }
    }
    return o
}

fun boardTexture(board: List<Int>): Texture {
    val t = Texture()
    if (board.size < 3) return t
    t.valid = true
    val suits = IntArray(4)
    for (c in board) suits[c and 3]++
    val maxSuit = suits.max()
    val ranks = mutableSetOf<Int>()
    var high = 0
    for (c in board) {
        ranks.add(c shr 2)
        high = maxOf(high, c shr 2)
    }
    t.paired = ranks.size < board.size
    val m = rankMask(board)
    var windows = 0
    for (lo in -1..8) {
        var cnt = 0
        for (r in lo until lo + 5) {
            val rr = if (r == -1) 12 else r
            if (m and (1 shl rr) != 0) cnt++
        }
        if (cnt >= 3) windows++
    }
    t.monotone = maxSuit >= 3
    t.twoTone = maxSuit == 2
    t.rainbow = maxSuit == 1
    t.connected = windows >= 2
    var wet = if (t.monotone) 0.45 else if (t.twoTone) 0.25 else 0.0
    wet += minOf(0.45, windows * 0.12)
    if (t.paired) wet -= 0.1
    t.wetness = wet.coerceIn(0.0, 1.0)
    val labels = mutableListOf<String>()
    if (maxSuit == board.size) labels.add("monotone")
    else if (maxSuit >= 4) labels.add("four-flush")
    else if (maxSuit == 3) labels.add(if (board.size == 3) "monotone" else "flush possible")
    else labels.add(if (t.twoTone) "two-tone" else "rainbow")
    if (t.paired) labels.add("paired")
    if (t.connected) labels.add("connected")
    labels.add(if (high >= 10) rankName(high) + "-high" else "low")
    t.description = labels.joinToString(", ")
    return t
}

fun analyzeHand(hole: List<Int>, board: List<Int>): HandAnalysis {
    val a = HandAnalysis()
    val all = hole + board
    val h = listOf(hole[0] shr 2, hole[1] shr 2).sortedDescending()
    if (board.isEmpty()) {
        a.category = if (h[0] == h[1]) PAIR else HIGH_CARD
        val suited = hole[0] and 3 == hole[1] and 3
        a.name = if (h[0] == h[1]) "Pocket " + rankPlural(h[0]) else rankName(h[0]) + "-" + rankName(h[1]) + if (suited) " suited" else " offsuit"
        a.detail = if (h[0] == h[1]) "pocket pair" else ""
        return a
    }
    a.score = evaluate(all)
    a.category = categoryOf(a.score)
    a.name = describeScore(a.score)
    a.draws = drawInfo(hole, board)
    a.outs = countOuts(hole, board)
    a.texture = boardTexture(board)
    val br = board.map { it shr 2 }.sortedDescending().distinct()
    if (board.size >= 5 && evaluate(board) == a.score) {
        a.detail = "playing the board"
        return a
    }
    fun has(r: Int) = r in br
    when (a.category) {
        PAIR -> if (h[0] == h[1]) {
            a.detail = if (h[0] > br.first()) "overpair" else if (h[0] < br.last()) "underpair" else "pocket pair below top card"
        } else {
            val pr = br.firstOrNull { it == h[0] || it == h[1] } ?: -1
            if (pr < 0) a.detail = "pair on board"
            else {
                val kicker = if (h[0] == pr) h[1] else h[0]
                val idx = br.indexOf(pr)
                a.detail = if (idx == 0) {
                    var best = 12
                    while (has(best)) --best
                    if (kicker == best) "top pair, top kicker" else if (kicker >= 9) "top pair, good kicker" else "top pair, weak kicker"
                } else if (idx == br.size - 1) "bottom pair" else "middle pair"
            }
        }
        TWO_PAIR -> a.detail = if (h[0] != h[1] && has(h[0]) && has(h[1])) "two pair (both cards)" else "two pair"
        TRIPS -> a.detail = if (h[0] == h[1]) "set" else "trips"
        HIGH_CARD -> {
            val overs = (if (h[0] > br.first()) 1 else 0) + (if (h[1] > br.first()) 1 else 0)
            a.detail = if (overs == 2) "two overcards" else if (overs == 1) "one overcard" else "no pair"
        }
    }
    return a
}

fun outsToEquity(outs: Int, cardsToCome: Int, unseen: Int = 47): Double {
    if (cardsToCome <= 0 || outs <= 0) return 0.0
    if (cardsToCome == 1) return outs.toDouble() / unseen
    val miss = ((unseen - outs).toDouble() / unseen) * ((unseen - 1 - outs).toDouble() / (unseen - 1))
    return 1 - miss
}
