import androidx.compose.foundation.*
import androidx.compose.foundation.relocation.bringIntoViewRequester
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontStyle
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.em
import androidx.compose.ui.unit.sp
import holdem.*
import kotlinx.coroutines.delay
import java.io.File

// Hold'em Lab: play against bots with a coach, drills, a beginner's course and your stats.
internal class PokerRoute(val page: String, val title: String, val arg: Int = 0, val text: String = "")

internal class PokerNav {
    val stack = mutableStateListOf<PokerRoute>()
    var revision by mutableIntStateOf(0)
    fun open(route: PokerRoute) { stack.add(route) }
    fun back(): Boolean = if (stack.isEmpty()) false else { stack.removeAt(stack.size - 1); true }
    fun changed() { revision++ }
}

private val pokerStores = HashMap<File, PokerData>()

// The poker save files live in a "poker" folder next to the practice notebook.
internal fun pokerData(data: Notebook): PokerData = synchronized(pokerStores) {
    pokerStores.getOrPut(data.folder) { PokerData(PokerFiles(File(data.folder, "poker"))).also { it.load() } }
}

internal val orange = Color(0xffff8a4c)
internal val felt = Color(0xff0f3b2a)
private val gradeTones = listOf(mint, mint, amber, orange, red)
internal fun gradeTone(level: Int) = gradeTones[level.coerceIn(0, 4)]

internal fun signed(v: Double, digits: Int = 1): String =
    (if (v > 0) "+" else if (v < 0) "−" else "") + fixedText(Math.abs(v), digits)

internal fun fixedText(v: Double, digits: Int) = java.lang.String.format(java.util.Locale.ROOT, "%.${digits}f", v)

@Composable
internal fun PokerLab(data: Notebook, nav: PokerNav) {
    val lab = pokerData(data)
    val route = nav.stack.lastOrNull()
    @Suppress("UNUSED_EXPRESSION") nav.revision
    key(route) {
        when (route?.page) {
            "table" -> PokerTable(lab, nav)
            "drills" -> PokerDrills(lab, nav)
            "drill" -> PokerDrill(lab, nav, route.text)
            "learn" -> PokerLearn(lab, nav)
            "chapter" -> PokerChapter(lab, nav, route.arg)
            "ranges" -> PokerRanges()
            "stats" -> PokerStats(lab, nav)
            "hand" -> PokerHand(lab, route.arg)
            "settings" -> PokerSettings(lab, nav)
            else -> PokerHome(lab, nav)
        }
    }
}

// Line spacing that follows the font size, so small table text stays compact.
@Composable
internal fun PokerScroll(content: @Composable ColumnScope.() -> Unit) {
    ProvideTextStyle(LocalTextStyle.current.merge(androidx.compose.ui.text.TextStyle(lineHeight = 1.3.em))) { Scroll(content) }
}

@Composable
internal fun GameTile(title: String, glyph: String, tint: Color, subtitle: String, stat: String = "", tag: String = "",
                      onClick: () -> Unit) {
    Row(Modifier.fillMaxWidth().clip(shape).background(panel).border(1.dp, line, shape).clickable(onClick = onClick).padding(12.dp),
        verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(12.dp)) {
        Box(Modifier.size(46.dp).clip(RoundedCornerShape(12.dp)).background(tint.copy(alpha = .18f)).border(1.dp, tint.copy(alpha = .5f),
            RoundedCornerShape(12.dp)), contentAlignment = Alignment.Center) {
            Text(glyph, color = tint, fontSize = if (glyph.length > 2) 14.sp else 22.sp, fontWeight = FontWeight.Bold)
        }
        Column(Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(2.dp)) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Text(title, Modifier.weight(1f, false), fontWeight = FontWeight.Bold, fontSize = 15.sp)
                if (tag.isNotEmpty()) {
                    Spacer(Modifier.width(8.dp))
                    Label(tag, tint)
                }
            }
            Text(subtitle, color = muted, fontSize = 13.sp)
            if (stat.isNotEmpty()) Text(stat, color = tint, fontSize = 12.sp, fontWeight = FontWeight.Bold)
        }
    }
}

