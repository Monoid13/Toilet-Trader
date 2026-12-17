package holdem

// Starting-hand classes (169), combos (1326), hand ranking, range notation and preflop charts.
const val NUM_COMBOS = 1326
const val NUM_CLASSES = 169

typealias Range = FloatArray
typealias ClassSet = BooleanArray

enum class ClassType { Pair, Suited, Offsuit }

class HandClass(val index: Int, val name: String, val type: ClassType, val hi: Int, val lo: Int, val row: Int, val col: Int,
                val combos: Int)

private const val RANKING_TEXT =
    "AA KK QQ AKs JJ AQs KQs AJs AKo TT " +
        "KJs ATs QJs AQo KTs 99 QTs JTs A9s AJo " +
        "KQo 88 A8s K9s T9s A7s Q9s J9s A5s ATo " +
        "KJo A6s A4s 77 QJo A3s K8s KTo T8s 98s " +
        "A2s J8s Q8s K7s 66 QTo JTo A9o 87s K6s " +
        "97s T7s K5s 55 76s Q7s K4s A8o 86s J7s " +
        "65s K3s Q6s 44 K9o 96s K2s Q5s 54s 75s " +
        "T9o A7o Q4s J9o Q9o A5o 33 T6s J6s 85s " +
        "Q3s 64s A6o 95s J5s Q2s A4o 22 74s 53s " +
        "J4s K8o T8o 98o J8o A3o T5s 84s 63s J3s " +
        "43s A2o K7o 94s J2s T4s 73s Q8o 52s 87o " +
        "T3s 97o 93s K6o 62s 42s T2s 83s 92s 76o " +
        "K5o 82s J7o 32s 86o T7o 72s Q7o K4o 65o " +
        "96o K3o 75o Q6o 54o J6o 85o K2o T6o 64o " +
        "Q5o 95o 53o 74o Q4o J5o 43o 84o Q3o J4o " +
        "63o T5o 94o Q2o J3o 73o 52o T4o J2o 93o " +
        "42o 83o T3o 62o 92o 32o T2o 82o 72o"

fun classOf(c1: Int, c2: Int): Int {
    val r1 = c1 shr 2
    val r2 = c2 shr 2
    val hi = maxOf(r1, r2)
    val lo = minOf(r1, r2)
    if (hi == lo) return (12 - hi) * 14
    if (c1 and 3 == c2 and 3) return (12 - hi) * 13 + (12 - lo)
    return (12 - lo) * 13 + (12 - hi)
}

object R {
    val classes = mutableListOf<HandClass>()
    val byName = mutableMapOf<String, Int>()
    val c1 = IntArray(NUM_COMBOS)
    val c2 = IntArray(NUM_COMBOS)
    val comboClass = IntArray(NUM_COMBOS)
    val comboIndex = IntArray(52 * 52) { -1 }
    val classCombos = List(NUM_CLASSES) { mutableListOf<Int>() }
    val ranking = mutableListOf<Int>()
    val percentile = FloatArray(NUM_CLASSES)
    val rankPos = IntArray(NUM_CLASSES)

    init {
        for (row in 0 until 13) for (col in 0 until 13) {
            val rr = 12 - row
            val cr = 12 - col
            val c = when {
                row == col -> HandClass(row * 13 + col, "${RANKS[rr]}${RANKS[rr]}", ClassType.Pair, maxOf(rr, cr), minOf(rr, cr), row, col, 6)
                col > row -> HandClass(row * 13 + col, "${RANKS[rr]}${RANKS[cr]}s", ClassType.Suited, maxOf(rr, cr), minOf(rr, cr), row, col, 4)
                else -> HandClass(row * 13 + col, "${RANKS[cr]}${RANKS[rr]}o", ClassType.Offsuit, maxOf(rr, cr), minOf(rr, cr), row, col, 12)
            }
            byName[c.name] = c.index
            classes.add(c)
        }
        var k = 0
        for (a in 1 until 52) for (b in 0 until a) {
            c1[k] = a
            c2[k] = b
            val cls = classOf(a, b)
            comboClass[k] = cls
            comboIndex[a * 52 + b] = k
            comboIndex[b * 52 + a] = k
            classCombos[cls].add(k)
            k++
        }
        for (tok in RANKING_TEXT.split(' ').filter { it.isNotEmpty() }) ranking.add(byName.getValue(tok))
        check(ranking.size == NUM_CLASSES)
        var cum = 0.0
        ranking.forEachIndexed { i, idx ->
            cum += classes[idx].combos
            percentile[idx] = (cum / NUM_COMBOS).toFloat()
            rankPos[idx] = i
        }
    }
}

fun classNameOf(a: Int, b: Int) = R.classes[classOf(a, b)].name
fun comboIndex(a: Int, b: Int) = R.comboIndex[a * 52 + b]

private fun rankIdx(ch: Char): Int {
    val p = RANKS.indexOf(ch.uppercaseChar())
    require(p >= 0) { "bad rank" }
    return p
}

private fun addClass(set: ClassSet, hi: Int, lo: Int, type: Char) {
    if (hi == lo) {
        set[(12 - hi) * 14] = true
        return
    }
    if (type != 'o') set[(12 - hi) * 13 + (12 - lo)] = true
    if (type != 's') set[(12 - lo) * 13 + (12 - hi)] = true
}

