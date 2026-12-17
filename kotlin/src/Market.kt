@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.abs
import kotlin.math.exp
import kotlin.math.sqrt

// Market Making: quote a bid and an ask on a hidden total as its items are
// revealed. A sharp trader who knows the next item picks off bad quotes;
// customers trade at random, more often when the spread is tight.
@JsExport
class MarketTrade internal constructor(val who: String, val quantity: Int, val price: Double)

@JsExport
class MarketRound internal constructor(val bid: Double, val ask: Double, val fair: Double, val trades: Array<MarketTrade>,
                                       val revealed: String) {
    val net get() = trades.sumOf { it.quantity }
}

private fun rankName(rank: Int) = when (rank) {
    1 -> "A"
    11 -> "J"
    12 -> "Q"
    13 -> "K"
    else -> rank.toString()
}

@JsExport
class MarketGame(stream: PracticeRandom) {
    private val rng = Draws(stream)
    // 0 dice, 1 cards, 2 big dice, 3 mixed dice, 4 coins, 5 signed cards, 6 urn.
    val kind: Int
    val items: Int
    val title: String
    val description: String
    val fairRule: String
    val maxWidth: Double
    val tick: Double
    private val noise: Double
    private val sides: List<Int>
    private val urnSize: Int
    private val values: List<Int>
    var round = 0
        private set
    var position = 0
        private set
    var cash = 0.0
        private set
    val history = mutableListOf<MarketRound>()
    // A starting mid near fair value, nudged so it doesn't give the answer away.
    val suggestedMid: Double

    init {
        var sidesList = listOf<Int>()
        var urnN = 0
        val list = mutableListOf<Int>()
        when (rng.int(0, 6)) {
            0 -> {
                kind = 0
                items = rng.int(6, 10)
                title = "Sum of $items dice"
                description = "$items fair six-sided dice are rolled in secret. One is revealed after each round."
                fairRule = "Fair = revealed dice + 3.5 for every hidden die."
                maxWidth = 3.0
                tick = 0.5
                noise = 1.0
                repeat(items) { list.add(rng.int(1, 6)) }
            }
            1 -> {
                kind = 1
                items = rng.int(5, 8)
                title = "Sum of $items cards"
                description = "$items cards are dealt face down from a shuffled 52-card deck. Ace = 1, J = 11, Q = 12, K = 13. " +
                    "One is turned over after each round."
                fairRule = "Fair = revealed cards + hidden cards × the average of the cards left in the deck " +
                    "(a full deck adds up to 364, so 7 per card on average)."
                maxWidth = 6.0
                tick = 0.5
                noise = 2.5
                val deck = mutableListOf<Int>()
                for (v in 1..13) repeat(4) { deck.add(v) }
                rng.shuffle(deck)
                list.addAll(deck.take(items))
            }
            2 -> {
                kind = 2
                items = rng.int(6, 10)
                val s = rng.pick(listOf(4, 8, 10, 12, 20))
                sidesList = listOf(s)
                title = "Sum of $items d$s"
                description = "$items fair $s-sided dice (faces 1 to $s) are rolled in secret. One is revealed after each round."
                fairRule = "Fair = revealed dice + ${s / 2}.5 for every hidden die (the average face of a d$s)."
                maxWidth = s / 2.0
                tick = if (s <= 8) 0.5 else 1.0
                noise = sqrt((s * s - 1) / 12.0)
                repeat(items) { list.add(rng.int(1, s)) }
            }
            3 -> {
                kind = 3
                items = 8
                val order = mutableListOf(4, 4, 6, 6, 8, 8, 12, 12)
                rng.shuffle(order)
                sidesList = order
                title = "Sum of 8 mixed dice"
                description = "Two each of d4, d6, d8 and d12 are rolled in secret and revealed one a round, in this order: " +
                    order.joinToString(", ") { "d$it" } + "."
                fairRule = "Fair = revealed dice + the average of each hidden die: 2.5 for a d4, 3.5 for a d6, 4.5 for a d8, 6.5 for a d12."
                maxWidth = 5.0
                tick = 0.5
                noise = 2.0
                for (s in order) list.add(rng.int(1, s))
            }
            4 -> {
                kind = 4
                items = rng.int(8, 12)
                title = "$items coins, 10 for each head"
                description = "$items fair coins are tossed in secret; each head scores 10 and each tail 0. One is revealed after each round."
                fairRule = "Fair = revealed coins + 5 for every hidden coin."
                maxWidth = 10.0
                tick = 1.0
                noise = 5.0
                repeat(items) { list.add(if (rng.chance(0.5)) 10 else 0) }
            }
            5 -> {
                kind = 5
                items = rng.int(5, 8)
                title = "Red minus black: $items cards"
                description = "$items cards are dealt face down from a shuffled deck. Red cards count plus their rank, black cards " +
                    "minus (A = 1, J = 11, Q = 12, K = 13). One is turned over after each round."
                fairRule = "The whole deck adds up to 0, so the cards left average minus the revealed total spread over them: " +
                    "fair = revealed + hidden cards × that average."
                maxWidth = 12.0
                tick = 0.5
                noise = 5.0
                val deck = mutableListOf<Int>()
                for (v in 1..13) for (s in 0 until 4) deck.add(if (s < 2) v else -v)
                rng.shuffle(deck)
                list.addAll(deck.take(items))
            }
            else -> {
                kind = 6
                items = rng.int(5, 8)
                val n = rng.pick(listOf(20, 50, 100))
                urnN = n
                title = "Sum of $items balls numbered 1 to $n"
                description = "An urn holds balls numbered 1 to $n. $items are drawn without replacement in secret; one is shown after each round."
                fairRule = "Fair = revealed + hidden balls × the average of the numbers still in the urn (all $n add up to ${n * (n + 1) / 2})."
                maxWidth = n / 2.0
                tick = if (n == 20) 0.5 else 1.0
                noise = n / 5.0
                val urn = (1..n).toMutableList()
                rng.shuffle(urn)
                list.addAll(urn.take(items))
            }
        }
        sides = sidesList
        urnSize = urnN
        values = list
        suggestedMid = cRound((fairValue + rng.int(-8, 8) * tick) / tick) * tick
    }

