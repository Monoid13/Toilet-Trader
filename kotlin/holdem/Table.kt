package holdem

import java.util.TreeMap

// No-limit Texas Hold'em table engine, deterministic given an Rng.
enum class Act { Fold, Check, Call, Bet, Raise, AllIn, SB, BB, Ante, Uncalled }
enum class Street { Preflop, Flop, Turn, River, Showdown }

fun streetName(s: Street) = when (s) {
    Street.Preflop -> "preflop"
    Street.Flop -> "flop"
    Street.Turn -> "turn"
    Street.River -> "river"
    else -> "showdown"
}

fun actName(a: Act) = when (a) {
    Act.Fold -> "fold"
    Act.Check -> "check"
    Act.Call -> "call"
    Act.Bet -> "bet"
    Act.Raise -> "raise"
    Act.AllIn -> "allin"
    Act.SB -> "sb"
    Act.BB -> "bb"
    Act.Ante -> "ante"
    else -> "uncalled"
}

fun boardCardsAt(s: Street) = when (s) {
    Street.Preflop -> 0
    Street.Flop -> 3
    Street.Turn -> 4
    else -> 5
}

class SeatPlayer {
    var occupied = false
    var id = ""
    var name = ""
    var stack = 0
    var sittingOut = false
    var isHero = false
}

class HandPlayer {
    var inHand = false
    var seat = -1
    var id = ""
    var name = ""
    var startStack = 0
    var stack = 0
    val hole = IntArray(2)
    var bet = 0
    var contrib = 0
    var folded = false
    var allIn = false
    var hasActed = false
    var raiseLocked = false
    var position = ""
    var orderFromButton = 0
    var net = 0
}

class LogEntry {
    var street = Street.Preflop
    var seat = -1
    var id = ""
    var type = Act.Check
    var amount = 0
    var to = 0
    var blind = false
    var potBefore = 0
    var toCall = 0
    var raiseCount = 0
    var potAfter = 0
    var allIn = false
    var fullRaise = false
}

class Pot(var amount: Int = 0, val eligible: MutableList<Int> = mutableListOf(), val winners: MutableList<Int> = mutableListOf())

class ShowdownHand(val seat: Int, val hole: IntArray, val score: Int, val handName: String, val bestCards: List<Int>)

class Results {
    var uncontested = false
    val showdown = mutableListOf<ShowdownHand>()
    var pots = mutableListOf<Pot>()
    val winnings = TreeMap<Int, Int>()
}

class Legal {
    var seat = -1
    var toCall = 0
    var canCheck = false
    var canCall = false
    var canBet = false
    var canRaise = false
    var minTo = 0
    var maxTo = 0
    var pot = 0
    var currentBet = 0
    var myBet = 0
    var stack = 0
}

class Action(val type: Act = Act.Check, val amount: Int = 0)

class Hand {
    var id = 0
    var buttonSeat = -1
    var sbSeat = -1
    var bbSeat = -1
    var sb = 1
    var bb = 2
    var ante = 0
    var deck = mutableListOf<Int>()
    var deckPos = 0
    val board = mutableListOf<Int>()
    var street = Street.Preflop
    var players = listOf<HandPlayer>()
    val order = mutableListOf<Int>()
    var pot = 0
    var currentBet = 0
    var minRaise = 0
    var actor = -1
    var lastAggressor = -1
    var raiseCount = 0
    val streetAggressor = intArrayOf(-1, -1, -1, -1)
    val log = mutableListOf<LogEntry>()
    var finished = false
    var results = Results()
    var runoutFrom = -1
    fun p(seat: Int) = players[seat]
}

class Table(val numSeats: Int, var sb: Int, var bb: Int, var ante: Int, val rng: Rng) {
    val seats = List(numSeats) { SeatPlayer() }
    var buttonSeat = -1
    var handNumber = 0
    var hasHand = false
    var hand = Hand()