@Composable
private fun PokerHome(lab: PokerData, nav: PokerNav) {
    @Suppress("UNUSED_EXPRESSION") nav.revision
    val s = lab.settings
    val t = lab.progress.totals()
    PokerScroll {
        Text("No-limit Texas Hold'em against bots that bluff, tilt and adapt to you. A coach grades every decision you make.", color = muted)
        GameTile("Play", "♠", mint, "${s.numOpponents} opponents · ${s.startingStackBB} big blind stacks · coach " +
            (if (s.coachMode == "off") "off" else "on"),
            if (t.hands > 0) "${t.hands} hands · " + (if (t.bb100 >= 0) "+" else "") + fixedText(t.bb100, 1) + " bb/100" else "",
            if (s.mode == "tournament") "TOURNAMENT" else "CASH") { nav.open(PokerRoute("table", "Hold'em")) }
        GameTile("Drills", "⚑", blue, "Preflop decisions, equity, pot odds, counting outs and reading showdowns.") {
            nav.open(PokerRoute("drills", "Poker drills"))
        }
        GameTile("Learn", "♣", amber, "A beginner's course: rules, hand rankings, positions, odds and strategy.") {
            nav.open(PokerRoute("learn", "Learn poker"))
        }
        GameTile("Opening ranges", "▦", mint, "Which hands to open from each seat: the charts the bots and the coach use.") {
            nav.open(PokerRoute("ranges", "Opening ranges"))
        }
        GameTile("Stats & hand history", "↗", orange, "Win rate, coach grades, your leaks, results by position and every hand replayed.") {
            nav.open(PokerRoute("stats", "Poker stats"))
        }
        GameTile("Settings", "⚙", muted, "Opponents, cash or tournament, speed, coach and beginner help.") {
            nav.open(PokerRoute("settings", "Poker settings"))
        }
    }
}

// ---------- cards ----------

// A playing card; -1 draws the back of a card.
@Composable
internal fun PlayingCard(card: Int, width: Dp, dimmed: Boolean = false, fourColor: Boolean = false) {
    val hidden = card !in 0..51
    val corner = RoundedCornerShape(maxOf(3f, width.value * 0.1f).dp)
    Box(Modifier.width(width).height(width * 1.4f).alpha(if (dimmed) 0.45f else 1f).clip(corner)
        .background(if (hidden) Color(0xff2b4c7e) else Color(0xfffafaf7))
        .border(1.dp, if (hidden) Color(0xff9db4d6) else Color(0xffc9ced6), corner), contentAlignment = Alignment.Center) {
        if (hidden) Box(Modifier.fillMaxSize().padding(maxOf(2f, width.value * 0.1f).dp)
            .border(1.dp, Color(0xff6f8fbf), RoundedCornerShape((width.value * 0.06f).dp)))
        else {
            val suit = card and 3
            val ink = if (fourColor) listOf(Color(0xff1e8e3e), Color(0xff1a73e8), Color(0xffd93025), Color(0xff202124))[suit]
            else if (suit == 1 || suit == 2) Color(0xffd93025) else Color(0xff202124)
            val rank = rankLabel(card shr 2)
            Column(horizontalAlignment = Alignment.CenterHorizontally, verticalArrangement = Arrangement.spacedBy((-width.value * 0.1f).dp)) {
                Text(rank, color = ink, fontWeight = FontWeight.Bold, fontSize = (width.value * (if (rank.length > 1) 0.4f else 0.48f)).sp,
                    lineHeight = (width.value * 0.55f).sp)
                Text(suitSymbol(suit), color = ink, fontSize = (width.value * 0.42f).sp, lineHeight = (width.value * 0.5f).sp)
            }
        }
    }
}

@Composable
internal fun CardRow(cards: List<Int>, width: Dp, slots: Int = 0, dimmed: Boolean = false, fourColor: Boolean = false) {
    Row(horizontalArrangement = Arrangement.spacedBy(maxOf(2f, width.value * 0.1f).dp)) {
        for (i in 0 until maxOf(cards.size, slots)) {
            if (i < cards.size) PlayingCard(cards[i], width, dimmed, fourColor)
            else Box(Modifier.width(width).height(width * 1.4f).border(1.dp, ink.copy(alpha = .18f),
                RoundedCornerShape(maxOf(3f, width.value * 0.1f).dp)))
        }
    }
}

// ---------- the table ----------

