import holdem.*
import java.io.File
import java.util.Locale
import kotlin.io.path.createTempDirectory
import kotlin.math.abs
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertTrue

class HoldemTest {
    private fun ev(s: String) = evaluate(parseCards(s))
    private fun c(s: String) = parseCards(s)[0]
    private fun totalChips(t: Table) = t.seats.sumOf { if (it.occupied) it.stack else 0 }
    private fun makeTable(n: Int, stacks: List<Int>, seed: Long): Table {
        val t = Table(n, 1, 2, 0, Rng(seed))
        for (i in 0 until n) t.sit(i, "p$i", "P$i", stacks.getOrElse(i) { 200 })
        return t
    }
    private fun rig(h: Hand, cards: String) { h.deck.addAll(h.deckPos, parseCards(cards)) }
    private fun setHole(h: Hand, seat: Int, cards: String) {
        val cs = parseCards(cards)
        h.p(seat).hole[0] = cs[0]
        h.p(seat).hole[1] = cs[1]
    }

    // Every five-card hand, counted by category, against the known totals.
    @Test fun evaluatorExhaustiveCategoryCounts() {
        val counts = LongArray(9)
        val h = IntArray(5)
        for (a in 0 until 52) for (b in a + 1 until 52) for (c in b + 1 until 52) for (d in c + 1 until 52) for (e in d + 1 until 52) {
            h[0] = a; h[1] = b; h[2] = c; h[3] = d; h[4] = e
            counts[categoryOf(evaluate(h, 5))]++
        }
        assertEquals(listOf(1302540L, 1098240, 123552, 54912, 10200, 5108, 3744, 624, 40), counts.toList())
    }

    @Test fun evaluatorComparisons() {
        assertTrue(ev("As Ks Qs Js Ts 2c 3d") > ev("9s Ks Qs Js Ts 2c 3d"))
        assertTrue(ev("Ah 2d 3c 4s 5h 9c Kd") < ev("2d 3c 4s 5h 6h 9c Kd"))
        assertTrue(ev("Ah Ad Kc Ks 2h 2d Qc") > ev("Ah Ad Kc Ks 2h 2d Jc"))
        assertEquals(ev("7h 7d 7c 8s 8h 8d 2c"), ev("8s 8h 8d 7h 7d 2c 3c"))
        assertEquals("Royal Flush", describeScore(ev("Ts Js Qs Ks As")))
        assertEquals("Straight, Five high", describeScore(ev("Ah 2d 3c 4s 5h")))
    }

    @Test fun rangesRankingAndParsing() {
        assertEquals(169, R.ranking.size)
        assertTrue(abs(R.percentile[R.ranking[168]] - 1f) < 1e-5)
        assertEquals(13, parseRange("22+").count { it })
        assertEquals(12, parseRange("A2s+").count { it })
        assertEquals(4, parseRange("A5s-A2s").count { it })
        assertEquals(2, parseRange("AK").count { it })
        assertTrue(rfiWidth("UTG") < rfiWidth("HJ") && rfiWidth("HJ") < rfiWidth("CO") && rfiWidth("CO") < rfiWidth("BTN"))
    }

    // Exact enumeration of the flop, turn and river for two known hands, compared with the engine.
    @Test fun equityMatchesEnumeration() {
        val rng = Rng(1)
        val e = knownEquity(listOf(intArrayOf(c("As"), c("Ks")), intArrayOf(c("Qh"), c("Qd"))), emptyList(), 40000, rng)
        assertTrue(abs(e[0] - 0.46) < 0.02)
        val r = calcEquity(intArrayOf(c("As"), c("Ad")), emptyList(), listOf(Opponent()), 20000, rng)
        assertTrue(abs(r.equity - 0.852) < 0.015)
        val a = intArrayOf(c("Ah"), c("Kh"))
        val b = intArrayOf(c("7c"), c("7d"))
        val board = parseCards("Kd 7h 2h")
        val live = (0 until 52).filter { it !in a && it !in b && it !in board }
        var share = 0.0
        var n = 0
        for (i in live.indices) for (j in i + 1 until live.size) {
            val sa = evaluate(a.toList() + board + live[i] + live[j])
            val sb = evaluate(b.toList() + board + live[i] + live[j])
            share += if (sa > sb) 1.0 else if (sa == sb) 0.5 else 0.0
            n++
        }
        val exact = knownEquity(listOf(a, b), board, 1000, rng)
        assertEquals(share / n, exact[0], 1e-12)
    }

