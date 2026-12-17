import androidx.compose.foundation.*
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.delay
import kotlin.math.*
import androidx.compose.ui.geometry.Offset

internal fun quantity(raw: String): Double? = parseQuantity(raw)

internal fun rangeScore(fermi: Boolean, low: Double, high: Double, truth: Double): Int =
    if (fermi) scoreFermiQuote(low, high, truth).points else intervalScore(low, high, truth)

// One quantity to bracket: an Intervals question or a Fermi market.
internal class RangeItem(val topic: String, val prompt: String, val unit: String, val truth: Double, val why: String,
                         val dots: Array<Double> = emptyArray(), val grid: Array<Int> = emptyArray()) {
    val truthText get() = formatFull(truth) + when {
        unit.isEmpty() -> ""
        unit.startsWith("%") -> unit
        else -> " $unit"
    }
}

internal fun ranges(fermi: Boolean, stream: PracticeRandom): List<RangeItem> =
    if (fermi) fermiPaper(stream).map {
        RangeItem(it.category, it.prompt, it.unit, it.truth, it.explanation)
    } else intervalPaper(stream).map {
        RangeItem(it.kindName, it.prompt, it.unit, it.truth, it.working, it.dots, it.grid)
    }

@Composable
internal fun Ranges(name: String, stream: PracticeRandom, done: Finish) {
    val fermi = name == "fermi"
    val items = remember { ranges(fermi, stream) }
    val log = remember { mutableStateListOf<Response>() }
    var points by remember { mutableIntStateOf(0) }
    var hits by remember { mutableIntStateOf(0) }
    val item = items.getOrNull(log.size) ?: return
    key(log.size) {
        var lower by remember { mutableStateOf("") }
        var upper by remember { mutableStateOf("") }
        val a = parseQuantity(lower)
        val b = parseQuantity(upper)
        fun advance(timeout: Boolean) {
            val score = if (timeout || a == null || b == null) 0 else rangeScore(fermi, a, b, item.truth)
            if (!timeout && a != null && b != null && item.truth >= minOf(a, b) * (1 - 1e-9) &&
                item.truth <= maxOf(a, b) * (1 + 1e-9)) hits++
            points += score
            val card = Card("$score points · ${item.topic}", item.prompt +
                if (item.unit.isNotEmpty()) " (${item.unit})" else "", item.truthText, item.why)
            log.add(Response(card, if (timeout) null else "$lower – $upper", true))
            if (log.size == items.size)
                done(GameResult(points.toDouble(), "Out of ${items.size * 100}   ·   $hits of ${items.size} held the truth", log.toList()))
        }
        Scroll {
            Clock(if (fermi) fermiShotSeconds else intervalSeconds()) { advance(true) }
            Label("${log.size + 1} / ${items.size}   ·   ${item.topic.uppercase()}   ·   $points POINTS")
            Sheet {
                Heading(item.prompt)
                if (item.unit.isNotEmpty()) Text("(${item.unit})", color = muted)
                if (item.grid.isNotEmpty()) Text(item.grid.toList().chunked(8).joinToString("\n") {
                    it.joinToString("  ") { n -> n.toString().padStart(3) }
                }, fontFamily = mono, fontSize = 14.sp)
                if (item.dots.isNotEmpty()) Canvas(Modifier.fillMaxWidth().aspectRatio(1f).background(base)) {
                    val r = size.minDimension / 110
                    for (i in 0 until item.dots.size / 2)
                        drawCircle(mint, r, Offset((item.dots[2 * i] * size.width).toFloat(), (item.dots[2 * i + 1] * size.height).toFloat()))
                }
            }
            Entry(lower, if (fermi) "Bid (low)" else "Lower bound", { lower = it })
            Entry(upper, if (fermi) "Ask (high)" else "Upper bound", { upper = it })
            Text("Positive values only. You can use k, M, B or T.", color = muted)
            Action(if (fermi) "Quote" else "Submit", Modifier.fillMaxWidth(), true, a != null && b != null && a <= b) { advance(false) }
            Action("Skip") { advance(true) }
        }
    }
}

@Composable
internal fun Likelihood(stream: PracticeRandom, done: Finish) {
    val rounds = remember { likelihoodGame(stream) }
    var index by remember { mutableIntStateOf(0) }
    var score by remember { mutableIntStateOf(0) }
    var perfect by remember { mutableIntStateOf(0) }
    val order = remember(index) { mutableStateListOf<Int>() }
    var revealed by remember(index) { mutableStateOf(false) }
    // Six minutes in all; the clock stops while an answer is shown.
    var usedMs by remember { mutableLongStateOf(0L) }
    var startMs by remember(index) { mutableLongStateOf(clockMs()) }
    var left by remember { mutableIntStateOf(360) }
    val round = rounds[index]
    fun finish() = done(GameResult(score.toDouble(), "$score of ${10 * rounds.size} pairs in order   ·   $perfect perfect rounds"))
    LaunchedEffect(index, revealed) {
        while (!revealed) {
            left = ((360_000 - usedMs - (clockMs() - startMs) + 999) / 1000).toInt().coerceAtLeast(0)
            if (left == 0) {
                finish()
                return@LaunchedEffect
            }
            kotlinx.coroutines.delay(100)
        }
    }
    Scroll {
        Row {
            Label("ROUND ${index + 1} / ${rounds.size}   ·   $score PAIRS RIGHT", mint)
            Spacer(Modifier.weight(1f))
            Label(timeText(left), if (left <= 10) red else ink)
        }
        Heading("Most likely first")
        if (revealed) {
            Label("${round.pairsRight(order.toTypedArray())} / 10 PAIRS IN ORDER", amber)
            round.ranking.forEach { i ->
                val e = round.events[i]
                Sheet {
                    Text("${order.indexOf(i) + 1} → ${round.ranking.indexOf(i) + 1}.  ${e.text}")
                    Text(e.working, color = muted)
                }
            }
            Action(if (index == rounds.lastIndex) "See results" else "Continue", Modifier.fillMaxWidth(), true) {
                if (index == rounds.lastIndex) finish() else index++
            }
        } else {
            round.events.forEachIndexed { i, item ->
                val rank = order.indexOf(i)
                Action((if (rank < 0) "" else "${rank + 1}.  ") + item.text, Modifier.fillMaxWidth(), rank >= 0) {
                    if (!order.remove(i)) order.add(i)
                }
            }
            Action("Lock in", Modifier.fillMaxWidth(), true, order.size == 5) {
                val pairs = round.pairsRight(order.toTypedArray())
                score += pairs
                if (pairs == 10) perfect++
                usedMs += clockMs() - startMs
                revealed = true
            }
        }
    }
}
