package holdem

import kotlin.math.abs

// Training drills: question generators and graders.
enum class DrillKind { Preflop, Equity, PotOdds, Outs, Showdown }

class DrillInfo(val key: String, val title: String, val desc: String)

private val drillInfos = listOf(
    DrillInfo("preflop", "Preflop decisions", "6-max, 100bb. Choose fold, call or raise. Answers come from the same charts and range logic the coach uses."),
    DrillInfo("equity", "Equity estimation", "Estimate how often your hand wins against the opponent's exact hand. Builds the intuition behind every call."),
    DrillInfo("potodds", "Pot odds & bet math", "Required equity to call, break-even bluff frequency, minimum defence frequency and outs to equity."),
    DrillInfo("outs", "Counting outs", "Count the cards that complete a straight or flush (or better) for you."),
    DrillInfo("showdown", "Read the showdown", "Who wins? Spot the best five-card hand fast: kickers, counterfeits and board plays included."),
)

fun drillInfo(k: DrillKind) = drillInfos[k.ordinal]

class DrillQuestion {
    var kind = DrillKind.Preflop
    var prompt = ""
    var heroPos = ""; var openerPos = ""; var hand = ""
    var pct = 0.0
    var choices = listOf<Int>()
    var choiceLabels = listOf("Fold", "Call", "Raise")
    val weights = DoubleArray(3)
    var notes = listOf<String>()
    var hero = listOf<Int>(); var villain = listOf<Int>(); var board = listOf<Int>(); var outCards = listOf<Int>()
    val hands = mutableListOf<List<Int>>()
    val scores = mutableListOf<Int>()
    val names = mutableListOf<String>()
    var street = Street.Preflop
    var answer = 0.0
    var answerInt = 0
    var options = listOf<Int>()
    var explain = ""
}

class DrillResult {
    var correct = false
    var score = 0
    val explanation = mutableListOf<String>()
    var best = -1
}

private fun dealN(rng: Rng): MutableList<Int> {
    val d = fullDeck()
    shuffleVec(d, rng)
    return d
}

// Synthetic 6-max 100bb preflop view (used by the preflop drill).
fun makePreflopView(heroPos: String, openerPos: String, hole: IntArray, stackBB: Int = 100, bb: Int = 2): View {
    val n = 6
    val labels = positionLabels(n)
    fun seatOf(p: String) = labels.indexOf(p).let { if (it < 0) labels.size else it }
    val actionOrder = intArrayOf(3, 4, 5, 0, 1, 2)
    val heroSeat = seatOf(heroPos)
    val openerSeat = if (openerPos.isEmpty()) -1 else seatOf(openerPos)
    val stack = stackBB * bb
    val bets = sortedMapOf(1 to bb / 2, 2 to bb)
    val v = View()
    val sbE = LogEntry().apply { seat = 1; type = Act.SB; amount = bb / 2; to = bb / 2; blind = true }
    val bbE = LogEntry().apply { seat = 2; type = Act.BB; amount = bb; to = bb; blind = true }
    val log = mutableListOf(sbE, bbE)
    val folded = mutableSetOf<Int>()
    val openTo = lround(bb * (if (openerPos == "SB") 3.0 else 2.5)).toInt()
    for (s in actionOrder) {
        if (s == heroSeat) break
        val e = LogEntry()
        e.seat = s
        if (s == openerSeat) {
            val cur = bets[s] ?: 0
            e.type = Act.Raise
            e.to = openTo
            e.amount = openTo - cur
            e.toCall = bb - cur
            bets[s] = openTo
        } else {
            e.type = Act.Fold
            folded.add(s)
        }
        log.add(e)
    }
    v.log = log
    val currentBet = if (openerSeat >= 0) openTo else bb
    val heroBet = bets[heroSeat] ?: 0
    val potTotal = bets.values.sum()
    for (seat in 0 until n) {
        val b = bets[seat] ?: 0
        v.players.add(ViewPlayer(seat, "s$seat", labels[seat], stack - b, b, b, seat in folded, false, labels[seat], seat, stack))
    }
    v.street = Street.Preflop
    v.potTotal = potTotal
    v.currentBet = currentBet
    v.bb = bb
    v.sb = bb / 2
    v.numPlayers = n
    v.raiseCount = if (openerSeat >= 0) 1 else 0
    v.me = v.players[heroSeat]
    v.hole = hole.copyOf()
    v.legal = Legal().apply {
        seat = heroSeat
        toCall = currentBet - heroBet
        canCheck = currentBet == heroBet
        canCall = currentBet > heroBet
        canRaise = true
        minTo = currentBet * 2
        maxTo = stack
        this.currentBet = currentBet
        pot = potTotal
        myBet = heroBet
        this.stack = stack - heroBet
    }
    return v
}

