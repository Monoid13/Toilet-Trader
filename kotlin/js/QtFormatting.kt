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
