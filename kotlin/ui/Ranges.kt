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

internal fun quantity(raw: String): Double? {
    val text = raw.trim().lowercase()
    val scale = mapOf('k' to 1e3, 'm' to 1e6, 'b' to 1e9, 't' to 1e12)[text.lastOrNull()]
    val n = if (scale == null) text else text.dropLast(1)
    if (!n.matches(Regex("""(?:\d+|\d{1,3}(?:,\d{3})+)(?:\.\d*)?|\.\d+"""))) return null
    return (n.replace(",", "").toDouble() * (scale ?: 1.0)).takeIf { it > 0 && it.isFinite() }
}

internal fun rangeScore(fermi: Boolean, low: Double, high: Double, truth: Double): Int {
    if (low <= 0 || low > high || !high.isFinite() || !low.isFinite()) return 0
    if (!fermi) return if (truth < low - truth * 1e-9 || truth > high + truth * 1e-9) 0
        else (100 * (low / high)).roundToInt()
    val miss = maxOf(0.0, log10(low / truth), log10(truth / high))
    return (100 * maxOf(0.0, 1 - (log10(high / low) + 10 * miss) / 3)).roundToInt()
}

internal fun Draws.ranges(fermi: Boolean): List<Card> {
    if (fermi) {
        val pool = paper("fermi", 4, 2, 2, 2, first = 0)
        return listOf(4, 0, 5, 1, 6, 7, 2, 8, 3, 9).map { pool[it] }
    }
    val cards = paper("intervals", 4, 4, 4, first = 0).toMutableList()
    repeat(3) {
        val grid = List(48) { int(10, 99) }
        cards.add(Card("Mean", grid.chunked(8).joinToString("\n") { it.joinToString("  ") },
            grid.average().toString(), "${grid.sum()} / 48"))
        cards.add(Card("Dots", "How many dots?", int(40, 180).toString()))
    }
    shuffle(cards)
    return cards
}

@Composable
internal fun Ranges(name: String, stream: PracticeRandom, done: Finish) {
    val fermi = name == "fermi"
    val rng = remember { Draws(stream) }
    val items = remember { rng.ranges(fermi) }
    val log = remember { mutableStateListOf<Response>() }
    var points by remember { mutableIntStateOf(0) }
    val card = items.getOrNull(log.size) ?: return
    key(log.size) {
        var lower by remember { mutableStateOf("") }
        var upper by remember { mutableStateOf("") }
        val a = quantity(lower)
        val b = quantity(upper)
        fun advance(timeout: Boolean) {
            val truth = card.answer.toDouble()
            val score = if (timeout) 0 else rangeScore(fermi, a!!, b!!, truth)
            points += score
            log.add(Response(card.copy(topic = "$score points · ${card.topic}"),
                if (timeout) null else "$lower – $upper", true))
            if (log.size == items.size) done(GameResult(points.toDouble(), "Out of ${items.size * 100}", log.toList()))
        }
        Scroll {
            Clock(if (fermi) 60 else 30) { advance(true) }
            Label("${log.size + 1} / ${items.size}   ·   ${card.topic}")
            Sheet {
                Heading(if (card.topic == "Mean") "Estimate the mean" else card.prompt)
                if (card.topic == "Mean") Text(card.prompt, fontFamily = mono, fontSize = 14.sp)
                if (card.topic == "Dots") {
                    val cells = remember { MutableList(240) { it }.also { rng.shuffle(it) }.take(card.answer.toInt()) }
                    Canvas(Modifier.fillMaxWidth().height(160.dp)) {
                        cells.forEach { i ->
                            drawCircle(mint, size.minDimension / 50,
                                Offset((i % 20 + .5f) * size.width / 20, (i / 20 + .5f) * size.height / 12))
                        }
                    }
                }
            }
            Entry(lower, "Lower bound", { lower = it })
            Entry(upper, "Upper bound", { upper = it })
            Text("Positive values only. You can use k, M, B or T.", color = muted)
            Action("Submit", Modifier.fillMaxWidth(), true, a != null && b != null && a <= b) { advance(false) }
            Action("Skip") { advance(true) }
        }
    }
}

internal data class Event(val text: String, val p: Double)
internal fun Draws.events(tier: Int): List<Event> {
    val pool = buildList {
        for (i in 2..12) add(Event("Two dice total $i", (6 - abs(7 - i)) / 36.0))
        for (i in 2..10) {
            add(Event("At least one six in $i rolls", 1 - (5.0 / 6).pow(i)))
            add(Event("Exactly one head in $i tosses", i / 2.0.pow(i)))
            add(Event("Two red balls from $i red and 5 blue, without replacement", i * (i - 1.0) / ((i + 5) * (i + 4))))
        }
        for (n in 8..40 step 4) add(Event("Shared birthday among $n people (365 equal days)",
            1 - (0 until n).fold(1.0) { p, i -> p * (365 - i) / 365 }))
    }.toMutableList()
    val ratio = listOf(1.5, 1.2, 1.05)[tier - 1]
    while (true) {
        shuffle(pool)
        val group = mutableListOf<Event>()
        for (e in pool) {
            if (group.all { max(it.p, e.p) >= min(it.p, e.p) * ratio && abs(it.p - e.p) >= .003 }) group.add(e)
            if (group.size == 5) return group
        }
    }
}

@Composable
internal fun Likelihood(stream: PracticeRandom, done: Finish) {
    val rng = remember { Draws(stream) }
    var index by remember { mutableIntStateOf(0) }
    var score by remember { mutableIntStateOf(0) }
    val items = remember(index) { rng.events(1 + index / 3) }
    val order = remember(index) { mutableStateListOf<Event>() }
    var revealed by remember(index) { mutableStateOf(false) }
    Scroll {
        Label("ROUND ${index + 1} / 8   ·   $score PAIRS RIGHT", mint)
        Heading("Most likely first")
        if (revealed) {
            items.sortedByDescending { it.p }.forEach { Text("${scoreText(it.p * 100)}%   ${it.text}") }
            Action("Continue", primary = true) {
                if (index == 7) done(GameResult(score.toDouble(), "$score of 80 pairs in order")) else index++
            }
        } else {
            items.forEach { item ->
                val rank = order.indexOf(item)
                Action((if (rank < 0) "" else "${rank + 1}.  ") + item.text, Modifier.fillMaxWidth(), rank >= 0) {
                    if (!order.remove(item)) order.add(item)
                }
            }
            Action("Check order", enabled = order.size == 5) {
                order.forEachIndexed { i, e -> score += order.drop(i + 1).count { e.p > it.p } }
                revealed = true
            }
        }
    }
}
