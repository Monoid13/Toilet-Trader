@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.abs
import kotlin.math.ceil
import kotlin.math.roundToInt
import kotlin.math.sqrt

private const val LETTERS = "AEHKMRSTXZ"
private const val BUCKET_SECONDS = 15.0
private const val EQUATION_SECONDS = 6.0
private val halfBands = doubleArrayOf(0.2, 0.18, 0.17)
private val noise = doubleArrayOf(0.08, 0.09, 0.10)

@JsExport
class FocusBucket {
    var mathPoints = 0
    var gaugePenalty = 0.0
    var alertPoints = 0
}

@JsExport
class FocusResults {
    var mathCorrect = 0
    var mathWrong = 0
    var mathMissed = 0
    var gaugeFixes = 0
    var wastedTaps = 0
    var alertHits = 0
    var alertMiss = 0
    var alertFalse = 0
    internal var answerTime = 0.0
    internal var gaugeTime = 0.0
    internal var inBandTime = 0.0
    internal var reactionTime = 0.0

    val mathSeconds get() = answerTime / maxOf(1, mathCorrect + mathWrong)
    val reactionSeconds get() = reactionTime / maxOf(1, gaugeFixes)
    val inBandPct get() = if (gaugeTime > 0.0) 100.0 * inBandTime / gaugeTime else 100.0
}

@JsExport
class FocusGauge {
    var value = 0.5
    var low = 0.3
    var high = 0.7
    var out = false
    internal var velocity = 0.0
    internal var outSince = 0.0

    internal fun advance(level: Int, time: Double, dt: Double, rng: Draws) {
        low = 0.5 - halfBands[level - 1]
        high = 0.5 + halfBands[level - 1]
        velocity += (-0.8 * velocity - 0.05 * (value - 0.5)) * dt +
            noise[level - 1] * sqrt(dt) * rng.normal(0.0, 1.0)
        value += velocity * dt
        if (level == 3 && rng.chance(0.05 * dt)) {
            val sign = if (rng.chance()) 1 else -1
            value += sign * rng.real(0.2, 0.3)
        }
        if (value < 0) {
            value = -value
            velocity = abs(velocity)
        }
        if (value > 1) {
            value = 2 - value
            velocity = -abs(velocity)
        }
        value = value.coerceIn(0.0, 1.0)
        val outside = value < low || value > high
        if (outside && !out) outSince = time
        out = outside
    }
}

private class Equation(val text: String, val correct: Boolean, val shownAt: Double)

private fun Draws.nextEquation(level: Int, time: Double): Equation {
    val op: String
    var a: Int
    var b: Int
    when {
        level == 1 -> {
            op = if (chance()) "+" else "−"
            a = int(2, 60)
            b = if (op == "+") int(2, 40) else int(1, a)
        }
        level == 2 -> {
            op = if (chance()) "+" else "×"
            fun operand() = if (op == "+") int(10, 99) else int(2, 12)
            a = operand()
            b = operand()
        }
        chance(0.6) -> {
            op = "×"
            a = int(11, 99)
            b = int(2, 9)
        }
        else -> {
            op = if (chance()) "+" else "−"
            a = int(20, 99)
            b = int(10, 99)
            if (op == "−" && b > a) {
                val temp = a
                a = b
                b = temp
            }
        }
    }
    val truth = when (op) {
        "+" -> a + b
        "−" -> a - b
        else -> a * b
    }
    val correct = chance()
    val shown = if (correct) truth else {
        val wrong = mutableListOf(truth + 1, truth - 1, truth + 2, truth - 2, truth + 10, truth - 10)
        val digits = truth.toString()
        if (digits.length >= 2) {
            val swapped = digits.dropLast(2) + digits.takeLast(2).reversed()
            if (swapped.first() != '0') wrong.add(swapped.toInt())
        }
        wrong.add(if (op == "+") abs(a - b) else a + b)
        pick(wrong.filter { it != truth && it >= 0 })
    }
    return Equation("$a $op $b = $shown", correct, time)
}

