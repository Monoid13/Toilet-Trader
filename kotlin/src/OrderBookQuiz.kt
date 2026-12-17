@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.abs
import kotlin.math.pow

// Order Book: reading a depth ladder and trade tape. Prices are in cents.
@JsExport
class BookLevel(val price: Int, var size: Int)

@JsExport
class OrderBook(val bids: MutableList<BookLevel> = mutableListOf(), val asks: MutableList<BookLevel> = mutableListOf()) {
    val bestBid get() = bids.firstOrNull()?.price ?: 0
    val bestAsk get() = asks.firstOrNull()?.price ?: 0
    val spread get() = bestAsk - bestBid
    val mid get() = (bestBid + bestAsk) / 2.0
    internal fun copy() = OrderBook(bids.map { BookLevel(it.price, it.size) }.toMutableList(),
        asks.map { BookLevel(it.price, it.size) }.toMutableList())
    // Both sides non-empty, prices strictly ordered, sizes positive and the best bid below the best ask.
    val valid: Boolean get() {
        if (bids.isEmpty() || asks.isEmpty() || bestBid >= bestAsk) return false
        for (i in bids.indices) if (bids[i].size <= 0 || bids[i].price <= 0 || (i > 0 && bids[i].price >= bids[i - 1].price)) return false
        for (i in asks.indices) if (asks[i].size <= 0 || (i > 0 && asks[i].price <= asks[i - 1].price)) return false
        return true
    }
}

@JsExport
class TapePrint(val price: Int, val size: Int, val buyerInitiated: Boolean)

internal class Fill(val price: Int, val size: Int)
internal class SweepResult(val fills: List<Fill>, val filled: Int, val vwap: Double, val lastPrice: Int)

@JsExport
class BookQuestion internal constructor(
    val book: OrderBook, val tape: Array<TapePrint>, val events: Array<String>, val text: String, val choices: Array<String>,
    val correct: Int, val explanation: String, val category: Int, val tier: Int, internal val variant: Int = 0
) {
    val answer get() = choices.getOrElse(correct) { "" }
    val categoryName get() = bookCategoryName(category)
    internal fun withVariant(v: Int) = BookQuestion(book, tape, events, text, choices, correct, explanation, category, tier, v)
}

@JsExport
fun bookCategoryName(category: Int) = listOf("Spread & mid", "One order", "Sweeping the book", "Microprice & imbalance",
    "Queue position", "Order sequences", "Slippage", "Reading the tape").getOrElse(category) { "" }

internal fun bookCategoryTier(category: Int) = when (category) {
    0, 1 -> 1
    2, 3, 4 -> 2
    else -> 3
}

internal fun bookVariantCount(category: Int) = listOf(8, 8, 7, 4, 4, 2, 5, 6)[category]

private const val minus = "−"
private const val times = "×"
private const val about = "≈"
private const val divide = "÷"
private const val cent = "¢"

private fun withCommas(v: Long) = commas(v)
private fun withCommas(v: Int) = commas(v.toLong())

// In dollars with fixed decimals, − for negatives.
internal fun formatPrice(cents: Double, decimals0: Int): String {
    val decimals = decimals0.coerceIn(0, 6)
    val scaled = if (decimals >= 2) cents * 10.0.pow(decimals - 2) else cents / 10.0.pow(2 - decimals)
    val units = cLround(scaled)
    var unit = 1L
    repeat(decimals) { unit *= 10 }
    val a = abs(units)
    var text = (if (units < 0) minus else "") + (a / unit)
    if (decimals > 0) text += "." + (a % unit).toString().padStart(decimals, '0')
    return text
}

internal fun formatCents(cents: Int) = formatPrice(cents.toDouble(), 2)

private fun money(cents: Double): String {
    val c = cLround(cents)
    val a = abs(c)
    val frac = a % 100
    return (if (c < 0) minus else "") + "$" + withCommas(a / 100) + "." + (frac / 10) + (frac % 10)
}

private fun lots(n: Double) = withCommas(cLround(n)) + " lots"
private fun price(cents: Int) = formatCents(cents)
private fun sideWord(buy: Boolean) = if (buy) "BUY" else "SELL"
private fun Draws.sizeDraw(lo: Int = 1, hi: Int = 15) = 100 * int(lo, hi)

private class Style(val label: (Double) -> String, var step: Double = 1.0, var lowest: Double = Double.NEGATIVE_INFINITY,
                    var accept: ((Double) -> Boolean)? = null)

private fun priceStyle(decimals: Int = 2) =
    Style({ formatPrice(it, decimals) }, if (decimals == 2) 1.0 else if (decimals == 3) 0.1 else 0.25, 1.0)

private fun lotStyle() = Style({ lots(it) }, 100.0, 0.0)
private fun centsStyle() = Style({ cLround(it).toString() + cent }, 1.0, 1.0)

// Fixed decimals with a suffix ("2.5¢", "1.3 bp"), optionally signed.
private fun fixedStyle(decimals: Int, suffix: String, step: Double, lowest: Double, sign: Boolean = false) = Style({ v ->
    val scale = 10.0.pow(decimals)
    val r = cLround(v * scale)
    val a = abs(r)
    var digits = (a / scale.toLong()).toString()
    if (decimals > 0) digits += "." + (a % scale.toLong()).toString().padStart(decimals, '0')
    (if (r < 0) minus else if (sign && r > 0) "+" else "") + digits + suffix
}, step, lowest)

private fun midStyle(answer: Double): Style {
    val half = abs(answer - cRound(answer)) > 1e-9
    val s = priceStyle(if (half) 3 else 2)
    s.step = if (half) 0.5 else 1.0
    s.accept = { v ->
        val twice = v * 2
        abs(twice - cRound(twice)) < 1e-9 && (half || abs(v - cRound(v)) < 1e-9)
    }
    return s
}

// The question under construction.
private class Draft(val category: Int) {
    var book = OrderBook()
    var tape = mutableListOf<TapePrint>()
    var events = mutableListOf<String>()
    var text = ""
    var explanation = ""
    var choices = listOf<String>()
    var correct = 0
    fun build() = BookQuestion(book, tape.toTypedArray(), events.toTypedArray(), text, choices.toTypedArray(), correct, explanation,
        category, bookCategoryTier(category))
}

private fun Draws.setChoices(q: Draft, answer: Double, mistakes0: List<Double>, style: Style) {
    val a = style.label(answer)
    val nudge = 1e-7 * maxOf(1.0, abs(answer))
    val below = style.label(answer - nudge)
    val above = style.label(answer + nudge)
    val wrong = mutableListOf<String>()
    fun tryAdd(v: Double) {
        if (wrong.size >= 4 || !v.isFinite() || v < style.lowest - 1e-9 || (style.accept != null && !style.accept!!(v))) return
        val s = style.label(v)
        if (s == a || s == below || s == above || s in wrong) return
        wrong.add(s)
    }
    val mistakes = mistakes0.toMutableList()
    shuffle(mistakes)
    for (m in mistakes) tryAdd(m)
    var k = 1
    while (wrong.size < 4 && k < 1000) {
        val sign = if (chance(0.5)) 1.0 else -1.0
        tryAdd(answer + sign * k * style.step)
        tryAdd(answer - sign * k * style.step)
        k++
    }
    val choices = wrong.toMutableList()
    choices.add(a)
    shuffle(choices)
    q.choices = choices
    q.correct = choices.indexOf(a)
}