private class SeatView(
    val seat: Int, val hero: Boolean, val name: String, val inHand: Boolean, val stack: Int, val bet: Int, val folded: Boolean,
    val allIn: Boolean, val out: Boolean, val position: String, val button: Boolean, val cards: List<Int>, val handName: String,
    val won: Int, val equity: Double, val flash: String, val chat: String, val thinking: Boolean, val thinkProgress: Double,
    val toAct: Boolean, val color: Color?, val profile: String, val hud: String,
)

private fun hudLine(s: StatsBook, id: String): String {
    val p = s.peek(id)
    if (p.hands == 0) return "no reads yet"
    fun pct(k: String) = s.raw(id, k).pct?.let { Math.round(it * 100).toString() } ?: "–"
    val af = s.af(id)
    val afs = if (af == null) "–" else if (af.isInfinite()) "∞" else fixedText(af, 1)
    return pct("vpip") + "/" + pct("pfr") + "/" + afs + " · " + p.hands + "h"
}

private fun seatViews(c: GameController, lab: PokerData): List<SeatView> {
    val t = c.table ?: return emptyList()
    val h = t.hand
    val settings = lab.settings
    val shown = if (h.finished && !h.results.uncontested) h.results.showdown.associateBy { it.seat } else emptyMap()
    val out = mutableListOf<SeatView>()
    for (seat in 0 until t.numSeats) {
        val sp = t.seats[seat]
        if (!sp.occupied) continue
        val hp = h.p(seat)
        val hero = seat == c.heroSeat
        val reveal = hero || seat in shown || (settings.showAllCards && hp.inHand)
        val cards = if (hp.inHand && !(hp.folded && !hero)) (if (reveal) hp.hole.toList() else listOf(-1, -1)) else emptyList()
        val bot = c.bots[seat]
        val thinking = c.st.thinkingSeat == seat
        out.add(SeatView(seat, hero, sp.name, hp.inHand, if (hp.inHand) hp.stack else sp.stack, if (hp.inHand) hp.bet else 0, hp.folded,
            hp.allIn, sp.sittingOut || (!hp.inHand && sp.stack <= 0), hp.position, seat == h.buttonSeat, cards,
            shown[seat]?.handName ?: "", if (c.st.handOver) h.results.winnings[seat] ?: 0 else 0,
            if (settings.allInEquity) c.st.allInEquity[seat] ?: -1.0 else -1.0, c.st.flashes[seat] ?: "", c.st.chats[seat]?.text ?: "",
            thinking, if (thinking && c.st.thinkUntil > c.st.thinkFrom) ((c.now - c.st.thinkFrom) / (c.st.thinkUntil - c.st.thinkFrom)).coerceIn(0.0, 1.0) else 0.0,
            !h.finished && h.actor == seat, bot?.let { Color(0xff000000.toInt() or it.color) },
            if (bot != null && settings.revealProfiles) profile(bot.profileKey).label else "",
            if (bot != null && settings.showHud) hudLine(lab.stats, sp.id) else ""))
    }
    return out
}

