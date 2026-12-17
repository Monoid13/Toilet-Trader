@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.abs
import kotlin.math.ln1p
import kotlin.math.pow

// Edge & Sizing: twenty gambles to size with the Kelly criterion. Each pays
// `payout` to 1; some have a positive edge, some a negative one.
@JsExport
class BetOffer internal constructor(val text: String, val p: Double, val payout: Double, val working: String, val tier: Int,
                                    internal val kind: Int, internal val a: Int, internal val b: Int) {
    internal fun withPayout(x: Double) = BetOffer(text, p, x, working, tier, kind, a, b)
    val payoutText get() = betPayoutText(payout)
    val kelly get() = kellyFraction(p, payout)
}

@JsExport
class BetRecord internal constructor(val offer: BetOffer, val fraction: Double, val won: Boolean, val bankrollAfter: Double,
                                     val kellyAfter: Double)

private const val stated = 0
private const val dieAtLeast = 1
private const val cardHeart = 2
private const val cardFace = 3
private const val cardTen = 4
private const val cardRed = 5
private const val urn = 6
private const val twoDiceSum = 7
private const val sixInRolls = 8
private const val twoRedCards = 9
private const val maxOfTwo = 10
private const val twoDiceDouble = 11
private const val headInFlips = 12
private const val twoCardsSuit = 13
private const val cardSet = 14
private const val urn3 = 15
private const val coinsMatch = 16
private const val threeDiceSum = 17
private const val twoDiceProduct = 18
private const val pointBeforeSeven = 19
private const val urnTwoRed = 20
private const val exactHeads = 21
private const val aceInCards = 22

private fun chooseInt(n: Int, k: Int): Double {
    var r = 1.0
    for (i in 1..k) r = r * (n - k + i) / i
    return r
}

private fun inCardSet(card: Int, rankMask: Int, suitMask: Int): Boolean {
    val rank = (rankMask shr (card % 13)) and 1 == 1
    val suit = (suitMask shr (card / 13)) and 1 == 1
    return if (suitMask and 16 != 0) rank || suit else rank && suit
}

private const val deck = "Draw a card from a shuffled 52-card deck. "
private fun percent(p: Double) = cFixed(p * 100, 1) + "%"
private fun betFrac(top: Int, bottom: Int) = "$top/$bottom = " + percent(top.toDouble() / bottom)
private fun event(kind: Int, a: Int, b: Int, text: String, p: Double, working: String, tier: Int) =
    BetOffer(text, p, 1.0, working, tier, kind, a, b)

