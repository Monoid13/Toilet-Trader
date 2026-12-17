@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.abs
import kotlin.math.pow
import kotlin.math.sqrt

// Quick Estimates: rough maths against the clock. Within 5% scores a point,
// within 15% half a point.
@JsExport
class EstimationProblem internal constructor(val kind: Int, val tier: Int, val text: String, val answer: Double,
                                             val percent: Boolean, val tip: String) {
    val kindName get() = estimationKindName(kind)
}

internal const val estimationKinds = 13

@JsExport
fun estimationKindName(kind: Int) = listOf("Multiply", "Divide", "Percent of", "Decimals", "3-digit product", "Long division",
    "Ratio as %", "Triple product", "Square root", "Divide by decimal", "Mixed", "Growth", "Big product").getOrElse(kind) { "" }

internal fun estimationKindTier(kind: Int) = if (kind < 4) 1 else if (kind < 9) 2 else 3

private val tips = listOf(
    "Round one factor to a round number, then correct: 47 × 389 ≈ 50 × 389 − 3 × 389.",
    "Round the divisor, then nudge: dividing by 48 instead of 50 makes the answer about 4% bigger.",
    "Build the percentage from easy pieces: 17% = 10% + 5% + 2%.",
    "Drop the decimal point, multiply, then put it back: 4.7 × 38 is 47 × 38 / 10.",
    "Round both to two significant figures; if you round one up and the other down the errors cancel.",
    "Count the digits first to get the size right, then divide the leading digits.",
    "Find 10% of the whole, then see how many tens fit: 2,300 of 6,100 is a bit under 4 × 610.",
    "Pair the factors that make round numbers first, then multiply in the last one.",
    "Bracket between squares: 76² = 5,776, so √5,830 is a little over 76.",
    "Dividing by 0.37 is multiplying by about 2.7: 1 / 0.37 = 100 / 37.",
    "Cancel before you multiply: divide one factor by the divisor first, then multiply.",
    "Rule of 72: at r% money doubles in about 72/r years.",
    "Work in thousands: 4,700 × 3,200 is 4.7 × 3.2 million.")

// Whole numbers with separators from 1,000; below that up to three decimals, trailing zeros dropped.
internal fun formatEstimationNumber(value: Double): String {
    val a = abs(value)
    val text: String
    if (a >= 999.5) {
        text = commas(cLround(a))
    } else {
        val decimals = if (a >= 10) 1 else if (a >= 1) 2 else 3
        var scale = 1L
        repeat(decimals) { scale *= 10 }
        val scaled = cLround(a * scale)
        val frac = (scaled % scale).toString().padStart(decimals, '0').trimEnd('0')
        text = (scaled / scale).toString() + if (frac.isNotEmpty()) ".$frac" else ""
    }
    return if (value < 0 && text != "0") "−$text" else text
}

private fun num(v: Double) = formatEstimationNumber(v)
private fun num(v: Int) = formatEstimationNumber(v.toDouble())

private fun Draws.awkward(lo: Int, hi: Int): Int {
    var n = int(lo, hi)
    while (n % 10 == 0) n = int(lo, hi)
    return n
}

private fun isqrtFloor(n: Long): Long {
    var r = sqrt(n.toDouble()).toLong()
    while (r * r > n) --r
    while ((r + 1) * (r + 1) <= n) ++r
    return r
}

