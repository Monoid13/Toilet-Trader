import androidx.compose.foundation.*
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.delay
import kotlin.math.abs
import kotlin.math.exp

internal data class Fill(val signed: Int, val price: Int, val text: String)
internal class Ledger(val fills: List<Fill>, val mark: Int) {
    val lots = fills.sumOf { it.signed }
    val cash = fills.sumOf { -it.price * it.signed }
    val pnl = lots * mark + cash
    fun grade(position: Int?, profit: Int?): Int {
        val diff = if (profit == null) Long.MAX_VALUE else abs(pnl.toLong() - profit)
        return (if (position == lots) 1 else 0) + when {
            diff == 0L -> 2
            diff <= maxOf(2, abs(pnl) / 20) -> 1
            else -> 0
        }
    }
}

internal fun Draws.ledger(tier: Int): Ledger {
    repeat(20) { attempt ->
        var p = int(95, 105)
        val fills = List(3 + 2 * tier) {
            p += int(-2, 2)
            val phrase = int(if (tier == 3) 2 else 0, listOf(1, 5, 7)[tier - 1])
            val q = int(1, listOf(5, 9, 20)[tier - 1])
            val text = listOf("You buy $q @ $p", "You sell $q @ $p", "You lift the $p offer for $q",
                "You hit the $p bid for $q", "Your $p bid is hit for $q", "Your $p offer is lifted for $q",
                "You're given on $q at $p", "You're taken on $q at $p")[phrase]
            Fill(if (phrase % 2 == 0) q else -q, p, text)
        }
        val result = Ledger(fills, p + int(-3, 3))
        if (attempt == 19 || abs(result.lots) <= 40 && (tier != 1 || result.lots != 0)) return result
    }
    error("Unreachable")
}

@Composable
internal fun Position(stream: PracticeRandom, done: Finish) {
    val rng = remember { Draws(stream) }
    var score by remember { mutableIntStateOf(0) }
    var index by remember { mutableIntStateOf(0) }
    key(index) {
        val ledger = remember { rng.ledger(1 + index / 3) }
        var pos by remember { mutableStateOf("") }
        var profit by remember { mutableStateOf("") }
        var revealed by remember { mutableStateOf(false) }
        var i by remember { mutableIntStateOf(-1) }
        LaunchedEffect(Unit) {
            delay(650)
            ledger.fills.indices.forEach { i = it; delay(1800) }
            i = ledger.fills.size
        }
        Scroll {
            Label("ROUND ${index + 1} / 8   ·   $score POINTS")
            if (i < ledger.fills.size) Sheet {
                Label("FILL ${i + 1} / ${ledger.fills.size}", mint)
                Heading(ledger.fills.getOrNull(i)?.text ?: "Get ready")
            } else if (!revealed) {
                Heading("Mark at ${ledger.mark}")
                Entry(pos, "Net position", { pos = it })
                Entry(profit, "Profit or loss", { profit = it })
                Action("Check", primary = true, enabled = pos.toIntOrNull() != null && profit.toIntOrNull() != null) {
                    score += ledger.grade(pos.toInt(), profit.toInt())
                    revealed = true
                }
            } else {
                Sheet {
                    Heading("Position   ${ledger.lots}    ·    P&L   ${ledger.pnl}")
                    Text("${ledger.lots} × ${ledger.mark} + (${ledger.cash}) = ${ledger.pnl}")
                    ledger.fills.forEach { Text(it.text) }
                }
                Action("Next", primary = true) {
                    if (index == 7) done(GameResult(score.toDouble(), "Out of 24")) else index++
                }
            }
        }
    }
}

internal class Exchange(private val rng: Draws) {
    val names = mutableListOf("ALPH", "BRVO", "CHRL", "DLTA", "ECHO", "FXTR", "GOLF", "HTLS", "INDG", "JULT")
        .also { rng.shuffle(it) }.take(3) + "ETF"
    private val mids = IntArray(4)
    private val spread = intArrayOf(0, 0, 0, 3)
    private var offset = 0
    private var cash = 0
    val lots = IntArray(4)
    var trades = 0
        private set
    init {
        for (i in 0..2) {
            mids[i] = rng.int(1500, 9000)
            spread[i] = rng.int(1, 2)
            mids[3] += mids[i]
        }
    }
    fun tick() = with(rng) {
        for (i in 0..2) {
            if (chance(.35)) mids[i] += if (chance()) 1 else -1
            if (chance(.012)) mids[i] += (if (chance()) 1 else -1) * int(10, 40)
            mids[i] = maxOf(500, mids[i])
        }
        if (chance(.22)) {
            mids[3] = mids.take(3).sum()
            if (offset != 0 && chance(.35)) offset = 0
        }
        if (offset == 0 && chance(.008)) offset = (if (chance()) 1 else -1) * int(8, 20)
    }
    private fun mid(i: Int) = mids[i] + if (i == 3) offset else 0
    fun bid(i: Int) = mid(i) - spread[i]
    fun ask(i: Int) = mid(i) + spread[i]
    fun trade(i: Int, buy: Boolean): Boolean {
        if (i !in lots.indices) return false
        val next = lots[i] + if (buy) 1 else -1
        if (abs(next) > 10) return false
        lots[i] = next
        cash += if (buy) -ask(i) else bid(i)
        trades++
        return true
    }
    val closed get() = cash + lots.indices.sumOf { lots[it] * if (lots[it] > 0) bid(it) else ask(it) }
    val marked get() = cash + lots.indices.sumOf { lots[it] * mid(it) }
}

