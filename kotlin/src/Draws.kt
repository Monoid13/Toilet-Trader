@file:OptIn(ExperimentalJsExport::class)

// Qt owns the per-page MT19937-64 stream. Sharing it with the remaining
// native question banks keeps the draw order identical across sections.
internal class Draws(private val stream: dynamic) {
    fun int(lo: Int, hi: Int): Int = stream.drawInt(lo, hi)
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
