import kotlin.math.abs
import kotlin.math.floor
import kotlin.math.log10
import kotlin.math.pow

// Rounding and number text shared by the generators, matching the native
// helpers digit for digit. C rounds halves away from zero.
internal fun cRound(x: Double): Double {
    if (!x.isFinite()) return x
    val a = abs(x)
    var f = floor(a)
    if (a - f >= 0.5) f += 1.0
    return if (x < 0) -f else f
}

internal fun cLround(x: Double): Long = cRound(x).toLong()

private const val superDigits = "⁰¹²³⁴⁵⁶⁷⁸⁹"

// 12 -> ¹²
internal fun superscript(n: Long): String = n.toString().map { if (it == '-') '⁻' else superDigits[it - '0'] }.joinToString("")
internal fun superscript(n: Int): String = superscript(n.toLong())

// 1234567 -> "1,234,567", negatives with a proper minus sign.
internal fun commas(v: Long): String {
    val digits = StringBuilder(abs(v).toString())
    var i = digits.length - 3
    while (i > 0) {
        digits.insert(i, ',')
        i -= 3
    }
    return (if (v < 0) "−" else "") + digits
}

private fun pow10(n: Int): Long {
    var unit = 1L
    repeat(n) { unit *= 10 }
    return unit
}

// Fixed decimals, rounding the scaled value half away from zero.
internal fun roundedFixed(v: Double, decimals: Int): String {
    val unit = pow10(decimals)
    val scaled = cLround(abs(v) * unit.toDouble())
    var text = (scaled / unit).toString()
    if (decimals > 0) text += "." + (scaled % unit).toString().padStart(decimals, '0')
    return (if (v < 0 && scaled != 0L) "−" else "") + text
}

// In full with thousands separators: 331449281 -> "331,449,281", 9.80665 -> "9.80665".
internal fun formatFull(value: Double): String {
    if (!value.isFinite()) return ""
    val a = abs(value)
    var decimals = 0
    if (a >= 1) {
        val intDigits = floor(log10(a)).toInt() + 1
        decimals = maxOf(0, minOf(5, 6 - intDigits))
    } else if (a > 0) {
        decimals = minOf(9, 3 - floor(log10(a)).toInt())
    }
    val unit = pow10(decimals)
    val scaled = cLround(a * unit.toDouble())
    var text = commas(scaled / unit)
    if (decimals > 0 && scaled % unit != 0L) {
        val frac = (scaled % unit).toString().padStart(decimals, '0').trimEnd('0')
        text += ".$frac"
    }
    return (if (value < 0 && scaled != 0L) "−" else "") + text
}

// Three significant figures with a suffix: 1234567 -> "1.23M", 999 -> "999", 1e12 -> "1T".
internal fun formatQuantity(value: Double): String {
    if (!value.isFinite() || value <= 0) return "0"
    var e = floor(log10(value)).toInt()
    var step = 10.0.pow(e - 2)
    var r = cRound(value / step) * step
    if (r >= 10.0.pow(e + 1)) {
        ++e
        step *= 10
        r = cRound(value / step) * step
    }
    var unit = 1.0
    var suffix = ""
    for ((u, s) in listOf(1e12 to "T", 1e9 to "B", 1e6 to "M", 1e3 to "k")) {
        if (r >= u * (1 - 1e-12)) {
            unit = u
            suffix = s
            break
        }
    }
    val mantissa = r / unit
    val intDigits = floor(log10(mantissa) + 1e-9).toInt()
    var text = roundedFixed(mantissa, maxOf(0, 2 - intDigits))
    if ('.' in text) text = text.trimEnd('0').removeSuffix(".")
    return text + suffix
}

// "2.5M", "40k", "1,200", "0.95": digits with at most one point, commas before it, one suffix.
// Null for empty, zero or negative input and anything else.
internal fun parseQuantity(raw: String): Double? {
    var begin = 0
    var end = raw.length
    while (begin < end && (raw[begin] == ' ' || raw[begin] == '\t')) ++begin
    while (end > begin && (raw[end - 1] == ' ' || raw[end - 1] == '\t')) --end
    if (begin == end) return null
    val scale = when (raw[end - 1]) {
        'k', 'K' -> 1e3
        'm', 'M' -> 1e6
        'b', 'B' -> 1e9
        't', 'T' -> 1e12
        else -> 1.0
    }
    if (scale != 1.0) --end
    var digits = 0.0
    var decimals = 0
    var point = false
    var any = false
    for (i in begin until end) {
        val c = raw[i]
        when {
            c in '0'..'9' -> {
                any = true
                digits = digits * 10 + (c - '0')
                if (point) decimals++
            }
            c == '.' && !point -> point = true
            c == ',' && !point -> {}
            else -> return null
        }
    }
    val value = digits / 10.0.pow(decimals) * scale
    if (!any || !value.isFinite() || value <= 0) return null
    return value
}

// Up to four significant figures, with thousands separators.
internal fun fourSig(v: Double): String {
    if (v == 0.0) return "0"
    val digits = floor(log10(abs(v))).toInt() + 1
    val factor = 10.0.pow(maxOf(0, 4 - digits))
    return formatFull(cRound(v * factor) / factor)
}

// C's "%.*g" (and an ostream's default with setprecision): p significant
// figures, trailing zeros dropped, exponent form outside 1e-4 .. 10^p.
internal fun cGeneral(v: Double, p: Int): String {
    if (v == 0.0) return if (1 / v < 0) "-0" else "0"
    if (!v.isFinite()) return if (v.isNaN()) "nan" else if (v > 0) "inf" else "-inf"
    var x = floor(log10(abs(v))).toInt()
    var s = cFixed(v, maxOf(0, p - 1 - x))
    if (abs(s.toDouble()) >= 10.0.pow(x + 1)) {
        x += 1
        s = cFixed(v, maxOf(0, p - 1 - x))
    }
    fun strip(t: String) = if ('.' in t) t.trimEnd('0').removeSuffix(".") else t
    if (x < -4 || x >= p) {
        val m = strip(cFixed(v / 10.0.pow(x), p - 1))
        return m + "e" + (if (x < 0) "-" else "+") + abs(x).toString().padStart(2, '0')
    }
    return strip(s)
}

internal fun sixFigures(v: Double) = cGeneral(v, 6)