    @Test fun handAnalysisDraws() {
        val a = analyzeHand(parseCards("9c 8c"), parseCards("Tc Jh 2c"))
        assertTrue(a.draws.flushDraw && a.draws.oesd)
        assertEquals(15, a.outs.drawOuts)
        assertEquals("top pair, top kicker", analyzeHand(parseCards("Ah Kh"), parseCards("Kd 7h 2h")).detail)
        assertEquals("overpair", analyzeHand(parseCards("Qs Qd"), parseCards("Jd 7h 2c")).detail)
    }

    @Test fun tableBlindsAndPositions() {
        val t = makeTable(6, emptyList(), 1)
        t.buttonSeat = 5
        val h = t.startHand()
        assertEquals(0, h.buttonSeat)
        assertEquals(1, h.p(1).bet)
        assertEquals(2, h.p(2).bet)
        assertEquals(3, h.actor)
        assertEquals("LJ", h.p(3).position)
    }

    @Test fun tableHeadsUpOrder() {
        val t = makeTable(2, emptyList(), 1)
        t.buttonSeat = 1
        val h = t.startHand()
        assertEquals(0, h.actor)
        t.act(Action(Act.Call))
        assertEquals(1, h.actor)
        t.act(Action(Act.Check))
        assertEquals(Street.Flop, h.street)
        assertEquals(1, t.hand.actor)
    }

    @Test fun incompleteRaiseDoesNotReopen() {
        val t = makeTable(3, listOf(200, 200, 31), 1)
        t.buttonSeat = 2
        t.startHand()
        t.act(Action(Act.Raise, 3))
        assertEquals(4, t.hand.p(0).bet)
        t.act(Action(Act.Raise, 24))
        assertEquals(20, t.hand.minRaise)
        t.act(Action(Act.AllIn))
        assertEquals(31, t.hand.currentBet)
        assertTrue(t.legal().canRaise)
        t.act(Action(Act.Call))
        assertTrue(!t.legal().canRaise)
        t.act(Action(Act.Call))
        assertEquals(Street.Flop, t.hand.street)
    }

    @Test fun sidePots() {
        val t = makeTable(3, listOf(50, 100, 200), 7)
        t.buttonSeat = 2
        val h = t.startHand()
        setHole(h, 0, "As Ad")
        setHole(h, 1, "Ks Kd")
        setHole(h, 2, "6c 2d")
        rig(h, "3h 9c Th 4s 5c Jd 2h 8s")
        t.act(Action(Act.AllIn))
        t.act(Action(Act.AllIn))
        t.act(Action(Act.Call))
        assertTrue(t.hand.finished)
        assertEquals(2, t.hand.results.pots.size)
        assertEquals(150, t.hand.results.pots[0].amount)
        assertEquals(listOf(150, 100, 100), t.seats.map { it.stack })
    }

    @Test fun randomPlayConservesChips() {
        val rng = Rng(42)
        val t = makeTable(6, emptyList(), 3)
        repeat(3000) {
            for (p in t.seats) if (p.stack == 0) p.stack = 200
            val before = totalChips(t)
            t.startHand()
            var guard = 0
            while (!t.hand.finished) {
                val l = t.legal()
                val r = rng.next()
                val a = if (r < 0.15 && l.toCall > 0) Action(Act.Fold)
                else if (r < 0.65) Action(if (l.toCall > 0) Act.Call else Act.Check)
                else if (r < 0.95 && (l.canBet || l.canRaise)) Action(Act.Raise, l.minTo + rng.below(l.maxTo - l.minTo + 1))
                else Action(Act.AllIn)
                t.act(a)
                if (++guard > 200) break
            }
            assertTrue(guard <= 200)
            assertEquals(before, totalChips(t))
            if (!t.hand.results.uncontested) assertEquals(5, t.hand.board.size)
        }
    }

