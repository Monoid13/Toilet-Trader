package holdem

import java.io.File
import java.nio.file.Files
import java.nio.file.StandardCopyOption
import java.util.TreeMap
import java.util.TreeSet

// Saved data: settings, long-term progress, hand histories and HUD stats, as JSON files in one folder.
class PokerFiles(val folder: File?) {
    fun load(name: String): Json {
        val f = folder?.let { File(it, "$name.json") } ?: return Json.Null
        return if (f.isFile) Json.parse(f.readText()) else Json.Null
    }

    fun save(name: String, j: Json) {
        val dir = folder ?: return
        dir.mkdirs()
        val f = File(dir, "$name.json")
        val tmp = File(dir, "$name.json.tmp")
        tmp.writeText(j.dump())
        Files.move(tmp.toPath(), f.toPath(), StandardCopyOption.REPLACE_EXISTING)
    }

    fun clearAll() {
        for (n in listOf("settings", "progress", "history", "stats")) folder?.let { File(it, "$n.json").delete() }
    }
}

private val GRADE_KEYS = listOf("best", "good", "inaccuracy", "mistake", "blunder")
private val STREET_KEYS = listOf("preflop", "flop", "turn", "river")

// ---------- settings ----------
class Settings {
    var heroName = "You"
    var numOpponents = 5
    var lineup = "beginner"
    var customSeats = listOf("shark", "station", "tag", "lag", "nit", "maniac", "scared", "tag")
    var startingStackBB = 100
    var bigBlind = 2
    var mode = "cash" // cash | tournament
    var autoRebuy = true
    var levelHands = 10
    var speed = "normal" // relaxed | normal | fast (instant: tests only)
    var coachMode = "all" // all | mistakes | off
    var showHud = true; var showOppStats = false; var revealProfiles = false; var showAllCards = false; var fourColor = false
    var autoDeal = true; var allInEquity = true
    var revealInReview = true
    var beginnerMode = true
    var showSuggestion = true
    var seenWelcome = false

    fun speedFactor() = when (speed) {
        "instant" -> 0.04
        "fast" -> 0.45
        "relaxed" -> 1.5
        else -> 1.0
    }

    fun minBotGapMs() = when (speed) {
        "instant" -> 0.0
        "fast" -> 500.0
        "relaxed" -> 1600.0
        else -> 1000.0
    }

    fun toJson(): Json = Json.obj("heroName" to heroName, "numOpponents" to numOpponents, "lineup" to lineup, "customSeats" to customSeats,
        "startingStackBB" to startingStackBB, "bigBlind" to bigBlind, "mode" to mode, "autoRebuy" to autoRebuy, "levelHands" to levelHands,
        "speed" to speed, "coachMode" to coachMode, "showHud" to showHud, "showOppStats" to showOppStats, "revealProfiles" to revealProfiles,
        "showAllCards" to showAllCards, "fourColor" to fourColor, "autoDeal" to autoDeal, "allInEquity" to allInEquity,
        "revealInReview" to revealInReview, "beginnerMode" to beginnerMode, "showSuggestion" to showSuggestion, "seenWelcome" to seenWelcome)

    // Changes one setting by its key, as the settings screen does.
    fun set(key: String, value: Any) {
        val j = toJson() as Json.Obj
        j.fields[key] = Json.of(value)
        val s = fromJson(j)
        copyFrom(s)
    }

    private fun copyFrom(s: Settings) {
        heroName = s.heroName; numOpponents = s.numOpponents; lineup = s.lineup; customSeats = s.customSeats
        startingStackBB = s.startingStackBB; bigBlind = s.bigBlind; mode = s.mode; autoRebuy = s.autoRebuy; levelHands = s.levelHands
        speed = s.speed; coachMode = s.coachMode; showHud = s.showHud; showOppStats = s.showOppStats; revealProfiles = s.revealProfiles
        showAllCards = s.showAllCards; fourColor = s.fourColor; autoDeal = s.autoDeal; allInEquity = s.allInEquity
        revealInReview = s.revealInReview; beginnerMode = s.beginnerMode; showSuggestion = s.showSuggestion; seenWelcome = s.seenWelcome
    }

