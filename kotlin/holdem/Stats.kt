package holdem

import java.util.TreeMap

// Player statistics (HUD stats) built purely from public hand logs.
class PlayerStats {
    var hands = 0; var vpip = 0; var pfr = 0; var threeBetOpp = 0; var threeBet = 0; var foldTo3betOpp = 0; var foldTo3bet = 0
    var stealOpp = 0; var steal = 0; var cbetOpp = 0; var cbet = 0; var foldToCbetOpp = 0; var foldToCbet = 0
    var facingBet = 0; var foldVsBet = 0; var postActs = 0; var aggActs = 0; var callActs = 0; var sawFlop = 0; var wtsd = 0
    var wsd = 0
    var net = 0L

    // Field order used by the save file.
    fun counts(): IntArray = intArrayOf(hands, vpip, pfr, threeBetOpp, threeBet, foldTo3betOpp, foldTo3bet, stealOpp, steal, cbetOpp,
        cbet, foldToCbetOpp, foldToCbet, facingBet, foldVsBet, postActs, aggActs, callActs, sawFlop, wtsd, wsd)

    fun setCounts(c: IntArray) {
        hands = c[0]; vpip = c[1]; pfr = c[2]; threeBetOpp = c[3]; threeBet = c[4]; foldTo3betOpp = c[5]; foldTo3bet = c[6]
        stealOpp = c[7]; steal = c[8]; cbetOpp = c[9]; cbet = c[10]; foldToCbetOpp = c[11]; foldToCbet = c[12]; facingBet = c[13]
        foldVsBet = c[14]; postActs = c[15]; aggActs = c[16]; callActs = c[17]; sawFlop = c[18]; wtsd = c[19]; wsd = c[20]
    }

    companion object {
        val fieldNames = listOf("hands", "vpip", "pfr", "threeBetOpp", "threeBet", "foldTo3betOpp", "foldTo3bet", "stealOpp", "steal",
            "cbetOpp", "cbet", "foldToCbetOpp", "foldToCbet", "facingBet", "foldVsBet", "postActs", "aggActs", "callActs", "sawFlop",
            "wtsd", "wsd")
    }
}

class StatDef(val key: String, val label: String, val prior: Double, val strength: Double, val opp: (PlayerStats) -> Int,
              val hit: (PlayerStats) -> Int, val desc: String)

val statDefs = listOf(
    StatDef("vpip", "VPIP", 0.26, 12.0, { it.hands }, { it.vpip }, "Voluntarily put money in the pot preflop"),
    StatDef("pfr", "PFR", 0.18, 12.0, { it.hands }, { it.pfr }, "Preflop raise"),
    StatDef("threeBet", "3-Bet", 0.07, 15.0, { it.threeBetOpp }, { it.threeBet }, "Re-raise vs a single raise"),
    StatDef("foldTo3bet", "Fold to 3-Bet", 0.55, 8.0, { it.foldTo3betOpp }, { it.foldTo3bet }, "Fold after opening and facing a 3-bet"),
    StatDef("steal", "Steal", 0.35, 10.0, { it.stealOpp }, { it.steal }, "Open-raise from CO/BTN/SB when folded to"),
    StatDef("cbet", "C-Bet", 0.6, 8.0, { it.cbetOpp }, { it.cbet }, "Bet the flop as preflop aggressor"),
    StatDef("foldToCbet", "Fold to C-Bet", 0.45, 8.0, { it.foldToCbetOpp }, { it.foldToCbet }, "Fold facing a flop continuation bet"),
    StatDef("foldToBet", "Fold vs Bet", 0.42, 12.0, { it.facingBet }, { it.foldVsBet }, "Fold when facing any postflop bet"),
    StatDef("aggFreq", "Agg %", 0.38, 15.0, { it.postActs }, { it.aggActs }, "Share of postflop actions that are bets/raises"),
    StatDef("wtsd", "WTSD", 0.28, 10.0, { it.sawFlop }, { it.wtsd }, "Went to showdown after seeing the flop"),
    StatDef("wsd", "W\$SD", 0.5, 8.0, { it.wtsd }, { it.wsd }, "Won money at showdown"),
)

fun statDef(key: String) = statDefs.firstOrNull { it.key == key } ?: throw IllegalArgumentException("unknown stat $key")

class RawStat(val n: Int = 0, val k: Int = 0, val pct: Double? = null)

class StatsBook {
    val players = TreeMap<String, PlayerStats>()

    fun get(id: String): PlayerStats = players.getOrPut(id) { PlayerStats() }
    fun peek(id: String): PlayerStats = players[id] ?: empty

