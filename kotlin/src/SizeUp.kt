@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.*

@JsExport
class SizePair internal constructor(
    val tier: Int, val leftText: String, val rightText: String, val leftBigger: Boolean, val working: String
)

private fun exponent(n: Int) = n.toString().map { "⁰¹²³⁴⁵⁶⁷⁸⁹"[it - '0'] }.joinToString("")

private fun decimalText(scaled: Int, places: Int): String {
    val digits = scaled.toString().padStart(places + 1, '0')
    return (digits.dropLast(places) + "." + digits.takeLast(places)).trimEnd('0').trimEnd('.')
}

private class Expression(val text: String, val value: Double, val decimal: Boolean = false) {
    fun describe(): String {
        if (decimal) return text
        if (value >= 1e7) {
            var e = floor(log10(value)).toInt()
            var m = value / 10.0.pow(e)
            if (m >= 9.9995) {
                m /= 10
                ++e
            }
            return "$text ≈ " + m.asDynamic().toFixed(3) + " × 10" + exponent(e)
        }
        if (value == floor(value)) {
            val whole = value.toInt().toString().reversed().chunked(3).joinToString(",").reversed()
            return if (whole == text) text else "$text = $whole"
        }
        // The native formatter rounds halfway values to even (36.625 -> 36.62).
        // Limit that correction to exact binary ties, not nearby fractions.
        val places = 3 - floor(log10(value)).toInt()
        val scale = 10.0.pow(places)
        val scaled = value * scale
        val binary = value * 2.0.pow(places + 1)
        val short = if (binary == floor(binary) && scaled - floor(scaled) == 0.5)
            round(scaled) / scale
        else (value.asDynamic().toPrecision(4) as String).toDouble()
        val sign = if (abs(short - value) <= value * 1e-14) "=" else "≈"
        return "$text $sign $short"
    }
}

private fun product(a: Int, b: Int) = Expression("$a × $b", (a * b).toDouble())
private fun triple(a: Int, b: Int, c: Int) = Expression("$a × $b × $c", (a * b * c).toDouble())
private fun power(base: Int, n: Int) = Expression("$base" + exponent(n), base.toDouble().pow(n))
private fun decimal(scaled: Int, places: Int) =
    Expression(decimalText(scaled, places), scaled / 10.0.pow(places), true)
private fun percent(tenths: Int, n: Int) = Expression(decimalText(tenths, 1) + "% of $n", tenths * n / 1000.0)
private fun fractionExpr(p: Int, q: Int) = Expression("$p/$q", p.toDouble() / q)

private fun Draws.numerator(q: Int): Int {
    while (true) {
        val p = int(1, q - 1)
        if (gcd(p, q) == 1) return p
    }
}

private fun Draws.easyPair(family: Int): Pair<Expression, Expression> {
    fun twoDigits() = product(int(11, 49), int(11, 49))
    fun percentage() = percent(50 * int(1, 19), 10 * int(2, 20))
    fun quotient(): Expression {
        val a = int(30, 300)
        val b = int(3, 12)
        return Expression("$a ÷ $b", a.toDouble() / b)
    }
    return when (family) {
        0 -> twoDigits() to twoDigits()
        1 -> {
            val q = int(3, 12)
            // The reference Windows build draws the second argument first.
            val other = decimal(int(5, 95), 2)
            fractionExpr(numerator(q), q) to other
        }
        2 -> percentage() to percentage()
        else -> quotient() to quotient()
    }
}

private fun Draws.rootPair(cube: Boolean): Pair<Expression, Expression> {
    while (true) {
        val x = if (cube) int(10, 400) else int(11, 199)
        val root = if (cube) cbrt(x.toDouble()) else sqrt(x.toDouble())
        val n = root.roundToInt()
        if ((if (cube) n * n * n else n * n) == x) continue
        val r = real(1.03, 1.12)
        val near = if (chance()) root * r else root / r
        return Expression(if (cube) "∛$x" else "√$x", root) to decimal((near * 10).roundToInt(), 1)
    }
}

private fun Draws.mediumPair(family: Int): Pair<Expression, Expression> {
    fun smallPower(avoid: Int): Expression {
        while (true) {
            val b = int(2, 9)
            val expr = power(b, int(2, 12))
            if (b != avoid && expr.value in 50.0..2e6) return expr
        }
    }
    return when (family) {
        0 -> {
            val first = smallPower(0)
            first to smallPower(first.text.first() - '0')
        }
        1, 2 -> rootPair(family == 2)
        3 -> {
            val q = int(3, 12)
            val p = numerator(q)
            val n = q * int(maxOf(2, 80 / q), 960 / q)
            percent(25 * int(2, 36), 40 * int(2, 24)) to Expression("$p/$q of $n", (p * n / q).toDouble())
        }
        else -> {
            val m = int(15, 95)
            val d = int(1, 9)
            product(m - d, m + d) to power(m + int(-3, 3), 2)
        }
    }
}