internal fun Draws.estimationProblem(kind: Int): EstimationProblem {
    var percent = false
    val text: String
    val answer: Double
    when (kind) {
        0 -> {
            val a = awkward(12, 98)
            val b = awkward(102, 998)
            text = num(a) + " × " + num(b)
            answer = a.toDouble() * b
        }
        1 -> {
            val n = awkward(1002, 9998)
            val d = awkward(13, 97)
            text = num(n) + " ÷ " + num(d)
            answer = n.toDouble() / d
        }
        2 -> {
            var pc = int(3, 97)
            while (pc % 5 == 0) pc = int(3, 97)
            val n = awkward(1002, 9998)
            text = num(pc) + "% of " + num(n)
            answer = pc.toDouble() * n / 100.0
        }
        3 -> {
            val x = awkward(11, 99)
            val y = awkward(12, 98)
            text = num(x / 10.0) + " × " + num(y)
            answer = x / 10.0 * y
        }
        4 -> {
            val a = awkward(102, 998)
            val b = awkward(102, 998)
            text = num(a) + " × " + num(b)
            answer = a.toDouble() * b
        }
        5 -> {
            var n = long(10003, 99997)
            while (n % 10 == 0L) n = long(10003, 99997)
            val d = awkward(102, 998)
            text = num(n.toDouble()) + " ÷ " + num(d)
            answer = n.toDouble() / d
        }
        6 -> {
            val w = awkward(1002, 9998)
            val part = awkward(w / 20, 9 * w / 10)
            text = num(part) + " is what % of " + num(w) + "?"
            answer = 100.0 * part / w
            percent = true
        }
        7 -> {
            val a = awkward(12, 98)
            val b = awkward(12, 98)
            val c = awkward(12, 98)
            text = num(a) + " × " + num(b) + " × " + num(c)
            answer = a.toDouble() * b * c
        }
        8 -> {
            var n = long(1002, 99998)
            while (isqrtFloor(n) * isqrtFloor(n) == n || n % 10 == 0L) n = long(1002, 99998)
            text = "√" + num(n.toDouble())
            answer = sqrt(n.toDouble())
        }
        9 -> {
            val n = awkward(1002, 9998)
            val d = awkward(11, 99)
            text = num(n) + " ÷ " + num(d / 100.0)
            answer = n / (d / 100.0)
        }
        10 -> {
            val a = awkward(12, 98)
            val b = awkward(102, 998)
            val c = awkward(12, 98)
            text = num(a) + " × " + num(b) + " ÷ " + num(c)
            answer = a.toDouble() * b / c
        }
        11 -> {
            val principal = awkward(1002, 9998)
            val rate = int(2, 12)
            val years = int(5, 20)
            text = num(principal) + " × 1." + (if (rate < 10) "0" else "") + rate + superscript(years)
            answer = principal * (1.0 + rate / 100.0).pow(years)
        }
        else -> {
            val a = awkward(1002, 9998)
            val b = awkward(1002, 9998)
            text = num(a) + " × " + num(b) + " (in millions)"
            answer = a.toDouble() * b / 1e6
        }
    }
    return EstimationProblem(kind, estimationKindTier(kind), text, answer, percent, tips[kind])
}

// One problem after another: tier 1 for six, tier 2 to fourteen, then a 60% chance of tier 3; never the
// same kind twice running, nor a repeated question where avoidable.
@JsExport
class EstimationRun(stream: PracticeRandom) {
    private val rng = Draws(stream)
    private var index = 0
    private var previous = -1
    private val texts = mutableSetOf<String>()

    fun next(): EstimationProblem {
        var tier = if (index < 6) 1 else if (index < 14) 2 else 3
        if (tier == 3 && !rng.chance(0.6)) tier = 2
        val kinds = (0 until estimationKinds).filter { estimationKindTier(it) == tier && it != previous }
        val kind = rng.pick(kinds)
        var p = rng.estimationProblem(kind)
        var tries = 0
        while (tries < 20 && p.text in texts) {
            p = rng.estimationProblem(kind)
            tries++
        }
        texts.add(p.text)
        previous = kind
        index++
        return p
    }
}

// Signed relative error; 0 right, 1 close (within 15%), 2 wrong.
@JsExport
fun gradeEstimation(answer: Double, attempt: Double): Int {
    val e = if (answer == 0.0) 1e9 else abs((attempt - answer) / abs(answer))
    return if (e <= 0.05 + 1e-9) 0 else if (e <= 0.15 + 1e-9) 1 else 2
}
