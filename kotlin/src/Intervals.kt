@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.abs
import kotlin.math.pow
import kotlin.math.sqrt

// Intervals: eighteen quantities, 30 seconds each. A range holding the truth
// scores 100 × lower / upper; a miss scores nothing.
@JsExport
class IntervalQuestion internal constructor(
    val kind: Int, val prompt: String, val unit: String, val truth: Double, val working: String,
    val dots: Array<Double>, val grid: Array<Int>
) {
    val kindName get() = intervalKindName(kind)
    val truthText get() = formatNumber(truth) + unit
}

internal const val intervalChance = 0
internal const val intervalExpectation = 1
internal const val intervalArithmetic = 2
internal const val intervalDots = 3
internal const val intervalGrid = 4

@JsExport
fun intervalKindName(kind: Int) = when (kind) {
    intervalChance -> "Chance"
    intervalExpectation -> "Expected value"
    intervalArithmetic -> "Arithmetic"
    intervalDots -> "Dots"
    intervalGrid -> "Average"
    else -> ""
}

@JsExport
fun intervalSeconds() = 30

private fun question(kind: Int, prompt: String, truth: Double, working: String, unit: String = "",
                     dots: Array<Double> = emptyArray(), grid: Array<Int> = emptyArray()) =
    IntervalQuestion(kind, prompt, unit, truth, working, dots, grid)

private fun full(v: Long) = formatFull(v.toDouble())

private fun harmonic(n: Int): Double {
    var h = 0.0
    for (i in 1..n) h += 1.0 / i
    return h
}

private fun Draws.chanceQuestion(): IntervalQuestion {
    while (true) {
        val e = likelihoodEvent(int(0, likelihoodFamilies - 1))
        if (e.probability < 0.005 || e.probability > 0.99) continue
        return question(intervalChance, e.text, 100.0 * e.probability, e.working, "%")
    }
}

private fun Draws.expectation(): IntervalQuestion = when (int(0, 5)) {
    0 -> {
        val n = listOf(4, 5, 6, 8, 10, 12, 20)[int(0, 6)]
        val truth = n * harmonic(n)
        question(intervalExpectation,
            if (n == 6) "Expected rolls of a die until every face has come up"
            else "Expected draws, with replacement, to collect all $n different coupons", truth,
            "$n × (1 + 1/2 + … + 1/$n) ≈ " + fourSig(truth))
    }
    1 -> {
        val k = int(2, 6)
        var e = 0.0
        for (m in 1..6) e += 1.0 - ((m - 1) / 6.0).pow(k)
        question(intervalExpectation, "Expected highest number when rolling $k dice", e,
            "Sum over m = 1 to 6 of P(max ≥ m) = 1 − ((m − 1)/6)" + superscript(k) + " ≈ " + fourSig(e))
    }
    2 -> {
        val k = int(2, 7)
        val truth = 2.0.pow(k + 1) - 2.0
        question(intervalExpectation, "Expected coin flips until $k heads in a row", truth,
            "2" + superscript(k + 1) + " − 2 = " + fourSig(truth))
    }
    3 -> {
        val n = int(3, 12)
        val truth = 6.0 * (1.0 - (5.0 / 6.0).pow(n))
        question(intervalExpectation, "Expected number of different faces seen in $n rolls of a die", truth,
            "6 × (1 − (5/6)" + superscript(n) + ") ≈ " + fourSig(truth))
    }
    4 -> {
        val k = int(2, 5)
        var e = 0.0
        for (m in 1..6) e += ((7 - m) / 6.0).pow(k)
        question(intervalExpectation, "Expected lowest number when rolling $k dice", e,
            "Sum over m = 1 to 6 of P(min ≥ m) = ((7 − m)/6)" + superscript(k) + " ≈ " + fourSig(e))
    }
    else -> {
        val m = int(5, 20)
        val n = int(5, 30)
        val truth = m * (1.0 - 1.0 / m).pow(n)
        question(intervalExpectation, "$n balls are dropped at random into $m boxes. Expected number of empty boxes",
            truth, "$m × (1 − 1/$m)" + superscript(n) + " ≈ " + fourSig(truth))
    }
}