private fun Draws.spreadFor(tier: Int) = if (tier == 1 && chance(0.3)) int(2, 4) else int(1, 3)

// Four levels a side; from tier 2 sometimes a two-tick gap between two levels.
private fun Draws.randomBook(tier: Int, spread0: Int = 0): OrderBook {
    val spreadTicks = if (spread0 <= 0) spreadFor(tier) else spread0
    val gap = if (tier >= 2 && chance(0.25)) int(0, 5) else -1
    val book = OrderBook()
    var p = int(1000, 20000)
    for (i in 0 until 4) {
        book.bids.add(BookLevel(p, sizeDraw()))
        p -= if (gap == i) 2 else 1
    }
    p = book.bids[0].price + spreadTicks
    for (i in 0 until 4) {
        book.asks.add(BookLevel(p, sizeDraw()))
        p += if (gap == 3 + i) 2 else 1
    }
    return book
}

private fun OrderBook.side(buy: Boolean) = if (buy) bids else asks
private fun better(buy: Boolean, a: Int, b: Int) = if (buy) a > b else a < b

// Adds resting size at a price, keeping the levels sorted.
private fun rest(book: OrderBook, buy: Boolean, price: Int, quantity: Int) {
    if (quantity <= 0) return
    val levels = book.side(buy)
    var i = 0
    while (i < levels.size && better(buy, levels[i].price, price)) i++
    if (i < levels.size && levels[i].price == price) levels[i].size += quantity
    else levels.add(i, BookLevel(price, quantity))
}

internal fun sweep(book: OrderBook, buy: Boolean, quantity: Int): SweepResult {
    val fills = mutableListOf<Fill>()
    var filled = 0
    var notional = 0.0
    var last = 0
    for (l in if (buy) book.asks else book.bids) {
        if (filled >= quantity) break
        val take = minOf(l.size, quantity - filled)
        if (take <= 0) continue
        fills.add(Fill(l.price, take))
        filled += take
        notional += l.price.toDouble() * take
        last = l.price
    }
    return SweepResult(fills, filled, if (filled > 0) notional / filled else 0.0, last)
}

internal fun applyMarket(book0: OrderBook, buy: Boolean, quantity0: Int): OrderBook {
    val book = book0.copy()
    val levels = if (buy) book.asks else book.bids
    var quantity = quantity0
    while (quantity > 0 && levels.isNotEmpty()) {
        val take = minOf(quantity, levels[0].size)
        levels[0].size -= take
        quantity -= take
        if (levels[0].size <= 0) levels.removeAt(0)
    }
    return book
}

internal fun applyLimit(book0: OrderBook, buy: Boolean, price: Int, quantity0: Int, fills: MutableList<Fill>? = null): OrderBook {
    fills?.clear()
    val book = book0.copy()
    val opposite = if (buy) book.asks else book.bids
    fun crosses(p: Int) = if (buy) p <= price else p >= price
    var quantity = quantity0
    while (quantity > 0 && opposite.isNotEmpty() && crosses(opposite[0].price)) {
        val take = minOf(quantity, opposite[0].size)
        fills?.add(Fill(opposite[0].price, take))
        opposite[0].size -= take
        quantity -= take
        if (opposite[0].size <= 0) opposite.removeAt(0)
    }
    rest(book, buy, price, quantity)
    return book
}

internal fun applyCancel(book0: OrderBook, buy: Boolean, price: Int, quantity: Int): OrderBook {
    val book = book0.copy()
    val levels = book.side(buy)
    val i = levels.indexOfFirst { it.price == price }
    if (i >= 0) {
        levels[i].size -= minOf(levels[i].size, maxOf(0, quantity))
        if (levels[i].size <= 0) levels.removeAt(i)
    }
    return book
}

internal fun microprice(book: OrderBook): Double {
    if (book.bids.isEmpty() || book.asks.isEmpty()) return 0.0
    val bs = book.bids[0].size.toDouble()
    val asz = book.asks[0].size.toDouble()
    if (bs + asz <= 0) return book.mid
    return (book.bestBid * asz + book.bestAsk * bs) / (bs + asz)
}

internal fun tapeVwap(tape: List<TapePrint>): Double {
    var notional = 0.0
    var volume = 0.0
    for (t in tape) {
        notional += t.price.toDouble() * t.size
        volume += t.size
    }
    return if (volume > 0) notional / volume else 0.0
}

private enum class Quantity { BestBid, BestAsk, Spread, BidSize, AskSize, Mid }

private fun bestOf(buy: Boolean) = if (buy) Quantity.BestBid else Quantity.BestAsk
private fun sizeOf(buy: Boolean) = if (buy) Quantity.BidSize else Quantity.AskSize

private fun value(book: OrderBook, q: Quantity): Double? = when (q) {
    Quantity.BestBid -> if (book.bids.isEmpty()) null else book.bids[0].price.toDouble()
    Quantity.BestAsk -> if (book.asks.isEmpty()) null else book.asks[0].price.toDouble()
    Quantity.Spread -> if (book.bids.isEmpty() || book.asks.isEmpty()) null else book.spread.toDouble()
    Quantity.BidSize -> if (book.bids.isEmpty()) null else book.bids[0].size.toDouble()
    Quantity.AskSize -> if (book.asks.isEmpty()) null else book.asks[0].size.toDouble()
    Quantity.Mid -> if (book.bids.isEmpty() || book.asks.isEmpty()) null else book.mid
}

private fun quantityQuestion(q: Quantity) = when (q) {
    Quantity.BestBid -> "the best bid"
    Quantity.BestAsk -> "the best ask"
    Quantity.Spread -> "the spread (in cents)"
    Quantity.BidSize -> "the size at the best bid"
    Quantity.AskSize -> "the size at the best ask"
    Quantity.Mid -> "the mid price"
}

private fun quantityStyle(q: Quantity) = when (q) {
    Quantity.BestBid, Quantity.BestAsk -> priceStyle()
    Quantity.Spread -> centsStyle()
    Quantity.Mid -> priceStyle(3)
    else -> lotStyle().also { it.lowest = 100.0 }
}

private fun tickOf(q: Quantity) = if (q == Quantity.BidSize || q == Quantity.AskSize) 100.0 else if (q == Quantity.Mid) 0.5 else 1.0
private fun styleFor(q: Quantity, answer: Double) = if (q == Quantity.Mid) midStyle(answer) else quantityStyle(q)

private fun topText(book: OrderBook): String {
    if (book.bids.isEmpty() || book.asks.isEmpty()) return ""
    return "best bid " + price(book.bestBid) + " $times " + withCommas(book.bids[0].size) + ", best ask " + price(book.bestAsk) +
        " $times " + withCommas(book.asks[0].size) + ", spread " + book.spread + cent
}

private fun fillsText(fills: List<Fill>) = fills.joinToString(" + ") { withCommas(it.size) + " @ " + price(it.price) }

private enum class EventKind { Limit, Market, Cancel }
private class BookEvent(val kind: EventKind, val buy: Boolean, val price: Int, val quantity: Int)

private fun eventText(e: BookEvent) = when (e.kind) {
    EventKind.Limit -> "Limit " + sideWord(e.buy) + " " + withCommas(e.quantity) + " @ " + price(e.price)
    EventKind.Market -> "Market " + sideWord(e.buy) + " " + withCommas(e.quantity)
    EventKind.Cancel -> "Cancel " + withCommas(e.quantity) + " of the " + (if (e.buy) "bid" else "ask") + " @ " + price(e.price)
}

