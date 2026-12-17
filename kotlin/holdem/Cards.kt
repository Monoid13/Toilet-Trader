package holdem

// A card is an int 0..51: rank = c shr 2 (0 = deuce .. 12 = ace), suit = c and 3.
const val RANKS = "23456789TJQKA"
const val SUITS = "cdhs"
private val suitSymbols = listOf("♣", "♦", "♥", "♠")
private val rankNames = listOf("Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine", "Ten", "Jack", "Queen", "King", "Ace")
private val rankPlurals = listOf("Twos", "Threes", "Fours", "Fives", "Sixes", "Sevens", "Eights", "Nines", "Tens", "Jacks", "Queens", "Kings", "Aces")

fun rankOf(c: Int) = c shr 2
fun suitOf(c: Int) = c and 3
fun makeCard(rank: Int, suit: Int) = (rank shl 2) or suit
fun cardStr(c: Int) = "${RANKS[c shr 2]}${SUITS[c and 3]}"
fun rankLabel(r: Int) = if (r == 8) "10" else RANKS[r].toString()
fun cardPretty(c: Int) = "${RANKS[c shr 2]}" + suitSymbols[c and 3]
fun cardsPretty(cs: List<Int>) = cs.joinToString(" ") { cardPretty(it) }
fun suitSymbol(s: Int) = suitSymbols[s and 3]
fun rankName(r: Int) = rankNames[r]
fun rankPlural(r: Int) = rankPlurals[r]

fun parseCard(s: String): Int {
    require(s.length >= 2) { "bad card" }
    val r = RANKS.indexOf(s[0].uppercaseChar())
    val su = SUITS.indexOf(s[1].lowercaseChar())
    require(r >= 0 && su >= 0) { "bad card: $s" }
    return makeCard(r, su)
}

fun parseCards(s: String): List<Int> {
    val out = mutableListOf<Int>()
    var tok = ""
    for (ch in s) {
        if (ch == ' ' || ch == ',') continue
        tok += ch
        if (tok.length == 2) {
            out.add(parseCard(tok))
            tok = ""
        }
    }
    return out
}

fun fullDeck() = MutableList(52) { it }

// xoshiro256**, seeded by splitmix64, with a uniform double helper.
class Rng(seed: Long = -7046029254386353131L) {
    private val s = LongArray(4)

    init {
        var x = seed
        for (i in 0 until 4) {
            x += -7046029254386353131L
            var z = x
            z = (z xor (z ushr 30)) * -4658895280553007687L
            z = (z xor (z ushr 27)) * -7723592293110705685L
            s[i] = z xor (z ushr 31)
        }
    }

    private fun rotl(x: Long, k: Int) = (x shl k) or (x ushr (64 - k))

    fun nextU64(): Long {
        val result = rotl(s[1] * 5, 7) * 9
        val t = s[1] shl 17
        s[2] = s[2] xor s[0]
        s[3] = s[3] xor s[1]
        s[1] = s[1] xor s[2]
        s[0] = s[0] xor s[3]
        s[2] = s[2] xor t
        s[3] = rotl(s[3], 45)
        return result
    }

    fun next(): Double = (nextU64() ushr 11).toDouble() * (1.0 / 9007199254740992.0)
    fun below(n: Int) = (next() * n).toInt()

    companion object {
        fun fromEntropy() = Rng(kotlin.random.Random.nextLong())
    }
}

fun <T> shuffleVec(v: MutableList<T>, rng: Rng) {
    for (i in v.size - 1 downTo 1) {
        val j = rng.below(i + 1)
        val t = v[i]
        v[i] = v[j]
        v[j] = t
    }
}

// ---- Evaluator: higher score = better hand. category shl 20 | r1 shl 16 | r2 shl 12 | r3 shl 8 | r4 shl 4 | r5 ----

const val HIGH_CARD = 0
const val PAIR = 1
const val TWO_PAIR = 2
const val TRIPS = 3
const val STRAIGHT = 4
const val FLUSH = 5
const val FULL_HOUSE = 6
const val QUADS = 7
const val STRAIGHT_FLUSH = 8
val CATEGORY_NAMES = listOf("High Card", "Pair", "Two Pair", "Three of a Kind", "Straight", "Flush", "Full House",
    "Four of a Kind", "Straight Flush")

object EvalTables {
    val straightHigh = IntArray(8192)
    val top5 = IntArray(8192)
    val popcount = IntArray(8192)
    val highest = IntArray(8192)