private fun Draws.randomBetEvent(tier: Int): BetOffer {
    if (tier <= 1) {
        val pct = int(20, 80)
        val wording = int(0, 7)
        val counted = pct % 5 == 0 && chance(0.4)
        val n = if (!counted) "$pct%" else if (pct % 10 == 0) "${pct / 10} in 10" else "${pct / 5} in 20"
        val text = when (wording) {
            0 -> "A biased coin lands heads $n of the time. You win if it lands heads."
            1 -> "A spinner lands on green $n of the time. You win on green."
            2 -> "A basketball player makes $n of her free throws. You win if she makes the next one."
            3 -> "The forecast puts the chance of rain tomorrow at $n. You win if it rains."
            4 -> "Your model says the stock beats its earnings estimate $n of the time. You win if it beats."
            5 -> "A penalty taker scores $n of his penalties. You win if he scores the next one."
            6 -> "A horse wins $n of races like this one. You win if it wins."
            else -> "A weighted die lands on 6 $n of the time. You win on a 6."
        }
        return event(stated, pct, wording, text, pct / 100.0, "The chance is given: $n" + (if (counted) " = $pct%." else "."), 1)
    }
    if (tier == 2) {
        return when (int(0, 9)) {
            0 -> {
                val face = int(2, 6)
                val ways = 7 - face
                event(dieAtLeast, face, 0, "Roll a fair die. You win on " + (if (face == 6) "a 6." else "a $face or higher."),
                    ways / 6.0, "$ways of the 6 faces win: " + betFrac(ways, 6) + ".", 2)
            }
            1 -> event(cardHeart, 0, 0, deck + "You win on a heart.", 0.25, "13 of the 52 cards are hearts: " + betFrac(13, 52) + ".", 2)
            2 -> event(cardFace, 0, 0, deck + "You win on a jack, queen or king.", 12 / 52.0,
                "3 face cards in each of 4 suits: " + betFrac(12, 52) + ".", 2)
            3 -> event(cardTen, 0, 0, deck + "You win on a 10, jack, queen, king or ace.", 20 / 52.0,
                "5 ranks in each of 4 suits: " + betFrac(20, 52) + ".", 2)
            4 -> event(cardRed, 0, 0, deck + "You win on a red card.", 0.5, "Half the deck is red: 26/52 = 50.0%.", 2)
            6 -> {
                val sets = listOf(
                    listOf(1 shl 12, 8 or 16) to ("a spade or an ace" to "13 spades plus the 3 other aces"),
                    listOf((1 shl 9) or (1 shl 10) or (1 shl 11), 4 or 8) to ("a black jack, queen or king" to "3 face cards in each of the 2 black suits"),
                    listOf(0x3F, 15) to ("a 2, 3, 4, 5, 6 or 7" to "6 ranks in each of 4 suits"),
                    listOf((1 shl 12) or (1 shl 11), 15) to ("an ace or a king" to "4 aces and 4 kings"),
                    listOf(0x1FFF, 2 or 4 or 8) to ("anything but a heart" to "the 39 cards that are not hearts"))
                val (masks, words) = pick(sets)
                val ways = (0 until 52).count { inCardSet(it, masks[0], masks[1]) }
                event(cardSet, masks[0], masks[1], deck + "You win on " + words.first + ".", ways / 52.0,
                    words.second + ": " + betFrac(ways, 52) + ".", 2)
            }
            7 -> {
                val sides = pick(listOf(8, 10, 12))
                val face = int(2, sides)
                val ways = sides - face + 1
                event(dieAtLeast, face, sides, "Roll a fair $sides-sided die. You win on " + (if (face == sides) "a $sides." else "a $face or higher."),
                    ways.toDouble() / sides, "$ways of the $sides faces win: " + betFrac(ways, sides) + ".", 2)
            }
            8 -> {
                val red = int(1, 6)
                val green = int(1, 6)
                val blue = int(1, 8)
                val total = red + green + blue
                event(urn3, red + green, blue, "An urn holds $red red, $green green and $blue blue balls. Draw one at random; you win on red or green.",
                    (red + green).toDouble() / total, "$red + $green of the $total balls win: " + betFrac(red + green, total) + ".", 2)
            }
            9 -> event(coinsMatch, 0, 0, "Toss two fair coins. You win if they land the same way.", 0.5,
                "Whatever the first coin shows, the second matches half the time: 50.0%.", 2)
            else -> {
                val red = int(1, 9)
                val blue = int(1, 9)
                event(urn, red, blue, "An urn holds $red red and $blue blue balls. Draw one at random; you win on red.",
                    red.toDouble() / (red + blue), "$red of the ${red + blue} balls are red: " + betFrac(red, red + blue) + ".", 2)
            }
        }
    }
    return when (int(0, 12)) {
        0 -> {
            val total = int(6, 11)
            var ways = 0
            for (x in 1..6) for (y in 1..6) if (x + y >= total) ways++
            event(twoDiceSum, total, 0, "Roll two dice. You win if they add up to $total or more.", ways / 36.0,
                "Count the ordered pairs: $ways of the 36 add up to $total or more, so " + betFrac(ways, 36) + ".", 3)
        }
        1 -> {
            val rolls = int(2, 4)
            val none = (5.0 / 6.0).pow(rolls)
            event(sixInRolls, rolls, 0, "Roll a die $rolls times. You win if at least one 6 comes up.", 1 - none,
                "No 6 at all has chance (5/6)^$rolls = " + percent(none) + ", so at least one 6 is 1 − " + percent(none) + " = " +
                    percent(1 - none) + ".", 3)
        }
        2 -> event(twoRedCards, 0, 0, "Draw two cards from a shuffled deck. You win if both are red.", 25 / 102.0,
            "26/52 for the first, then 25/51 for the second: 1/2 × 25/51 = 25/102 = " + percent(25 / 102.0) + ".", 3)
        3 -> {
            val face = int(3, 6)
            val below = face - 1
            event(maxOfTwo, face, 0, "Roll two dice. You win if the higher one shows " + (if (face == 6) "a 6." else "$face or more."),
                1 - below * below / 36.0, "You lose only if both dice show $below or less: ${below * below} of 36 pairs. So you win with " +
                    betFrac(36 - below * below, 36) + ".", 3)
        }
        4 -> event(twoDiceDouble, 0, 0, "Roll two dice. You win if they show the same number.", 6 / 36.0,
            "Whatever the first die shows, the second matches it 1 time in 6: " + betFrac(6, 36) + ".", 3)
        5 -> {
            val flips = int(2, 4)
            val none = 1 shl flips
            event(headInFlips, flips, 0, "Toss a fair coin $flips times. You win if it lands heads at least once.", 1 - 1.0 / none,
                "You lose only on all tails, 1 in $none, so you win with " + betFrac(none - 1, none) + ".", 3)
        }
        6 -> event(twoCardsSuit, 0, 0, "Draw two cards from a shuffled deck. You win if they are the same suit.", 12 / 51.0,
            "Whatever the first card is, 12 of the other 51 cards share its suit: " + betFrac(12, 51) + ".", 3)
        7 -> {
            val total = int(9, 14)
            var ways = 0
            for (x in 1..6) for (y in 1..6) for (z in 1..6) if (x + y + z >= total) ways++
            event(threeDiceSum, total, 0, "Roll three dice. You win if they add up to $total or more.", ways / 216.0,
                "Count the 216 ordered triples: $ways add up to $total or more, so " + betFrac(ways, 216) + ".", 3)
        }
        8 -> {
            val target = int(6, 20)
            var ways = 0
            for (x in 1..6) for (y in 1..6) if (x * y >= target) ways++
            event(twoDiceProduct, target, 0, "Roll two dice. You win if they multiply to $target or more.", ways / 36.0,
                "$ways of the 36 ordered pairs multiply to $target or more: " + betFrac(ways, 36) + ".", 3)
        }
        9 -> {
            val point = pick(listOf(4, 5, 6, 8, 9, 10))
            val ways = 6 - abs(point - 7)
            event(pointBeforeSeven, point, 0, "Roll two dice again and again until the total is $point or 7. You win if $point comes first.",
                ways.toDouble() / (ways + 6), "Only the rolls that end it matter: $ways ways to make $point against 6 ways to make 7, so " +
                    betFrac(ways, ways + 6) + ".", 3)
        }
        10 -> {
            val red = int(2, 8)
            val blue = int(2, 8)
            val n = red + blue
            event(urnTwoRed, red, blue, "An urn holds $red red and $blue blue balls. Draw two without replacement; you win if both are red.",
                (red * (red - 1)).toDouble() / (n * (n - 1)), "$red/$n × ${red - 1}/${n - 1} = " + betFrac(red * (red - 1), n * (n - 1)) + ".", 3)
        }
        11 -> {
            val tosses = int(3, 6)
            val heads = int(1, tosses - 1)
            val ways = cLround(chooseInt(tosses, heads)).toInt()
            event(exactHeads, heads, tosses, "Toss a fair coin $tosses times. You win on exactly $heads heads.", ways.toDouble() / (1 shl tosses),
                "C($tosses,$heads) = $ways of the ${1 shl tosses} sequences: " + betFrac(ways, 1 shl tosses) + ".", 3)
        }
        else -> {
            val cards = int(2, 4)
            val none = chooseInt(48, cards) / chooseInt(52, cards)
            event(aceInCards, cards, 0, "Draw $cards cards from a shuffled deck. You win if at least one is an ace.", 1 - none,
                "No ace has chance C(48,$cards)/C(52,$cards) = " + percent(none) + ", so at least one is " + percent(1 - none) + ".", 3)
        }
    }
}