    companion object {
        fun fromJson(j: Json): Settings {
            val s = Settings()
            if (j !is Json.Obj) return s
            s.heroName = j["heroName"].str(s.heroName)
            s.numOpponents = j["numOpponents"].int(s.numOpponents).coerceIn(1, 8)
            s.lineup = j["lineup"].str(s.lineup)
            if (j["customSeats"].arr().size == 8) s.customSeats = j["customSeats"].arr().map { it.str("tag") }
            s.startingStackBB = j["startingStackBB"].int(s.startingStackBB).coerceIn(10, 500)
            s.bigBlind = maxOf(2, j["bigBlind"].int(s.bigBlind) / 2 * 2)
            s.mode = j["mode"].str(s.mode)
            s.autoRebuy = j["autoRebuy"].bool(s.autoRebuy)
            s.levelHands = j["levelHands"].int(s.levelHands).coerceIn(3, 50)
            s.speed = j["speed"].str(s.speed)
            if (s.speed == "realistic") s.speed = "relaxed"
            s.coachMode = j["coachMode"].str(s.coachMode)
            s.showHud = j["showHud"].bool(s.showHud)
            s.showOppStats = j["showOppStats"].bool(s.showOppStats)
            s.revealProfiles = j["revealProfiles"].bool(s.revealProfiles)
            s.showAllCards = j["showAllCards"].bool(s.showAllCards)
            s.fourColor = j["fourColor"].bool(s.fourColor)
            s.autoDeal = j["autoDeal"].bool(s.autoDeal)
            s.allInEquity = j["allInEquity"].bool(s.allInEquity)
            s.revealInReview = j["revealInReview"].bool(s.revealInReview)
            s.beginnerMode = j["beginnerMode"].bool(s.beginnerMode)
            s.showSuggestion = j["showSuggestion"].bool(s.showSuggestion)
            s.seenWelcome = j["seenWelcome"].bool(s.seenWelcome)
            return s
        }
    }
}

// Tournament blind schedule as multiples of the starting small blind: {sb, bb, ante}.
val blindLevels = listOf(
    intArrayOf(1, 2, 0), intArrayOf(2, 4, 0), intArrayOf(3, 6, 0), intArrayOf(4, 8, 1), intArrayOf(5, 10, 1), intArrayOf(6, 12, 2),
    intArrayOf(8, 16, 2), intArrayOf(10, 20, 3), intArrayOf(15, 30, 4), intArrayOf(20, 40, 5), intArrayOf(25, 50, 6), intArrayOf(30, 60, 8),
    intArrayOf(40, 80, 10), intArrayOf(50, 100, 12), intArrayOf(75, 150, 20), intArrayOf(100, 200, 25),
)

// ---------- progress ----------
class HandSummary(var id: Int = 0, var t: Long = 0, var netBB: Double = 0.0, var position: String = "", var vpip: Boolean = false,
                  var showdown: Boolean = false, var c1: Int = -1, var c2: Int = -1)

class DrillStat(var attempts: Int = 0, var correct: Int = 0, var streak: Int = 0, var bestStreak: Int = 0, var scoreSum: Long = 0)

class PosStat(var hands: Int = 0, var vpip: Int = 0, var netBB: Double = 0.0)

class Totals {
    var hands = 0; var decisions = 0
    var netBB = 0.0; var bb100 = 0.0; var accuracy = -1.0
    val grades = IntArray(5)
}

class Progress(private val files: PokerFiles) {
    val hands = mutableListOf<HandSummary>()
    val decisions = TreeMap<String, IntArray>()
    val tags = TreeMap<String, Int>()
    var evLossBB = 0.0
    val drills = TreeMap<String, DrillStat>()
    val byPosition = TreeMap<String, PosStat>()
    var sessions = 0
    val learnRead = TreeSet<String>()

    private fun clear() {
        hands.clear(); decisions.clear(); tags.clear(); evLossBB = 0.0; drills.clear(); byPosition.clear(); sessions = 0; learnRead.clear()
    }

