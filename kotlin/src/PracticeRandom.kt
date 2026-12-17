@file:OptIn(ExperimentalJsExport::class, ExperimentalUnsignedTypes::class)

import kotlin.math.ln
import kotlin.math.sqrt

// MT19937-64 with the same distributions and draw order as quantcore/random.hpp.
// Use decimal text at the JS boundary to keep all 64 bits of a replay seed.
@JsExport
class PracticeRandom(seed: String) {
    private val state = ULongArray(312)
    private var index = state.size

    init {
        state[0] = seed.toULong()
        for (i in 1 until state.size) {
            val x = state[i - 1]
            state[i] = 6364136223846793005uL * (x xor (x shr 62)) + i.toULong()
        }
    }

    private fun next(): ULong {
        if (index == state.size) {
            for (i in state.indices) {
                val x = (state[i] and 0xffffffff80000000uL) or (state[(i + 1) % 312] and 0x7fffffffuL)
                val twist = if ((x and 1uL) == 0uL) 0uL else 0xb5026f5aa96619e9uL
                state[i] = state[(i + 156) % 312] xor (x shr 1) xor twist
            }
            index = 0
        }
        var x = state[index++]
        x = x xor ((x shr 29) and 0x5555555555555555uL)
        x = x xor ((x shl 17) and 0x71d67fffeda60000uL)
        x = x xor ((x shl 37) and 0xfff7eee000000000uL)
        return x xor (x shr 43)
    }

    fun drawInt(lo: Int, hi: Int): Int {
        val start = minOf(lo, hi)
        val width = maxOf(lo, hi).toDouble() - start + 1.0
        if (width > 2097152.0) {
            val bound = width.toLong().toULong()
            val threshold = (0uL - bound) % bound
            var r = next()
            while (r < threshold) r = next()
            return start + (r % bound).toInt()
        }
        // Avoid emulating unsigned 64-bit division for every small range in Qt.
        // Reducing the upper word first keeps the combined value below 2^53.
        val word = 4294967296.0
        while (true) {
            val r = next()
            val high = (r shr 32).toInt().toUInt().toDouble()
            val low = r.toInt().toUInt().toDouble()
            if (high == 0.0 && low < ((word % width) * word) % width) continue
            return start + (((high % width) * word + low) % width).toInt()
        }
    }

    // The full 64-bit range, as qp::Random::uniformLong.
    internal fun drawLong(lo: Long, hi: Long): Long {
        val start = minOf(lo, hi)
        val range = maxOf(lo, hi).toULong() - start.toULong()
        if (range == ULong.MAX_VALUE) return next().toLong()
        val bound = range + 1uL
        val threshold = (0uL - bound) % bound
        var r = next()
        while (r < threshold) r = next()
        return (start.toULong() + r % bound).toLong()
    }

    fun drawReal(lo: Double, hi: Double): Double {
        val fraction = (next() shr 11).toDouble() / 9007199254740992.0
        return lo + (hi - lo) * fraction
    }

    fun drawChance(p: Double) = drawReal(0.0, 1.0) < p

    fun drawNormal(mean: Double, deviation: Double): Double {
        if (deviation <= 0.0) return mean
        // The original generator discards the second sample of each accepted pair.
        while (true) {
            val u = drawReal(-1.0, 1.0)
            val v = drawReal(-1.0, 1.0)
            val s = u * u + v * v
            if (s > 0.0 && s < 1.0) return mean + deviation * u * sqrt(-2.0 * ln(s) / s)
        }
    }
}

@JsExport
fun practiceRandom() = PracticeRandom(kotlin.random.Random.nextLong().toULong().toString())
