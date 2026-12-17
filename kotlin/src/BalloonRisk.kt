@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.floor
import kotlin.math.pow

// Balloon Risk: ten balloons of four colours; each pump adds a point and pops
// the balloon with the colour's secret chance. Bank before it pops.
@JsExport
class BalloonType(val name: String, val popChance: Double, val points: Int = 1)

@JsExport
class BalloonRecord(val type: Int, val pumps: Int, val popped: Boolean, val points: Int)

// Expected points of pumping `pumps` times then banking.
@JsExport
fun balloonExpectedValue(popChance: Double, points: Int, pumps: Int): Double =
    if (pumps <= 0) 0.0 else points.toDouble() * pumps * (1.0 - popChance).pow(pumps)

// The pumps that maximise the expected points, the smaller on a tie.
@JsExport
fun balloonOptimalPumps(popChance: Double): Int {
    if (popChance <= 0.0) return 1000
    if (popChance >= 1.0) return 0
    val lo = maxOf(1, floor((1.0 - popChance) / popChance).toInt())
    return if (balloonExpectedValue(popChance, 1, lo + 1) > balloonExpectedValue(popChance, 1, lo) + 1e-12) lo + 1 else lo
}

// One game. Each colour's pop chance is a whole percentage in its own band,
// 10-20%, 20-30%, 30-40% and 40-50%, with the bands shuffled between colours.
@JsExport
class BalloonRound(stream: PracticeRandom) {
    private val rng = Draws(stream)
    val types: Array<BalloonType>
    val sequence: Array<Int>
    val history = mutableListOf<BalloonRecord>()
    var index = 0
        private set
    var pumps = 0
        private set
    var score = 0
        private set

    init {
        val names = listOf("Green", "Blue", "Yellow", "Red")
        val bands = mutableListOf(0, 1, 2, 3)
        rng.shuffle(bands)
        types = Array(4) {
            val lo = 10 + bands[it] * 10
            BalloonType(names[it], rng.int(lo, lo + 10) / 100.0)
        }
        sequence = Array(10) { rng.int(0, 3) }
    }

    val finished get() = index >= sequence.size
    val currentType get() = sequence[minOf(index, sequence.size - 1)]
    val pot get() = if (finished) 0 else pumps * types[currentType].points

    // True when the balloon popped.
    fun pump(): Boolean {
        if (finished) return false
        pumps++
        if (rng.chance(types[currentType].popChance)) {
            finish(true)
            return true
        }
        return false
    }

    fun bank(): Int {
        if (finished) return 0
        val points = pot
        finish(false)
        return points
    }

    private fun finish(popped: Boolean) {
        val points = if (popped) 0 else pot
        history.add(BalloonRecord(currentType, pumps, popped, points))
        score += points
        index++
        pumps = 0
    }

    // Pumps survived and pops seen for a colour so far.
    fun seenPumps(type: Int) = history.filter { it.type == type }.sumOf { it.pumps } + if (!finished && currentType == type) pumps else 0
    fun seenPops(type: Int) = history.count { it.type == type && it.popped }

    // The expected score of the best plan over this game's balloons, knowing the odds, and of the choices made.
    val optimalExpected get() = sequence.sumOf { t -> types[t].let { balloonExpectedValue(it.popChance, it.points, balloonOptimalPumps(it.popChance)) } }
    val decisionExpected get() = history.sumOf { r -> types[r.type].let { balloonExpectedValue(it.popChance, it.points, r.pumps) } }
}