    init {
        for (m in 0 until 8192) {
            var pc = 0
            var enc = 0
            var taken = 0
            var hi = -1
            for (r in 12 downTo 0) {
                if (m and (1 shl r) != 0) {
                    pc++
                    if (hi < 0) hi = r
                    if (taken < 5) {
                        enc = enc or (r shl (4 * (4 - taken)))
                        taken++
                    }
                }
            }
            popcount[m] = pc
            top5[m] = enc
            highest[m] = hi
            straightHigh[m] = -1
            for (h in 12 downTo 4) {
                val sm = 0x1f shl (h - 4)
                if (m and sm == sm) {
                    straightHigh[m] = h
                    break
                }
            }
            if (straightHigh[m] < 0 && m and 0x100f == 0x100f) straightHigh[m] = 3
        }
    }
}

fun evaluate(cards: IntArray, n: Int = cards.size): Int {
    val t = EvalTables
    val sm = IntArray(4)
    var m1 = 0
    var m2 = 0
    var m3 = 0
    var m4 = 0
    for (i in 0 until n) {
        val c = cards[i]
        val b = 1 shl (c shr 2)
        sm[c and 3] = sm[c and 3] or b
        m4 = m4 or (m3 and b)
        m3 = m3 or (m2 and b)
        m2 = m2 or (m1 and b)
        m1 = m1 or b
    }
    for (s in 0 until 4) {
        if (t.popcount[sm[s]] >= 5) {
            val sf = t.straightHigh[sm[s]]
            if (sf >= 0) return (STRAIGHT_FLUSH shl 20) or (sf shl 16)
            return (FLUSH shl 20) or t.top5[sm[s]]
        }
    }
    if (m4 != 0) {
        val q = t.highest[m4]
        val k = t.highest[m1 and (1 shl q).inv()]
        return (QUADS shl 20) or (q shl 16) or (maxOf(k, 0) shl 12)
    }
    if (m3 != 0) {
        val tr = t.highest[m3]
        val rest = m2 and (1 shl tr).inv()
        if (rest != 0) return (FULL_HOUSE shl 20) or (tr shl 16) or (t.highest[rest] shl 12)
    }
    val st = t.straightHigh[m1]
    if (st >= 0) return (STRAIGHT shl 20) or (st shl 16)
    if (m3 != 0) {
        val tr = t.highest[m3]
        return (TRIPS shl 20) or (tr shl 16) or ((t.top5[m1 and (1 shl tr).inv()] shr 4) and 0xff00)
    }
    if (m2 != 0) {
        val p1 = t.highest[m2]
        val rem = m2 and (1 shl p1).inv()
        if (rem != 0) {
            val p2 = t.highest[rem]
            val k = t.highest[m1 and (1 shl p1).inv() and (1 shl p2).inv()]
            return (TWO_PAIR shl 20) or (p1 shl 16) or (p2 shl 12) or (maxOf(k, 0) shl 8)
        }
        return (PAIR shl 20) or (p1 shl 16) or ((t.top5[m1 and (1 shl p1).inv()] shr 4) and 0xfff0)
    }
    return t.top5[m1]
}

fun evaluate(cards: List<Int>) = evaluate(cards.toIntArray())
fun categoryOf(score: Int) = score shr 20

private fun nib(score: Int, i: Int) = (score shr (16 - 4 * i)) and 15

fun describeScore(score: Int): String {
    val a = nib(score, 0)
    val b = nib(score, 1)
    return when (categoryOf(score)) {
        HIGH_CARD -> rankName(a) + " high"
        PAIR -> "Pair of " + rankPlural(a)
        TWO_PAIR -> "Two Pair, " + rankPlural(a) + " and " + rankPlural(b)
        TRIPS -> "Three of a Kind, " + rankPlural(a)
        STRAIGHT -> "Straight, " + rankName(a) + " high"
        FLUSH -> "Flush, " + rankName(a) + " high"
        FULL_HOUSE -> "Full House, " + rankPlural(a) + " full of " + rankPlural(b)
        QUADS -> "Four of a Kind, " + rankPlural(a)
        STRAIGHT_FLUSH -> if (a == 12) "Royal Flush" else "Straight Flush, " + rankName(a) + " high"
        else -> "Unknown"
    }
}

class BestFive(val cards: List<Int>, val score: Int)

fun bestFive(cards: List<Int>): BestFive {
    val n = cards.size
    if (n <= 5) return BestFive(cards, evaluate(cards))
    var best = BestFive(emptyList(), -1)
    val pick = IntArray(5)
    for (a in 0 until n) for (b in a + 1 until n) for (c in b + 1 until n) for (d in c + 1 until n) for (e in d + 1 until n) {
        pick[0] = cards[a]; pick[1] = cards[b]; pick[2] = cards[c]; pick[3] = cards[d]; pick[4] = cards[e]
        val s = evaluate(pick, 5)
        if (s > best.score) best = BestFive(pick.toList(), s)
    }
    return best
}