private fun applyEvent(book: OrderBook, e: BookEvent, fills: MutableList<Fill>? = null): OrderBook = when (e.kind) {
    EventKind.Limit -> applyLimit(book, e.buy, e.price, e.quantity, fills)
    EventKind.Market -> {
        if (fills != null) {
            fills.clear()
            fills.addAll(sweep(book, e.buy, e.quantity).fills)
        }
        applyMarket(book, e.buy, e.quantity)
    }
    EventKind.Cancel -> applyCancel(book, e.buy, e.price, e.quantity)
}

private fun marketable(book: OrderBook, e: BookEvent): Boolean {
    if (e.kind != EventKind.Limit) return false
    val opposite = book.side(!e.buy)
    return opposite.isNotEmpty() && (if (e.buy) e.price >= opposite[0].price else e.price <= opposite[0].price)
}

private fun effectText(before: OrderBook, e: BookEvent): String {
    val fills = mutableListOf<Fill>()
    val after = applyEvent(before, e, fills)
    val own = if (e.buy) "bid" else "ask"
    val opp = if (e.buy) "ask" else "bid"
    val filled = fills.sumOf { it.size }
    return when (e.kind) {
        EventKind.Limit -> {
            if (filled > 0) {
                val left = if (filled < e.quantity) "; the other " + withCommas(e.quantity - filled) + " rest at " + price(e.price) +
                    " as the new best $own." else "; nothing is left to rest."
                val oppBest = before.side(!e.buy)[0].price
                (if (e.price == oppBest) "It is priced at the best " else "It is priced through the best ") + opp +
                    ", so it trades first: " + fillsText(fills) + left
            } else {
                val levels = before.side(e.buy)
                if (levels.isEmpty() || better(e.buy, e.price, levels[0].price))
                    "It improves on the best $own, so " + price(e.price) + " is the new best $own with " + withCommas(e.quantity) + " lots."
                else if (e.price == levels[0].price)
                    "It joins the best $own at " + price(e.price) + ", which grows from " + withCommas(levels[0].size) + " to " +
                        withCommas(levels[0].size + e.quantity) + " lots."
                else "It rests behind the best $own, at " + price(e.price) + "."
            }
        }
        EventKind.Market -> {
            var text = "It takes the ${opp}s: " + fillsText(fills) + "."
            val was = before.side(!e.buy)
            val now = after.side(!e.buy)
            if (was.isNotEmpty() && now.isNotEmpty() && now[0].price != was[0].price) text += " The new best $opp is " + price(now[0].price) + "."
            text
        }
        EventKind.Cancel -> {
            var size = 0
            for (l in before.side(e.buy)) if (l.price == e.price) size = l.size
            if (e.quantity >= size) "It removes all " + withCommas(size) + " lots at " + price(e.price) + ", so that level is gone."
            else "It takes " + withCommas(e.quantity) + " of the " + withCommas(size) + " lots at " + price(e.price) + " away, leaving " +
                withCommas(size - e.quantity) + "."
        }
    }
}

// The ladder may show only three levels a side, so the events must be playable on those alone.
private fun readableFromTopThree(start: OrderBook, events: List<BookEvent>, end: OrderBook): Boolean {
    if (!end.valid) return false
    var shown = start.copy()
    while (shown.bids.size > 3) shown.bids.removeAt(shown.bids.lastIndex)
    while (shown.asks.size > 3) shown.asks.removeAt(shown.asks.lastIndex)
    for (e in events) {
        if (e.kind == EventKind.Cancel && shown.side(e.buy).none { it.price == e.price && it.size >= e.quantity }) return false
        shown = applyEvent(shown, e)
        if (!shown.valid) return false
    }
    return shown.bestBid == end.bestBid && shown.bestAsk == end.bestAsk &&
        shown.bids[0].size == end.bids[0].size && shown.asks[0].size == end.asks[0].size
}

private fun Draws.randomEvent(book: OrderBook, crossing: Boolean): BookEvent {
    val buy = chance(0.5)
    val own = book.side(buy)
    val opp = book.side(!buy)
    val dir = if (buy) 1 else -1
    if (crossing) {
        val reach = if (opp.size > 1 && chance(0.4)) 1 else 0
        val p = opp[reach].price
        var available = 0
        for (l in opp) if (if (buy) l.price <= p else l.price >= p) available += l.size
        return BookEvent(EventKind.Limit, buy, p, available + sizeDraw(1, 5))
    }
    return when (int(0, 2)) {
        0 -> {
            val lo = own[0].price - 2 * dir
            val hi = opp[0].price - dir
            val p = int(minOf(lo, hi), maxOf(lo, hi))
            BookEvent(EventKind.Limit, buy, p, sizeDraw(1, 10))
        }
        1 -> {
            val depth = opp[0].size + (if (opp.size > 1) opp[1].size else 0) - 100
            BookEvent(EventKind.Market, buy, 0, if (depth >= 100) 100 * int(1, depth / 100) else 0)
        }
        else -> {
            val level = int(0, minOf(2, own.size - 1))
            val l = own[level]
            BookEvent(EventKind.Cancel, buy, l.price, if (chance(0.4)) l.size else 100 * int(1, maxOf(1, l.size / 100)))
        }
    }
}

private fun d(v: Int) = v.toDouble()