    fun load() {
        val j = files.load("progress")
        clear()
        for (h in j["hands"].arr()) {
            val hc = h["h"].arr()
            hands.add(HandSummary(h["id"].int(), h["t"].num().toLong(), h["netBB"].num(), h["position"].str(), h["vpip"].bool(), h["showdown"].bool(),
                if (hc.size == 2) hc[0].int() else -1, if (hc.size == 2) hc[1].int() else -1))
        }
        for (st in STREET_KEYS) decisions[st] = IntArray(5) { g -> j["decisions"][st][GRADE_KEYS[g]].int() }
        for ((k, v) in j["tags"].obj()) tags[k] = v.int()
        evLossBB = j["evLossBB"].num()
        for ((k, v) in j["drills"].obj())
            drills[k] = DrillStat(v["attempts"].int(), v["correct"].int(), v["streak"].int(), v["bestStreak"].int(), v["scoreSum"].num().toLong())
        for ((k, v) in j["byPosition"].obj()) byPosition[k] = PosStat(v["hands"].int(), v["vpip"].int(), v["netBB"].num())
        sessions = j["sessions"].int()
        for (v in j["learnRead"].arr()) learnRead.add(v.str())
    }

    fun save() {
        val start = if (hands.size > 5000) hands.size - 5000 else 0
        val hs = hands.subList(start, hands.size).map { h ->
            val o = Json.obj("id" to h.id, "t" to h.t.toDouble(), "netBB" to h.netBB, "position" to h.position, "vpip" to h.vpip, "showdown" to h.showdown)
            if (h.c1 >= 0) o.fields["h"] = Json.of(listOf(h.c1, h.c2))
            o
        }
        val j = Json.obj(
            "hands" to hs,
            "decisions" to decisions.mapValues { (_, c) -> Json.obj(*GRADE_KEYS.mapIndexed { g, k -> k to c[g] }.toTypedArray()) },
            "tags" to tags,
            "evLossBB" to evLossBB,
            "drills" to drills.mapValues { (_, v) ->
                Json.obj("attempts" to v.attempts, "correct" to v.correct, "streak" to v.streak, "bestStreak" to v.bestStreak, "scoreSum" to v.scoreSum.toDouble())
            },
            "byPosition" to byPosition.mapValues { (_, v) -> Json.obj("hands" to v.hands, "vpip" to v.vpip, "netBB" to v.netBB) },
            "sessions" to sessions,
            "learnRead" to learnRead.toList(),
        )
        files.save("progress", j)
    }

    // Clears play history but keeps drills, chapters read and the session count.
    fun reset() {
        val keep = TreeMap(drills)
        val read = TreeSet(learnRead)
        val s = sessions
        clear()
        drills.putAll(keep)
        learnRead.addAll(read)
        sessions = s
        save()
    }

    fun recordDecision(g: Grade) {
        val c = decisions.getOrPut(streetName(g.street)) { IntArray(5) }
        c[g.grade.ordinal]++
        if (g.hasEvLoss && g.grade != GradeLevel.Best && g.grade != GradeLevel.Good) evLossBB += g.evLossBB
        for (t in g.tags) tags[t] = (tags[t] ?: 0) + 1
    }

    fun recordHand(h: HandSummary) {
        hands.add(h)
        val p = byPosition.getOrPut(h.position) { PosStat() }
        p.hands++
        p.netBB += h.netBB
        if (h.vpip) p.vpip++
    }

    fun recordDrill(key: String, correct: Boolean, score: Int): DrillStat {
        val d = drills.getOrPut(key) { DrillStat() }
        d.attempts++
        if (correct) {
            d.correct++
            d.streak++
            d.bestStreak = maxOf(d.bestStreak, d.streak)
        } else d.streak = 0
        d.scoreSum += score
        save()
        return d
    }

    fun totals(): Totals {
        val t = Totals()
        t.hands = hands.size
        for (h in hands) t.netBB += h.netBB
        t.bb100 = if (t.hands != 0) t.netBB / t.hands * 100 else 0.0
        for (c in decisions.values) for (g in 0 until 5) t.grades[g] += c[g]
        for (g in t.grades) t.decisions += g
        if (t.decisions != 0) {
            var s = 0.0
            for (g in 0 until 5) s += t.grades[g] * gradeScore(GradeLevel.entries[g])
            t.accuracy = s / t.decisions
        }
        return t
    }
}