private fun holeNear(rng: Rng, width: Double): IntArray {
    for (t in 0 until 200) {
        val d = dealN(rng)
        val h = intArrayOf(maxOf(d[0], d[1]), minOf(d[0], d[1]))
        val p = R.percentile[classOf(h[0], h[1])]
        if (rng.next() < 0.3 || (p > width * 0.45 && p < width * 2.2)) return h
    }
    val d = dealN(rng)
    return intArrayOf(maxOf(d[0], d[1]), minOf(d[0], d[1]))
}

private fun genPreflop(rng: Rng): DrillQuestion {
    val q = DrillQuestion()
    q.kind = DrillKind.Preflop
    val vsOpen = rng.next() < 0.5
    if (!vsOpen) {
        q.heroPos = listOf("LJ", "HJ", "CO", "BTN", "SB")[rng.below(5)]
    } else {
        val order = listOf("LJ", "HJ", "CO", "BTN", "SB", "BB")
        val oi = rng.below(5)
        q.openerPos = order[oi]
        q.heroPos = order[oi + 1 + rng.below(5 - oi)]
    }
    val width = if (vsOpen) rfiWidth(q.openerPos) * 0.6 else rfiWidth(q.heroPos)
    val hole = holeNear(rng, width)
    val v = makePreflopView(q.heroPos, q.openerPos, hole)
    val r2 = Rng(rng.nextU64())
    val st = preflopStrategy(v, null, coachProfile, r2, 400)
    for (o in st.options) {
        val idx = if (o.type == Act.Fold) 0 else if (o.type == Act.Call || o.type == Act.Check) 1 else 2
        q.weights[idx] += o.w
    }
    q.hero = listOf(hole[0], hole[1])
    val cls = classOf(hole[0], hole[1])
    q.hand = R.classes[cls].name
    q.pct = R.percentile[cls].toDouble()
    q.notes = st.notes.toList()
    if (vsOpen) {
        q.choices = listOf(0, 1, 2)
        q.choiceLabels = listOf("Fold", "Call", "3-Bet")
        q.prompt = q.openerPos + " opens to 2.5bb. You are in the " + q.heroPos + " with"
    } else {
        q.choices = listOf(0, 2)
        q.prompt = "Folded to you in the " + q.heroPos + ". You hold"
    }
    return q
}

private fun genEquity(rng: Rng): DrillQuestion {
    val q = DrillQuestion()
    q.kind = DrillKind.Equity
    val d = dealN(rng)
    q.street = listOf(Street.Preflop, Street.Preflop, Street.Flop, Street.Flop, Street.Turn)[rng.below(5)]
    val nb = boardCardsAt(q.street)
    q.hero = listOf(d[0], d[1])
    q.villain = listOf(d[2], d[3])
    q.board = d.subList(4, 4 + nb).toList()
    val eq = knownEquity(listOf(intArrayOf(d[0], d[1]), intArrayOf(d[2], d[3])), q.board, 40000, rng)
    q.answer = eq[0]
    q.prompt = "What is your equity (win% + half of ties) " + (if (nb != 0) "on this " + streetName(q.street) else "preflop") + "?"
    return q
}

