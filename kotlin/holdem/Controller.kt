package holdem

import java.util.TreeMap

// Game loop: deals hands, asks bots for decisions on human-like timers, waits for the hero,
// runs the coach, records history/stats and handles cash rebuys or tournament blinds.
const val HERO_ID = "hero"

class BotSeat(val profileKey: String, val name: String, val color: Int) {
    val memory = BotMemory()
}

class ChatBubble(val text: String, val until: Double)

class GameOver(val active: Boolean = false, val won: Boolean = false, val place: Int = 0, val of: Int = 0)

class GameState {
    var awaitingHero = false
    var spot: Spot? = null
    var thinkingSeat = -1
    var thinkFrom = 0.0; var thinkUntil = 0.0
    val flashes = TreeMap<Int, String>()
    val chats = TreeMap<Int, ChatBubble>()
    var revealCount = 5
    val allInEquity = TreeMap<Int, Double>()
    var lastGrade: Grade? = null
    var handOver = false; var heroBusted = false; var levelUp = false
    var gameOver = GameOver()
    var level = 0; var handsThisGame = 0
    val log = mutableListOf<String>()
}

class PokerData(val files: PokerFiles) {
    var settings = Settings()
    val progress = Progress(files)
    val history = HistoryStore(files)
    val stats = StatsBook()

    fun load() {
        settings = Settings.fromJson(files.load("settings"))
        progress.load()
        history.load()
        statsFromJson(stats, files.load("stats"))
    }

    fun saveSettings() = files.save("settings", settings.toJson())
    fun saveStats() = files.save("stats", statsToJson(stats))
}

class GameController(val data: PokerData, private val rng: Rng = Rng.fromEntropy(), private val clock: () -> Long = { System.currentTimeMillis() }) {
    val settings get() = data.settings
    var table: Table? = null
    var tracker: RangeTracker? = null
    val bots = TreeMap<Int, BotSeat>()
    var st = GameState()
    val heroSeat = 0
    var startingStack = 200
    var paused = false
    var now = 0.0
        private set

    private class Event(var at: Double, val gen: Long, val fn: () -> Unit)

    private val events = mutableListOf<Event>()
    private var gen = 0L
    private var record = HandRecord()
    private var endingHandId = -1
    private var endingHand: Hand? = null

    private fun schedule(delayMs: Double, fn: () -> Unit) {
        events.add(Event(now + maxOf(0.0, delayMs), gen, fn))
    }

    private fun speed(ms: Double) = ms * settings.speedFactor()
    private fun gap(ms: Double) = maxOf(speed(ms), settings.minBotGapMs())

    // Call every frame.
    fun update(nowMs: Double) {
        now = nowMs
        st.chats.entries.removeIf { it.value.until < now }
        if (paused) {
            for (e in events) e.at += 16
            return
        }
        val due = events.filter { it.at <= now }
        events.removeAll(due)
        for (e in due.filter { it.gen == gen }.sortedBy { it.at }) e.fn()
    }

    fun togglePause() { paused = !paused }

    fun newGame() {
        gen++
        events.clear()
        val nOpp = settings.numOpponents.coerceIn(1, 8)
        val bb = settings.bigBlind
        val t = Table(nOpp + 1, bb / 2, bb, 0, Rng(rng.nextU64()))
        table = t
        tracker = null
        startingStack = settings.startingStackBB * bb
        t.sit(heroSeat, HERO_ID, settings.heroName.ifEmpty { "You" }, startingStack, true)
        val seats = if (settings.lineup == "custom") settings.customSeats else lineup(settings.lineup).seats
        val names = botNames.toMutableList()
        shuffleVec(names, rng)
        bots.clear()
        for (i in 0 until nOpp) {
            val key = seats[i % seats.size]
            val nm = names[i % names.size]
            val seat = i + 1
            t.sit(seat, "bot:" + nm.name + ":" + key, nm.name, startingStack)
            bots[seat] = BotSeat(key, nm.name, nm.color)
        }
        st = GameState()
        endingHand = null
        endingHandId = -1
        if (settings.mode == "tournament") applyLevel(0)
        data.progress.sessions++
        chat(1 + rng.below(nOpp), randomChat("greet", rng))
        schedule(400.0) { deal() }
    }

    private fun applyLevel(level: Int) {
        val lv = blindLevels[minOf(level, blindLevels.size - 1)]
        val unit = settings.bigBlind / 2
        table!!.setBlinds(lv[0] * unit, lv[1] * unit, lv[2] * unit)
        st.level = level
    }