// ---------- history ----------
class SnapPlayer(val stack: Int = 0, val bet: Int = 0, val folded: Boolean = false, val allIn: Boolean = false)

class Snapshot {
    var label = ""
    var seat = -1
    var street = Street.Preflop
    var board = listOf<Int>()
    var pot = 0
    val players = TreeMap<Int, SnapPlayer>()
    var result = false
    var actStreet = -1 // street on which this step's action was taken (-1: not an action)
    var added = 0 // chips the action put in
    fun potTotal() = pot + players.values.sumOf { it.bet }
}

class RecPlayer {
    var seat = 0
    var id = ""; var name = ""; var position = ""; var profile = ""
    var startStack = 0
    var hole = IntArray(2)
    var color = 0
}

class RecDecision {
    var step = 0
    var street = Street.Preflop
    var grade = GradeLevel.Good
    var heroLabel = ""; var bestLabel = ""
    var hasEvLoss = false
    var evLossBB = 0.0
    var lines = listOf<String>()
    var tags = listOf<String>()
}

class HandRecord {
    var id = ""
    var handNo = 0
    var time = 0L
    var sb = 1; var bb = 2; var ante = 0; var buttonSeat = 0; var heroSeat = 0
    val players = mutableListOf<RecPlayer>()
    val steps = mutableListOf<Snapshot>()
    val decisions = mutableListOf<RecDecision>()
    var board = listOf<Int>()
    var uncontested = true
    val winnings = TreeMap<Int, Int>()
    val nets = TreeMap<Int, Int>()
    val showdownNames = TreeMap<Int, String>()
    fun heroNet() = nets[heroSeat] ?: 0

    // The worst grade among your decisions, or null when you made none.
    fun worstGrade(): GradeLevel? = decisions.maxOfOrNull { it.grade.ordinal }?.let { GradeLevel.entries[it] }
}

fun snapshot(t: Table, label: String, seat: Int = -1): Snapshot {
    val h = t.hand
    val s = Snapshot()
    s.label = label
    s.seat = seat
    s.street = h.street
    s.board = h.board.toList()
    s.pot = h.pot
    for (st in h.order) {
        val p = h.p(st)
        s.players[st] = SnapPlayer(p.stack, p.bet, p.folded, p.allIn)
    }
    return s
}

private fun recordToJson(r: HandRecord): Json = Json.obj(
    "id" to r.id, "handNo" to r.handNo, "time" to r.time.toDouble(), "sb" to r.sb, "bb" to r.bb, "ante" to r.ante,
    "buttonSeat" to r.buttonSeat, "heroSeat" to r.heroSeat,
    "players" to r.players.map {
        Json.obj("seat" to it.seat, "id" to it.id, "name" to it.name, "position" to it.position, "profile" to it.profile,
            "startStack" to it.startStack, "hole" to it.hole.toList(), "color" to it.color.toDouble())
    },
    "steps" to r.steps.map { s ->
        Json.obj("label" to s.label, "seat" to s.seat, "street" to s.street.ordinal, "board" to s.board, "pot" to s.pot, "result" to s.result,
            "as" to s.actStreet, "ad" to s.added,
            "players" to s.players.entries.associate { (seat, p) -> seat.toString() to listOf<Any>(p.stack, p.bet, p.folded, p.allIn) })
    },
    "decisions" to r.decisions.map { d ->
        Json.obj("step" to d.step, "street" to d.street.ordinal, "grade" to d.grade.ordinal, "heroLabel" to d.heroLabel, "bestLabel" to d.bestLabel,
            "hasEvLoss" to d.hasEvLoss, "evLossBB" to d.evLossBB, "lines" to d.lines, "tags" to d.tags)
    },
    "board" to r.board, "uncontested" to r.uncontested,
    "winnings" to r.winnings.mapKeys { it.key.toString() }, "nets" to r.nets.mapKeys { it.key.toString() },
    "showdownNames" to r.showdownNames.mapKeys { it.key.toString() },
)

private fun cardsFrom(j: Json) = j.arr().map { it.int() }

