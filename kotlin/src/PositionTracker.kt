@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.abs

// Position Tracker: fills flash past one at a time; keep the net position and
// P&L in your head, then mark to market.
@JsExport
class PositionFill internal constructor(val side: Int, val qty: Int, val price: Int, val phrasing: Int, val text: String)

@JsExport
class PositionRound internal constructor(val fills: Array<PositionFill>, val mark: Int, val position: Int, internal val cash: Long,
                                         internal val pnlValue: Long, val tier: Int, val explanation: String) {
    val pnl get() = pnlValue.toDouble()
    val pnlText get() = formatPnl(pnlValue)
}

private val phrasings = listOf("You buy {q} @ {p}", "You sell {q} @ {p}", "You lift the {p} offer for {q}",
    "You hit the {p} bid for {q}", "Your {p} bid is hit for {q}", "Your {p} offer is lifted for {q}",
    "You're given on {q} at {p}", "You're taken on {q} at {p}")

// Even phrasings buy, odd ones sell.
internal fun positionPhrasingSide(phrasing: Int) = if (phrasing % 2 == 0) 1 else -1

internal fun positionFillText(phrasing: Int, qty: Int, price: Int) =
    phrasings[phrasing].replace("{q}", qty.toString()).replace("{p}", price.toString())

// Three eighths at tier 1, three at tier 2, the rest at tier 3.
internal fun positionRoundTier(index: Int, rounds: Int = 8): Int {
    val t1 = rounds * 3 / 8
    val t2 = rounds * 6 / 8
    return if (index < t1) 1 else if (index < t2) 2 else 3
}

private fun signedLots(v: Long) = if (v > 0) "+$v" else if (v < 0) "−${-v}" else "0"
private fun dollars(v: Long) = "$" + commas(abs(v))

@JsExport
fun formatPnl(value: Double) = formatPnl(value.toLong())
internal fun formatPnl(value: Long) = if (value == 0L) "$0" else (if (value > 0) "+" else "−") + dollars(value)

internal fun Draws.positionRound(tier: Int): PositionRound {
    val fillCount = if (tier <= 1) 5 else if (tier == 2) 7 else 9
    val first = if (tier <= 2) 0 else 2
    val last = if (tier <= 1) 1 else if (tier == 2) 5 else 7
    val maxQty = if (tier <= 1) 5 else if (tier == 2) 9 else 20
    var fills = listOf<PositionFill>()
    var position = 0
    var cash = 0L
    var mark = 100
    var pnl = 0L
    for (attempt in 0 until 20) {
        val list = mutableListOf<PositionFill>()
        position = 0
        cash = 0
        var price = int(95, 105)
        repeat(fillCount) {
            price += int(-2, 2)
            val phrasing = int(first, last)
            val qty = int(1, maxQty)
            val side = positionPhrasingSide(phrasing)
            list.add(PositionFill(side, qty, price, phrasing, positionFillText(phrasing, qty, price)))
            position += side * qty
            cash -= side.toLong() * qty * price
        }
        fills = list
        mark = price + int(-3, 3)
        pnl = position.toLong() * mark + cash
        val flat = position == 0 && tier <= 1
        if (!flat && abs(position) <= 40) break
    }
    var boughtQty = 0L
    var boughtCost = 0L
    var soldQty = 0L
    var soldCash = 0L
    for (f in fills) {
        if (f.side > 0) {
            boughtQty += f.qty
            boughtCost += f.qty.toLong() * f.price
        } else {
            soldQty += f.qty
            soldCash += f.qty.toLong() * f.price
        }
    }
    var e = ""
    if (boughtQty > 0) e += "Bought $boughtQty for " + dollars(boughtCost)
    if (soldQty > 0) e += (if (e.isEmpty()) "Sold " else ", sold ") + soldQty + " for " + dollars(soldCash)
    e += ": position " + signedLots(position.toLong()) + ", cash " + formatPnl(cash) + ". At $mark: " + signedLots(position.toLong()) +
        " × $mark" + (if (cash < 0) " − " else " + ") + dollars(abs(cash)) + " = " + formatPnl(pnl) + "."
    return PositionRound(fills.toTypedArray(), mark, position, cash, pnl, tier, e)
}

@JsExport
fun positionGame(stream: PracticeRandom, rounds: Int = 8): Array<PositionRound> {
    val rng = Draws(stream)
    return Array(rounds) { rng.positionRound(positionRoundTier(it, rounds)) }
}

// 2 exact, 1 within $2 or 5%, else 0.
@JsExport
fun gradePositionPnl(exact: Double, given: Double): Int {
    val diff = abs(given.toLong() - exact.toLong())
    if (diff == 0L) return 2
    val size = abs(exact.toLong())
    return if (diff <= 2 || diff * 100 <= size * 5) 1 else 0
}
