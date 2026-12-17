import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.delay
import kotlin.math.abs
import kotlin.math.roundToLong

private fun money(v: Double): String {
    val r = v.roundToLong()
    return (if (r < 0) "−" else "") + "$" + commas(abs(r))
}

private fun wholePercent(v: Double) = (if (v.roundToLong() < 0) "−" else "") + abs(v.roundToLong()) + "%"

// Edge & Sizing: twenty gambles and a $1,000 bankroll, scored against the Kelly stake.
@Composable
internal fun Betting(stream: PracticeRandom, data: Notebook, done: Finish) {
    val game = remember { BettingGame(stream) }
    val clock = data.read("betting.clock", "no") == "yes"
    var version by remember { mutableIntStateOf(0) }
    var stake by remember { mutableIntStateOf(0) }
    var last by remember { mutableStateOf<BetRecord?>(null) }
    var cooling by remember { mutableStateOf(false) }
    var left by remember { mutableIntStateOf(20) }
    fun place(percent: Int) {
        if (cooling || game.finished) return
        last = game.bet(percent / 100.0)
        cooling = true
        version++
    }
    LaunchedEffect(version, cooling) {
        if (cooling) {
            delay(900)
            cooling = false
            stake = 0
            if (game.finished) {
                val lines = game.history.mapIndexed { i, r ->
                    "${i + 1}. p " + cFixed(r.offer.p * 100, 1) + "%, pays " + r.offer.payoutText + ": Kelly " +
                        wholePercent(r.offer.kelly * 100) + ", you " + (if (r.fraction <= 0) "pass" else wholePercent(r.fraction * 100))
                }
                done(GameResult(Math.round(game.efficiency).toDouble(), "Kelly efficiency " + wholePercent(game.efficiency) +
                    "   ·   bankroll " + money(game.bankroll) + " (Kelly " + money(game.kellyBankroll) + ")\n" +
                    "${game.passedGood} good bets passed   ·   ${game.tookBad} bad bets taken   ·   ${game.overbets} stakes over twice Kelly\n" +
                    lines.joinToString("\n"), unit = "% efficiency"))
            }
        } else if (clock && !game.finished) {
            left = 20
            while (left > 0) {
                delay(1000)
                left--
            }
            place(0)
        }
    }
    if (game.finished && !cooling) return
    val offer = game.offer
    Scroll {
        Row {
            Label("OFFER ${minOf(game.round + (if (cooling) 0 else 1), 20)} / 20", mint)
            Spacer(Modifier.weight(1f))
            if (clock && !cooling) Label("0:" + left.toString().padStart(2, '0'), if (left <= 5) red else ink)
            Spacer(Modifier.width(12.dp))
            Label("BANKROLL " + money(game.bankroll))
        }
        Sheet {
            val record = last
            if (cooling && record != null) {
                val change = record.bankrollAfter - record.bankrollAfter / (if (record.won) 1 + record.fraction * record.offer.payout else 1 - record.fraction)
                Box(Modifier.fillMaxWidth().height(170.dp), contentAlignment = Alignment.Center) {
                    Column(horizontalAlignment = Alignment.CenterHorizontally) {
                        Text(if (record.fraction <= 0) "Passed" else (if (change >= 0.5) "+" else "") + money(change), fontSize = 44.sp,
                            color = if (record.fraction <= 0) muted else if (change > 0) mint else red)
                        Text(if (record.fraction <= 0) (if (record.won) "It would have won" else "It would have lost")
                        else if (record.won) "It won" else "It lost", color = muted)
                    }
                }
            } else {
                Text(offer.text, fontSize = 19.sp, textAlign = TextAlign.Center, modifier = Modifier.fillMaxWidth())
                Text("Pays " + offer.payoutText, fontSize = 24.sp, color = amber, textAlign = TextAlign.Center, modifier = Modifier.fillMaxWidth())
                Text("Win $" + scoreText(offer.payout) + " for every $1 staked, or lose the $1", color = muted, fontSize = 13.sp,
                    textAlign = TextAlign.Center, modifier = Modifier.fillMaxWidth())
            }
        }
        Text(if (stake == 0) "Stake 0%: pass" else "Stake $stake% = " + money(game.bankroll * stake / 100),
            fontSize = 18.sp, textAlign = TextAlign.Center, modifier = Modifier.fillMaxWidth(), color = if (stake == 0) muted else ink)
        Slider(stake.toFloat(), { stake = it.toInt() }, enabled = !cooling, valueRange = 0f..50f)
        Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
            for (p in listOf(0, 2, 5, 10, 20, 30)) Chip("$p%", Modifier.weight(1f), stake == p, !cooling) { stake = p }
        }
        Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
            Action("Pass", Modifier.weight(1f).height(54.dp), enabled = !cooling) { place(0) }
            Action(if (stake == 0) "Bet" else "Bet $stake%", Modifier.weight(1f).height(54.dp), true, !cooling && stake > 0) { place(stake) }
        }
    }
}