// One simulation per run. The view supplies monotonic elapsed time and input events.
@JsExport
class SplitFocus(stream: PracticeRandom, seconds: Double) {
    private val rng = Draws(stream)
    private val duration = maxOf(1.0, seconds)
    private var time = 0.0
    private var points = 0.0
    private fun letter() = LETTERS[rng.int(0, LETTERS.lastIndex)].toString()
    val targetLetter = letter()
    var gauges = Array(2) {
        FocusGauge().apply {
            value = rng.real(0.42, 0.58)
            velocity = rng.normal(0.0, 0.05)
        }
    }
        private set
    private var nextAlert = duration * 2 / 3 + rng.real(1.5, 4.0)
    private var alertStart = 0.0
    var alertVisible = false
        private set
    var alertLetter = " "
        private set
    val results = FocusResults()
    private val intervals = Array(ceil(duration / BUCKET_SECONDS).toInt()) { FocusBucket() }
    val buckets get() = intervals.copyOfRange(0, ceil(time / BUCKET_SECONDS).toInt())
    private val bucket get() = intervals[minOf(intervals.lastIndex, (time / BUCKET_SECONDS).toInt())]
    val finished get() = time >= duration
    val level: Int get() = when {
        time < duration / 3 -> 1
        time < duration * 2 / 3 -> 2
        else -> 3
    }
    private var current: Equation = rng.nextEquation(level, time)
    val equation get() = current.text
    val equationAge get() = ((time - current.shownAt) / EQUATION_SECONDS).coerceIn(0.0, 1.0)
    val score get() = if (points < 0) -(-points).roundToInt() else points.roundToInt()

    private fun markMath(change: Int) {
        points += change
        bucket.mathPoints += change
        current = rng.nextEquation(level, time)
    }

    private fun markAlert(change: Int) {
        points += change
        bucket.alertPoints += change
    }

    fun step(elapsed: Double) {
        val dt = minOf(elapsed, duration - time)
        if (finished || dt <= 0 || !dt.isFinite()) return
        if (level >= 2 && gauges.size < 3) gauges += FocusGauge()
        for (g in gauges) {
            g.advance(level, time, dt, rng)
            results.gaugeTime += dt
            if (g.out) {
                points -= 5 * dt
                bucket.gaugePenalty += 5 * dt
            } else results.inBandTime += dt
        }
        // A step crossing a bucket boundary charges drift to the old bucket
        // and any timeout at the end of the step to the new one.
        time += dt
        if (time - current.shownAt >= EQUATION_SECONDS) {
            results.mathMissed++
            markMath(-5)
        }
        if (alertVisible && time - alertStart >= 1.2) {
            alertVisible = false
            if (alertLetter == targetLetter) {
                results.alertMiss++
                markAlert(-10)
            }
            nextAlert = -1.0
        }
        if (!alertVisible && nextAlert < 0) nextAlert = time + rng.real(6.0, 10.0)
        if (!alertVisible && level == 3 && time >= nextAlert && !finished) {
            alertVisible = true
            alertStart = time
            alertLetter = targetLetter
            if (!rng.chance(0.4)) {
                while (alertLetter == targetLetter) alertLetter = letter()
            }
        }
    }

    fun answer(saysTrue: Boolean): Boolean {
        if (finished) return false
        val right = saysTrue == current.correct
        results.answerTime += time - current.shownAt
        if (right) results.mathCorrect++ else results.mathWrong++
        markMath(if (right) 10 else -10)
        return right
    }

    fun tapGauge(index: Int): Boolean {
        if (finished || index !in gauges.indices) return false
        val g = gauges[index]
        if (!g.out) {
            results.wastedTaps++
            points -= 2
            bucket.gaugePenalty += 2.0
            return false
        }
        results.gaugeFixes++
        results.reactionTime += time - g.outSince
        g.value = 0.5
        g.velocity = 0.0
        g.out = false
        return true
    }

    fun tapAlert(): Boolean {
        if (finished || !alertVisible) return false
        alertVisible = false
        nextAlert = -1.0
        val hit = alertLetter == targetLetter
        if (hit) results.alertHits++ else results.alertFalse++
        markAlert(if (hit) 10 else -10)
        return hit
    }
}
