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

private fun marketPrice(v: Double): String {
    val r = Math.round(v * 2) / 2.0
    return if (r % 1.0 == 0.0) r.toLong().toString().replace("-", "−") else cFixed(r, 1).replace("-", "−")
}

private fun marketMoney(v: Double): String {
    val r = Math.round(v * 10) / 10.0
    val s = if (r % 1.0 == 0.0) kotlin.math.abs(r).toLong().toString() else cFixed(kotlin.math.abs(r), 1)
    return (if (r < 0) "−" else if (r > 0) "+" else "") + s
}

// Market Making: quote around fair value on a hidden total as it is revealed.
@Composable
internal fun Market(stream: PracticeRandom, data: Notebook, done: Finish) {
    val game = remember { MarketGame(stream) }
    val showFair = data.read("market.fair", "no") == "yes"
    var version by remember { mutableIntStateOf(0) }
    val halfTicks = maxOf(1, Math.round(game.maxWidth / 4 / game.tick).toInt())
    var bid by remember { mutableDoubleStateOf(game.suggestedMid - halfTicks * game.tick) }
    var ask by remember { mutableDoubleStateOf(game.suggestedMid + halfTicks * game.tick) }
    val width = ask - bid
    fun widen(delta: Double) {
        val w = (width + delta).coerceIn(game.tick, game.maxWidth)
        if (kotlin.math.abs(w - width) < 1e-9) return
        val even = Math.round(width / game.tick) % 2 == 0L
        if (delta > 0) { if (even) ask += game.tick else bid -= game.tick }
        else { if (even) bid += game.tick else ask -= game.tick }
    }
    key(version) {
        if (game.finished) {
            LaunchedEffect(Unit) {
                val rounds = game.history.mapIndexed { i, r ->
                    "${i + 1}. " + marketPrice(r.bid) + " @ " + marketPrice(r.ask) + "  (fair " + marketPrice(r.fair) + ")  " +
                        (if (r.trades.isEmpty()) "no trades" else r.trades.joinToString(", ") {
                            it.who + " " + (if (it.quantity > 0) "sold you ${it.quantity}" else "bought ${-it.quantity}") + " @ " + marketPrice(it.price)
                        }) + "  ·  then " + r.revealed
                }
                done(GameResult(Math.round(game.finalPnl * 10) / 10.0, game.title + ": the total was " + marketPrice(game.trueValue) +
                    ". Position " + game.position + ", cash " + marketMoney(game.cash) + ", P&L " + marketMoney(game.finalPnl) + ".\n" +
                    game.fairRule + "\n" + rounds.joinToString("\n"), unit = "P&L"))
            }
        } else Scroll {
            Row {
                Label("ROUND ${game.round + 1} / ${game.items}", mint)
                Spacer(Modifier.weight(1f))
                Label("POSITION ${game.position}   ·   CASH " + marketMoney(game.cash))
            }
            Sheet {
                Heading(game.title)
                Text(game.description, color = muted)
                Label("REVEALED")
                Text(game.revealed.joinToString("   ").ifEmpty { "Nothing yet" }, fontFamily = mono, fontSize = 18.sp)
                if (showFair) Text("Fair value now " + marketPrice(game.fairValue), color = amber)
                game.history.lastOrNull()?.let { r ->
                    Text("Last round: " + (if (r.trades.isEmpty()) "no trades" else r.trades.joinToString(", ") {
                        it.who + (if (it.quantity > 0) " sold you ${it.quantity}" else " bought ${-it.quantity}")
                    }) + ", then " + r.revealed + " was revealed.", color = muted)
                }
            }
            Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.Center, verticalAlignment = Alignment.CenterVertically) {
                Column(horizontalAlignment = Alignment.CenterHorizontally) {
                    Label("BID")
                    Text(marketPrice(bid), fontSize = 34.sp, color = mint)
                }
                Text("   @   ", color = muted, fontSize = 22.sp)
                Column(horizontalAlignment = Alignment.CenterHorizontally) {
                    Label("ASK")
                    Text(marketPrice(ask), fontSize = 34.sp, color = red)
                }
            }
            Text("Width " + marketPrice(width) + "  (max " + marketPrice(game.maxWidth) + ")", color = muted,
                modifier = Modifier.fillMaxWidth(), textAlign = androidx.compose.ui.text.style.TextAlign.Center)
            Row(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
                for (d in listOf(-5.0, -1.0, -0.5, 0.5, 1.0, 5.0))
                    Chip((if (d > 0) "+" else "−") + marketPrice(kotlin.math.abs(d)), Modifier.weight(1f)) { bid += d; ask += d }
            }
            Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                Action("Tighter", Modifier.weight(1f), enabled = width > game.tick + 1e-9) { widen(-game.tick) }
                Action("Wider", Modifier.weight(1f), enabled = width < game.maxWidth - 1e-9) { widen(game.tick) }
            }
            Action("Quote " + marketPrice(bid) + " @ " + marketPrice(ask), Modifier.fillMaxWidth(), true) {
                if (game.quote(bid, ask)) version++
            }
        }
    }
}