private fun Draws.arithmetic(): IntervalQuestion = when (int(0, 5)) {
    0 -> {
        val a = int(1200, 9899).toLong()
        val b = int(120, 989).toLong()
        question(intervalArithmetic, full(a) + " × " + full(b), (a * b).toDouble(),
            full(a) + " × " + full(b) + " = " + full(a * b))
    }
    1 -> {
        val a = int(10000, 98999).toLong()
        val b = int(13, 97).toLong()
        val truth = a.toDouble() / b
        question(intervalArithmetic, full(a) + " ÷ " + full(b), truth, full(a) + " ÷ " + full(b) + " ≈ " + fourSig(truth))
    }
    2 -> {
        val rate = int(3, 12)
        val years = int(8, 30)
        val base = 1.0 + rate / 100.0
        val truth = base.pow(years)
        question(intervalArithmetic, cFixed(base, 2) + superscript(years), truth,
            "Rule of 72: doubles every " + fourSig(72.0 / rate) + " years, so about 2 to the power " +
                fourSig(years * rate / 72.0) + "; exactly " + fourSig(truth))
    }
    3 -> {
        var n: Long
        while (true) {
            n = int(10000, 999999).toLong()
            val r = cLround(sqrt(n.toDouble()))
            if (r * r != n) break
        }
        val truth = sqrt(n.toDouble())
        question(intervalArithmetic, "√" + full(n), truth, "√" + full(n) + " ≈ " + fourSig(truth))
    }
    4 -> {
        val pct = int(11, 89)
        val a = int(1200, 98000).toLong()
        val truth = pct / 100.0 * a
        question(intervalArithmetic, "$pct% of " + full(a), truth, "0.$pct × " + full(a) + " = " + fourSig(truth))
    }
    else -> {
        val a = int(13, 98).toLong()
        val b = int(13, 98).toLong()
        val c = int(13, 98).toLong()
        question(intervalArithmetic, full(a) + " × " + full(b) + " × " + full(c), (a * b * c).toDouble(),
            full(a) + " × " + full(b) + " = " + full(a * b) + "; × " + full(c) + " = " + full(a * b * c))
    }
}

private fun Draws.dots(): IntervalQuestion {
    val n = int(30, 220)
    // Spread the dots so they don't overlap where possible.
    val gap = 0.55 / sqrt(n.toDouble())
    val xy = mutableListOf<Double>()
    var placed = 0
    var attempt = 0
    while (placed < n) {
        val x = real(0.03, 0.97)
        val y = real(0.03, 0.97)
        var clear = true
        if (attempt < 200000) {
            var i = 0
            while (i < placed && clear) {
                val dx = xy[2 * i] - x
                val dy = xy[2 * i + 1] - y
                clear = dx * dx + dy * dy >= gap * gap
                i++
            }
        }
        attempt++
        if (!clear) continue
        xy.add(x)
        xy.add(y)
        placed++
    }
    return question(intervalDots, "How many dots?", n.toDouble(),
        "$n dots. Count one patch and scale up by how many patches fill the square.", dots = xy.toTypedArray())
}

private fun Draws.grid(): IntervalQuestion {
    val big = chance(0.5)
    val centre = if (big) int(300, 700) else int(30, 70)
    val spread = if (big) int(100, 280) else int(10, 28)
    var sum = 0L
    val grid = Array(48) {
        val v = int(maxOf(1, centre - spread), centre + spread)
        sum += v
        v
    }
    val truth = sum.toDouble() / 48
    return question(intervalGrid, "The average of these 48 numbers", truth,
        "They add up to " + full(sum) + "; " + full(sum) + " ÷ 48 ≈ " + fourSig(truth) +
            ". Guess a middle value, then adjust by row.", grid = grid)
}

internal fun Draws.intervalQuestion(kind: Int) = when (kind) {
    intervalExpectation -> expectation()
    intervalArithmetic -> arithmetic()
    intervalDots -> dots()
    intervalGrid -> grid()
    else -> chanceQuestion()
}

// Four chances, four expectations, four sums, three dot counts and three grids, shuffled.
@JsExport
fun intervalPaper(stream: PracticeRandom): Array<IntervalQuestion> {
    val rng = Draws(stream)
    val kinds = mutableListOf<Int>()
    repeat(4) { kinds += listOf(intervalChance, intervalExpectation, intervalArithmetic) }
    repeat(3) { kinds += listOf(intervalDots, intervalGrid) }
    rng.shuffle(kinds)
    val paper = mutableListOf<IntervalQuestion>()
    for (kind in kinds) {
        while (true) {
            val q = rng.intervalQuestion(kind)
            if (paper.none { it.prompt == q.prompt && q.kind != intervalDots && q.kind != intervalGrid }) {
                paper.add(q)
                break
            }
        }
    }
    return paper.toTypedArray()
}

// 0 unless 0 < lower ≤ truth ≤ upper (swapped if reversed); else round(100 × lower / upper).
@JsExport
fun intervalScore(lower: Double, upper: Double, truth: Double): Int {
    val lo = minOf(lower, upper)
    val hi = maxOf(lower, upper)
    val slack = 1e-9 * abs(truth)
    if (!(lo > 0.0) || !hi.isFinite() || truth < lo - slack || truth > hi + slack) return 0
    return cLround(100.0 * lo / hi).toInt()
}

// A bound typed as "2.5k", "1,200" or "0.4"; -1 when it can't be read.
@JsExport
fun parseBound(text: String): Double = parseQuantity(text.trim()) ?: -1.0

// Four significant figures, in full with separators: 37.24, 1,234, 0.4167.
@JsExport
fun formatNumber(value: Double): String = if (value <= 0.0) "0" else fourSig(value)