    private fun fairWith(known: Int): Double {
        var sum = 0.0
        for (i in 0 until known) sum += values[i]
        val hidden = items - known
        return when (kind) {
            0 -> sum + 3.5 * hidden
            1 -> sum + (364.0 - sum) / (52 - known) * hidden
            2 -> sum + (sides[0] + 1) / 2.0 * hidden
            3 -> sum + (known until items).sumOf { (sides[it] + 1) / 2.0 }
            4 -> sum + 5.0 * hidden
            5 -> sum + (0.0 - sum) / (52 - known) * hidden
            else -> sum + (urnSize * (urnSize + 1) / 2.0 - sum) / (urnSize - known) * hidden
        }
    }

    val finished get() = round >= items
    val fairValue get() = fairWith(round)
    val trueValue get() = values.sum().toDouble()
    val finalPnl get() = cash + position * trueValue
    fun pnlAt(value: Double) = cash + position * value

    private fun itemName(value: Int) = when (kind) {
        1 -> rankName(value)
        5 -> (if (value < 0) "−" else "+") + rankName(abs(value))
        else -> value.toString()
    }

    // "4", "Q", "d8: 5", "+Q", "−7"
    fun itemLabel(index: Int): String {
        if (index < 0 || index >= values.size) return ""
        return if (kind == 3) "d${sides[index]}: ${values[index]}" else itemName(values[index])
    }

    val revealed get() = Array(round) { itemLabel(it) }

    // False, doing nothing, for a quote off the tick limits or once over.
    fun quote(bid: Double, ask: Double): Boolean {
        if (finished) return false
        val width = ask - bid
        if (width < tick - 1e-9 || width > maxWidth + 1e-9) return false
        val fair = fairValue
        val trades = mutableListOf<MarketTrade>()
        fun trade(who: String, qty: Int, price: Double) {
            position += qty
            cash -= qty * price
            trades.add(MarketTrade(who, qty, price))
        }
        val sharpView = fairWith(round + 1) + rng.normal(0.0, noise)
        val sharpHere = rng.chance(0.6)
        if (sharpHere && sharpView > ask) trade("Sharp", -(if (sharpView - ask > 2 * noise) 2 else 1), ask)
        else if (sharpHere && sharpView < bid) trade("Sharp", if (bid - sharpView > 2 * noise) 2 else 1, bid)
        val relativeWidth = (width - tick) / maxWidth
        val chance = 0.85 * exp(-3.0 * relativeWidth)
        repeat(3) {
            if (!rng.chance(chance)) return@repeat
            val lots = rng.int(1, 3)
            if (rng.chance(0.5)) trade("Customer", -lots, ask) else trade("Customer", lots, bid)
        }
        history.add(MarketRound(bid, ask, fair, trades.toTypedArray(), itemLabel(round)))
        round++
        return true
    }
}