private fun recordFromJson(j: Json): HandRecord {
    val r = HandRecord()
    r.id = j["id"].str()
    r.handNo = j["handNo"].int()
    r.time = j["time"].num().toLong()
    r.sb = j["sb"].int(1)
    r.bb = j["bb"].int(2)
    r.ante = j["ante"].int()
    r.buttonSeat = j["buttonSeat"].int()
    r.heroSeat = j["heroSeat"].int()
    for (o in j["players"].arr()) {
        val p = RecPlayer()
        p.seat = o["seat"].int()
        p.id = o["id"].str()
        p.name = o["name"].str()
        p.position = o["position"].str()
        p.profile = o["profile"].str()
        p.startStack = o["startStack"].int()
        val h = cardsFrom(o["hole"])
        if (h.size == 2) p.hole = intArrayOf(h[0], h[1])
        p.color = o["color"].num().toLong().toInt()
        r.players.add(p)
    }
    for (o in j["steps"].arr()) {
        val s = Snapshot()
        s.label = o["label"].str()
        s.seat = o["seat"].int(-1)
        s.street = Street.entries[o["street"].int().coerceIn(0, 4)]
        s.board = cardsFrom(o["board"])
        s.pot = o["pot"].int()
        s.result = o["result"].bool()
        s.actStreet = o["as"].int(-1)
        s.added = o["ad"].int()
        for ((k, q) in o["players"].obj()) {
            val a = q.arr()
            if (a.size == 4) k.toIntOrNull()?.let { s.players[it] = SnapPlayer(a[0].int(), a[1].int(), a[2].bool(), a[3].bool()) }
        }
        r.steps.add(s)
    }
    for (o in j["decisions"].arr()) {
        val d = RecDecision()
        d.step = o["step"].int()
        d.street = Street.entries[o["street"].int().coerceIn(0, 4)]
        d.grade = GradeLevel.entries[o["grade"].int(1).coerceIn(0, 4)]
        d.heroLabel = o["heroLabel"].str()
        d.bestLabel = o["bestLabel"].str()
        d.hasEvLoss = o["hasEvLoss"].bool()
        d.evLossBB = o["evLossBB"].num()
        d.lines = o["lines"].arr().map { it.str() }
        d.tags = o["tags"].arr().map { it.str() }
        r.decisions.add(d)
    }
    r.board = cardsFrom(j["board"])
    r.uncontested = j["uncontested"].bool(true)
    for ((k, v) in j["winnings"].obj()) k.toIntOrNull()?.let { r.winnings[it] = v.int() }
    for ((k, v) in j["nets"].obj()) k.toIntOrNull()?.let { r.nets[it] = v.int() }
    for ((k, v) in j["showdownNames"].obj()) k.toIntOrNull()?.let { r.showdownNames[it] = v.str() }
    return r
}

class HistoryStore(private val files: PokerFiles) {
    val hands = mutableListOf<HandRecord>()
    fun load() {
        hands.clear()
        for (o in files.load("history").arr()) hands.add(recordFromJson(o))
    }

    fun save() = files.save("history", Json.of(hands.map { recordToJson(it) }))

    fun add(rec: HandRecord) {
        hands.add(rec)
        while (hands.size > 150) hands.removeAt(0)
        save()
    }

    fun clear() {
        hands.clear()
        save()
    }
}

// ---------- stats ----------
fun statsToJson(s: StatsBook): Json = Json.Obj(LinkedHashMap<String, Json>().also { m ->
    for ((id, p) in s.players) {
        val o = Json.Obj()
        val c = p.counts()
        PlayerStats.fieldNames.forEachIndexed { i, f -> o.fields[f] = Json.Num(c[i].toDouble()) }
        o.fields["net"] = Json.Num(p.net.toDouble())
        m[id] = o
    }
})

fun statsFromJson(s: StatsBook, j: Json) {
    s.players.clear()
    for ((id, o) in j.obj()) {
        val p = PlayerStats()
        p.setCounts(IntArray(PlayerStats.fieldNames.size) { o[PlayerStats.fieldNames[it]].int() })
        p.net = o["net"].num().toLong()
        s.players[id] = p
    }
}