@Composable
private fun SeatTile(s: SeatView, modifier: Modifier, fourColor: Boolean) {
    val f = s.flash.lowercase()
    val actionColor = when {
        "all-in" in f -> red
        f.startsWith("fold") -> muted
        f.startsWith("check") || f.startsWith("call") -> mint
        else -> amber
    }
    val border = if (s.toAct) amber else if (s.won > 0) mint else line
    Column(modifier.alpha(if (s.out) 0.35f else 1f).clip(RoundedCornerShape(12.dp))
        .background(if (s.won > 0) mint.copy(alpha = .14f) else panel)
        .border(if (s.toAct || s.won > 0) 2.dp else 1.dp, border, RoundedCornerShape(12.dp)).padding(8.dp),
        verticalArrangement = Arrangement.spacedBy(3.dp)) {
        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(5.dp)) {
            Box(Modifier.size(10.dp).clip(CircleShape).background(s.color ?: mint))
            Text(s.name, Modifier.weight(1f).alpha(if (s.folded) 0.5f else 1f), fontSize = 13.sp, fontWeight = FontWeight.Bold,
                maxLines = 1, overflow = TextOverflow.Ellipsis)
            if (s.button) Box(Modifier.size(18.dp).clip(CircleShape).background(Color(0xfff5f5f5)), contentAlignment = Alignment.Center) {
                Text("D", color = Color(0xff111111), fontSize = 10.sp, fontWeight = FontWeight.Bold)
            }
        }
        Text((if (s.position.isNotEmpty()) s.position + " · " else "") + s.stack + (if (s.allIn) " · ALL-IN" else ""), color = muted,
            fontSize = 12.sp, maxLines = 1, overflow = TextOverflow.Ellipsis)
        if (s.cards.isNotEmpty()) CardRow(s.cards, 22.dp, dimmed = s.folded, fourColor = fourColor)
        val action = if (s.won > 0) "Wins " + s.won else s.flash
        if (action.isNotEmpty()) Text(action, color = if (s.won > 0) mint else actionColor, fontSize = 12.sp, fontWeight = FontWeight.Bold,
            maxLines = 1, overflow = TextOverflow.Ellipsis)
        if (s.handName.isNotEmpty()) Text(s.handName, fontSize = 11.sp)
        if (s.bet > 0 && s.won == 0) Text("Bet " + s.bet, fontSize = 11.sp, color = amber)
        if (s.equity >= 0) Text("Equity " + Math.round(s.equity * 100) + "%", fontSize = 11.sp, color = blue)
        if (s.thinking) Box(Modifier.fillMaxWidth().height(4.dp).clip(RoundedCornerShape(2.dp)).background(line)) {
            Box(Modifier.fillMaxWidth((1 - s.thinkProgress).toFloat()).fillMaxHeight().background(amber))
        }
        if (s.chat.isNotEmpty()) Text("“" + s.chat + "”", fontSize = 11.sp, fontStyle = FontStyle.Italic, color = muted, maxLines = 2,
            overflow = TextOverflow.Ellipsis)
        val extra = listOf(s.profile, s.hud).filter { it.isNotEmpty() }.joinToString(" · ")
        if (extra.isNotEmpty()) Text(extra, fontSize = 10.sp, color = muted, maxLines = 1, overflow = TextOverflow.Ellipsis)
    }
}

// Fold / call / raise button with an optional plain-language caption and a "suggested" outline.
@Composable
private fun PokerButton(text: String, caption: String, fill: Color, suggested: Boolean, modifier: Modifier, enabled: Boolean = true,
                        onClick: () -> Unit) {
    val corner = RoundedCornerShape(12.dp)
    Column(modifier.heightIn(min = if (caption.isNotEmpty()) 56.dp else 48.dp).clip(corner).background(if (enabled) fill else line)
        .border(if (suggested) 3.dp else 0.dp, if (suggested) ink else Color.Transparent, corner)
        .clickable(enabled = enabled, onClick = onClick).padding(4.dp),
        horizontalAlignment = Alignment.CenterHorizontally, verticalArrangement = Arrangement.Center) {
        Text(text, color = if (enabled) Color(0xff0b0f16) else muted, fontSize = 15.sp, fontWeight = FontWeight.Bold, maxLines = 1,
            overflow = TextOverflow.Ellipsis, textAlign = TextAlign.Center)
        if (caption.isNotEmpty()) Text(caption, color = if (enabled) Color(0xff1b2433) else muted, fontSize = 11.sp, maxLines = 1)
    }
}

private fun actionKind(a: Act) = when (a) {
    Act.Fold -> "fold"
    Act.Check, Act.Call -> "call"
    Act.Bet, Act.Raise, Act.AllIn -> "raise"
    else -> ""
}