    @Test fun rangeTrackerNarrowsRaiser() {
        val t = makeTable(6, emptyList(), 3)
        val h = t.startHand()
        val tr = RangeTracker(h, StatsBook())
        val seat = h.actor
        tr.observe(t.act(Action(Act.Raise, 5)), t.hand)
        val w = tr.width(seat)
        assertTrue(w < 0.35 && w > 0.03)
        assertTrue(tr.range(seat)[comboIndex(c("As"), c("Ah"))] > 0.9f)
        assertTrue(tr.range(seat)[comboIndex(c("7c"), c("2d"))] < 0.05f)
    }

    @Test fun botsPlayLegallyEveryProfile() {
        val rng = Rng(11)
        val keys = profileKeys
        val t = Table(keys.size, 1, 2, 0, Rng(12))
        keys.forEachIndexed { i, k -> t.sit(i, k, k, 200) }
        val stats = StatsBook()
        val mem = List(keys.size) { BotMemory() }
        repeat(200) {
            for (p in t.seats) if (p.stack < 50) p.stack = 200
            val h = t.startHand()
            val tr = RangeTracker(h, stats)
            var guard = 0
            while (!t.hand.finished) {
                val seat = t.hand.actor
                val l = t.legal()
                val d = decideBot(t, seat, profile(keys[seat]), mem[seat], tr, rng, 0.4)
                if (d.action.type == Act.Check) assertEquals(0, l.toCall)
                if (d.action.type == Act.Bet || d.action.type == Act.Raise) assertTrue(d.action.amount in l.minTo..l.maxTo)
                assertTrue(d.thinkMs in 200..9000)
                tr.observe(t.act(d.action), t.hand)
                if (++guard > 300) break
            }
            stats.recordHand(t.hand)
        }
        assertTrue(stats.raw("station", "vpip").pct!! > stats.raw("nit", "vpip").pct!!)
    }

    @Test fun coachGradesFoldingTheNutsBadly() {
        val t = Table(2, 1, 2, 0, Rng(5))
        t.sit(0, "hero", "Hero", 200, true)
        t.sit(1, "v", "V", 200)
        t.buttonSeat = 1
        val h = t.startHand()
        val tr = RangeTracker(h, StatsBook())
        setHole(h, 0, "Ah Kh")
        setHole(h, 1, "7c 2d")
        rig(h, "3c Qh Jh Th 4d 2s 5c 9s")
        tr.observe(t.act(Action(Act.Call)), t.hand)
        tr.observe(t.act(Action(Act.Check)), t.hand)
        tr.observe(t.act(Action(Act.Bet, 4)), t.hand)
        assertEquals(0, t.hand.actor)
        val spot = analyzeSpot(t, 0, tr, Rng(2))
        assertTrue(spot.equity > 0.97)
        val fold = gradeDecision(spot, Action(Act.Fold))
        assertTrue(fold.grade == GradeLevel.Mistake || fold.grade == GradeLevel.Blunder)
        val raise = gradeDecision(spot, Action(Act.Raise, 16))
        assertTrue(raise.grade == GradeLevel.Best || raise.grade == GradeLevel.Good)
        val adv = beginnerAdvice(spot)
        assertEquals(4, adv.level)
        assertEquals("Very strong", adv.strengthWord)
        assertTrue("Fold" !in adv.suggestion)
        assertTrue(adv.reasons.isNotEmpty())
        assertTrue("istake" in plainSummary(fold))
        assertTrue("move" in plainSummary(raise))
    }