private fun Draws.spreadMid(variant: Int): Draft {
    val q = Draft(0)
    q.book = randomBook(1)
    val b = q.book
    val bid = b.bestBid
    val ask = b.bestAsk
    val s = b.spread
    val sides = "The best bid is the highest price a buyer is showing: " + price(bid) + " for " + withCommas(b.bids[0].size) +
        " lots. The best ask is the lowest price a seller is showing: " + price(ask) + " for " + withCommas(b.asks[0].size) + " lots."
    when (variant) {
        0 -> {
            q.text = "What is the best bid?"
            q.explanation = sides
            setChoices(q, d(bid), listOf(d(ask), d(b.bids[1].price), d(bid + 1), d(b.asks[1].price), d(bid - 1)), priceStyle())
        }
        1 -> {
            q.text = "What is the best ask?"
            q.explanation = sides
            setChoices(q, d(ask), listOf(d(bid), d(b.asks[1].price), d(ask - 1), d(b.bids[1].price), d(ask + 1)), priceStyle())
        }
        2 -> {
            q.text = "What is the spread, in cents?"
            q.explanation = sides + " Spread = " + price(ask) + " $minus " + price(bid) + " = $" + formatPrice(d(s), 2) + " = " + s + cent + "."
            setChoices(q, d(s), listOf(d(s + 1), d(s - 1), d(2 * s), d(b.asks[1].price - b.bids[1].price)), centsStyle())
        }
        3 -> {
            val decimals = if (s % 2 == 0) 2 else 3
            val mid = b.mid
            q.text = "What is the mid price?"
            q.explanation = sides + " Mid = (" + price(bid) + " + " + price(ask) + ") $divide 2 = " + formatPrice(mid, decimals) + "."
            setChoices(q, mid, listOf(mid + 1, mid - 1, (b.bids[1].price + b.asks[1].price) / 2.0, d(bid), d(ask), mid + 0.5, mid - 0.5),
                priceStyle(decimals))
        }
        4 -> {
            val bids = chance(0.5)
            val levels = if (bids) b.bids else b.asks
            val name = if (bids) "bid" else "ask"
            q.text = "What is the second-best $name price?"
            q.explanation = (if (bids) "Bids are best at the top, highest first: " else "Asks are best at the bottom, lowest first: ") +
                price(levels[0].price) + ", then " + price(levels[1].price) + "."
            val dir = if (bids) -1 else 1
            setChoices(q, d(levels[1].price), listOf(d(levels[0].price), d(levels[2].price), d(levels[1].price + dir),
                d(levels[1].price - dir), d((if (bids) b.asks else b.bids)[1].price)), priceStyle())
        }
        5 -> {
            val bids = chance(0.5)
            val levels = if (bids) b.bids else b.asks
            val others = if (bids) b.asks else b.bids
            val three = levels[0].size + levels[1].size + levels[2].size
            q.text = "How many lots are " + (if (bids) "bid" else "offered") + " at the best three price levels?"
            q.explanation = withCommas(levels[0].size) + " + " + withCommas(levels[1].size) + " + " + withCommas(levels[2].size) + " = " +
                withCommas(three) + " lots."
            setChoices(q, d(three), listOf(d(levels[0].size + levels[1].size), d(three + levels[3].size),
                d(others[0].size + others[1].size + others[2].size), d(three + 100), d(three - 100)), lotStyle())
        }
        6 -> {
            val notional = ask.toDouble() * b.asks[0].size
            q.text = "What is the best ask level worth, price $times size, in dollars?"
            q.explanation = price(ask) + " $times " + withCommas(b.asks[0].size) + " = " + money(notional) + "."
            setChoices(q, notional, listOf(notional * 100, notional / 100, bid.toDouble() * b.bids[0].size, ask.toDouble() * b.asks[1].size,
                b.asks[1].price.toDouble() * b.asks[0].size), Style({ money(it) }, 100.0 * b.asks[0].size / 100, 1.0))
        }
        else -> {
            q.text = "What is the half-spread, in cents?"
            q.explanation = sides + " Half of the " + s + cent + " spread is " + fixedStyle(1, cent, 0.5, 0.0).label(s / 2.0) +
                ": what you pay over the mid to buy at the ask."
            setChoices(q, s / 2.0, listOf(d(s), s / 2.0 + 0.5, s / 2.0 - 0.5, 2.0 * s, s / 4.0), fixedStyle(1, cent, 0.5, 0.5))
        }
    }
    return q
}

private fun Draws.singleEvent(kind: Int): Draft {
    val q = Draft(1)
    val buy = chance(0.5)
    q.book = randomBook(1, if (kind == 0) int(2, 4) else 0)
    val b = q.book
    val own = b.side(buy)
    if (own[0].size < 200) own[0].size = sizeDraw(2, 15)
    val opp = b.side(!buy)
    val dir = if (buy) 1 else -1
    val e: BookEvent
    val mirror: BookEvent
    val asks: List<Quantity>
    when (kind) {
        0 -> {
            val p = own[0].price + dir * int(1, b.spread - 1)
            e = BookEvent(EventKind.Limit, buy, p, sizeDraw(1, 10))
            mirror = BookEvent(EventKind.Limit, !buy, e.price, e.quantity)
            asks = listOf(bestOf(buy), Quantity.Spread, sizeOf(buy))
        }
        1 -> {
            e = BookEvent(EventKind.Cancel, buy, own[0].price, own[0].size)
            mirror = BookEvent(EventKind.Cancel, !buy, opp[0].price, opp[0].size)
            asks = listOf(bestOf(buy), Quantity.Spread, sizeOf(buy))
        }
        2 -> {
            e = BookEvent(EventKind.Market, !buy, 0, own[0].size)
            mirror = BookEvent(EventKind.Market, buy, 0, own[0].size)
            asks = listOf(bestOf(buy), Quantity.Spread, sizeOf(buy))
        }
        3 -> {
            e = BookEvent(EventKind.Market, !buy, 0, 100 * int(1, own[0].size / 100 - 1))
            mirror = BookEvent(EventKind.Market, buy, 0, e.quantity)
            asks = listOf(sizeOf(buy), sizeOf(buy), bestOf(buy))
        }
        4 -> {
            e = BookEvent(EventKind.Limit, buy, own[0].price, sizeDraw(1, 10))
            mirror = BookEvent(EventKind.Limit, !buy, opp[0].price, e.quantity)
            asks = listOf(sizeOf(buy), sizeOf(buy), bestOf(buy))
        }
        5 -> {
            e = BookEvent(EventKind.Cancel, buy, own[0].price, 100 * int(1, own[0].size / 100 - 1))
            mirror = BookEvent(EventKind.Cancel, !buy, opp[0].price, minOf(e.quantity, opp[0].size))
            asks = listOf(sizeOf(buy), sizeOf(buy), bestOf(buy))
        }
        6 -> {
            e = BookEvent(EventKind.Limit, buy, own[0].price - dir * int(1, 2), sizeDraw(1, 10))
            mirror = BookEvent(EventKind.Limit, buy, own[0].price, e.quantity)
            asks = listOf(bestOf(buy), sizeOf(buy), Quantity.Spread)
        }
        else -> {
            e = BookEvent(EventKind.Limit, buy, opp[0].price, opp[0].size + sizeDraw(1, 5))
            mirror = BookEvent(EventKind.Market, buy, 0, e.quantity)
            asks = listOf(bestOf(buy), Quantity.Spread, sizeOf(buy), Quantity.Mid)
        }
    }
    val asked = pick(asks)
    val after = applyEvent(b, e)
    val wrongSide = applyEvent(b, mirror)
    q.events = mutableListOf("1. " + eventText(e))
    q.text = "This order arrives. What is " + quantityQuestion(asked) + " now?"
    q.explanation = effectText(b, e) + " Now: " + topText(after) + "."
    val answer = value(after, asked)
    if (!after.valid || answer == null) return q
    val mistakes = mutableListOf(answer + tickOf(asked), answer - tickOf(asked))
    for (alt in listOf(b, wrongSide)) value(alt, asked)?.let { mistakes.add(it) }
    when (asked) {
        Quantity.BidSize, Quantity.AskSize -> {
            mistakes.add(d(e.quantity))
            mistakes.add(d(own[0].size + e.quantity))
            mistakes.add(d(own[0].size))
            mistakes.add(d(own[1].size))
        }
        Quantity.Spread -> mistakes.add(d(b.spread))
        Quantity.Mid -> {
            mistakes.add(b.mid)
            mistakes.add(d(opp[0].price))
            mistakes.add((opp[0].price + opp[1].price) / 2.0)
        }
        else -> {
            mistakes.add(d(own[1].price))
            mistakes.add(d(opp[0].price))
        }
    }
    setChoices(q, answer, mistakes, styleFor(asked, answer))
    return q
}

// A market order that trades through `last` + 1 levels and ends partway into the last one.
private fun Draws.sweepQuantity(book: OrderBook, buy: Boolean, last: Int): Int {
    val levels = book.side(!buy)
    if (levels[last].size < 200) levels[last].size = sizeDraw(2, 15)
    var qty = 0
    for (i in 0 until last) qty += levels[i].size
    return qty + 100 * int(1, levels[last].size / 100 - 1)
}

