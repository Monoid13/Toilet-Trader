package holdem

import java.math.BigDecimal
import java.math.RoundingMode

internal fun clampd(x: Double, a: Double, b: Double) = if (x < a) a else if (x > b) b else x

// C lround: halves away from zero.
internal fun lround(x: Double): Long = if (x < 0) -Math.round(-x) else Math.round(x)

// C round: halves away from zero, as a double.
internal fun cround(x: Double): Double {
    val m = Math.abs(x)
    val f = Math.floor(m)
    val r = if (m - f >= 0.5) f + 1 else f
    return if (x < 0) -r else r
}

// printf("%.*f"): the exact binary value, halves to even.
internal fun fixed(x: Double, digits: Int): String {
    if (x.isNaN()) return "nan"
    if (x.isInfinite()) return if (x > 0) "inf" else "-inf"
    val s = BigDecimal(x).setScale(digits, RoundingMode.HALF_EVEN).toPlainString()
    return if ((x < 0 || 1.0 / x < 0) && !s.startsWith("-")) "-$s" else s
}

internal fun pctStr(x: Double, digits: Int = 0) = fixed(x * 100, digits) + "%"

// libstdc++ std::sort, so ties come out in the same order as the native build.
internal fun cppSort(a: IntArray, less: (Int, Int) -> Boolean) {
    val n = a.size
    if (n < 2) return
    var lg = 0
    while ((1 shl (lg + 1)) <= n) lg++
    introsortLoop(a, 0, n, lg * 2, less)
    if (n > 16) {
        insertionSort(a, 0, 16, less)
        for (i in 16 until n) unguardedLinearInsert(a, i, less)
    } else insertionSort(a, 0, n, less)
}

private fun introsortLoop(a: IntArray, first: Int, lastIn: Int, depthIn: Int, less: (Int, Int) -> Boolean) {
    var last = lastIn
    var depth = depthIn
    while (last - first > 16) {
        if (depth == 0) {
            heapSort(a, first, last, less)
            return
        }
        depth--
        val mid = first + (last - first) / 2
        moveMedianToFirst(a, first, first + 1, mid, last - 1, less)
        val cut = unguardedPartition(a, first + 1, last, first, less)
        introsortLoop(a, cut, last, depth, less)
        last = cut
    }
}

private fun swap(a: IntArray, i: Int, j: Int) {
    val t = a[i]
    a[i] = a[j]
    a[j] = t
}

private fun moveMedianToFirst(a: IntArray, result: Int, x: Int, y: Int, z: Int, less: (Int, Int) -> Boolean) {
    if (less(a[x], a[y])) {
        if (less(a[y], a[z])) swap(a, result, y)
        else if (less(a[x], a[z])) swap(a, result, z)
        else swap(a, result, x)
    } else if (less(a[x], a[z])) swap(a, result, x)
    else if (less(a[y], a[z])) swap(a, result, z)
    else swap(a, result, y)
}

private fun unguardedPartition(a: IntArray, firstIn: Int, lastIn: Int, pivot: Int, less: (Int, Int) -> Boolean): Int {
    var first = firstIn
    var last = lastIn
    while (true) {
        while (less(a[first], a[pivot])) first++
        last--
        while (less(a[pivot], a[last])) last--
        if (first >= last) return first
        swap(a, first, last)
        first++
    }
}

private fun insertionSort(a: IntArray, first: Int, last: Int, less: (Int, Int) -> Boolean) {
    if (first == last) return
    for (i in first + 1 until last) {
        if (less(a[i], a[first])) {
            val v = a[i]
            System.arraycopy(a, first, a, first + 1, i - first)
            a[first] = v
        } else unguardedLinearInsert(a, i, less)
    }
}

private fun unguardedLinearInsert(a: IntArray, lastIn: Int, less: (Int, Int) -> Boolean) {
    var last = lastIn
    val v = a[last]
    var next = last - 1
    while (less(v, a[next])) {
        a[last] = a[next]
        last = next
        next--
    }
    a[last] = v
}

private fun heapSort(a: IntArray, first: Int, lastIn: Int, less: (Int, Int) -> Boolean) {
    val len = lastIn - first
    if (len >= 2) {
        var parent = (len - 2) / 2
        while (true) {
            adjustHeap(a, first, parent, len, a[first + parent], less)
            if (parent == 0) break
            parent--
        }
    }
    var last = lastIn
    while (last - first > 1) {
        last--
        val v = a[last]
        a[last] = a[first]
        adjustHeap(a, first, 0, last - first, v, less)
    }
}

private fun adjustHeap(a: IntArray, first: Int, holeIn: Int, len: Int, value: Int, less: (Int, Int) -> Boolean) {
    var hole = holeIn
    val top = hole
    var second = hole
    while (second < (len - 1) / 2) {
        second = 2 * (second + 1)
        if (less(a[first + second], a[first + second - 1])) second--
        a[first + hole] = a[first + second]
        hole = second
    }
    if (len and 1 == 0 && second == (len - 2) / 2) {
        second = 2 * (second + 1)
        a[first + hole] = a[first + second - 1]
        hole = second - 1
    }
    var parent = (hole - 1) / 2
    while (hole > top && less(a[first + parent], value)) {
        a[first + hole] = a[first + parent]
        hole = parent
        parent = (hole - 1) / 2
    }
    a[first + hole] = value
}
