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

private fun cents(n: Int) = (if (n < 0) "−" else "") + "${kotlin.math.abs(n) / 100}." + (kotlin.math.abs(n) % 100).toString().padStart(2, '0')

private fun dollars(v: Double): String {
    val r = Math.round(v)
    return (if (r < 0) "−" else if (r > 0) "+" else "") + "$" + commas(kotlin.math.abs(r))
}

// ETF Arbitrage: two minutes of live quotes; trade the ETF against its three stocks and stay hedged.
@Composable
internal fun Etf(stream: PracticeRandom, done: Finish) {
    val sim = remember { EtfSim(stream) }
    var tick by remember { mutableIntStateOf(0) }
    var message by remember { mutableStateOf("") }
    LaunchedEffect(Unit) {
        val start = clockMs()
        while (tick < 480) {
            delay(50)
            val target = minOf(480, ((clockMs() - start) / 250).toInt())
            while (tick < target) { sim.tick(); tick++ }
        }
        done(GameResult(Math.round(sim.pnlIfClosed).toDouble(), "${sim.trades} trades   ·   P&L at mid " + dollars(sim.pnlAtMid) +
            "\nA lot is 100 shares, so a one-cent edge on one lot is $1. The score closes everything at the market.", unit = "dollars"))
    }
    LaunchedEffect(message) {
        if (message.isNotEmpty()) {
            delay(1500)
            message = ""
        }
    }
    key(tick) {
        Scroll {
            Row {
                Label(timeText((480 - tick + 3) / 4), mint)
                Spacer(Modifier.weight(1f))
                Label("P&L IF CLOSED " + dollars(sim.pnlIfClosed) + "   ·   ${sim.trades} TRADES")
            }
            Sheet {
                Label("BASKET OF THE THREE STOCKS")
                Text(cents(sim.basketBid) + "  /  " + cents(sim.basketAsk), fontFamily = mono, fontSize = 18.sp)
                Text("ETF  " + cents(sim.bid(3)) + "  /  " + cents(sim.ask(3)), fontFamily = mono, fontSize = 18.sp,
                    color = if (sim.bid(3) > sim.basketAsk || sim.ask(3) < sim.basketBid) amber else ink)
            }
            for (i in 0..3) {
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Label(sim.names[i], if (i == 3) amber else mint)
                    Spacer(Modifier.weight(1f))
                    Label("${sim.position(i)} lots" + if (i < 3) "   ·   Δ ${sim.delta(i)}" else "")
                }
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    Action("Sell " + cents(sim.bid(i)), Modifier.weight(1f)) {
                        if (!sim.trade(i, false)) message = "Position limit is 10 lots"
                    }
                    Action("Buy " + cents(sim.ask(i)), Modifier.weight(1f)) {
                        if (!sim.trade(i, true)) message = "Position limit is 10 lots"
                    }
                }
            }
            if (message.isNotEmpty()) Text(message, color = red)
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