    fun deal() {
        val t = table ?: return
        if (paused) return
        if (t.hasHand && !t.hand.finished) return
        st.handOver = false
        st.flashes.clear()
        st.allInEquity.clear()
        st.revealCount = 5
        val hero = t.seats[heroSeat]
        if (settings.mode == "cash") {
            for (s in 0 until t.numSeats) {
                val p = t.seats[s]
                if (!p.occupied || p.isHero) continue
                if (p.stack < startingStack / 4) {
                    p.stack = startingStack
                    p.sittingOut = false
                }
            }
            if (hero.stack <= 0) {
                if (settings.autoRebuy) hero.stack = startingStack
                else {
                    st.heroBusted = true
                    return
                }
            }
        } else {
            var alive = 0
            var total = 0
            for (p in t.seats) {
                if (!p.occupied) continue
                total++
                if (p.stack <= 0) p.sittingOut = true else alive++
            }
            if (hero.stack <= 0) {
                st.gameOver = GameOver(true, false, alive + 1, total)
                return
            }
            if (alive == 1) {
                st.gameOver = GameOver(true, true, 1, total)
                return
            }
            val level = st.handsThisGame / maxOf(1, settings.levelHands)
            st.levelUp = level != st.level
            if (st.levelUp) applyLevel(level)
        }
        st.heroBusted = false
        val h = t.startHand()
        st.handsThisGame++
        tracker = RangeTracker(h, data.stats)

        val time = clock()
        record = HandRecord()
        record.id = "${System.nanoTime()}-${h.id}"
        record.handNo = h.id
        record.time = time
        record.sb = h.sb
        record.bb = h.bb
        record.ante = h.ante
        record.buttonSeat = h.buttonSeat
        record.heroSeat = heroSeat
        for (s in h.order) {
            val p = h.p(s)
            val rp = RecPlayer()
            rp.seat = s
            rp.id = p.id
            rp.name = p.name
            rp.position = p.position
            rp.startStack = p.startStack
            rp.hole = p.hole.copyOf()
            bots[s]?.let {
                rp.profile = it.profileKey
                rp.color = it.color
            }
            record.players.add(rp)
        }
        record.steps.add(snapshot(t, "Blinds posted"))
        st.log.clear()
        st.log.add("Hand #" + h.id + " - blinds " + h.sb + "/" + h.bb + (if (h.ante != 0) " ante " + h.ante else ""))
        next()
    }

    private fun next() {
        val t = table!!
        if (t.hand.finished) {
            handEnd()
            return
        }
        val seat = t.hand.actor
        if (seat == heroSeat) {
            st.thinkingSeat = -1
            st.awaitingHero = true
            st.spot = analyzeSpot(t, seat, tracker!!, rng)
            return
        }
        val bot = bots.getValue(seat)
        st.thinkingSeat = seat
        st.awaitingHero = false
        val d = decideBot(t, seat, profile(bot.profileKey), bot.memory, tracker!!, rng)
        val handId = t.hand.id
        val delay = gap(d.thinkMs.toDouble())
        st.thinkFrom = now
        st.thinkUntil = now + delay
        schedule(delay) { applyBot(handId, seat, d) }
    }

    private fun applyBot(handId: Int, seat: Int, d: Decision) {
        val t = table!!
        if (!t.hasHand || t.hand.id != handId || t.hand.finished || t.hand.actor != seat) return
        if (d.chat.isNotEmpty()) chat(seat, d.chat)
        apply(seat, d.action)
    }

    fun heroAct(a: Action): Boolean {
        val spot = st.spot
        if (!st.awaitingHero || paused || spot == null) return false
        st.awaitingHero = false
        val g = gradeDecision(spot, a)
        data.progress.recordDecision(g)
        val rd = RecDecision()
        rd.step = record.steps.size
        rd.street = g.street
        rd.grade = g.grade
        rd.heroLabel = g.heroLabel
        rd.bestLabel = g.bestLabel
        rd.hasEvLoss = g.hasEvLoss
        rd.evLossBB = g.evLossBB
        rd.lines = g.lines.toList()
        rd.tags = g.tags.toList()
        record.decisions.add(rd)
        st.lastGrade = g
        st.spot = null
        apply(heroSeat, a)
        return true
    }

