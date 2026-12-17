import kotlin.math.abs

private fun gcd(a: Long, b: Long): Long {
    var x = abs(a)
    var y = abs(b)
    while (y != 0L) {
        val t = x % y
        x = y
        y = t
    }
    return x
}

// An exact fraction in lowest terms with a positive denominator, so that
// decimals such as 0.1 + 0.2 compare exactly.
internal class Rational(numerator: Long, denominator: Long = 1) : Comparable<Rational> {
    val num: Long
    val den: Long

    init {
        require(denominator != 0L) { "Rational with zero denominator" }
        var n = numerator
        var d = denominator
        if (d < 0) {
            n = -n
            d = -d
        }
        val g = gcd(n, d)
        if (g > 1) {
            n /= g
            d /= g
        }
        if (n == 0L) d = 1
        num = n
        den = d
    }

    constructor(value: Int) : this(value.toLong())
    constructor(n: Int, d: Int) : this(n.toLong(), d.toLong())

    val isInteger get() = den == 1L
    val isTerminating: Boolean get() {
        var d = den
        while (d % 2 == 0L) d /= 2
        while (d % 5 == 0L) d /= 5
        return d == 1L
    }

    // Digits after the point, or -1 for a repeating decimal.
    val decimalPlaces: Int get() {
        if (!isTerminating) return -1
        var twos = 0
        var fives = 0
        var d = den
        while (d % 2 == 0L) { d /= 2; twos++ }
        while (d % 5 == 0L) { d /= 5; fives++ }
        return maxOf(twos, fives)
    }

    fun toDouble() = num.toDouble() / den.toDouble()

    fun toDecimalString(): String {
        val places = decimalPlaces
        if (places < 0) return sixFigures(toDouble())
        var scale = 1L
        repeat(places) { scale *= 10 }
        val scaled = num * (scale / den)
        val magnitude = abs(scaled)
        var text = (magnitude / scale).toString()
        if (places > 0) text += "." + (magnitude % scale).toString().padStart(places, '0')
        return if (scaled < 0) "-$text" else text
    }

    fun toFractionString() = if (den == 1L) num.toString() else "$num/$den"
    // An integer, a terminating decimal or a fraction: whichever is exact.
    override fun toString() = if (isTerminating) toDecimalString() else toFractionString()

    operator fun plus(b: Rational): Rational {
        val g = gcd(den, b.den)
        return Rational(num * (b.den / g) + b.num * (den / g), den / g * b.den)
    }
    operator fun unaryMinus() = Rational(-num, den)
    operator fun minus(b: Rational) = this + -b
    operator fun times(b: Rational): Rational {
        val g1 = gcd(num, b.den)
        val g2 = gcd(b.num, den)
        val n1 = if (g1 != 0L) num / g1 else num
        val d2 = if (g1 != 0L) b.den / g1 else b.den
        val n2 = if (g2 != 0L) b.num / g2 else b.num
        val d1 = if (g2 != 0L) den / g2 else den
        return Rational(n1 * n2, d1 * d2)
    }
    operator fun div(b: Rational): Rational {
        require(b.num != 0L) { "Rational division by zero" }
        return this * Rational(b.den, b.num)
    }
    override fun compareTo(other: Rational) = (num * other.den).compareTo(other.num * den)
    override fun equals(other: Any?) = other is Rational && num == other.num && den == other.den
    override fun hashCode() = 31 * num.hashCode() + den.hashCode()

    companion object {
        fun fromScaled(scaled: Long, decimals: Int): Rational {
            var p = 1L
            repeat(decimals) { p *= 10 }
            return Rational(scaled, p)
        }

        private fun parseDecimal(text: String): Rational? {
            if (text.isEmpty()) return null
            var pos = 0
            var negative = false
            if (text[0] == '-' || text[0] == '+') {
                negative = text[0] == '-'
                pos++
            }
            var scaled = 0L
            var decimals = 0
            var point = false
            var digit = false
            while (pos < text.length) {
                val c = text[pos++]
                if (c == '.') {
                    if (point) return null
                    point = true
                } else if (c in '0'..'9') {
                    if (scaled > 100000000000000L) return null
                    scaled = scaled * 10 + (c - '0')
                    digit = true
                    if (point) decimals++
                } else return null
            }
            if (!digit || decimals > 15) return null
            return fromScaled(if (negative) -scaled else scaled, decimals)
        }

        // "1.25", "−3/4", "1,200": commas, spaces and the minus sign are allowed.
        fun parse(raw: String): Rational? {
            val text = buildString {
                for (c in raw) when {
                    c == '−' -> append('-')
                    c == ',' || c.isWhitespace() -> {}
                    else -> append(c)
                }
            }
            val slash = text.indexOf('/')
            if (slash < 0) return parseDecimal(text)
            val top = parseDecimal(text.substring(0, slash)) ?: return null
            val bottom = parseDecimal(text.substring(slash + 1)) ?: return null
            if (bottom.num == 0L) return null
            return top / bottom
        }
    }
}

internal operator fun Int.times(r: Rational) = Rational(this) * r
