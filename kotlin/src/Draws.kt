@file:OptIn(ExperimentalJsExport::class)

// A paper must share a single stream with every bank it uses.
internal class Draws(private val stream: PracticeRandom) {
    fun int(lo: Int, hi: Int): Int = stream.drawInt(lo, hi)
    fun long(lo: Long, hi: Long): Long = stream.drawLong(lo, hi)
    fun real(lo: Double, hi: Double): Double = stream.drawReal(lo, hi)
    fun normal(mean: Double, deviation: Double): Double = stream.drawNormal(mean, deviation)
    fun chance(p: Double = 0.5): Boolean = stream.drawChance(p)
    fun <T> pick(items: List<T>): T = items[int(0, items.lastIndex)]

    fun <T> shuffle(items: MutableList<T>, start: Int = 0) {
        for (i in items.lastIndex downTo start + 1) {
            val j = int(start, i)
            val temp = items[i]
            items[i] = items[j]
            items[j] = temp
        }
    }
}
