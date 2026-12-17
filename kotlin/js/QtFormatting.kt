@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.roundToInt

@JsExport
fun averageMs(answers: dynamic): Int {
    var count = 0
    var total = 0.0
    for (i in 0 until (answers.length as Int)) {
        if (answers[i].right as Boolean) {
            total += answers[i].ms as Double
            count++
        }
    }
    return if (count == 0) 0 else (total / count).roundToInt()
}

@JsExport
fun accuracy(answers: dynamic): String {
    val size = answers.length as Int
    if (size == 0) return "–"
    val right = (0 until size).count { answers[it].right as Boolean }
    return (100.0 * right / size).roundToInt().toString() + "%"
}

internal fun fixedThree(value: Double): String = value.asDynamic().toFixed(3)
internal fun fourFigures(value: Double): Double = (value.asDynamic().toPrecision(4) as String).toDouble()

// C's "%.*f": the exact binary value, ties to even. toFixed is exact but
// breaks ties upwards, so spot an exact tie from the longer expansion.
internal fun cFixed(value: Double, places: Int): String {
    val negative = value < 0 || 1 / value < 0
    val a = kotlin.math.abs(value)
    var text = a.asDynamic().toFixed(places) as String
    val long = a.asDynamic().toFixed(minOf(100, places + 40)) as String
    val tail = long.substring(long.length - 40)
    if (tail[0] == '5' && tail.drop(1).all { it == '0' }) {
        val kept = long.dropLast(40)
        val last = kept.lastOrNull { it.isDigit() }?.digitToInt() ?: 0
        if (last % 2 == 0) text = kept.removeSuffix(".")
    }
    return (if (negative) "-" else "") + text
}