    fun rate(id: String, stat: String): Double {
        val d = statDef(stat)
        val s = peek(id)
        return (d.hit(s) + d.prior * d.strength) / (d.opp(s) + d.strength)
    }

    fun raw(id: String, stat: String): RawStat {
        val d = statDef(stat)
        val s = peek(id)
        val n = d.opp(s)
        val k = d.hit(s)
        return RawStat(n, k, if (n > 0) k.toDouble() / n else null)
    }

    fun af(id: String): Double? {
        val s = peek(id)
        if (s.callActs > 0) return s.aggActs.toDouble() / s.callActs
        if (s.aggActs > 0) return Double.POSITIVE_INFINITY
        return null
    }

    fun reset(id: String) { players.remove(id) }
    fun resetAll() { players.clear() }

    private class Flags {
        var vpip = false; var pfr = false; var threeBetOpp = false; var foldTo3betOpp = false; var stealOpp = false
        var cbetOpp = false; var foldToCbetOpp = false
    }

    fun recordHand(h: Hand) {
        val flags = HashMap<String, Flags>()
        for (seat in h.order) get(h.p(seat).id).hands++
        var raises = 0
        var opener = ""
        var pfa = ""
        var anyVoluntary = false
        var flopBetSeen = false
        var cbetActive = false
        for (e in h.log) {
            if (e.blind || e.type == Act.Uncalled) continue
            val s = get(e.id)
            val f = flags.getOrPut(e.id) { Flags() }
            if (e.street == Street.Preflop) {
                val pos = h.p(e.seat).position
                if (raises == 0 && !anyVoluntary && !f.stealOpp && (pos == "CO" || pos == "BTN" || pos == "SB")) {
                    f.stealOpp = true
                    s.stealOpp++
                    if (e.type == Act.Raise) s.steal++
                }
                if (raises == 1 && e.id != opener && !f.threeBetOpp) {
                    f.threeBetOpp = true
                    s.threeBetOpp++
                    if (e.type == Act.Raise) s.threeBet++
                }
                if (raises == 2 && e.id == opener && !f.foldTo3betOpp) {
                    f.foldTo3betOpp = true
                    s.foldTo3betOpp++
                    if (e.type == Act.Fold) s.foldTo3bet++
                }
                if ((e.type == Act.Call || e.type == Act.Raise || e.type == Act.Bet) && !f.vpip) {
                    f.vpip = true
                    s.vpip++
                }
                if (e.type == Act.Raise && !f.pfr) {
                    f.pfr = true
                    s.pfr++
                }
                if (e.type == Act.Call || e.type == Act.Raise) anyVoluntary = true
                if (e.type == Act.Raise) {
                    raises++
                    if (raises == 1) opener = e.id
                    pfa = e.id
                }
                continue
            }
            if (e.street == Street.Flop) {
                if (!flopBetSeen && e.id == pfa && !f.cbetOpp) {
                    f.cbetOpp = true
                    s.cbetOpp++
                    if (e.type == Act.Bet) {
                        s.cbet++
                        cbetActive = true
                    }
                } else if (cbetActive && e.id != pfa && !f.foldToCbetOpp && e.toCall > 0) {
                    f.foldToCbetOpp = true
                    s.foldToCbetOpp++
                    if (e.type == Act.Fold) s.foldToCbet++
                }
                if (e.type == Act.Bet || e.type == Act.Raise) {
                    if (e.type == Act.Raise) cbetActive = false
                    flopBetSeen = true
                }
            }
            if (e.toCall > 0) {
                s.facingBet++
                if (e.type == Act.Fold) s.foldVsBet++
            }
            s.postActs++
            if (e.type == Act.Bet || e.type == Act.Raise) s.aggActs++
            if (e.type == Act.Call) s.callActs++
        }
        val reachedFlop = h.board.size >= 3
        if (reachedFlop) {
            val foldedPre = h.log.filter { it.street == Street.Preflop && it.type == Act.Fold }.map { it.seat }.toSet()
            for (seat in h.order) if (seat !in foldedPre) get(h.p(seat).id).sawFlop++
        }
        if (!h.results.uncontested && reachedFlop) {
            for (sd in h.results.showdown) {
                val st = get(h.p(sd.seat).id)
                st.wtsd++
                val won = h.results.winnings[sd.seat]
                if (won != null && won > 0) st.wsd++
            }
        }
        for (seat in h.order) get(h.p(seat).id).net += h.p(seat).net
    }

    companion object {
        private val empty = PlayerStats()
    }
}
