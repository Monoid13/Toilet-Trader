@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.roundToInt

@JsExport
fun reactionPoints(averageMs: Double): Int =
    if (averageMs > 0) (100.0 - (averageMs - 200.0) / 3.0).coerceIn(0.0, 100.0).roundToInt() else 0

@JsExport
fun lookBackScore(hits: Int, falseAlarms: Int, targets: Int): Int =
    if (targets <= 0) 0 else (100.0 * (hits - falseAlarms) / targets).roundToInt().coerceAtLeast(0)

@JsExport
fun towerPoints(solved: Boolean, moves: Int, minMoves: Int, secondsLeft: Double, seconds: Int): Int {
    if (!solved || seconds <= 0) return 0
    val movePoints = 100 - 20 * (moves - minMoves).coerceIn(0, 4)
    return movePoints + (50 * (secondsLeft / seconds).coerceIn(0.0, 1.0)).roundToInt()
}

@JsExport
fun towerCapacity(): Int = 4