private val payouts = listOf(0.5, 0.8, 1.0, 1.5, 2.0, 2.5, 3.0, 4.0, 5.0, 9.0)

// "even money", "3 to 2", "4 to 5".
@JsExport
fun betPayoutText(payout: Double): String {
    if (abs(payout - 1) < 1e-9) return "even money"
    for (den in 1..10) {
        val num = payout * den
        if (abs(num - cRound(num)) < 1e-9) return "${cLround(num)} to $den"
    }
    return cFixed(payout, 2) + " to 1"
}

@JsExport
fun betEdge(p: Double, payout: Double) = payout * p - (1 - p)

@JsExport
fun kellyFraction(p: Double, payout: Double) = if (payout <= 0) 0.0 else maxOf(0.0, betEdge(p, payout) / payout)

internal fun expectedLogGrowth(p: Double, payout: Double, fraction: Double): Double {
    val f = fraction.coerceIn(0.0, 0.999999)
    return p * ln1p(f * payout) + (1 - p) * ln1p(-f)
}

private fun fits(p: Double, payout: Double, favourable: Boolean): Boolean {
    val edge = betEdge(p, payout)
    if (!favourable) return edge <= -0.02 && edge >= -0.20
    val f = edge / payout
    return edge >= 0.02 && edge <= 0.20 && f >= 0.03 && f <= 0.40
}