    fun sit(seat: Int, id: String, name: String, stack: Int, isHero: Boolean = false) {
        val s = seats[seat]
        s.occupied = true
        s.id = id
        s.name = name
        s.stack = stack
        s.isHero = isHero
        s.sittingOut = false
    }

    fun setBlinds(s: Int, b: Int, a: Int) {
        sb = s
        bb = b
        ante = a
    }

    fun eligibleSeats() = (0 until numSeats).filter { seats[it].occupied && seats[it].stack > 0 && !seats[it].sittingOut }

    private fun nextSeat(from: Int, ok: BooleanArray): Int {
        for (i in 1..numSeats) {
            val s = ((from + i) % numSeats + numSeats) % numSeats
            if (ok[s]) return s
        }
        return -1
    }

    private fun draw() = hand.deck[hand.deckPos++]

    fun startHand(): Hand {
        check(!(hasHand && !hand.finished)) { "hand in progress" }
        val elig = eligibleSeats()
        check(elig.size >= 2) { "need two players with chips" }
        val ok = BooleanArray(numSeats)
        for (s in elig) ok[s] = true
        buttonSeat = if (buttonSeat < 0) elig[rng.below(elig.size)] else nextSeat(buttonSeat, ok)
        val h = Hand()
        h.id = ++handNumber
        h.buttonSeat = buttonSeat
        h.sb = sb
        h.bb = bb
        h.ante = ante
        h.deck = fullDeck()
        shuffleVec(h.deck, rng)
        h.order.add(buttonSeat)
        var s = nextSeat(buttonSeat, ok)
        while (s != buttonSeat) {
            h.order.add(s)
            s = nextSeat(s, ok)
        }
        val labels = positionLabels(h.order.size)
        h.players = List(numSeats) { HandPlayer() }
        h.order.forEachIndexed { i, seat ->
            val hp = h.players[seat]
            hp.inHand = true
            hp.seat = seat
            hp.id = seats[seat].id
            hp.name = seats[seat].name
            hp.startStack = seats[seat].stack
            hp.stack = seats[seat].stack
            hp.position = labels[i]
            hp.orderFromButton = i
        }
        h.minRaise = bb
        hand = h
        hasHand = true
        if (ante > 0) for (seat in hand.order) {
            val hp = hand.p(seat)
            val a = minOf(ante, hp.stack)
            hp.stack -= a
            hp.contrib += a
            hand.pot += a
            if (hp.stack == 0) hp.allIn = true
            hand.log.add(LogEntry().also { it.seat = seat; it.id = hp.id; it.type = Act.Ante; it.amount = a; it.blind = true })
        }
        val headsUp = hand.order.size == 2
        hand.sbSeat = if (headsUp) hand.order[0] else hand.order[1]
        hand.bbSeat = if (headsUp) hand.order[1] else hand.order[2]
        post(hand.p(hand.sbSeat), sb, Act.SB)
        post(hand.p(hand.bbSeat), bb, Act.BB)
        hand.currentBet = bb
        hand.minRaise = bb
        val dealOrder = if (headsUp) listOf(hand.order[0], hand.order[1]) else hand.order.drop(1) + hand.order[0]
        for (r in 0..1) for (seat in dealOrder) hand.p(seat).hole[r] = draw()
        val firstPre = if (headsUp) hand.order[0] else hand.order[3 % hand.order.size]
        hand.actor = if (needsAction(firstPre) && !roundComplete()) firstPre else nextActor(firstPre)
        if (hand.actor < 0) endStreet()
        return hand
    }

    private fun post(hp: HandPlayer, amount: Int, kind: Act) {
        val a = minOf(amount, hp.stack)
        hp.stack -= a
        hp.bet += a
        hp.contrib += a
        if (hp.stack == 0) hp.allIn = true
        hand.log.add(LogEntry().also { it.seat = hp.seat; it.id = hp.id; it.type = kind; it.amount = a; it.to = hp.bet; it.blind = true })
    }

