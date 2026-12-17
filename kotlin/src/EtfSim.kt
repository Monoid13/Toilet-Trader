@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.abs

// ETF Arbitrage: three stocks and an ETF holding one share of each. The ETF's
// market maker is slow to follow the stocks, so for a moment it can be bought
// below (or sold above) the basket. Whole cents; a lot is 100 shares.
@JsExport
class EtfSim(stream: PracticeRandom) {
    private val rng = Draws(stream)
    val names: Array<String>
    private val mids = IntArray(3)
    private val halfSpread = IntArray(3)
    private var etfMid2 = 0
    private var etfOffset = 0
    private val positions = IntArray(4)
    private var cashCents = 0L
    val cash get() = cashCents.toDouble()
    var trades = 0
        private set
    var ticks = 0
        private set

    init {
        val pool = mutableListOf("ALPH", "BRVO", "CHRL", "DLTA", "ECHO", "FXTR", "GOLF", "HTLS", "INDG", "JULT")
        rng.shuffle(pool)
        var fair2 = 0
        for (i in 0 until 3) {
            mids[i] = rng.int(1500, 9000)
            halfSpread[i] = rng.int(1, 2)
            fair2 += 2 * mids[i]
        }
        names = arrayOf(pool[0], pool[1], pool[2], "ETF")
        etfMid2 = fair2
    }

    // One step of the market, a quarter of a second.
    fun tick() {
        ticks++
        for (i in 0 until 3) {
            if (rng.chance(0.35)) mids[i] += if (rng.chance(0.5)) 1 else -1
            if (rng.chance(0.012)) {
                val sign = if (rng.chance(0.5)) 1 else -1
                mids[i] += sign * rng.int(10, 40)
            }
            mids[i] = maxOf(500, mids[i])
        }
        if (rng.chance(0.22)) {
            etfMid2 = mids.sumOf { 2 * it }
            if (etfOffset != 0 && rng.chance(0.35)) etfOffset = 0
        }
        if (etfOffset == 0 && rng.chance(0.008)) {
            val sign = if (rng.chance(0.5)) 1 else -1
            etfOffset = sign * rng.int(8, 20)
        }
    }

    fun bid(i: Int): Int = if (i == 3) etfMid2 / 2 + etfOffset - 3 else mids[i] - halfSpread[i]
    fun ask(i: Int): Int = if (i == 3) etfMid2 / 2 + etfOffset + 3 + etfMid2 % 2 else mids[i] + halfSpread[i]
    fun position(i: Int) = positions[i]
    // Exposure to a stock: its own position plus the ETF's.
    fun delta(stock: Int) = positions[stock] + positions[3]
    val basketBid get() = (0 until 3).sumOf { bid(it) }
    val basketAsk get() = (0 until 3).sumOf { ask(it) }

    // One lot at the market; false when it would break the limit of 10 lots.
    fun trade(i: Int, buy: Boolean): Boolean {
        if (i !in 0..3) return false
        val next = positions[i] + if (buy) 1 else -1
        if (abs(next) > 10) return false
        cashCents += if (buy) -ask(i).toLong() else bid(i).toLong()
        positions[i] = next
        trades++
        return true
    }

    // P&L in dollars, marked at mid or as if everything were closed at the market now.
    val pnlAtMid: Double get() = cashCents.toDouble() + (0 until 4).sumOf { positions[it] * (bid(it) + ask(it)) / 2.0 }
    val pnlIfClosed: Double get() = cashCents.toDouble() + (0 until 4).sumOf {
        val pos = positions[it]
        (if (pos > 0) pos * bid(it) else pos * ask(it)).toDouble()
    }
}
