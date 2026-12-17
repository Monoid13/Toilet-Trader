package holdem

// Bot personalities: biases layered over one EV engine, so weaker profiles make the mistakes real
// players make (calling too much, folding too much, spewing).
data class Profile(
    var key: String = "", var label: String = "", var style: String = "", var desc: String = "", var tip: String = "",
    var skill: Double = 0.8, var adapt: Double = 0.8, var looseness: Double = 1.0, var aggression: Double = 0.0,
    var callBias: Double = 0.0, var foldBias: Double = 0.0, var threeBetMult: Double = 1.0, var bluff3bet: Double = 0.25,
    var trap: Double = 0.1, var tiltResist: Double = 0.7, var sizingTell: Boolean = false, var limp: Double = 0.0,
    var overvalue: Double = 0.0, var chat: Double = 0.1, var hollywood: Double = 0.0, var openSize: Double = 0.0,
    var pfrMult: Double = 0.0,
)

private val allProfiles: List<Profile> = listOf(
    Profile(key = "shark", label = "Shark", style = "Balanced pro",
        desc = "Plays close to equilibrium, mixes bluffs and value, and adapts quickly to your tendencies.",
        tip = "Play solid; avoid predictable lines.",
        skill = 0.96, adapt = 1.0, looseness = 1.0, bluff3bet = 0.3, trap = 0.1, tiltResist = 0.92, chat = 0.08, hollywood = 0.25),
    Profile(key = "tag", label = "TAG", style = "Tight-aggressive regular",
        desc = "Solid and straightforward. Bets when strong, gives up when weak. Slightly too tight.",
        tip = "Steal more; attack its c-bets when it gives up.",
        skill = 0.82, adapt = 0.7, looseness = 0.85, callBias = -0.01, foldBias = 0.02, threeBetMult = 0.9, bluff3bet = 0.18,
        trap = 0.08, tiltResist = 0.75, chat = 0.08, hollywood = 0.1),
    Profile(key = "lag", label = "LAG", style = "Loose-aggressive",
        desc = "Plays many hands and applies pressure with frequent bets and 3-bets. Hard to read.",
        tip = "Widen your calling and 4-bet ranges; trap with strong hands.",
        skill = 0.78, adapt = 0.8, looseness = 1.35, aggression = 0.035, foldBias = -0.01, threeBetMult = 1.4, bluff3bet = 0.5,
        trap = 0.06, tiltResist = 0.55, chat = 0.12, hollywood = 0.15),
    Profile(key = "nit", label = "Nit", style = "Tight-passive rock",
        desc = "Waits for premium hands. When a nit raises, believe them.",
        tip = "Steal its blinds; fold to its big bets and 3-bets.",
        skill = 0.6, adapt = 0.3, looseness = 0.55, aggression = -0.04, callBias = -0.02, foldBias = 0.07, threeBetMult = 0.6,
        bluff3bet = 0.03, trap = 0.25, tiltResist = 0.8, chat = 0.05),
    Profile(key = "station", label = "Calling Station", style = "Loose-passive fish",
        desc = "Calls far too much and rarely folds a pair. Bet sizing leaks hand strength.",
        tip = "Value bet thinly and size up; almost never bluff.",
        skill = 0.3, adapt = 0.1, looseness = 1.7, aggression = -0.07, callBias = 0.16, foldBias = -0.06, threeBetMult = 0.35,
        bluff3bet = 0.02, trap = 0.2, tiltResist = 0.6, sizingTell = true, limp = 0.75, overvalue = 0.08, chat = 0.15,
        openSize = 3.5, pfrMult = 0.35),
    Profile(key = "maniac", label = "Maniac", style = "Hyper-aggressive",
        desc = "Raises and bluffs constantly.",
        tip = "Call down lighter and let it bluff; avoid bluffing it.",
        skill = 0.38, adapt = 0.2, looseness = 2.0, aggression = 0.16, callBias = 0.04, foldBias = -0.04, threeBetMult = 2.2,
        bluff3bet = 0.75, trap = 0.03, tiltResist = 0.2, overvalue = 0.03, chat = 0.25, openSize = 3.5),
    Profile(key = "scared", label = "Weak-Tight", style = "Scared recreational",
        desc = "Plays a fair number of hands but folds to pressure.",
        tip = "Bluff it on scary turns and rivers.",
        skill = 0.42, adapt = 0.15, looseness = 1.15, aggression = -0.05, callBias = -0.02, foldBias = 0.09, threeBetMult = 0.5,
        bluff3bet = 0.05, trap = 0.1, tiltResist = 0.5, sizingTell = true, limp = 0.45, chat = 0.1, pfrMult = 0.6),
)

val profileKeys: List<String> = allProfiles.map { it.key }

fun profile(key: String): Profile = allProfiles.firstOrNull { it.key == key } ?: allProfiles[1]

val coachProfile: Profile = profile("shark").copy(key = "coach", skill = 1.0, adapt = 1.0, aggression = 0.0, callBias = 0.0,
    foldBias = 0.0, overvalue = 0.0)

class Lineup(val key: String, val label: String, val seats: List<String>)

val lineups = listOf(
    Lineup("beginner", "Soft table (learn the basics)", listOf("station", "scared", "station", "nit", "maniac", "scared", "station", "tag")),
    Lineup("mixed", "Mixed table (realistic)", listOf("tag", "station", "shark", "scared", "lag", "nit", "maniac", "station")),
    Lineup("tough", "Tough table (regulars)", listOf("shark", "lag", "tag", "shark", "tag", "lag", "shark", "nit")),
    Lineup("sharks", "Shark tank (strongest bots)", listOf("shark", "shark", "shark", "shark", "shark", "shark", "shark", "shark")),
)

fun lineup(key: String) = lineups.firstOrNull { it.key == key } ?: lineups[1]

class BotName(val name: String, val color: Int)

val botNames = listOf(
    BotName("Viktor", 0x4f7cac), BotName("Mia", 0xd9822b), BotName("Dante", 0x6b5b95), BotName("Priya", 0x2a9d8f),
    BotName("Hank", 0x8d6e63), BotName("Lena", 0xc0577a), BotName("Omar", 0xc9a227), BotName("Greta", 0x5b8c5a),
    BotName("Jules", 0x3d7ea6), BotName("Ravi", 0xb5523b), BotName("Nora", 0x7a6fd0), BotName("Sal", 0x4c8b6f),
    BotName("Kenji", 0x5f6b7a), BotName("Bea", 0xd4a017), BotName("Marco", 0xa0522d), BotName("Ingrid", 0x3f88c5),
)

private val chat = mapOf(
    "winBig" to listOf("nh me", "ship it!", "thanks for the chips", "too easy", "I knew it"),
    "badBeat" to listOf("unreal...", "every single time", "how do you call that??", "rigged", "sick river", "ok I'm done being nice"),
    "loseBig" to listOf("nice hand", "gg", "wow", "ugh", "should have folded"),
    "tiltPlay" to listOf("let's gamble", "I'm coming for you", "all day", "not again"),
    "greet" to listOf("gl all", "hi", "let's go", "gl"),
)

fun chatLines(kind: String): List<String> = chat[kind] ?: emptyList()