    private fun needsAction(seat: Int): Boolean {
        val p = hand.p(seat)
        return p.inHand && !p.folded && !p.allIn && (!p.hasActed || p.bet < hand.currentBet)
    }

    private fun nextActor(from: Int): Int {
        if (roundComplete()) return -1
        val ok = BooleanArray(numSeats)
        for (s in hand.order) ok[s] = needsAction(s)
        return nextSeat(from, ok)
    }

    fun liveSeats() = hand.order.filter { !hand.p(it).folded }

    private fun roundComplete(): Boolean {
        val live = liveSeats()
        if (live.size <= 1) return true
        val canAct = live.filter { !hand.p(it).allIn }
        if (canAct.isEmpty()) return true
        if (canAct.size == 1 && hand.p(canAct[0]).bet >= hand.currentBet) return true
        return canAct.all { hand.p(it).hasActed && hand.p(it).bet == hand.currentBet }
    }

    fun potTotal() = hand.pot + hand.order.sumOf { hand.p(it).bet }

    fun legal(seat: Int): Legal? {
        if (!hasHand || hand.finished || seat != hand.actor || seat < 0) return null
        val p = hand.p(seat)
        val l = Legal()
        l.seat = seat
        l.toCall = minOf(maxOf(0, hand.currentBet - p.bet), p.stack)
        val othersCanAct = liveSeats().any { it != seat && !hand.p(it).allIn }
        l.maxTo = p.bet + p.stack
        val canAggress = !p.raiseLocked && othersCanAct && p.stack > l.toCall
        l.minTo = minOf(if (hand.currentBet == 0) hand.bb else hand.currentBet + hand.minRaise, l.maxTo)
        l.canCheck = l.toCall == 0
        l.canCall = l.toCall > 0
        l.canBet = canAggress && hand.currentBet == 0
        l.canRaise = canAggress && hand.currentBet > 0
        l.pot = potTotal()
        l.currentBet = hand.currentBet
        l.myBet = p.bet
        l.stack = p.stack
        return l
    }

    fun legal(): Legal = legal(hand.actor)!!

    fun act(action: Action): LogEntry {
        check(hasHand && !hand.finished) { "no hand in progress" }
        val seat = hand.actor
        val p = hand.p(seat)
        val l = legal(seat)!!
        var type = action.type
        var to = action.amount
        if (type == Act.AllIn) {
            if (l.canBet || l.canRaise) {
                type = if (hand.currentBet == 0) Act.Bet else Act.Raise
                to = l.maxTo
            } else type = if (l.toCall > 0) Act.Call else Act.Check
        }
        if (type == Act.Call && l.toCall == 0) type = Act.Check
        check(!(type == Act.Check && l.toCall > 0)) { "cannot check facing a bet" }
        if (type == Act.Bet && hand.currentBet > 0) type = Act.Raise
        if (type == Act.Raise && hand.currentBet == 0) type = Act.Bet
        if ((type == Act.Bet || type == Act.Raise) && !(l.canBet || l.canRaise)) type = if (l.toCall > 0) Act.Call else Act.Check
        val e = LogEntry()
        e.street = hand.street
        e.seat = seat
        e.id = p.id
        e.type = type
        e.potBefore = potTotal()
        e.toCall = l.toCall
        e.raiseCount = hand.raiseCount
        if (type == Act.Fold) {
            p.folded = true
        } else if (type == Act.Call) {
            val a = l.toCall
            p.stack -= a
            p.bet += a
            p.contrib += a
            if (p.stack == 0) p.allIn = true
            e.amount = a
            e.to = p.bet
        } else if (type == Act.Bet || type == Act.Raise) {
            to = maxOf(l.minTo, minOf(l.maxTo, to))
            val added = to - p.bet
            val raiseSize = to - hand.currentBet
            p.stack -= added
            p.bet = to
            p.contrib += added
            if (p.stack == 0) p.allIn = true
            val full = raiseSize >= hand.minRaise
            for (s in hand.order) {
                val o = hand.p(s)
                if (s == seat || o.folded || o.allIn) continue
                if (full) {
                    o.hasActed = false
                    o.raiseLocked = false
                } else if (o.hasActed) {
                    o.hasActed = false
                    o.raiseLocked = true
                }
            }
            if (full) hand.minRaise = raiseSize
            hand.currentBet = maxOf(hand.currentBet, to)
            hand.lastAggressor = seat
            hand.streetAggressor[hand.street.ordinal] = seat
            if (hand.street == Street.Preflop) hand.raiseCount++
            e.amount = added
            e.to = to
            e.fullRaise = full
        }
        e.allIn = p.allIn
        e.potAfter = potTotal()
        p.hasActed = true
        hand.log.add(e)
        advance(seat)
        return e
    }