@Composable
internal fun PokerTable(lab: PokerData, nav: PokerNav?, rng: Rng? = null, preset: GameController? = null) {
    val game = remember {
        preset ?: GameController(lab, rng ?: Rng.fromEntropy()).also { it.newGame() }
    }
    val start = remember { System.nanoTime() }
    var tick by remember { mutableIntStateOf(0) }
    var amount by remember { mutableIntStateOf(0) }
    var amountKey by remember { mutableStateOf("") }
    var hintKey by remember { mutableStateOf<String?>(null) }
    var confirmNew by remember { mutableStateOf(false) }
    val offset = remember { game.now }
    fun now() = offset + (System.nanoTime() - start) / 1e6
    fun refresh() { tick++ }
    LaunchedEffect(game) {
        while (true) {
            game.update(now())
            refresh()
            delay(33)
        }
    }
    DisposableEffect(game) {
        onDispose {
            lab.saveStats()
            lab.progress.save()
            nav?.changed()
        }
    }
    @Suppress("UNUSED_EXPRESSION") tick
    val t = game.table
    if (t == null || !t.hasHand) {
        Box(Modifier.fillMaxSize(), contentAlignment = Alignment.Center) {
            if (game.st.heroBusted) Action("Rebuy (${game.startingStack})", primary = true) { game.rebuyHero(); refresh() }
            else CircularProgressIndicator(color = mint)
        }
        return
    }
    val h = t.hand
    val settings = lab.settings
    val decisionKey = "${h.id}:${h.log.size}"
    val seats = seatViews(game, lab)
    val hero = seats.first { it.hero }
    val others = seats.filter { !it.hero }
    val shownBoard = if (h.finished) minOf(h.board.size, game.st.revealCount) else h.board.size
    val board = h.board.subList(0, shownBoard).toList()
    val spot = game.st.spot
    val awaiting = game.st.awaitingHero && spot != null && !game.paused
    val legal = if (awaiting) t.legal() else null
    val showHint = hintKey == decisionKey
    if (awaiting && legal != null && (decisionKey != amountKey || amount < legal.minTo || amount > legal.maxTo)) {
        amountKey = decisionKey
        var a = if (h.street == Street.Preflop) (if (h.raiseCount == 0) Math.round(2.5 * h.bb).toInt() else legal.currentBet * 3)
        else if (legal.canBet) legal.myBet + Math.round(0.5 * legal.pot).toInt()
        else Math.round(legal.currentBet * 2.5).toInt()
        if (settings.beginnerMode && settings.showSuggestion && (spot!!.recommended.type == Act.Bet || spot.recommended.type == Act.Raise))
            a = spot.recommended.amount
        amount = a.coerceIn(legal.minTo, maxOf(legal.minTo, legal.maxTo))
    }
    val advice = if (awaiting) beginnerAdvice(spot!!) else null
    val adviceShown = awaiting && ((settings.beginnerMode && settings.showSuggestion) || showHint)
    val grade = game.st.lastGrade?.takeIf {
        settings.coachMode != "off" && (settings.coachMode == "all" || it.grade.ordinal >= GradeLevel.Inaccuracy.ordinal)
    }
    fun act(a: Action) {
        if (game.heroAct(a)) refresh()
    }

    val street = streetName(h.street).replaceFirstChar { it.uppercaseChar() }
    val blinds = "${h.sb}/${h.bb}" + (if (h.ante != 0) " ante ${h.ante}" else "")

    @Composable
    fun BoardView() {
        Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Text("$street  ·  blinds $blinds" + (if (settings.mode == "tournament") "  ·  level ${game.st.level + 1}" else ""),
                    Modifier.weight(1f), color = muted, fontSize = 12.sp)
                Text("Pot ${t.potTotal()}", color = amber, fontWeight = FontWeight.Bold, fontSize = 16.sp)
            }
            BoxWithConstraints(Modifier.fillMaxWidth().clip(RoundedCornerShape(14.dp)).background(felt)
                .border(1.dp, Color(0xff1f6b4c), RoundedCornerShape(14.dp)).padding(10.dp), contentAlignment = Alignment.Center) {
                CardRow(board, minOf(54f, (maxWidth.value - 40) / 5).dp, slots = 5, fourColor = settings.fourColor)
            }
        }
    }

    @Composable
    fun Opponents(cols: Int) {
        Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
            for (row in others.chunked(cols)) Row(Modifier.height(IntrinsicSize.Min), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                for (s in row) SeatTile(s, Modifier.weight(1f).fillMaxHeight(), settings.fourColor)
                repeat(cols - row.size) { Spacer(Modifier.weight(1f)) }
            }
        }
    }

    val heroView = remember { androidx.compose.foundation.relocation.BringIntoViewRequester() }
    LaunchedEffect(decisionKey, awaiting) { if (awaiting) heroView.bringIntoView() }

    @Composable
    fun HeroPanel() {
        val corner = RoundedCornerShape(12.dp)
        Column(Modifier.fillMaxWidth().bringIntoViewRequester(heroView).clip(corner).background(panel)
            .border(if (hero.toAct || hero.won > 0) 2.dp else 1.dp, if (hero.toAct) amber else if (hero.won > 0) mint else line, corner)
            .padding(12.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Row(horizontalArrangement = Arrangement.spacedBy(12.dp), verticalAlignment = Alignment.CenterVertically) {
                CardRow(hero.cards, 46.dp, dimmed = hero.folded, fourColor = settings.fourColor)
                Column(Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(2.dp)) {
                    Text(hero.name + (if (hero.button) "  (D)" else ""), fontWeight = FontWeight.Bold, maxLines = 1, overflow = TextOverflow.Ellipsis)
                    Text(hero.position + " · " + hero.stack + " chips", color = muted, fontSize = 13.sp)
                    val line = if (hero.won > 0) "You win " + hero.won else if (hero.bet > 0) "Bet " + hero.bet else hero.flash
                    if (line.isNotEmpty()) Text(line, color = if (hero.won > 0) mint else amber, fontWeight = FontWeight.Bold, fontSize = 13.sp)
                    if (hero.handName.isNotEmpty()) Text(hero.handName, fontSize = 12.sp)
                }
            }
            val heroHp = h.p(game.heroSeat)
            val heroFolded = heroHp.inHand && heroHp.folded && !h.finished
            val read = when {
                advice != null -> advice.handLine
                heroFolded -> "You folded. Watch what the others had: it is a good way to learn."
                heroHp.inHand -> {
                    val ha = analyzeHand(heroHp.hole.toList(), board)
                    "You have " + ha.name + (if (ha.detail.isEmpty() || board.isEmpty()) "" else " (" + ha.detail + ")") + "."
                }
                else -> ""
            }
            if (read.isNotEmpty()) Text(read, fontSize = 14.sp)
            if (advice != null) {
                Row(horizontalArrangement = Arrangement.spacedBy(4.dp)) {
                    for (i in 0 until 5) Box(Modifier.weight(1f).height(8.dp).clip(RoundedCornerShape(4.dp))
                        .background(if (i <= advice.level) blue else line))
                }
                Text("Strength: " + advice.strengthWord, color = muted, fontSize = 12.sp)
                if (!spot!!.isPreflop) {
                    BoxWithConstraints(Modifier.fillMaxWidth().height(14.dp), contentAlignment = Alignment.CenterStart) {
                        Box(Modifier.fillMaxWidth().height(10.dp).clip(RoundedCornerShape(5.dp)).background(line)) {
                            Box(Modifier.fillMaxWidth(spot.equity.coerceIn(0.0, 1.0).toFloat()).fillMaxHeight().background(blue))
                        }
                        if (spot.needed > 0) Box(Modifier.offset(x = maxWidth * spot.needed.toFloat() - 1.dp).width(2.dp).fillMaxHeight().background(ink))
                    }
                    Text("Chance to win about " + Math.round(spot.equity * 100) + "%" +
                        (if (spot.needed > 0) "  ·  needed to call " + Math.round(spot.needed * 100) + "%" else ""), color = muted, fontSize = 12.sp)
                }
                if (adviceShown) Column(Modifier.fillMaxWidth().clip(RoundedCornerShape(10.dp)).background(line.copy(alpha = .5f))
                    .border(1.dp, mint, RoundedCornerShape(10.dp)).padding(8.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
                    Text("Suggested: " + advice.suggestion, color = mint, fontWeight = FontWeight.Bold)
                    for (r in advice.reasons) Text("• $r", color = muted, fontSize = 13.sp)
                }
                else OutlinedButton({ hintKey = decisionKey }, Modifier.fillMaxWidth(), border = BorderStroke(1.dp, mint)) {
                    Text("What should I do?", color = mint)
                }
            }
        }
    }

    @Composable
    fun GradeCard() {
        val g = grade ?: return
        val tone = gradeTone(g.grade.ordinal)
        Column(Modifier.fillMaxWidth().clip(shape).background(panel).border(1.dp, tone, shape).padding(12.dp),
            verticalArrangement = Arrangement.spacedBy(4.dp)) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Text(gradeSymbol(g.grade) + " " + gradeLabel(g.grade), Modifier.weight(1f), color = tone, fontWeight = FontWeight.Bold, fontSize = 16.sp)
                Label("COACH · " + streetName(g.street).uppercase())
            }
            Text(plainSummary(g))
            if (g.hasEvLoss && g.evLossBB > 0.05) Text("You: " + g.heroLabel + "  ·  Best: " + g.bestLabel + "  ·  cost about " +
                fixedText(g.evLossBB, 1) + " bb", color = muted, fontSize = 12.sp)
            for (l in g.lines) Text("• $l", color = muted, fontSize = 12.sp)
        }
    }

    @Composable
    fun LogCard() {
        Sheet {
            Label("HAND LOG")
            game.st.log.takeLast(12).forEachIndexed { i, l -> Text(l, fontSize = 12.sp, color = if (i == 0 && game.st.log.size <= 12) muted else ink) }
        }
    }

    @Composable
    fun ActionBar() {
        Column(Modifier.fillMaxWidth().background(panel).border(1.dp, line).padding(10.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            if (grade != null && !awaiting) Text(gradeSymbol(grade.grade) + " " + gradeLabel(grade.grade) + ": " + plainSummary(grade),
                color = gradeTone(grade.grade.ordinal), fontSize = 13.sp, fontWeight = FontWeight.Bold, maxLines = 2, overflow = TextOverflow.Ellipsis)
            if (!awaiting || legal == null) {
                val go = game.st.gameOver
                val status = when {
                    go.active -> if (go.won) "You won the tournament!" else "Knocked out in place ${go.place} of ${go.of}."
                    game.st.heroBusted -> "You are out of chips."
                    game.paused -> "Paused."
                    game.st.handOver -> if (settings.autoDeal) "Next hand starting…" else ""
                    game.st.thinkingSeat >= 0 -> t.seats[game.st.thinkingSeat].name + " is thinking…"
                    else -> ""
                }
                if (status.isNotEmpty()) Text(status, Modifier.fillMaxWidth(), color = muted, textAlign = TextAlign.Center)
                if (game.st.heroBusted) Action("Rebuy (${game.startingStack})", Modifier.fillMaxWidth(), true) { game.rebuyHero(); refresh() }
                if (game.st.handOver && !game.st.heroBusted && !go.active)
                    Action("Deal next hand", Modifier.fillMaxWidth(), true) { game.deal(); refresh() }
                if (go.active) Action("New game", Modifier.fillMaxWidth(), true) { game.newGame(); refresh() }
            } else {
                val l = legal
                Text("Pot ${l.pot}  ·  " + (if (l.toCall > 0) "${l.toCall} to call" else "no bet to you") + "  ·  stack ${l.stack}",
                    color = muted, fontSize = 12.sp, maxLines = 1, overflow = TextOverflow.Ellipsis)
                val beginner = settings.beginnerMode
                val rec = if (adviceShown) actionKind(spot!!.recommended.type) else ""
                Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                    PokerButton("Fold", if (beginner) "give up" else "", Color(0xff4a5468), rec == "fold", Modifier.weight(1f), !l.canCheck) {
                        act(Action(Act.Fold, 0))
                    }
                    PokerButton(if (l.toCall > 0) (if (l.toCall >= l.stack) "Call all-in " else "Call ") + l.toCall else "Check",
                        if (beginner) (if (l.toCall > 0) "match the bet" else "pass for free") else "", mint, rec == "call", Modifier.weight(1f)) {
                        act(Action(if (l.toCall > 0) Act.Call else Act.Check, 0))
                    }
                    if (l.canBet || l.canRaise) PokerButton(if (amount >= l.maxTo) "All-in ${l.maxTo}" else (if (l.canBet) "Bet " else "Raise to ") + amount,
                        if (beginner) (if (l.canBet) "put chips in" else "bet more") else "", amber, rec == "raise", Modifier.weight(1f)) {
                        act(Action(if (l.canBet) Act.Bet else Act.Raise, amount.coerceIn(l.minTo, l.maxTo)))
                    }
                }
                if (l.canBet || l.canRaise) {
                    val presets = mutableListOf<Pair<String, Int>>()
                    if (h.street == Street.Preflop) {
                        if (h.raiseCount == 0) presets += listOf("2.5bb" to Math.round(2.5 * h.bb).toInt(), "3bb" to 3 * h.bb, "4bb" to 4 * h.bb)
                        else presets += listOf("3x" to l.currentBet * 3, "4x" to l.currentBet * 4)
                        presets += "Pot" to l.currentBet + l.pot + l.toCall
                    } else if (l.canBet) presets += listOf("⅓" to l.myBet + Math.round(0.33 * l.pot).toInt(), "½" to l.myBet + Math.round(0.5 * l.pot).toInt(),
                        "⅔" to l.myBet + Math.round(0.66 * l.pot).toInt(), "Pot" to l.myBet + l.pot)
                    else presets += listOf("2.5x" to Math.round(l.currentBet * 2.5).toInt(), "Pot" to l.currentBet + l.pot + l.toCall)
                    presets += "All-in" to l.maxTo
                    Row(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
                        for ((label, v) in presets) {
                            val value = v.coerceIn(l.minTo, maxOf(l.minTo, l.maxTo))
                            val on = amount == value
                            Box(Modifier.weight(1f).height(32.dp).clip(RoundedCornerShape(16.dp)).background(if (on) amber.copy(alpha = .25f) else line.copy(alpha = .5f))
                                .border(1.dp, if (on) amber else line, RoundedCornerShape(16.dp)).clickable { amount = value },
                                contentAlignment = Alignment.Center) {
                                Text(label, fontSize = 12.sp, fontWeight = FontWeight.Bold, maxLines = 1)
                            }
                        }
                    }
                    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                        val step = maxOf(1, h.bb)
                        TextButton({ amount = (amount - step).coerceIn(l.minTo, maxOf(l.minTo, l.maxTo)) }) { Text("−", fontSize = 20.sp) }
                        Slider(amount.toFloat(), { amount = Math.round(it).coerceIn(l.minTo, maxOf(l.minTo, l.maxTo)) }, Modifier.weight(1f),
                            valueRange = l.minTo.toFloat()..maxOf(l.minTo + 1, l.maxTo).toFloat(),
                            colors = SliderDefaults.colors(thumbColor = amber, activeTrackColor = amber))
                        TextButton({ amount = (amount + step).coerceIn(l.minTo, maxOf(l.minTo, l.maxTo)) }) { Text("+", fontSize = 20.sp) }
                    }
                }
            }
        }
    }

    ProvideTextStyle(LocalTextStyle.current.merge(androidx.compose.ui.text.TextStyle(lineHeight = 1.3.em))) {
    BoxWithConstraints(Modifier.fillMaxSize()) {
        val wide = maxWidth > maxHeight * 1.1f && maxWidth >= 640.dp
        val side = minOf(420.dp, maxWidth * 0.45f)
        Column(Modifier.fillMaxSize()) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Text(if (settings.mode == "tournament") "Tournament" else "Cash game", Modifier.weight(1f), color = muted, fontSize = 13.sp)
                TextButton({ game.togglePause(); refresh() }) { Text(if (game.paused) "▶ Resume" else "❚❚ Pause", color = muted) }
                TextButton({ confirmNew = true }) { Text("New game", color = muted) }
            }
            if (wide) Row(Modifier.weight(1f), horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                Column(Modifier.weight(1f).fillMaxHeight().verticalScroll(rememberScrollState()), verticalArrangement = Arrangement.spacedBy(10.dp)) {
                    Opponents(3)
                    BoardView()
                    LogCard()
                }
                Column(Modifier.width(side).fillMaxHeight()) {
                    Column(Modifier.weight(1f).verticalScroll(rememberScrollState()), verticalArrangement = Arrangement.spacedBy(10.dp)) {
                        HeroPanel()
                        GradeCard()
                    }
                    ActionBar()
                }
            } else {
                Column(Modifier.weight(1f).verticalScroll(rememberScrollState()).padding(bottom = 10.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
                    Opponents(if (others.size <= 4) 2 else 3)
                    BoardView()
                    HeroPanel()
                    GradeCard()
                    LogCard()
                }
                ActionBar()
            }
        }
    }
    }
    if (confirmNew) AlertDialog(onDismissRequest = { confirmNew = false },
        title = { Heading("Start a new game?") },
        text = { Text("Everyone gets a fresh stack and new opponents. Your stats are kept.") },
        confirmButton = { TextButton({ confirmNew = false; game.newGame(); refresh() }) { Text("New game", color = mint) } },
        dismissButton = { TextButton({ confirmNew = false }) { Text("Cancel") } })
}