@Composable
internal fun Etf(stream: PracticeRandom, done: Finish) {
    val sim = remember { Exchange(Draws(stream)) }
    var tick by remember { mutableIntStateOf(0) }
    LaunchedEffect(Unit) {
        val start = clockMs()
        while (tick < 480) {
            delay(50)
            val target = minOf(480, ((clockMs() - start) / 250).toInt())
            while (tick < target) { sim.tick(); tick++ }
        }
        done(GameResult(sim.closed.toDouble(), "${sim.trades} trades   ·   Marked P&L ${sim.marked}", unit = "closed P&L"))
    }
    fun price(n: Int) = "${n / 100}.${(n % 100).toString().padStart(2, '0')}"
    Scroll {
        Label("${timeText(120 - tick / 4)}   ·   P&L ${sim.marked}   ·   CLOSE ${sim.closed}", mint)
        Text("Basket   ${price((0..2).sumOf { sim.bid(it) })} / ${price((0..2).sumOf { sim.ask(it) })}")
        for (i in 0..3) {
            Label("${sim.names[i]}    ${sim.lots[i]} lots" + if (i < 3) "    Δ ${sim.lots[i] + sim.lots[3]}" else "")
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                Action("Sell ${price(sim.bid(i))}", Modifier.weight(1f), enabled = sim.lots[i] > -10) { sim.trade(i, false) }
                Action("Buy ${price(sim.ask(i))}", Modifier.weight(1f), enabled = sim.lots[i] < 10) { sim.trade(i, true) }
            }
        }
    }
}

internal class QuoteGame(private val rng: Draws) {
    private val balls = MutableList(12) { it + 1 }.also { rng.shuffle(it) }
    val seen = mutableStateListOf<Int>()
    var cash = 0.0
    var position = 0
    var last = ""
    fun quote(bid: Double, ask: Double) {
        require(bid >= 0 && ask <= 78 && ask - bid in 0.5..3.0 && seen.size < 8)
        seen.add(balls[seen.size])
        val fills = mutableListOf<String>()
        fun trade(q: Int) {
            val price = if (q > 0) bid else ask
            cash -= q * price
            position += q
            fills.add("$q @ $price")
        }
        val fair = seen.sum() + (8 - seen.size) * balls.drop(seen.size).average()
        val view = fair + rng.normal(0.0, 1.0)
        if (rng.chance(.6)) {
            if (view > ask) trade(if (view - ask > 2) -2 else -1)
            if (view < bid) trade(if (bid - view > 2) 2 else 1)
        }
        repeat(3) {
            if (rng.chance(.85 * exp(-(ask - bid - .5)))) {
                val qty = rng.int(1, 3)
                trade(if (rng.chance()) -qty else qty)
            }
        }
        last = fills.joinToString("   ").ifEmpty { "No fills" }
    }
}

@Composable
internal fun Market(stream: PracticeRandom, done: Finish) {
    val game = remember { QuoteGame(Draws(stream)) }
    var bid by remember { mutableStateOf("") }
    var ask by remember { mutableStateOf("") }
    val b = bid.toDoubleOrNull()
    val a = ask.toDoubleOrNull()
    Scroll {
        Label("REVEALED   ${game.seen.size} / 8", mint)
        Heading("Sum of eight numbers drawn from 1–12 without replacement")
        Sheet {
            Text(game.seen.joinToString("   ").ifEmpty { "No numbers revealed" })
            Text("Cash ${scoreText(game.cash)}    Position ${game.position}")
            Text(game.last, color = muted)
        }
        Entry(bid, "Bid", { bid = it })
        Entry(ask, "Ask", { ask = it })
        Text("Use a spread of 0.5 to 3.0 and prices between 0 and 78.")
        Action("Quote", primary = true, enabled = b != null && a != null && b >= 0 && a <= 78 && a - b in .5..3.0) {
            game.quote(b!!, a!!)
            bid = ""
            ask = ""
            if (game.seen.size == 8) done(GameResult(game.cash + game.position * game.seen.sum(),
                "Final sum ${game.seen.sum()}   ·   ${game.position} lots", unit = "P&L"))
        }
    }
}
