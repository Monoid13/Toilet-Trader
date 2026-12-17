package holdem

// Equity: Monte Carlo against weighted ranges or random hands, exact enumeration for known hands.
class Opponent(val range: Range? = null, val known: Boolean = false, val cards: IntArray = IntArray(2))

class EquityResult(val equity: Double = 0.5, val win: Double = 0.0, val tie: Double = 0.0, val samples: Int = 0)

private class Sampler(val idx: IntArray, val cum: DoubleArray, val total: Double)

private fun buildSampler(w: Range, dead: BooleanArray): Sampler {
    val idx = mutableListOf<Int>()
    val cum = mutableListOf<Double>()
    var total = 0.0
    for (k in 0 until NUM_COMBOS) {
        if (w[k] <= 0 || dead[R.c1[k]] || dead[R.c2[k]]) continue
        total += w[k]
        idx.add(k)
        cum.add(total)
    }
    return Sampler(idx.toIntArray(), cum.toDoubleArray(), total)
}

// The first entry above x, like std::upper_bound.
private fun upperBound(a: DoubleArray, x: Double): Int {
    var lo = 0
    var hi = a.size
    while (lo < hi) {
        val mid = (lo + hi) ushr 1
        if (a[mid] <= x) lo = mid + 1 else hi = mid
    }
    return lo
}

private fun sampleCombo(s: Sampler, rng: Rng): Int {
    val x = rng.next() * s.total
    return s.idx[minOf(upperBound(s.cum, x), s.idx.size - 1)]
}

fun calcEquity(hero: IntArray, board: List<Int>, opps: List<Opponent>, iterations: Int, rng: Rng): EquityResult {
    val dead = BooleanArray(52)
    dead[hero[0]] = true
    dead[hero[1]] = true
    for (c in board) dead[c] = true
    for (o in opps) if (o.known) {
        dead[o.cards[0]] = true
        dead[o.cards[1]] = true
    }
    val nOpp = opps.size
    val samplers = arrayOfNulls<Sampler>(nOpp)
    val useSampler = BooleanArray(nOpp)
    for (i in 0 until nOpp) if (!opps[i].known && opps[i].range != null) {
        samplers[i] = buildSampler(opps[i].range!!, dead)
        useSampler[i] = samplers[i]!!.total > 0
    }
    val nb = board.size
    val need = 5 - nb
    val heroH = IntArray(7)
    heroH[0] = hero[0]
    heroH[1] = hero[1]
    for (i in 0 until nb) heroH[2 + i] = board[i]
    val oh = Array(nOpp) { IntArray(7).also { h -> for (i in 0 until nb) h[2 + i] = board[i] } }
    var share = 0.0
    var wins = 0
    var ties = 0
    var samples = 0
    val used = BooleanArray(52)
    var it = 0
    while (it < iterations * 3 && samples < iterations) {
        it++
        dead.copyInto(used)
        var ok = true
        var o = 0
        while (o < nOpp && ok) {
            if (opps[o].known) {
                oh[o][0] = opps[o].cards[0]
                oh[o][1] = opps[o].cards[1]
                o++
                continue
            }
            var got = false
            var t = 0
            while (t < 25 && !got) {
                t++
                val a: Int
                val b: Int
                if (useSampler[o]) {
                    val k = sampleCombo(samplers[o]!!, rng)
                    a = R.c1[k]
                    b = R.c2[k]
                } else {
                    a = rng.below(52)
                    b = rng.below(52)
                    if (a == b) continue
                }
                if (used[a] || used[b]) continue
                used[a] = true
                used[b] = true
                oh[o][0] = a
                oh[o][1] = b
                got = true
            }
            ok = got
            o++
        }
        if (!ok) continue
        for (k in 0 until need) {
            var c: Int
            do c = rng.below(52) while (used[c])
            used[c] = true
            heroH[2 + nb + k] = c
            for (h in oh) h[2 + nb + k] = c
        }
        val hs = evaluate(heroH, 7)
        var best = -1
        var bestCount = 0
        for (h in oh) {
            val s = evaluate(h, 7)
            if (s > best) {
                best = s
                bestCount = 1
            } else if (s == best) bestCount++
        }
        samples++
        if (hs > best) {
            wins++
            share += 1.0
        } else if (hs == best) {
            ties++
            share += 1.0 / (bestCount + 1)
        }
    }
    if (samples == 0) return EquityResult()
    return EquityResult(share / samples, wins.toDouble() / samples, ties.toDouble() / samples, samples)
}

// Equity of each known hand: exact when at most two board cards remain, otherwise Monte Carlo.
fun knownEquity(hands: List<IntArray>, board: List<Int>, iterations: Int, rng: Rng): DoubleArray {
    val n = hands.size
    val nb = board.size
    val need = 5 - nb
    val dead = BooleanArray(52)
    for (h in hands) {
        dead[h[0]] = true
        dead[h[1]] = true
    }
    for (c in board) dead[c] = true
    val live = (0 until 52).filter { !dead[it] }
    val bufs = Array(n) { i -> IntArray(7).also { b -> b[0] = hands[i][0]; b[1] = hands[i][1]; for (j in 0 until nb) b[2 + j] = board[j] } }
    val eq = DoubleArray(n)
    val scores = IntArray(n)
    var count = 0L
    fun settle() {
        var best = -1
        var k = 0
        for (i in 0 until n) {
            scores[i] = evaluate(bufs[i], 7)
            if (scores[i] > best) {
                best = scores[i]
                k = 1
            } else if (scores[i] == best) k++
        }
        for (i in 0 until n) if (scores[i] == best) eq[i] += 1.0 / k
        count++
    }
    fun setCard(pos: Int, c: Int) {
        for (b in bufs) b[pos] = c
    }
    val base = 2 + nb
    when (need) {
        0 -> settle()
        1 -> for (c in live) {
            setCard(base, c)
            settle()
        }
        2 -> for (i in live.indices) {
            setCard(base, live[i])
            for (j in i + 1 until live.size) {
                setCard(base + 1, live[j])
                settle()
            }
        }
        else -> {
            val pool = live.toMutableList()
            repeat(iterations) {
                for (k in 0 until need) {
                    val j = k + rng.below(pool.size - k)
                    val t = pool[k]
                    pool[k] = pool[j]
                    pool[j] = t
                    setCard(base + k, pool[k])
                }
                settle()
            }
        }
    }
    for (i in 0 until n) eq[i] /= count.toDouble()
    return eq
}
