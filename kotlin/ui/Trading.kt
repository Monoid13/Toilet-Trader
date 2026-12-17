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

// Position Tracker: eight rounds of fills at the chosen pace, then the net position and P&L.
@Composable
internal fun Position(stream: PracticeRandom, done: Finish, data: Notebook? = null) {
    val rounds = remember { positionGame(stream, 8) }
    var score by remember { mutableIntStateOf(0) }
    var index by remember { mutableIntStateOf(0) }
    var pace by remember { mutableIntStateOf(data?.read("positionPace", "2000")?.toIntOrNull() ?: 2000) }
    key(index) {
        val round = rounds[index]
        var pos by remember { mutableStateOf("") }
        var profit by remember { mutableStateOf("") }
        var points by remember { mutableIntStateOf(-1) }
        var i by remember { mutableIntStateOf(-1) }
        var showing by remember { mutableStateOf(false) }
        LaunchedEffect(Unit) {
            delay(700)
            for (f in round.fills.indices) {
                i = f
                showing = true
                delay(pace.toLong())
                showing = false
                delay(150)
            }
            i = round.fills.size
        }
        fun number(s: String) = s.trim().replace("−", "-").replace(",", "").removePrefix("+").toLongOrNull()
        Scroll {
            Label("ROUND ${index + 1} / 8   ·   $score POINTS", mint)
            Row(verticalAlignment = Alignment.CenterVertically) {
                Label("PACE")
                for ((ms, name) in listOf(3000 to "Slow", 2000 to "Normal", 1400 to "Fast"))
                    TextButton({ pace = ms; data?.put("positionPace", ms.toString()) }) {
                        Text(name, color = if (pace == ms) mint else muted, fontSize = 13.sp)
                    }
            }
            if (i < round.fills.size) Sheet {
                Label(if (i < 0) "GET READY" else "FILL ${i + 1} / ${round.fills.size}", mint)
                Box(Modifier.fillMaxWidth().height(90.dp), contentAlignment = Alignment.CenterStart) {
                    val fill = round.fills.getOrNull(i)
                    if (showing && fill != null) Heading(fill.text)
                }
            } else if (points < 0) {
                Heading("Mark at ${round.mark}")
                Entry(pos, "Net position (lots, − for short)", { pos = it })
                Entry(profit, "P&L in dollars", { profit = it })
                Action("Check", Modifier.fillMaxWidth(), true, number(pos) != null && number(profit) != null) {
                    val right = number(pos) == round.position.toLong()
                    points = (if (right) 1 else 0) + gradePositionPnl(round.pnl, number(profit)!!.toDouble())
                    score += points
                }
            } else {
                Sheet {
                    Label("$points / 3 POINTS", if (points == 3) mint else amber)
                    Heading("Position " + (if (round.position > 0) "+" else if (round.position < 0) "−" else "") +
                        kotlin.math.abs(round.position) + "   ·   P&L " + round.pnlText)
                    Text(round.explanation, color = muted)
                    round.fills.forEach { Text(it.text) }
                }
                Action(if (index == 7) "See results" else "Next round", Modifier.fillMaxWidth(), true) {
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