private val bases = listOf(2, 3, 5, 6, 7, 10, 11, 12)
private val rates = listOf(103, 104, 105, 106, 107, 108, 110, 112, 115, 120, 125, 150)

private fun Draws.hardPair(family: Int): Pair<Expression, Expression> = when (family) {
    0 -> {
        val n = int(6, 14)
        val b = bases[int(0, 5)]
        val value = (2..n).fold(1.0) { v, i -> v * i }
        val e = (ln(value) / ln(b.toDouble())).roundToInt() + int(-1, 1)
        Expression("$n!", value) to power(b, maxOf(2, e))
    }
    1 -> {
        var b: Int
        var e: Int
        do {
            b = pick(bases)
            e = int(9, 80)
        } while (e * log10(b.toDouble()) !in 9.0..24.0)
        var other = b
        while (other == b) other = pick(bases)
        val n = (e * ln(b.toDouble()) / ln(other.toDouble())).roundToInt() + int(-1, 1)
        power(b, e) to power(other, maxOf(2, n))
    }
    2 -> {
        val q = int(7, 29)
        val p = numerator(q)
        val d = (100.0 * p / q).roundToInt() + int(-2, 2)
        fractionExpr(p, q) to decimal(d.coerceIn(1, 99), 2)
    }
    3 -> {
        val h = pick(rates)
        val n = int(3, 20)
        val growth = Expression(decimalText(h, 2) + exponent(n), (h / 100.0).pow(n))
        val halves = maxOf(2, (growth.value * 2).roundToInt() + int(-1, 1))
        growth to decimal(halves * 5, 1)
    }
    else -> {
        val first = triple(int(4, 29), int(4, 29), int(4, 29))
        val a = int(4, 29)
        val b = int(4, 29)
        val c = (first.value / (a * b)).roundToInt() + int(-1, 1)
        first to triple(a, b, maxOf(2, c))
    }
}

@JsExport
fun sizeUpSeconds() = 120

@JsExport
fun sizeUpPairs(stream: PracticeRandom): Array<SizePair> {
    val rng = Draws(stream)
    val pairs = mutableListOf<SizePair>()
    val used = mutableSetOf<String>()
    var run = 0
    var balance = 0
    var lastLeft = false
    for (tier in 1..3) {
        val types = MutableList(if (tier == 1) 4 else 5) { it }
        rng.shuffle(types)
        val plan = MutableList(if (tier == 3) 12 else 14) { types[it % types.size] }
        rng.shuffle(plan)
        val minRatio = when (tier) { 1 -> 1.10; 2 -> 1.03; else -> 1.005 }
        val maxRatio = when (tier) { 1 -> 1.60; 2 -> 1.30; else -> 1.20 }
        for (family in plan) {
            var attempts = 0
            while (true) {
                check(++attempts <= 5000) { "No suitable Size Up pair" }
                val (a, b) = when (tier) {
                    1 -> rng.easyPair(family)
                    2 -> rng.mediumPair(family)
                    else -> rng.hardPair(family)
                }
                val (big, small) = if (a.value > b.value) a to b else b to a
                val ratio = big.value / small.value
                // In the reference comparison, 1.6 and 1.3 round just above
                // their rational bounds, whereas 1.2 rounds just below 6/5.
                if (ratio < minRatio * exp(1e-9) || ratio > maxRatio + 1e-14) continue
                if (tier == 3 && abs(ratio - maxRatio) < 1e-14) continue
                if (!used.add(big.text + "|" + small.text)) continue
                val coin = rng.chance()
                val left = when {
                    run >= 4 -> !lastLeft
                    balance >= 4 -> false
                    balance <= -4 -> true
                    else -> coin
                }
                val (x, y) = if (left) big to small else small to big
                pairs.add(SizePair(tier, x.text, y.text, left, x.describe() + ";  " + y.describe()))
                run = if (lastLeft == left) run + 1 else 1
                lastLeft = left
                balance += if (left) 1 else -1
                break
            }
        }
    }
    return pairs.toTypedArray()
}