private fun vwapWorking(r: SweepResult, decimals: Int = 3): String {
    var notional = 0.0
    for (f in r.fills) notional += f.price.toDouble() * f.size
    val scale = 10.0.pow(decimals - 2)
    val exact = abs(cRound(r.vwap * scale) - r.vwap * scale) < 1e-9
    return fillsText(r.fills) + " = " + withCommas(r.filled) + " lots for " + money(notional) + "; $divide " + withCommas(r.filled) + " " +
        (if (exact) "=" else about) + " " + formatPrice(r.vwap, decimals)
}

private fun Draws.sweepQuestion(variant: Int): Draft {
    val q = Draft(2)
    q.book = randomBook(2)
    val buy = chance(0.5)
    val last = int(1, 2)
    val qty = sweepQuantity(q.book, buy, last)
    val b = q.book
    val levels = b.side(!buy)
    val opp = if (buy) "ask" else "bid"
    val r = sweep(b, buy, qty)
    q.events = mutableListOf("1. Market " + sideWord(buy) + " " + withCommas(qty))
    val intro = "A market " + sideWord(buy) + " order for " + withCommas(qty) + " lots arrives. "
    fun at(i: Int) = levels[i].price.toDouble()
    when (variant) {
        0 -> {
            q.text = intro + "What is its average fill price?"
            q.explanation = "It takes the ${opp}s from the best outward: " + vwapWorking(r) + "."
            var simple = 0.0
            for (f in r.fills) simple += f.price
            simple /= r.fills.size.toDouble()
            val mistakes = mutableListOf(simple, at(0), at(last), sweep(b, buy, qty - r.fills.last().size + levels[last].size).vwap)
            val wrong = sweep(b, !buy, qty)
            if (wrong.filled == qty) mistakes.add(wrong.vwap)
            setChoices(q, r.vwap, mistakes, priceStyle(3))
        }
        1 -> {
            q.text = intro + if (buy) "What is the highest (last) price it pays?" else "What is the lowest (last) price it gets?"
            q.explanation = "It takes the ${opp}s from the best outward: " + fillsText(r.fills) + ". The last fill is at " + price(r.lastPrice) + "."
            setChoices(q, d(r.lastPrice), listOf(at(0), at(last - 1), at(last + 1), cRound(r.vwap), d(b.side(buy)[0].price)), priceStyle())
        }
        2 -> {
            q.text = intro + "At how many price levels does it trade?"
            q.explanation = "It takes the ${opp}s from the best outward: " + fillsText(r.fills) + ". That is " + r.fills.size + " levels."
            setChoices(q, d(r.fills.size), listOf(d(last), d(last + 2), 1.0, 4.0), Style({ cLround(it).toString() }, lowest = 1.0))
        }
        3 -> {
            val after = applyMarket(b, buy, qty)
            val left = after.side(!buy)[0].size
            q.text = intro + "What is the best $opp afterwards?"
            q.explanation = "It takes the ${opp}s from the best outward: " + fillsText(r.fills) + ". The " + price(r.lastPrice) +
                " level keeps " + withCommas(left) + " of its " + withCommas(levels[last].size) + " lots, so it is the new best $opp."
            val ans = d(r.lastPrice)
            setChoices(q, ans, listOf(at(last + 1), at(last - 1), at(0), ans + (if (buy) 1 else -1), ans - (if (buy) 1 else -1)), priceStyle())
        }
        4 -> {
            val lastSize = levels[last].size
            val left = lastSize - r.fills.last().size
            q.text = intro + "How many lots are left at the last price level it trades at?"
            q.explanation = "It takes the ${opp}s from the best outward: " + fillsText(r.fills) + ". The " + price(r.lastPrice) + " level had " +
                withCommas(lastSize) + " lots: " + withCommas(lastSize) + " $minus " + withCommas(r.fills.last().size) + " = " +
                withCommas(left) + " left."
            setChoices(q, d(left), listOf(d(r.fills.last().size), d(lastSize), d(left + 100), d(left - 100), d(qty - left)), lotStyle())
        }
        5 -> {
            var notional = 0.0
            for (f in r.fills) notional += f.price.toDouble() * f.size
            q.text = intro + "What is the total value of its fills, in dollars?"
            q.explanation = fillsText(r.fills) + " = " + money(notional) + "."
            setChoices(q, notional, listOf(qty * at(0), qty * at(last), notional * 100, notional / 100, qty * cRound(r.vwap) + 100.0 * qty),
                Style({ money(it) }, 100.0 * r.fills.last().size, 1.0))
        }
        else -> {
            q.events.clear()
            val upTo = int(1, 2)
            var total = 0
            for (i in 0..upTo) total += levels[i].size
            val limitPrice = levels[upTo].price
            q.text = if (buy) "What is the largest market BUY order, in lots, that pays no more than " + price(limitPrice) + " on any fill?"
            else "What is the largest market SELL order, in lots, that gets no less than " + price(limitPrice) + " on any fill?"
            val sum = (0..upTo).joinToString(" + ") { withCommas(levels[it].size) }
            q.explanation = "Everything $opp at " + price(limitPrice) + " or better: " + sum + " = " + withCommas(total) +
                " lots. One lot more would trade at the next level."
            setChoices(q, d(total), listOf(d(total + levels[upTo + 1].size), d(total - levels[upTo].size), d(levels[upTo].size), d(total + 100)),
                lotStyle())
        }
    }
    return q
}