    @Test fun coachFolds72oUtg() {
        val t = makeTable(6, emptyList(), 8)
        t.buttonSeat = 2
        val h = t.startHand()
        assertEquals(0, h.actor)
        setHole(h, 0, "7c 2d")
        val tr = RangeTracker(h, StatsBook())
        val spot = analyzeSpot(t, 0, tr, Rng(3))
        assertEquals(Act.Fold, spot.recommended.type)
        assertEquals(GradeLevel.Best, gradeDecision(spot, Action(Act.Fold)).grade)
        val adv = beginnerAdvice(spot)
        assertEquals(0, adv.level)
        assertTrue(adv.suggestion.startsWith("Fold"))
        val g = gradeDecision(spot, Action(Act.Raise, 5)).grade
        assertTrue(g == GradeLevel.Mistake || g == GradeLevel.Blunder || g == GradeLevel.Inaccuracy)
    }

    // Drill answers checked by separate counts: outs by trying every card, showdown winners by scoring each hand.
    @Test fun drillsGenerateAndGrade() {
        val rng = Rng(4)
        for (kind in DrillKind.entries) repeat(15) {
            val q = generateDrill(kind, rng)
            assertTrue(gradeDrill(q, if (q.kind == DrillKind.Equity) 50 else 0).explanation.isNotEmpty())
            when (kind) {
                DrillKind.Outs -> {
                    val used = q.hero + q.board
                    assertTrue(categoryOf(evaluate(used)) < STRAIGHT)
                    // A card counts when it gives you a straight or better that the board alone does not have.
                    val outs = (0 until 52).filter { it !in used }.count {
                        val mine = categoryOf(evaluate(used + it))
                        val board = if (q.board.size == 4) categoryOf(evaluate(q.board + it))
                            else if ((q.board + it).groupingBy { c -> c shr 2 }.eachCount().values.max() == 4) QUADS else HIGH_CARD
                        mine >= STRAIGHT && mine > board
                    }
                    assertEquals(outs, q.answerInt)
                    assertTrue(gradeDrill(q, q.answerInt).correct)
                }
                DrillKind.Showdown -> {
                    val scores = q.hands.map { evaluate(it + q.board) }
                    val best = scores.max()
                    val winners = scores.indices.filter { scores[it] == best }
                    assertEquals(if (winners.size > 1) -1 else winners[0], q.answerInt)
                }
                DrillKind.PotOdds -> {
                    assertTrue(q.answerInt in q.options)
                    assertTrue(gradeDrill(q, q.answerInt).correct)
                }
                else -> {}
            }
        }
    }

    @Test fun controllerCashAndTournamentGames() {
        val dir = createTempDirectory().toFile()
        val data = PokerData(PokerFiles(dir))
        data.settings.speed = "instant"
        val c = GameController(data, Rng(1))
        fun run(maxHands: Int, style: Int) {
            var now = 0.0
            val rng = Rng(9)
            var guard = 0
            while (c.table!!.handNumber < maxHands && !c.st.gameOver.active && ++guard < 200000) {
                now += 50
                c.update(now)
                if (c.st.awaitingHero) {
                    val l = c.table!!.legal()
                    val r = rng.next()
                    var a = Action(if (l.toCall > 0) Act.Call else Act.Check, 0)
                    if (style == 1 && r < 0.3 && (l.canBet || l.canRaise)) a = Action(Act.Raise, l.minTo)
                    if (style == 1 && r > 0.85 && l.toCall > 0) a = Action(Act.Fold, 0)
                    if (style == 2 && l.toCall > 0) a = Action(Act.Fold, 0)
                    assertTrue(c.heroAct(a))
                }
            }
            assertTrue(guard < 200000)
        }
        c.newGame()
        run(40, 1)
        assertTrue(c.table!!.handNumber >= 40)
        assertTrue(data.history.hands.isNotEmpty())
        assertTrue(data.progress.totals().decisions > 0)
        val reloaded = PokerData(PokerFiles(dir)).also { it.load() }
        assertEquals(data.history.hands.size, reloaded.history.hands.size)
        assertEquals(data.history.hands.last().steps.size, reloaded.history.hands.last().steps.size)
        assertEquals(data.history.hands.last().decisions.map { it.lines }, reloaded.history.hands.last().decisions.map { it.lines })
        assertEquals(data.stats.peek(HERO_ID).hands, reloaded.stats.peek(HERO_ID).hands)
        assertEquals(data.progress.totals().decisions, reloaded.progress.totals().decisions)

        data.settings.mode = "tournament"
        data.settings.levelHands = 2
        data.settings.numOpponents = 3
        data.settings.startingStackBB = 20
        c.newGame()
        run(400, 2)
        assertTrue(c.st.gameOver.active)
        assertTrue(c.st.level > 0)
        dir.deleteRecursively()
    }