private fun genPotOdds(rng: Rng): DrillQuestion {
    val q = DrillQuestion()
    q.kind = DrillKind.PotOdds
    val pots = intArrayOf(20, 30, 40, 50, 60, 80, 100, 120, 150, 200)
    val fracs = doubleArrayOf(0.25, 0.33, 0.5, 0.66, 0.75, 1.0, 1.5)
    val p = pots[rng.below(10)]
    val b = lround(p * fracs[rng.below(7)]).toInt()
    val type = rng.below(4)
    val ex = StringBuilder()
    if (type == 0) {
        q.prompt = "The pot is $p. Villain bets $b. What equity do you need to call?"
        q.answer = b.toDouble() / (p + 2 * b)
        ex.append("You call $b to win ${p + b} (pot plus bet): $b / ($p + $b + $b) = ${fmtPct(q.answer)}.")
    } else if (type == 1) {
        q.prompt = "You bluff $b into a pot of $p. How often must villain fold for the bluff to break even?"
        q.answer = b.toDouble() / (p + b)
        ex.append("Risk $b to win $p: $b / ($p + $b) = ${fmtPct(q.answer)}.")
    } else if (type == 2) {
        q.prompt = "Villain bets $b into $p. What is your minimum defence frequency so their bluffs don't auto-profit?"
        q.answer = p.toDouble() / (p + b)
        ex.append("MDF = pot / (pot + bet) = $p / ${p + b} = ${fmtPct(q.answer)}.")
    } else {
        val outsOpts = intArrayOf(4, 6, 8, 9, 12, 15)
        val outs = outsOpts[rng.below(6)]
        val two = rng.next() < 0.5
        q.prompt = "On the " + (if (two) "flop (two cards to come, all-in)" else "turn (one card to come)") + " you have " + outs + " outs. Roughly what is your equity?"
        q.answer = outsToEquity(outs, if (two) 2 else 1, if (two) 47 else 46)
        val m = if (two) 4 else 2
        ex.append("Rule of $m: $outs x $m = ${outs * m}%. Exact: ${fixed(q.answer * 100, 1)}%.")
    }
    q.explain = ex.toString()
    val correct = lround(q.answer * 100).toInt()
    val opts = mutableListOf(correct)
    val deltas = mutableListOf(-20, -12, -8, 8, 12, 20, 25, -25)
    shuffleVec(deltas, rng)
    for (dl in deltas) {
        if (opts.size >= 4) break
        val v = correct + dl
        if (v > 2 && v < 98 && v !in opts) opts.add(v)
    }
    shuffleVec(opts, rng)
    q.options = opts
    q.answerInt = correct
    return q
}

private fun genOuts(rng: Rng): DrillQuestion {
    val q = DrillQuestion()
    q.kind = DrillKind.Outs
    for (t in 0 until 4000) {
        val d = dealN(rng)
        val hole = listOf(d[0], d[1])
        val board = d.subList(2, 2 + (if (rng.next() < 0.6) 3 else 4)).toList()
        val o = countOuts(hole, board)
        if (o.drawOuts >= 3 && categoryOf(evaluate(hole + board)) < STRAIGHT) {
            q.hero = hole
            q.board = board
            q.answerInt = o.drawOuts
            q.outCards = o.cards.toList()
            q.prompt = "How many outs do you have to make a straight or flush (or better)?"
            return q
        }
    }
    return q
}

private fun genShowdown(rng: Rng): DrillQuestion {
    val q = DrillQuestion()
    q.kind = DrillKind.Showdown
    val d = dealN(rng)
    val np = if (rng.next() < 0.5) 2 else 3
    for (i in 0 until np) q.hands.add(listOf(d[i * 2], d[i * 2 + 1]))
    q.board = d.subList(np * 2, np * 2 + 5).toList()
    var best = -1
    for (h in q.hands) {
        val s = evaluate(h + q.board)
        q.scores.add(s)
        q.names.add(describeScore(s))
        best = maxOf(best, s)
    }
    var winners = 0
    var idx = -1
    for (i in 0 until np) if (q.scores[i] == best) {
        winners++
        idx = i
    }
    q.answerInt = if (winners > 1) -1 else idx
    q.prompt = "Who wins at showdown?"
    return q
}