private fun Draws.micropriceQuestion(variant: Int): Draft {
    val q = Draft(3)
    val ratios = listOf(1 to 5, 1 to 4, 1 to 3, 2 to 5, 1 to 2, 3 to 5, 2 to 3, 3 to 4, 4 to 5)
    val (rp, rq) = pick(ratios)
    q.book = randomBook(2, if (rq == 3) 3 else int(1, 3))
    val b = q.book
    val m = int(1, 15 / maxOf(rp, rq - rp))
    b.bids[0].size = 100 * rp * m
    b.asks[0].size = 100 * (rq - rp) * m
    val bid = b.bestBid
    val ask = b.bestAsk
    val bs = b.bids[0].size.toDouble()
    val asz = b.asks[0].size.toDouble()
    val total = bs + asz
    val sizes = "Top of book: " + price(bid) + " $times " + withCommas(b.bids[0].size) + " bid, " + price(ask) + " $times " +
        withCommas(b.asks[0].size) + " offered."
    if (variant == 2) {
        val diff = microprice(b) - b.mid
        q.text = "How far is the microprice from the mid, in cents (+ above, $minus below)?"
        q.explanation = sizes + " Microprice = " + formatPrice(microprice(b), 4) + ", mid = " + formatPrice(b.mid, 3) + ": " +
            fixedStyle(2, cent, 0.25, -1e9, true).label(diff) + ". It leans toward the side with less size."
        setChoices(q, diff, listOf(-diff, microprice(b) - bid, ask - microprice(b), diff * 2, 0.0), fixedStyle(2, cent, 0.25, -1e9, true))
        return q
    }
    if (variant == 3) {
        val aggressor = chance(0.5)
        val hit = b.side(!aggressor)
        if (hit[0].size < 200) hit[0].size = sizeDraw(2, 15)
        val qty = 100 * int(1, hit[0].size / 100 - 1)
        val after = applyMarket(b, aggressor, qty)
        val mp = microprice(after)
        val decimals = if (abs(mp * 10 - cRound(mp * 10)) < 1e-6) 3 else 4
        q.events = mutableListOf("1. Market " + sideWord(aggressor) + " " + withCommas(qty))
        q.text = "This order arrives. What is the microprice now?"
        q.explanation = "It takes " + withCommas(qty) + " of the " + withCommas(hit[0].size) + " at the best " + (if (aggressor) "ask" else "bid") +
            ", leaving " + topText(after) + ". Microprice = (" + price(after.bestBid) + " $times " + withCommas(after.asks[0].size) + " + " +
            price(after.bestAsk) + " $times " + withCommas(after.bids[0].size) + ") $divide " +
            withCommas(after.bids[0].size + after.asks[0].size) + " = " + formatPrice(mp, decimals) + "."
        val mistakes = mutableListOf(microprice(b), after.mid)
        if (b.side(aggressor)[0].size > qty) mistakes.add(microprice(applyMarket(b, !aggressor, qty)))
        mistakes.add(d(after.bestBid))
        mistakes.add(d(after.bestAsk))
        setChoices(q, mp, mistakes, priceStyle(decimals))
        return q
    }
    if (variant == 0) {
        val mp = microprice(b)
        val decimals = if (abs(mp * 10 - cRound(mp * 10)) < 1e-6) 3 else 4
        q.text = "What is the microprice?"
        val lean = if (bs == asz) " The sizes are equal, so it is the mid."
        else if (bs > asz) " The bid has more size, so the fair price leans toward the ask."
        else " The ask has more size, so the fair price leans toward the bid."
        q.explanation = sizes + " Microprice = (bid $times ask size + ask $times bid size) $divide total = (" + price(bid) + " $times " +
            withCommas(b.asks[0].size) + " + " + price(ask) + " $times " + withCommas(b.bids[0].size) + ") $divide " +
            withCommas(total.toLong()) + " = " + formatPrice(mp, decimals) + "." + lean
        setChoices(q, mp, listOf((bid * bs + ask * asz) / total, b.mid, d(bid), d(ask)), priceStyle(decimals))
    } else {
        val decimals = if (rq == 3) 1 else 0
        val imb = 100 * bs / total
        q.text = "What is the top-of-book imbalance, bid size $divide (bid size + ask size)?"
        q.explanation = sizes + " Imbalance = " + withCommas(b.bids[0].size) + " $divide (" + withCommas(b.bids[0].size) + " + " +
            withCommas(b.asks[0].size) + ") = " + formatPrice(imb * 100, decimals) + "%. Above 50% means more size bidding than offered."
        setChoices(q, imb, listOf(100 * asz / total, 100 * bs / asz, 50.0, 100 * asz / bs),
            Style({ formatPrice(it * 100, decimals) + "%" }, 5.0, 0.0))
    }
    return q
}

private fun Draws.queueQuestion(variant: Int): Draft {
    if (variant >= 2) return queueMore(variant)
    val q = Draft(4)
    q.book = randomBook(2)
    val buy = chance(0.5)
    val own = q.book.side(buy)
    val x = sizeDraw(4, 15)
    own[0].size = x
    val p = own[0].price
    val t = 100 * int(1, x / 100 - 3)
    val c = 100 * int(1, (x - t) / 100 - 1)
    val y = sizeDraw(1, 10)
    val trap = chance(0.5)
    val behind = if (trap) sizeDraw(1, 5) else 0
    val ahead = x - t - c
    val where = if (buy) "bid" else "ask"
    q.text = "You join the $where at " + price(p) + " with " + withCommas(y) + " lots, behind the " + withCommas(x) +
        " lots already there. Then " + withCommas(t) + " lots trade at " + price(p) + (if (trap) ", " else " and ") + withCommas(c) +
        " lots ahead of you cancel" + (if (trap) ", and " + withCommas(behind) + " lots that joined behind you cancel" else "") + ". "
    var working = "Price-time priority: trades fill the queue from the front, so only orders ahead of you matter. " + withCommas(x) +
        " ahead $minus " + withCommas(t) + " traded $minus " + withCommas(c) + " cancelled = " + withCommas(ahead) + " ahead."
    if (trap) working += " The " + withCommas(behind) + " lots that cancelled were behind you, so they do not move you up."
    if (variant == 0) {
        q.text += "How many lots are ahead of you now?"
        q.explanation = working
        setChoices(q, d(ahead), listOf(d(x - t), d(x - c), d(ahead - (if (trap) behind else 100)), d(ahead + y), d(x)), lotStyle())
    } else {
        q.text += "How many more lots must trade at " + price(p) + " before your order is completely filled?"
        q.explanation = working + " Then your own " + withCommas(y) + " must trade too: " + withCommas(ahead) + " + " + withCommas(y) +
            " = " + withCommas(ahead + y) + "."
        setChoices(q, d(ahead + y), listOf(d(ahead), d(x - t + y), d(x - c + y), d(ahead + y - (if (trap) behind else 100)), d(x + y)), lotStyle())
    }
    return q
}

private fun Draws.queueMore(variant: Int): Draft {
    val q = Draft(4)
    q.book = randomBook(2)
    val buy = chance(0.5)
    val own = q.book.side(buy)
    val where = if (buy) "bid" else "ask"
    if (variant == 2) {
        val ahead = sizeDraw(2, 15)
        own[0].size = ahead
        val p = own[0].price
        val y = sizeDraw(2, 10)
        val traded = ahead + 100 * int(1, y / 100 + 3)
        val filled = minOf(traded - ahead, y)
        q.text = "You join the $where at " + price(p) + " with " + withCommas(y) + " lots, behind the " + withCommas(ahead) +
            " lots already there. Then " + withCommas(traded) + " lots trade at " + price(p) + ". How many of your lots are filled?"
        q.explanation = "The first " + withCommas(ahead) + " lots traded go to the orders ahead of you; the other " + withCommas(traded - ahead) +
            " reach you" + (if (traded - ahead > y) ", more than your " + withCommas(y) + ", so all " + withCommas(y) + " fill."
            else ": " + withCommas(filled) + " fill.")
        setChoices(q, d(filled), listOf(d(traded), d(y), d(maxOf(0, traded - y)), d(minOf(traded, y)), d(filled + 100)), lotStyle())
        return q
    }
    val x = pick(listOf(500, 1000, 2000))
    own[0].size = x
    val p = own[0].price
    val y = 100 * int(1, x / 100 - 1)
    val m = 100 * int(1, x / 100 - 1)
    val share = m * y / x
    val aggressor = if (buy) "SELL" else "BUY"
    q.text = "This market matches pro rata: a trade at a price is shared among the orders there in proportion to their size. A market " +
        aggressor + " for " + withCommas(m) + " lots hits the " + withCommas(x) + " lots at " + price(p) + ", of which " + withCommas(y) +
        " are yours. How many of your lots fill?"
    q.explanation = "Your share of the level is " + withCommas(y) + "/" + withCommas(x) + ": " + withCommas(m) + " $times " + withCommas(y) +
        " / " + withCommas(x) + " = " + withCommas(share) + " lots. Time priority would not matter here."
    val s = lotStyle()
    s.step = 10.0
    setChoices(q, d(share), listOf(d(minOf(m, y)), d(y), d(maxOf(0, m - (x - y))), d(share * 2), d(m)), s)
    return q
}