    @Test fun settingsRoundTrip() {
        val s = Settings()
        s.set("numOpponents", 12)
        assertEquals(8, s.numOpponents)
        s.set("speed", "realistic")
        assertEquals("relaxed", s.speed)
        s.set("heroName", "Ann \"Q\" \\ é")
        assertEquals("Ann \"Q\" \\ é", Settings.fromJson(Json.parse(s.toJson().dump())).heroName)
        assertEquals(12, course.size)
    }

    // The same seeds give the same bot decisions, coach advice, drills and grades as the native engine.
    @Test fun matchesNativeEngine() {
        val old = Locale.getDefault()
        Locale.setDefault(Locale.ROOT)
        try {
            fun f9(x: Double) = String.format("%.9f", x)
            val seed = 1L
            val n = 6
            val t = Table(n, 1, 2, 0, Rng(seed))
            val rng = Rng(seed * 31 + 7)
            val stats = StatsBook()
            val mem = List(n) { BotMemory() }
            val lu = lineup("mixed")
            for (s in 0 until n) t.sit(s, "b$s", botNames[s].name, 200)
            val out = mutableListOf<String>()
            repeat(60) {
                for (s in 0 until n) if (t.seats[s].stack <= 0) t.seats[s].stack = 200
                val h = t.startHand()
                val tr = RangeTracker(h, stats)
                var seen = 0
                while (!t.hand.finished) {
                    val seat = t.hand.actor
                    val d = decideBot(t, seat, profile(lu.seats[seat]), mem[seat], tr, rng, 0.3)
                    if (seat == 0) {
                        val sp = analyzeSpot(t, seat, tr, Rng(t.hand.id * 1000L + t.hand.log.size), 400)
                        val g = gradeDecision(sp, d.action)
                        out.add("C ${sp.recommendedLabel}|${gradeLabel(g.grade)}|${if (g.hasEvLoss) 1 else 0}|${f9(g.evLoss)}|${f9(sp.equity)}|${plainSummary(g)}")
                    }
                    t.act(d.action)
                    while (seen < t.hand.log.size) tr.observe(t.hand.log[seen++], t.hand)
                    out.add("A ${t.hand.id} $seat ${d.action.type.ordinal} ${d.action.amount} ${d.thinkMs} ${d.chat}")
                }
                stats.recordHand(t.hand)
                for (s in t.hand.order) mem[s].afterHand(t.hand.p(s).net / 2.0, false, profile(lu.seats[s]))
            }
            val dr = Rng(seed + 99)
            for (i in 0 until 60) {
                val kd = DrillKind.entries[i % 5]
                val q = generateDrill(kd, dr)
                out.add("Q ${kd.ordinal} ${q.prompt}|${q.heroPos}|${q.openerPos}|${q.hand}|${f9(q.pct)}|${String.format("%.12f", q.answer)}|${q.answerInt}|${q.explain}")
                for (a in listOf(0, 1, 2, 30, 55, q.answerInt)) {
                    val r = gradeDrill(q, a)
                    out.add("G ${if (r.correct) 1 else 0} ${r.score} ${r.best}")
                }
            }
            assertEquals(1118, out.size)
            assertEquals(362047406, out.joinToString("\n").hashCode())
        } finally {
            Locale.setDefault(old)
        }
    }

    @Test fun pokerFilesLiveNextToTheNotebook() {
        val folder = createTempDirectory().toFile()
        val book = Notebook(File(folder, "practice.properties"))
        val lab = pokerData(book)
        lab.settings.set("numOpponents", 3)
        lab.saveSettings()
        assertTrue(File(folder, "poker/settings.json").isFile)
        folder.deleteRecursively()
    }
}
