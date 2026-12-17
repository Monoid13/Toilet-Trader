import java.util.Locale

internal fun fixedThree(value: Double) = String.format(Locale.ROOT, "%.3f", value)
internal fun fourFigures(value: Double) = String.format(Locale.ROOT, "%.4g", value).toDouble()

// C's "%.*f": the exact binary value, ties to even.
internal fun cFixed(value: Double, places: Int): String {
    var text = java.math.BigDecimal(value).setScale(places, java.math.RoundingMode.HALF_EVEN).toPlainString()
    if ((value < 0 || 1 / value < 0) && !text.startsWith("-")) text = "-$text"
    return text
}