private fun Draws.multiEvent(variant: Int): Draft {
    val q = Draft(5)
    val withCrossing = chance(0.5)
    repeat(200) {
        q.book = randomBook(3)
        val count = int(2, 3)
        val crossingAt = if (withCrossing) int(0, count - 1) else -1
        val events = mutableListOf<BookEvent>()
        var book = q.book
        var ok = true
        var i = 0
        while (i < count && ok) {
            val e = randomEvent(book, i == crossingAt)
            if (e.quantity <= 0 || (i == crossingAt) != marketable(book, e)) {
                ok = false
                break
            }
            book = applyEvent(book, e)
            ok = book.valid
            events.add(e)
            i++
        }
        if (!ok || !readableFromTopThree(q.book, events, book)) return@repeat
        val all = listOf(Quantity.BestBid, Quantity.BestAsk, Quantity.Spread, Quantity.BidSize, Quantity.AskSize)
        val asked = if (variant == 1) Quantity.Mid else pick(all)
        val answer = value(book, asked)!!
        val mistakes = mutableListOf(answer + tickOf(asked), answer - tickOf(asked))
        fun run(list: List<BookEvent>, restOnly: Boolean): Double? {
            var b = q.book
            for (e in list) {
                if (restOnly && marketable(b, e)) {
                    b = b.copy()
                    rest(b, e.buy, e.price, e.quantity)
                } else b = applyEvent(b, e)
            }
            return value(b, asked)
        }
        for (skip in events.indices) run(events.filterIndexed { j, _ -> j != skip }, false)?.let { mistakes.add(it) }
        if (withCrossing) run(events, true)?.let { mistakes.add(it) }
        run(events.reversed(), false)?.let { mistakes.add(it) }
        value(q.book, asked)?.let { mistakes.add(it) }
        var working = ""
        var b = q.book
        for (j in events.indices) {
            q.events.add("${j + 1}. " + eventText(events[j]))
            working += (if (j > 0) " " else "") + "${j + 1}. " + effectText(b, events[j])
            b = applyEvent(b, events[j])
        }
        q.text = "These orders arrive in turn. What is " + quantityQuestion(asked) + " after all of them?"
        q.explanation = working + " Now: " + topText(book) + "."
        if (asked == Quantity.Mid) mistakes.add(answer + 1)
        setChoices(q, answer, mistakes, styleFor(asked, answer))
        return q
    }
    return q
}

private fun Draws.slippage(variant: Int): Draft {
    val q = Draft(6)
    q.book = randomBook(3)
    val buy = chance(0.5)
    val qty = sweepQuantity(q.book, buy, int(1, 2))
    val b = q.book
    val r = sweep(b, buy, qty)
    val sign = if (buy) 1.0 else -1.0
    val vsMid = variant != 1
    val mid = b.mid
    val touch = d(if (buy) b.bestAsk else b.bestBid)
    val near = d(if (buy) b.bestBid else b.bestAsk)
    val ref = if (vsMid) mid else touch
    var cost = 0.0
    var costOther = 0.0
    for (f in r.fills) {
        cost += sign * (f.price - ref) * f.size
        costOther += sign * (f.price - (if (vsMid) touch else mid)) * f.size
    }
    val refName = if (vsMid) "the mid" else if (buy) "the best ask when you arrived" else "the best bid when you arrived"
    q.events = mutableListOf("1. Market " + sideWord(buy) + " " + withCommas(qty))
    val intro = (if (buy) "You buy " else "You sell ") + withCommas(qty) + " lots with a market order. "
    if (variant >= 2) {
        val midText = "Mid = (" + price(b.bestBid) + " + " + price(b.bestAsk) + ") $divide 2 = " +
            formatPrice(mid, if (abs(mid - cRound(mid)) > 1e-9) 3 else 2) + ". The fills are " + fillsText(r.fills) + ", average " +
            formatPrice(r.vwap, 3) + ". "
        val perLot = sign * (r.vwap - mid)
        if (variant == 2) {
            q.text = intro + "What is your cost per lot against the mid, in cents?"
            q.explanation = midText + "Per lot: " + fixedStyle(1, cent, 0.5, 0.0).label(perLot) + "."
            setChoices(q, perLot, listOf(perLot * qty / 100, b.spread / 2.0, sign * (r.vwap - touch), sign * (r.lastPrice - mid), perLot * 2),
                fixedStyle(1, cent, 0.5, 0.1))
        } else if (variant == 3) {
            val bp = perLot / mid * 10000
            q.text = intro + "What is the cost against the mid, in basis points of the mid?"
            q.explanation = midText + "Cost per lot " + fixedStyle(2, cent, 0.5, 0.0).label(perLot) + " $divide mid " + formatPrice(mid, 3) +
                " $times 10,000 = " + fixedStyle(1, " bp", 0.5, 0.0).label(bp) + "."
            setChoices(q, bp, listOf(bp * 10, bp / 10, perLot, bp * 2, bp / 2), fixedStyle(1, " bp", maxOf(0.1, bp * 0.2), 0.1))
        } else {
            val effective = 2 * abs(r.vwap - mid)
            q.text = intro + "What is the effective spread you paid, 2 $times |average price $minus mid|, in cents?"
            q.explanation = midText + "2 $times |" + formatPrice(r.vwap, 3) + " $minus " + formatPrice(mid, 3) + "| = " +
                fixedStyle(1, cent, 0.5, 0.0).label(effective) + ". Compare the quoted spread, " + b.spread + cent + "."
            setChoices(q, effective, listOf(effective / 2, d(b.spread), effective + b.spread, 2 * abs(r.lastPrice - mid)),
                fixedStyle(1, cent, 0.5, 0.1))
        }
        return q
    }
    q.text = intro + "What is your total cost against $refName, in dollars?"
    val refDecimals = if (abs(ref - cRound(ref)) > 1e-9) 3 else 2
    var working = (if (vsMid) "Mid = (" + price(b.bestBid) + " + " + price(b.bestAsk) + ") $divide 2 = " + formatPrice(mid, refDecimals)
    else "The " + (if (buy) "best ask" else "best bid") + " was " + price(touch.toInt())) + ". The fills are " + fillsText(r.fills) + ". Cost = "
    r.fills.forEachIndexed { i, f ->
        working += (if (i > 0) " + " else "") + withCommas(f.size) + " $times " + formatPrice(sign * (f.price - ref), refDecimals)
    }
    working += " = " + money(cost) + "."
    q.explanation = working
    setChoices(q, cost, listOf(b.spread / 2.0 * qty, costOther, cost / qty, sign * (r.vwap - near) * qty), Style({ money(it) }, 100.0, 1.0))
    return q
}

internal fun describeTape(tape: List<TapePrint>) =
    tape.joinToString(", ") { (if (it.buyerInitiated) "B " else "S ") + withCommas(it.size) + " @ " + price(it.price) }