internal fun Draws.betOffer(tier0: Int, favourable: Boolean): BetOffer {
    val tier = tier0.coerceIn(1, 3)
    repeat(500) {
        val o = randomBetEvent(tier)
        val options = payouts.filter { fits(o.p, it, favourable) }
        if (options.isEmpty()) return@repeat
        return o.withPayout(pick(options))
    }
    val pc = if (favourable) "55" else "45"
    return event(stated, pc.toInt(), 0, "A biased coin lands heads $pc% of the time. You win if it lands heads.", pc.toInt() / 100.0,
        "The chance is given: $pc%.", tier)
}

// Plays the event out: rolls the dice, draws the cards.
internal fun Draws.drawBetOutcome(o: BetOffer): Boolean {
    fun card() = int(0, 51)
    fun die() = int(1, 6)
    return when (o.kind) {
        stated -> chance(o.a / 100.0)
        dieAtLeast -> int(1, if (o.b > 0) o.b else 6) >= o.a
        cardHeart -> card() / 13 == 0
        cardFace -> card() % 13 in 9..11
        cardTen -> card() % 13 >= 8
        cardRed -> card() / 13 <= 1
        urn, urn3 -> int(1, o.a + o.b) <= o.a
        twoDiceSum -> die() + die() >= o.a
        sixInRolls -> (0 until o.a).any { die() == 6 }
        twoRedCards, twoCardsSuit -> {
            val first = card()
            var second = int(0, 50)
            if (second >= first) second++
            if (o.kind == twoRedCards) first / 13 <= 1 && second / 13 <= 1 else first / 13 == second / 13
        }
        maxOfTwo -> maxOf(die(), die()) >= o.a
        twoDiceDouble -> {
            val x = die()
            die() == x
        }
        headInFlips -> (0 until o.a).any { chance(0.5) }
        cardSet -> inCardSet(card(), o.a, o.b)
        coinsMatch -> {
            val first = chance(0.5)
            chance(0.5) == first
        }
        threeDiceSum -> {
            var sum = 0
            repeat(3) { sum += die() }
            sum >= o.a
        }
        twoDiceProduct -> {
            val x = die()
            x * die() >= o.a
        }
        pointBeforeSeven -> {
            while (true) {
                val x = die()
                val total = x + die()
                if (total == o.a) return true
                if (total == 7) return false
            }
            false
        }
        urnTwoRed -> {
            val n = o.a + o.b
            if (int(1, n) > o.a) false else int(1, n - 1) <= o.a - 1
        }
        exactHeads -> {
            var heads = 0
            repeat(o.b) { if (chance(0.5)) heads++ }
            heads == o.a
        }
        aceInCards -> {
            val cards = IntArray(52) { it }
            for (i in 0 until o.a) {
                val at = int(i, 51)
                val t = cards[i]
                cards[i] = cards[at]
                cards[at] = t
                if (cards[i] % 13 == 12) return true
            }
            false
        }
        else -> chance(o.p)
    }
}