    private fun apply(seat: Int, a: Action) {
        val t = table!!
        val prevStreet = t.hand.street
        val before = buildView(t, seat)
        val e = t.act(a)
        tracker!!.observe(e, t.hand)
        val label = if (e.allIn && e.type != Act.Fold && e.type != Act.Check) "All-in " + e.to
        else actionLabel(e.type, if (e.type == Act.Call) e.amount else e.to, before)
        st.flashes[seat] = label
        val name = t.hand.p(seat).name
        st.log.add("$name: $label")
        val snap = snapshot(t, "$name: $label", seat)
        snap.actStreet = streetIndex(prevStreet)
        snap.added = e.amount
        record.steps.add(snap)
        st.thinkingSeat = -1
        if (!t.hand.finished && t.hand.street != prevStreet) {
            st.flashes.clear()
            val s = streetName(t.hand.street).replaceFirstChar { it.uppercaseChar() }
            st.log.add(s + ": " + cardsPretty(t.hand.board))
            schedule(gap(900.0)) { next() }
            return
        }
        if (t.hand.finished) handEnd() else next()
    }

    private fun handEnd() {
        val h = table!!.hand
        if (endingHandId == h.id && endingHand === h) return
        endingHand = h
        endingHandId = h.id
        st.awaitingHero = false
        st.thinkingSeat = -1
        if (h.runoutFrom in 0..4 && !h.results.uncontested) {
            val hands = h.results.showdown.map { it.hole }
            val seats = h.results.showdown.map { it.seat }
            val b = h.board.subList(0, h.runoutFrom).toList()
            val eqs = knownEquity(hands, b, 8000, rng)
            st.allInEquity.clear()
            for (i in seats.indices) st.allInEquity[seats[i]] = eqs[i]
            st.revealCount = h.runoutFrom
            schedule(gap(1300.0)) { runoutStep() }
            return
        }
        settle()
    }

    private fun runoutStep() {
        st.revealCount = if (st.revealCount == 0) 3 else st.revealCount + 1
        if (st.revealCount >= 5) {
            st.revealCount = 5
            schedule(gap(800.0)) { settle() }
        } else schedule(gap(1200.0)) { runoutStep() }
    }

    private fun settle() {
        val t = table!!
        val h = t.hand
        st.revealCount = 5
        data.stats.recordHand(h)
        data.saveStats()
        val res = h.results
        for ((seat, amt) in res.winnings) {
            val hp = h.p(seat)
            var desc = ""
            if (!res.uncontested) for (sd in res.showdown) if (sd.seat == seat) desc = " with " + sd.handName
            st.log.add((if (hp.id == HERO_ID) "You win " else hp.name + " wins ") + amt + desc)
        }
        for ((seat, bot) in bots) {
            val hp = h.p(seat)
            if (!hp.inHand) continue
            val prof = profile(bot.profileKey)
            val netBB = hp.net.toDouble() / h.bb
            val eq = st.allInEquity[seat]
            val badBeat = eq != null && eq >= 0.65 && hp.net < 0
            bot.memory.afterHand(netBB, badBeat, prof)
            if (badBeat && rng.next() < 0.7) chat(seat, randomChat("badBeat", rng))
            else if (netBB > 40 && rng.next() < prof.chat * 3) chat(seat, randomChat("winBig", rng))
            else if (netBB < -40 && rng.next() < prof.chat * 2) chat(seat, randomChat("loseBig", rng))
        }
        val hero = h.p(heroSeat)
        if (hero.inHand) {
            val hs = HandSummary()
            hs.id = h.id
            hs.t = record.time
            hs.netBB = hero.net.toDouble() / h.bb
            hs.position = hero.position
            hs.c1 = hero.hole[0]
            hs.c2 = hero.hole[1]
            for (e in h.log) if (e.seat == heroSeat && e.street == Street.Preflop && (e.type == Act.Call || e.type == Act.Raise)) hs.vpip = true
            if (!res.uncontested) for (sd in res.showdown) if (sd.seat == heroSeat) hs.showdown = true
            data.progress.recordHand(hs)
            data.progress.save()
        }
        record.board = h.board.toList()
        record.uncontested = res.uncontested
        record.winnings.putAll(res.winnings)
        for (s in h.order) record.nets[s] = h.p(s).net
        for (sd in res.showdown) record.showdownNames[sd.seat] = sd.handName
        val fin = snapshot(t, "Result")
        fin.result = true
        record.steps.add(fin)
        data.history.add(record)
        st.handOver = true
        if (settings.autoDeal)
            schedule(maxOf(speed(if (res.uncontested) 2000.0 else 4500.0), settings.minBotGapMs() * 2) + (if (settings.speed == "instant") 300 else 0)) { deal() }
    }

    private fun chat(seat: Int, text: String) {
        if (text.isEmpty()) return
        st.chats[seat] = ChatBubble(text, now + 3800)
    }

    fun rebuyHero() {
        val t = table ?: return
        if (t.seats[heroSeat].stack <= 0) t.seats[heroSeat].stack = startingStack
        st.heroBusted = false
        deal()
    }
}
