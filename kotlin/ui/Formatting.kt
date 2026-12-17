import java.util.Locale

internal fun fixedThree(value: Double) = String.format(Locale.ROOT, "%.3f", value)
internal fun fourFigures(value: Double) = String.format(Locale.ROOT, "%.4g", value).toDouble()