fun parseRange(str: String): ClassSet {
    val set = ClassSet(NUM_CLASSES)
    for (t in str.replace(',', ' ').split(' ', '\t', '\n').filter { it.isNotEmpty() }) {
        var a = t
        var b = ""
        val dash = t.indexOf('-')
        if (dash >= 0) {
            a = t.substring(0, dash)
            b = t.substring(dash + 1)
        }
        val plus = a.isNotEmpty() && a.last() == '+'
        if (plus) a = a.dropLast(1)
        require(a.length >= 2) { "bad range token $t" }
        var r1 = rankIdx(a[0])
        var r2 = rankIdx(a[1])
        val type = if (a.length > 2) a[2].lowercaseChar() else 0.toChar()
        if (r1 == r2) {
            if (plus) for (r in r1..12) addClass(set, r, r, 0.toChar())
            else if (b.isNotEmpty()) {
                val e = rankIdx(b[0])
                for (r in minOf(r1, e)..maxOf(r1, e)) addClass(set, r, r, 0.toChar())
            } else addClass(set, r1, r1, 0.toChar())
            continue
        }
        if (r2 > r1) {
            val x = r1
            r1 = r2
            r2 = x
        }
        if (plus) for (k in r2 until r1) addClass(set, r1, k, type)
        else if (b.isNotEmpty()) {
            val k2 = rankIdx(b[1])
            for (k in minOf(r2, k2)..maxOf(r2, k2)) addClass(set, r1, k, type)
        } else addClass(set, r1, r2, type)
    }
    return set
}

fun rangeWidth(set: ClassSet): Double {
    var c = 0
    for (i in 0 until NUM_CLASSES) if (set[i]) c += R.classes[i].combos
    return c.toDouble() / NUM_COMBOS
}

fun positionLabels(n: Int): List<String> {
    if (n == 2) return listOf("BTN", "BB")
    if (n == 3) return listOf("BTN", "SB", "BB")
    val early = listOf("UTG", "UTG+1", "UTG+2", "LJ", "HJ", "CO")
    return listOf("BTN", "SB", "BB") + early.subList(6 - (n - 3), 6)
}

private class Chart(val key: String, val text: String, val set: ClassSet, val width: Double)

private val charts: List<Chart> by lazy {
    listOf(
        "UTG" to "55+, A9s+, A5s, KTs+, QTs+, JTs, T9s, AJo+, KQo",
        "UTG+1" to "44+, A8s+, A5s-A4s, KTs+, QTs+, JTs, T9s, 98s, ATo+, KQo",
        "UTG+2" to "33+, A7s+, A5s-A4s, K9s+, QTs+, JTs, T9s, 98s, 87s, ATo+, KJo+",
        "LJ" to "22+, A2s+, K9s+, QTs+, JTs, T9s, 98s, 87s, 76s, 65s, ATo+, KJo+",
        "HJ" to "22+, A2s+, K7s+, Q9s+, J9s+, T8s+, 98s, 87s, 76s, 65s, 54s, ATo+, KTo+, QJo",
        "CO" to "22+, A2s+, K5s+, Q8s+, J8s+, T8s+, 97s+, 86s+, 75s+, 65s, 54s, A8o+, A5o, KTo+, QTo+, JTo",
        "BTN" to "22+, A2s+, K2s+, Q4s+, J6s+, T6s+, 96s+, 85s+, 74s+, 64s+, 53s+, 43s, A2o+, K8o+, Q9o+, J9o+, T8o+, 98o, 87o",
        "SB" to "22+, A2s+, K4s+, Q6s+, J7s+, T7s+, 96s+, 86s+, 75s+, 64s+, 54s, A5o+, K9o+, Q9o+, J9o+, T9o",
        "HU" to "22+, A2s+, K2s+, Q2s+, J2s+, T3s+, 95s+, 85s+, 74s+, 63s+, 53s+, 43s, A2o+, K4o+, Q6o+, J7o+, T7o+, 97o+, 87o, 76o, 65o"
    ).map { (k, t) -> val s = parseRange(t); Chart(k, t, s, rangeWidth(s)) }
}

val rfiPositions = listOf("UTG", "UTG+1", "UTG+2", "LJ", "HJ", "CO", "BTN", "SB", "HU")
fun rfiSet(key: String): ClassSet? = charts.firstOrNull { it.key == key }?.set
fun rfiWidth(key: String): Double = charts.firstOrNull { it.key == key }?.width ?: 0.2
fun rfiChartText(key: String): String = charts.firstOrNull { it.key == key }?.text ?: ""
fun rfiKey(position: String, n: Int): String = if (n == 2 && position == "BTN") "HU" else if (rfiSet(position) != null) position else ""

fun softIn(pct: Double, width: Double, softness: Double = 0.025): Double {
    if (width <= 0) return 0.0
    val s = softness * maxOf(0.3, minOf(1.5, width / 0.2)) + 0.004
    val v = (width - pct) / s + 0.5
    return if (v <= 0) 0.0 else if (v >= 1) 1.0 else v
}

fun comboWidth(r: Range): Double {
    var s = 0.0
    for (w in r) s += w
    return s / NUM_COMBOS
}

fun fullRange(v: Float = 1f): Range = FloatArray(NUM_COMBOS) { v }

fun combosToClassWeights(r: Range): FloatArray = FloatArray(NUM_CLASSES) { i ->
    val list = R.classCombos[i]
    var s = 0.0
    for (k in list) s += r[k]
    (s / list.size).toFloat()
}