private fun Draws.tapeQuestion(variant: Int): Draft {
    val q = Draft(7)
    q.book = randomBook(3)
    val b = q.book
    val prints = int(5, 6)
    var hasBuy = false
    while (!hasBuy) {
        q.tape.clear()
        for (i in 0 until prints) {
            val buy = chance(0.5)
            val levels = if (buy) b.asks else b.bids
            val level = if (chance(0.25)) 1 else 0
            val size = sizeDraw(1, 10)
            q.tape.add(TapePrint(levels[level].price, size, buy))
            hasBuy = hasBuy || buy
        }
        hasBuy = hasBuy || (variant != 3 && variant != 4)
    }
    var buys = 0
    var sells = 0
    var volume = 0
    var simple = 0.0
    val buyPrints = mutableListOf<TapePrint>()
    val sellPrints = mutableListOf<TapePrint>()
    for (t in q.tape) {
        if (t.buyerInitiated) buys += t.size else sells += t.size
        volume += t.size
        simple += t.price
        (if (t.buyerInitiated) buyPrints else sellPrints).add(t)
    }
    simple /= q.tape.size.toDouble()
    val intro = "The last $prints trades, oldest first (B = buyer-initiated, lifted the ask; S = seller-initiated, hit the bid). "
    when (variant) {
        0 -> {
            val vwap = tapeVwap(q.tape)
            var notional = 0.0
            var parts = ""
            q.tape.forEachIndexed { i, t ->
                notional += t.price.toDouble() * t.size
                parts += (if (i > 0) " + " else "") + withCommas(t.size) + " @ " + price(t.price)
            }
            val exact = abs(vwap * 10 - cRound(vwap * 10)) < 1e-9
            q.text = intro + "What is their volume-weighted average price?"
            q.explanation = parts + " = " + withCommas(volume) + " lots for " + money(notional) + "; $divide " + withCommas(volume) + " " +
                (if (exact) "=" else about) + " " + formatPrice(vwap, 3) + ". A simple average of the prices would ignore the sizes."
            val mistakes = mutableListOf(simple, b.mid, d(q.tape.last().price))
            if (buyPrints.isNotEmpty()) mistakes.add(tapeVwap(buyPrints))
            if (sellPrints.isNotEmpty()) mistakes.add(tapeVwap(sellPrints))
            setChoices(q, vwap, mistakes, priceStyle(3))
        }
        1 -> {
            val net = buys - sells
            q.text = intro + "What is the net aggressive volume, buyer-initiated minus seller-initiated?"
            q.explanation = "Buyer-initiated " + withCommas(buys) + " $minus seller-initiated " + withCommas(sells) + " = " +
                (if (net > 0) "+" else "") + withCommas(net) + (if (net > 0) ": buyers were the more aggressive side."
                else if (net < 0) ": sellers were the more aggressive side." else ": balanced.")
            setChoices(q, d(net), listOf(d(volume), d(-net), d(buys), d(sells), d(-volume)), Style({ v ->
                val n = cLround(v)
                (if (n > 0) "+" else "") + withCommas(n)
            }, 100.0))
        }
        3 -> {
            val share = 100.0 * buys / volume
            val decimals = if (abs(share - cRound(share)) < 1e-9) 0 else 1
            q.text = intro + "What share of the volume was buyer-initiated?"
            q.explanation = "Buyer-initiated " + withCommas(buys) + " of " + withCommas(volume) + " lots = " + fixedStyle(decimals, "%", 1.0, 0.0).label(share) + "."
            setChoices(q, share, listOf(100.0 * sells / volume, 100.0 * buyPrints.size / q.tape.size, 50.0, 100.0 * buys / maxOf(1, sells)),
                fixedStyle(decimals, "%", 5.0, 0.0))
        }
        4 -> {
            val vwap = tapeVwap(buyPrints)
            q.text = intro + "What is the volume-weighted average price of the buyer-initiated (B) trades only?"
            q.explanation = "The B prints: " + describeTape(buyPrints) + "; their VWAP is " + formatPrice(vwap, 3) + "."
            val mistakes = mutableListOf(tapeVwap(q.tape), d(b.bestAsk), simple)
            if (sellPrints.isNotEmpty()) mistakes.add(tapeVwap(sellPrints))
            setChoices(q, vwap, mistakes, priceStyle(3))
        }
        5 -> {
            var up = 0
            var down = 0
            for (i in 1 until q.tape.size) {
                if (q.tape[i].price > q.tape[i - 1].price) up++
                if (q.tape[i].price < q.tape[i - 1].price) down++
            }
            q.text = intro + "How many trades printed above the trade before them (upticks)?"
            q.explanation = "Compare each print with the one before: $up up, $down down, the rest unchanged."
            setChoices(q, d(up), listOf(d(up + 1), d(up - 1), d(down), d(buyPrints.size)), Style({ cLround(it).toString() }, lowest = 0.0))
        }
        else -> {
            q.text = intro + "What was the price of the last trade?"
            q.explanation = "The tape is oldest first, so the last trade is the final print: " + (if (q.tape.last().buyerInitiated) "B " else "S ") +
                withCommas(q.tape.last().size) + " @ " + price(q.tape.last().price) + "."
            setChoices(q, d(q.tape.last().price), listOf(d(q.tape.first().price), cRound(tapeVwap(q.tape)), d(b.bestBid), d(b.bestAsk),
                d(b.asks[1].price), d(b.bids[1].price)), priceStyle())
        }
    }
    return q
}

private fun Draws.generate(category: Int, variant: Int): Draft = when (category) {
    0 -> spreadMid(variant)
    1 -> singleEvent(variant)
    2 -> sweepQuestion(variant)
    3 -> micropriceQuestion(variant)
    4 -> queueQuestion(variant)
    5 -> multiEvent(variant)
    6 -> slippage(variant)
    else -> tapeQuestion(variant)
}

internal fun Draws.bookQuestion(category: Int, variant: Int = int(0, bookVariantCount(category) - 1)): BookQuestion {
    var q = generate(category, variant)
    var tries = 0
    while (tries < 50 && (!q.book.valid || q.choices.size != 5)) {
        q = generate(category, variant)
        tries++
    }
    return q.build().withVariant(variant)
}

@JsExport
fun bookPaper(stream: PracticeRandom, count0: Int = 20): Array<BookQuestion> {
    val rng = Draws(stream)
    val count = maxOf(0, count0)
    val first = cLround(count * 0.3).toInt()
    val second = cLround(count * 0.4).toInt()
    val sizes = listOf(first, second, count - first - second)
    val tiers = listOf(listOf(0, 1), listOf(2, 3, 4), listOf(5, 6, 7))
    val paper = mutableListOf<BookQuestion>()
    val templates = mutableSetOf<Pair<Int, Int>>()
    val texts = mutableSetOf<String>()
    fun key(b: BookQuestion) = b.text + b.events.joinToString("") { "\n" + it }
    for (t in tiers.indices) {
        val cats = tiers[t].toMutableList()
        rng.shuffle(cats)
        val plan = MutableList(sizes[t]) { cats[it % cats.size] }
        rng.shuffle(plan)
        for (c in plan) {
            var q = rng.bookQuestion(c)
            var tries = 0
            while (tries < 20 && ((c to q.variant) in templates || key(q) in texts)) {
                q = rng.bookQuestion(c)
                tries++
            }
            templates.add(c to q.variant)
            texts.add(key(q))
            paper.add(q)
        }
    }
    return paper.toTypedArray()
}

// "Asks 25.45×300, 25.44×200 | Bids 25.41×100, ..."
internal fun describeBook(book: OrderBook): String {
    var text = "Asks "
    for (i in book.asks.indices.reversed()) text += price(book.asks[i].price) + times + withCommas(book.asks[i].size) + (if (i > 0) ", " else "")
    text += " | Bids "
    book.bids.forEachIndexed { i, l -> text += (if (i > 0) ", " else "") + price(l.price) + times + withCommas(l.size) }
    return text
}
