@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.floor

// The memory page has always drawn from Math.random, independently of the
// assessment stream. Passing it in also lets tests replay a particular round.
@JsExport
fun memoryCells(size: Int, length: Int, random: () -> Double): Array<Int> {
    val cells = Array(size * size) { it }
    for (i in cells.lastIndex downTo 1) {
        val j = floor(random() * (i + 1)).toInt()
        val temp = cells[i]
        cells[i] = cells[j]
        cells[j] = temp
    }
    return cells.take(minOf(length, cells.lastIndex)).toTypedArray()
}

@JsExport
fun memoryDigits(length: Int, random: () -> Double): String = buildString {
    repeat(length) { append(floor(random() * 10).toInt()) }
}

@JsExport
fun memoryInput(current: String, key: String, length: Int): String = when {
    key == "back" -> current.dropLast(1)
    key == "clear" -> ""
    current.length < length -> current + key
    else -> current
}