    private fun advance(fromSeat: Int) {
        val live = liveSeats()
        if (live.size == 1) {
            finishUncontested(live[0])
            return
        }
        if (roundComplete()) {
            endStreet()
            return
        }
        hand.actor = nextActor(fromSeat)
        if (hand.actor < 0) endStreet()
    }

    private fun returnUncalled() {
        var top = -1
        var second = 0
        for (s in hand.order) {
            val p = hand.p(s)
            if (top < 0 || p.bet > hand.p(top).bet) {
                if (top >= 0) second = maxOf(second, hand.p(top).bet)
                top = s
            } else second = maxOf(second, p.bet)
        }
        if (top >= 0 && hand.p(top).bet > second) {
            val t = hand.p(top)
            val refund = t.bet - second
            t.bet -= refund
            t.contrib -= refund
            t.stack += refund
            if (t.stack > 0) t.allIn = false
            hand.log.add(LogEntry().also { it.street = hand.street; it.seat = top; it.id = t.id; it.type = Act.Uncalled; it.amount = refund })
        }
    }

    private fun collect() {
        for (s in hand.order) {
            hand.pot += hand.p(s).bet
            hand.p(s).bet = 0
        }
    }

    private fun endStreet() {
        returnUncalled()
        collect()
        val live = liveSeats()
        if (live.size == 1) {
            finishUncontested(live[0])
            return
        }
        if (hand.street == Street.River) {
            showdown()
            return
        }
        val canAct = live.count { !hand.p(it).allIn }
        if (canAct <= 1) {
            hand.runoutFrom = hand.board.size
            while (hand.board.size < 5) dealStreet()
            showdown()
            return
        }
        dealStreet()
        hand.currentBet = 0
        hand.minRaise = hand.bb
        for (s in hand.order) {
            hand.p(s).hasActed = false
            hand.p(s).raiseLocked = false
        }
        hand.actor = nextActor(hand.buttonSeat)
        if (hand.actor < 0) endStreet()
    }

    private fun dealStreet() {
        hand.street = Street.entries[hand.street.ordinal + 1]
        draw()
        val n = if (hand.street == Street.Flop) 3 else 1
        repeat(n) { hand.board.add(draw()) }
    }

    private fun finishUncontested(seat: Int) {
        returnUncalled()
        collect()
        val amount = hand.pot
        hand.p(seat).stack += amount
        hand.results = Results()
        hand.results.uncontested = true
        hand.results.pots.add(Pot(amount, mutableListOf(seat), mutableListOf(seat)))
        hand.results.winnings[seat] = amount
        finish()
    }

    fun buildPots(): MutableList<Pot> {
        val levels = hand.order.filter { !hand.p(it).folded }.map { hand.p(it).contrib }.sorted().distinct()
        val pots = mutableListOf<Pot>()
        var prev = 0
        val total = hand.order.sumOf { hand.p(it).contrib }
        var distributed = 0
        for (lvl in levels) {
            val pot = Pot()
            for (s in hand.order) {
                val c = hand.p(s).contrib
                pot.amount += maxOf(0, minOf(c, lvl) - minOf(c, prev))
            }
            for (s in hand.order) if (!hand.p(s).folded && hand.p(s).contrib >= lvl) pot.eligible.add(s)
            if (pot.amount > 0) {
                distributed += pot.amount
                pots.add(pot)
            }
            prev = lvl
        }
        if (pots.isNotEmpty() && total > distributed) pots.last().amount += total - distributed
        return pots
    }