@JsExport
class BettingGame(stream: PracticeRandom) {
    private val rng = Draws(stream)
    val offers: Array<BetOffer>
    val history = mutableListOf<BetRecord>()
    var bankroll = 1000.0
        private set
    var kellyBankroll = 1000.0
        private set

    init {
        // 7 or 8 of the 20 offers are bad bets.
        val bad = rng.int(7, 8)
        val favourable = MutableList(20) { it >= bad }
        rng.shuffle(favourable)
        val list = mutableListOf<BetOffer>()
        for (i in 0 until 20) {
            val tier = if (i < 6) 1 else if (i < 13) 2 else 3
            val good = favourable[i]
            fun repeated(x: BetOffer): Boolean {
                var sameKind = 0
                for (y in list) {
                    if (y.text == x.text && y.payout == x.payout) return true
                    if (x.kind == stated && y.kind == stated && x.b == y.b) return true
                    if (y.kind == x.kind) sameKind++
                }
                return x.kind != stated && sameKind >= 2
            }
            var o = rng.betOffer(tier, good)
            var tries = 0
            while (tries < 50 && repeated(o)) {
                o = rng.betOffer(tier, good)
                tries++
            }
            list.add(o)
        }
        offers = list.toTypedArray()
    }

    val round get() = history.size
    val finished get() = round >= offers.size
    val offer get() = offers[minOf(round, offers.size - 1)]

    // Stakes a share of the bankroll (0 to 0.5; 0 passes) and plays the offer out.
    fun bet(fraction: Double): BetRecord? {
        if (finished) return null
        val o = offer
        val f = fraction.coerceIn(0.0, 0.5)
        val won = rng.drawBetOutcome(o)
        val kelly = kellyFraction(o.p, o.payout)
        bankroll *= if (won) 1 + f * o.payout else 1 - f
        kellyBankroll *= if (won) 1 + kelly * o.payout else 1 - kelly
        val r = BetRecord(o, f, won, bankroll, kellyBankroll)
        history.add(r)
        return r
    }

    // 100 × your expected log growth over Kelly's on the offers played: 100 perfect, 0 passing everything.
    val efficiency: Double get() {
        var yours = 0.0
        var best = 0.0
        for (r in history) {
            yours += expectedLogGrowth(r.offer.p, r.offer.payout, r.fraction)
            best += expectedLogGrowth(r.offer.p, r.offer.payout, kellyFraction(r.offer.p, r.offer.payout))
        }
        return if (best > 1e-12) 100.0 * yours / best else 0.0
    }
    val passedGood get() = history.count { kellyFraction(it.offer.p, it.offer.payout) > 0 && it.fraction <= 0 }
    val tookBad get() = history.count { kellyFraction(it.offer.p, it.offer.payout) <= 0 && it.fraction > 0 }
    val overbets get() = history.count { val k = kellyFraction(it.offer.p, it.offer.payout); k > 0 && it.fraction > 2 * k + 1e-9 }
}