fun generateDrill(kind: DrillKind, rng: Rng): DrillQuestion = when (kind) {
    DrillKind.Preflop -> genPreflop(rng)
    DrillKind.Equity -> genEquity(rng)
    DrillKind.PotOdds -> genPotOdds(rng)
    DrillKind.Outs -> genOuts(rng)
    DrillKind.Showdown -> genShowdown(rng)
}

fun gradeDrill(q: DrillQuestion, answer: Int): DrillResult {
    val r = DrillResult()
    when (q.kind) {
        DrillKind.Preflop -> {
            var best = 0
            for (i in 0 until 3) if (q.weights[i] > q.weights[best]) best = i
            val w = q.weights[answer.coerceIn(0, 2)]
            r.best = best
            r.correct = w >= 0.3 || answer == best
            r.score = lround(minOf(1.0, w / maxOf(0.01, q.weights[best])) * 100).toInt()
            val strength = if (q.pct <= 0.5) "top " + fmtPct(q.pct) else "bottom " + fmtPct(1 - q.pct + 1.0 / 1326)
            r.explanation.add(q.hand + " is in the " + strength + " of starting hands.")
            r.explanation.addAll(q.notes)
            var mix = "Strategy:"
            var mixed = 0
            for (i in 0 until 3) if (q.weights[i] > 0.02) {
                mix += " " + q.choiceLabels[i] + " " + fmtPct(q.weights[i])
                if (q.weights[i] > 0.15) mixed++
            }
            r.explanation.add(mix + (if (mixed > 1) " (a mixed spot: either is fine)." else "."))
        }
        DrillKind.Equity -> {
            val err = abs(answer / 100.0 - q.answer) * 100
            r.score = maxOf(0, lround(100 - err * 4).toInt())
            r.correct = err <= 7
            r.explanation.add("Actual equity: " + fixed(q.answer * 100, 1) + "% (you said " + answer + "%). Off by " + fixed(err, 1) + " points.")
            if (q.board.isNotEmpty()) {
                val a = analyzeHand(q.hero, q.board)
                val outs = countOuts(q.hero, q.board, q.villain)
                r.explanation.add("You have " + a.name + (if (a.detail.isEmpty()) "" else " (" + a.detail + ")") +
                    (if (outs.drawOuts != 0) " with " + outs.drawOuts + " draw outs" else "") + ".")
            } else
                r.explanation.add("Benchmarks: pair vs two overcards is about 55/45, a dominated hand (AK vs AQ) about 70/30, pair vs smaller pair about 80/20.")
        }
        DrillKind.PotOdds -> {
            r.correct = answer == q.answerInt
            r.score = if (r.correct) 100 else 0
            r.explanation.add(q.explain)
        }
        DrillKind.Outs -> {
            r.correct = answer == q.answerInt
            r.score = if (r.correct) 100 else maxOf(0, 100 - abs(answer - q.answerInt) * 25)
            r.explanation.add(q.answerInt.toString() + " outs. Rule of 2/4: about " + (q.answerInt * (if (q.board.size == 3) 4 else 2)) + "% to hit" +
                (if (q.board.size == 3) " by the river (two cards)." else " on the river."))
        }
        DrillKind.Showdown -> {
            r.correct = answer == q.answerInt
            r.score = if (r.correct) 100 else 0
            val best = q.scores.max()
            for (i in q.hands.indices)
                r.explanation.add("Player " + (i + 1) + ": " + q.names[i] + (if (q.scores[i] == best) "  <- best" else ""))
        }
    }
    return r
}