    private fun showdown() {
        hand.street = Street.Showdown
        hand.results = Results()
        val scores = TreeMap<Int, Int>()
        for (s in liveSeats()) {
            val p = hand.p(s)
            val cards = listOf(p.hole[0], p.hole[1]) + hand.board
            val sc = evaluate(cards)
            scores[s] = sc
            hand.results.showdown.add(ShowdownHand(s, p.hole.copyOf(), sc, describeScore(sc), bestFive(cards).cards))
        }
        val pots = buildPots()
        val leftOfButton = hand.order.drop(1) + hand.order[0]
        for (pot in pots) {
            var best = -1
            for (s in pot.eligible) best = maxOf(best, scores[s] ?: 0)
            for (s in pot.eligible) if ((scores[s] ?: 0) == best) pot.winners.add(s)
            val share = pot.amount / pot.winners.size
            var rem = pot.amount - share * pot.winners.size
            for (s in leftOfButton) {
                if (s !in pot.winners) continue
                val amt = share + if (rem > 0) 1 else 0
                if (rem > 0) rem--
                hand.results.winnings[s] = (hand.results.winnings[s] ?: 0) + amt
                hand.p(s).stack += amt
            }
        }
        hand.results.pots = pots
        finish()
    }

    private fun finish() {
        hand.finished = true
        hand.actor = -1
        for (s in hand.order) {
            val hp = hand.p(s)
            seats[s].stack = hp.stack
            hp.net = hp.stack - hp.startStack
        }
    }
}

class ViewPlayer(val seat: Int, val id: String, val name: String, val stack: Int, val bet: Int, val contrib: Int, val folded: Boolean,
                 val allIn: Boolean, val position: String, val orderFromButton: Int, val startStack: Int)

// A view of the hand for one seat: no other player's hole cards.
class View {
    var handId = 0
    var street = Street.Preflop
    var board = listOf<Int>()
    var pot = 0
    var potTotal = 0
    var currentBet = 0
    var minRaise = 0
    var bb = 2
    var sb = 1
    var buttonSeat = -1
    var raiseCount = 0
    var lastAggressor = -1
    var streetAggressor = intArrayOf(-1, -1, -1, -1)
    var order = listOf<Int>()
    var log = listOf<LogEntry>()
    val players = mutableListOf<ViewPlayer>()
    lateinit var me: ViewPlayer
    var hole = IntArray(2)
    var legal = Legal()
    var numPlayers = 0
    fun player(seat: Int) = players.firstOrNull { it.seat == seat }
}

fun buildView(t: Table, seat: Int): View {
    val h = t.hand
    val v = View()
    v.handId = h.id
    v.street = h.street
    v.board = h.board.toList()
    v.pot = h.pot
    v.potTotal = t.potTotal()
    v.currentBet = h.currentBet
    v.minRaise = h.minRaise
    v.bb = h.bb
    v.sb = h.sb
    v.buttonSeat = h.buttonSeat
    v.raiseCount = h.raiseCount
    v.lastAggressor = h.lastAggressor
    v.streetAggressor = h.streetAggressor.copyOf()
    v.order = h.order.toList()
    v.log = h.log.toList()
    for (s in h.order) {
        val p = h.p(s)
        v.players.add(ViewPlayer(s, p.id, p.name, p.stack, p.bet, p.contrib, p.folded, p.allIn, p.position, p.orderFromButton, p.startStack))
    }
    v.me = v.player(seat)!!
    v.hole = h.p(seat).hole.copyOf()
    t.legal(seat)?.let { v.legal = it }
    v.numPlayers = h.order.size
    return v
}
