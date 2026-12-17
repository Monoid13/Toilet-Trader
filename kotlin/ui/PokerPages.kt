import androidx.compose.foundation.*
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.BasicTextField
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import holdem.*

// The other Hold'em Lab screens: drills, the course, opening ranges, stats, hand history and settings.
private val drillGlyphs = mapOf("preflop" to "A♠", "equity" to "%", "potodds" to "÷", "outs" to "#", "showdown" to "♛")

@Composable
internal fun PokerDrills(lab: PokerData, nav: PokerNav) {
    @Suppress("UNUSED_EXPRESSION") nav.revision
    PokerScroll {
        for (k in DrillKind.entries) {
            val info = drillInfo(k)
            val s = lab.progress.drills[info.key]
            GameTile(info.title, drillGlyphs[info.key] ?: "?", blue, info.desc,
                if (s != null && s.attempts > 0) "${s.correct} / ${s.attempts} correct · best streak ${s.bestStreak}" else "") {
                nav.open(PokerRoute("drill", info.title, text = info.key))
            }
        }
    }
}

@Composable
private fun Pill(text: String, on: Boolean, modifier: Modifier = Modifier, tint: Color = mint, onClick: () -> Unit) {
    Box(modifier.height(34.dp).clip(RoundedCornerShape(17.dp)).background(if (on) tint.copy(alpha = .25f) else line.copy(alpha = .5f))
        .border(1.dp, if (on) tint else line, RoundedCornerShape(17.dp)).clickable(onClick = onClick).padding(horizontal = 12.dp),
        contentAlignment = Alignment.Center) {
        Text(text, fontSize = 13.sp, fontWeight = FontWeight.Bold, maxLines = 1)
    }
}

@Composable
private fun AnswerButton(text: String, modifier: Modifier, state: Int, enabled: Boolean, onClick: () -> Unit) {
    // state: 0 plain, 1 right, 2 wrong pick
    val fill = when (state) { 1 -> mint; 2 -> red; else -> panel }
    Button(onClick, modifier.heightIn(min = 50.dp), enabled = enabled, shape = shape,
        colors = ButtonDefaults.buttonColors(containerColor = fill, contentColor = if (state == 0) ink else base,
            disabledContainerColor = panel.copy(alpha = .5f), disabledContentColor = muted),
        border = BorderStroke(1.dp, if (state == 0) line else fill)) {
        Text(text, fontWeight = FontWeight.Bold, textAlign = TextAlign.Center)
    }
}

private class DrillAnswer(val value: Int, val result: DrillResult, val stat: DrillStat)

@Composable
internal fun PokerDrill(lab: PokerData, nav: PokerNav?, kindKey: String, seed: Rng? = null) {
    val kind = DrillKind.entries.firstOrNull { drillInfo(it).key == kindKey } ?: DrillKind.Preflop
    val rng = remember { seed ?: Rng.fromEntropy() }
    var round by remember { mutableIntStateOf(0) }
    val q = remember(round) { generateDrill(kind, rng) }
    var answer by remember(round) { mutableStateOf<DrillAnswer?>(null) }
    var guess by remember(round) { mutableIntStateOf(50) }
    var outs by remember(round) { mutableIntStateOf(0) }
    val fourColor = lab.settings.fourColor
    fun submit(v: Int) {
        if (answer != null) return
        val r = gradeDrill(q, v)
        val stat = lab.progress.recordDrill(drillInfo(kind).key, r.correct, r.score)
        answer = DrillAnswer(v, r, stat)
        nav?.changed()
    }
    val a = answer
    PokerScroll {
        Text(q.prompt, fontSize = 17.sp)
        when (kind) {
            DrillKind.Preflop -> Sheet {
                Row(horizontalArrangement = Arrangement.spacedBy(12.dp), verticalAlignment = Alignment.CenterVertically) {
                    CardRow(q.hero, 52.dp, fourColor = fourColor)
                    Column {
                        Text(q.hand, fontWeight = FontWeight.Bold, fontSize = 18.sp)
                        Text("You are " + q.heroPos + (if (q.openerPos.isNotEmpty()) " · " + q.openerPos + " opened" else " · folded to you"), color = muted)
                    }
                }
            }
            DrillKind.Showdown -> Sheet {
                Text("Board", color = muted)
                CardRow(q.board, 44.dp, fourColor = fourColor)
                q.hands.forEachIndexed { i, hand ->
                    Row(horizontalArrangement = Arrangement.spacedBy(10.dp), verticalAlignment = Alignment.CenterVertically) {
                        Text("Player ${i + 1}", Modifier.width(70.dp), color = muted)
                        CardRow(hand, 44.dp, fourColor = fourColor)
                    }
                }
            }
            DrillKind.PotOdds -> {}
            else -> Sheet {
                for ((label, cards) in listOf("You" to q.hero, "Opponent" to q.villain, "Board" to q.board)) if (cards.isNotEmpty())
                    Row(horizontalArrangement = Arrangement.spacedBy(12.dp), verticalAlignment = Alignment.CenterVertically) {
                        Text(label, Modifier.width(80.dp), color = muted, fontSize = 14.sp, maxLines = 1)
                        CardRow(cards, 40.dp, fourColor = fourColor)
                    }
            }
        }
        when (kind) {
            DrillKind.Preflop -> Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                for (c in q.choices) {
                    val state = if (a == null) 0 else if (c == a.result.best) 1 else if (c == a.value) (if (a.result.correct) 1 else 2) else 0
                    AnswerButton(q.choiceLabels[c.coerceIn(0, 2)], Modifier.weight(1f), state, a == null || state != 0) { submit(c) }
                }
            }
            DrillKind.PotOdds, DrillKind.Showdown -> {
                val options = if (kind == DrillKind.PotOdds) q.options.map { "$it%" to it }
                else q.hands.indices.map { "Player ${it + 1}" to it } + ("Split pot" to -1)
                for (row in options.chunked(2)) Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    for ((label, v) in row) {
                        val state = if (a == null) 0 else if (v == q.answerInt) 1 else if (v == a.value) 2 else 0
                        AnswerButton(label, Modifier.weight(1f), state, a == null || state != 0) { submit(v) }
                    }
                    if (row.size == 1) Spacer(Modifier.weight(1f))
                }
            }
            DrillKind.Equity -> Sheet {
                Label("YOUR EQUITY")
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Slider(guess.toFloat(), { guess = Math.round(it) }, Modifier.weight(1f), enabled = a == null, valueRange = 0f..100f)
                    Text("${a?.value ?: guess}%", Modifier.width(56.dp), fontWeight = FontWeight.Bold, fontSize = 18.sp, textAlign = TextAlign.End)
                }
                if (a == null) Action("Submit", Modifier.fillMaxWidth(), true) { submit(guess) }
            }
            DrillKind.Outs -> Sheet {
                Label("HOW MANY OUTS?")
                Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                    OutlinedButton({ outs-- }, enabled = a == null && outs > 0) { Text("−", fontSize = 18.sp) }
                    Text("${a?.value ?: outs}", Modifier.width(44.dp), fontSize = 26.sp, fontWeight = FontWeight.Bold, textAlign = TextAlign.Center)
                    OutlinedButton({ outs++ }, enabled = a == null && outs < 25) { Text("+", fontSize = 18.sp) }
                    if (a == null) Action("Submit", Modifier.weight(1f), true) { submit(outs) }
                }
            }
        }
        if (a != null) {
            Sheet {
                Text(if (a.result.correct) "✓ Correct" else "✗ Not quite", color = if (a.result.correct) mint else red,
                    fontWeight = FontWeight.Bold, fontSize = 18.sp)
                Text("Score ${a.result.score}  ·  streak ${a.stat.streak}  ·  best ${a.stat.bestStreak}", color = muted, fontSize = 12.sp)
                for (e in a.result.explanation) Text(e)
            }
            Action("Next question", Modifier.fillMaxWidth(), true) { round++ }
        }
    }
}

@Composable
internal fun PokerLearn(lab: PokerData, nav: PokerNav) {
    @Suppress("UNUSED_EXPRESSION") nav.revision
    PokerScroll {
        Text("${course.count { it.key in lab.progress.learnRead }} of ${course.size} chapters read", color = muted)
        course.forEachIndexed { i, ch ->
            val read = ch.key in lab.progress.learnRead
            GameTile(ch.title, if (read) "✓" else "${i + 1}", if (read) mint else amber, ch.summary) {
                nav.open(PokerRoute("chapter", ch.title, i))
            }
        }
    }
}

private val rankingExamples = listOf(
    Triple("Royal flush", "As Ks Qs Js Ts", "A, K, Q, J, 10 all of the same suit. The best possible hand."),
    Triple("Straight flush", "9h 8h 7h 6h 5h", "Five cards in a row, all of the same suit."),
    Triple("Four of a kind", "Qc Qd Qh Qs 7d", "Four cards of the same rank."),
    Triple("Full house", "Ks Kh Kd 4c 4s", "Three of a kind plus a pair."),
    Triple("Flush", "Ad Jd 8d 6d 2d", "Any five cards of the same suit."),
    Triple("Straight", "Tc 9d 8h 7s 6c", "Five cards in a row, any suits. An ace can be high (A-K-Q-J-10) or low (5-4-3-2-A)."),
    Triple("Three of a kind", "7c 7d 7h Ks 2d", "Three cards of the same rank."),
    Triple("Two pair", "Js Jh 5d 5c Ah", "Two different pairs."),
    Triple("One pair", "As Ad Qc 8h 3s", "Two cards of the same rank."),
    Triple("High card", "Ah Jc 9d 6s 3c", "None of the above: your highest card plays."),
)

private fun cardList(text: String) = text.trim().split(Regex("\\s+")).filter { it.isNotEmpty() }.map { if (it.startsWith("?")) -1 else parseCard(it) }

@Composable
internal fun PokerChapter(lab: PokerData, nav: PokerNav?, index: Int) {
    var chapterIndex by remember { mutableIntStateOf(index) }
    val ch = course[chapterIndex.coerceIn(0, course.size - 1)]
    val scroll = rememberScrollState()
    val fourColor = lab.settings.fourColor
    LaunchedEffect(chapterIndex) { scroll.scrollTo(0) }
    Column(Modifier.fillMaxSize().verticalScroll(scroll).padding(bottom = 16.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
        if (nav != null && chapterIndex != index) Heading(ch.title)
        Text(ch.summary, color = muted)
        for (b in ch.blocks) when (b.type) {
            BlockType.Heading -> Text(b.a, Modifier.padding(top = 6.dp), fontSize = 18.sp, fontWeight = FontWeight.Bold)
            BlockType.Para -> Text(b.a, lineHeight = 21.sp)
            BlockType.Bullets -> Column(verticalArrangement = Arrangement.spacedBy(4.dp)) { for (l in b.b.split("\n")) Text("•  $l") }
            BlockType.Cards -> Column(verticalArrangement = Arrangement.spacedBy(10.dp)) {
                for (part in b.a.split("|")) {
                    val colon = part.indexOf(':')
                    Column(verticalArrangement = Arrangement.spacedBy(4.dp)) {
                        if (colon >= 0) Text(part.substring(0, colon), color = muted, fontSize = 12.sp)
                        CardRow(cardList(if (colon >= 0) part.substring(colon + 1) else part), 36.dp, fourColor = fourColor)
                    }
                }
            }
            BlockType.Tip, BlockType.Example -> {
                val example = b.type == BlockType.Example
                val tone = if (example) blue else amber
                Column(Modifier.fillMaxWidth().clip(shape).background(panel).border(1.dp, tone, shape).padding(12.dp),
                    verticalArrangement = Arrangement.spacedBy(4.dp)) {
                    Text((if (example) "Example: " else "Tip: ") + b.a, color = tone, fontWeight = FontWeight.Bold)
                    Text(b.b)
                }
            }
            BlockType.Rows -> Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                for (row in b.b.split("\n")) {
                    val parts = row.split("|")
                    Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                        Text(parts[0], Modifier.weight(0.34f), fontWeight = FontWeight.Bold)
                        Text(parts.drop(1).joinToString("|"), Modifier.weight(0.66f), color = muted)
                    }
                }
            }
            BlockType.Rankings -> Column(verticalArrangement = Arrangement.spacedBy(10.dp)) {
                rankingExamples.forEachIndexed { i, (name, cards, desc) ->
                    Column(verticalArrangement = Arrangement.spacedBy(3.dp)) {
                        Text("${i + 1}. $name", fontWeight = FontWeight.Bold)
                        CardRow(cardList(cards), 30.dp, fourColor = fourColor)
                        Text(desc, color = muted, fontSize = 13.sp)
                    }
                }
            }
            BlockType.Drill -> OutlinedButton({
                val key = drillInfo(DrillKind.entries[b.a.toIntOrNull()?.coerceIn(0, 4) ?: 0]).key
                nav?.open(PokerRoute("drill", b.b, text = key))
            }, Modifier.fillMaxWidth(), border = BorderStroke(1.dp, mint)) { Text(b.b, color = mint) }
        }
        val last = chapterIndex + 1 >= course.size
        Action(if (last) "Mark read" else "Mark read · next chapter", Modifier.fillMaxWidth().padding(top = 8.dp), true) {
            if (lab.progress.learnRead.add(ch.key)) lab.progress.save()
            nav?.changed()
            if (!last) chapterIndex++ else nav?.back()
        }
    }
}

@Composable
internal fun PokerRanges() {
    var position by remember { mutableStateOf(rfiPositions.first()) }
    val set = rfiSet(position)
    PokerScroll {
        BoxWithConstraints {
            val per = if (maxWidth >= 480.dp) 5 else 3
            Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                for (row in rfiPositions.chunked(per)) Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                    for (p in row) Pill(if (p == "HU") "Heads-up" else p, p == position, Modifier.weight(1f)) { position = p }
                    repeat(per - row.size) { Spacer(Modifier.weight(1f)) }
                }
            }
        }
        Text("Open-raise " + Math.round(rfiWidth(position) * 100) + "% of hands from " +
            (if (position == "HU") "the button heads-up" else position) + " when everyone before you folded.", color = muted)
        BoxWithConstraints(Modifier.fillMaxWidth()) {
            val cell = (maxWidth - 24.dp) / 13
            Column(verticalArrangement = Arrangement.spacedBy(2.dp)) {
                for (r in 0 until 13) Row(horizontalArrangement = Arrangement.spacedBy(2.dp)) {
                    for (c in 0 until 13) {
                        val hc = R.classes[r * 13 + c]
                        val open = set?.get(hc.index) == true
                        val fill = if (!open) panel else when (hc.type) {
                            ClassType.Pair -> Color(0xff2fbf7f)
                            ClassType.Suited -> Color(0xff3ddc97)
                            ClassType.Offsuit -> Color(0xff8fd9b6)
                        }
                        Box(Modifier.size(cell).clip(RoundedCornerShape(3.dp)).background(fill)
                            .border(if (open) 0.dp else 1.dp, if (open) Color.Transparent else line, RoundedCornerShape(3.dp)),
                            contentAlignment = Alignment.Center) {
                            Text(hc.name, color = if (open) Color(0xff06140d) else muted, fontSize = maxOf(7f, cell.value * 0.3f).sp,
                                fontWeight = if (open) FontWeight.Bold else FontWeight.Normal, maxLines = 1, softWrap = false)
                        }
                    }
                }
            }
        }
        Text("Diagonal: pairs. Above: suited (s). Below: offsuit (o).", color = muted, fontSize = 12.sp)
        Sheet {
            Label("IN RANGE NOTATION")
            Text(rfiChartText(position), fontFamily = mono, fontSize = 12.sp)
        }
    }
}

@Composable
private fun StatTile(label: String, value: String, modifier: Modifier, tint: Color = ink) {
    Column(modifier.clip(shape).background(panel).border(1.dp, line, shape).padding(10.dp), verticalArrangement = Arrangement.spacedBy(2.dp)) {
        Text(value, color = tint, fontWeight = FontWeight.Bold, fontSize = 16.sp, maxLines = 1, softWrap = false)
        Text(label, color = muted, fontSize = 12.sp, maxLines = 1)
    }
}

@Composable
internal fun PokerStats(lab: PokerData, nav: PokerNav?) {
    val rev = nav?.revision ?: 0
    var confirm by remember { mutableStateOf(false) }
    val t = remember(rev) { lab.progress.totals() }
    val p = lab.progress
    PokerScroll {
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            StatTile("Hands", "${t.hands}", Modifier.weight(1f))
            StatTile("Won (bb)", signed(t.netBB), Modifier.weight(1f), if (t.netBB >= 0) mint else red)
            StatTile("bb / 100", if (t.hands > 0) signed(t.bb100) else "—", Modifier.weight(1f))
        }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            StatTile("Decisions", "${t.decisions}", Modifier.weight(1f))
            StatTile("Accuracy", if (t.accuracy >= 0) "${Math.round(t.accuracy * 100)}%" else "—", Modifier.weight(1f), blue)
            StatTile("EV lost (bb)", fixedText(p.evLossBB, 1), Modifier.weight(1f), orange)
        }
        val cumulative = remember(rev) {
            var run = 0.0
            p.hands.takeLast(300).map { run += it.netBB; run }
        }
        if (cumulative.size > 1) Sheet {
            Label("RESULTS OVER TIME")
            ResultsChart(cumulative)
        }
        if (t.decisions > 0) Sheet {
            Label("COACH GRADES")
            for (g in 0 until 5) Row(verticalAlignment = Alignment.CenterVertically) {
                Text(gradeLabel(GradeLevel.entries[g]), Modifier.width(100.dp), fontSize = 14.sp, maxLines = 1)
                Box(Modifier.weight(1f).height(8.dp).clip(RoundedCornerShape(4.dp)).background(line)) {
                    Box(Modifier.fillMaxWidth(t.grades[g].toFloat() / maxOf(1, t.decisions)).fillMaxHeight().background(gradeTone(g)))
                }
                Text("${t.grades[g]}", Modifier.width(36.dp), color = muted, textAlign = TextAlign.End)
            }
        }
        val leaks = p.tags.entries.sortedByDescending { it.value }
        if (leaks.isNotEmpty()) Sheet {
            Label("YOUR LEAKS")
            for ((k, count) in leaks.take(6)) {
                val tag = leakTag(k)
                Text((tag?.label ?: k) + "  ×" + count, fontWeight = FontWeight.Bold)
                if (tag != null) Text(tag.tip, color = muted, fontSize = 13.sp)
            }
        }
        val positions = listOf("UTG", "UTG+1", "UTG+2", "LJ", "HJ", "CO", "BTN", "SB", "BB").mapNotNull { pos ->
            p.byPosition[pos]?.takeIf { it.hands > 0 }?.let { pos to it }
        }
        if (positions.isNotEmpty()) Sheet {
            Label("BY POSITION")
            for ((pos, s) in positions) Row {
                Text(pos, Modifier.width(60.dp), fontWeight = FontWeight.Bold)
                Text("${s.hands} hands · plays ${Math.round(s.vpip * 100.0 / s.hands)}%", Modifier.weight(1f), color = muted)
                Text(signed(s.netBB) + " bb", color = if (s.netBB >= 0) mint else red)
            }
        }
        Sheet {
            Label("RECENT HANDS")
            val hands = lab.history.hands
            if (hands.isEmpty()) Text("No hands played yet.", color = muted)
            for (i in hands.indices.reversed().take(60)) {
                val r = hands[i]
                val net = r.heroNet().toDouble() / maxOf(1, r.bb)
                val worst = r.worstGrade()
                val hole = r.players.firstOrNull { it.seat == r.heroSeat }?.hole?.toList() ?: emptyList()
                Row(Modifier.fillMaxWidth().clip(RoundedCornerShape(8.dp)).clickable { nav?.open(PokerRoute("hand", "Hand #${r.handNo}", i)) }
                    .padding(4.dp), verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    Text("#${r.handNo}", Modifier.width(40.dp), color = muted, fontSize = 12.sp)
                    CardRow(hole, 20.dp, fourColor = lab.settings.fourColor)
                    Text(worst?.let { gradeLabel(it) } ?: "", Modifier.weight(1f), color = worst?.let { gradeTone(it.ordinal) } ?: muted,
                        fontSize = 12.sp, maxLines = 1, overflow = TextOverflow.Ellipsis)
                    Text(signed(net) + " bb", color = if (net > 0) mint else if (net < 0) red else muted, fontWeight = FontWeight.Bold)
                }
            }
        }
        OutlinedButton({ confirm = true }, Modifier.fillMaxWidth(), border = BorderStroke(1.dp, line)) { Text("Reset poker stats", color = muted) }
    }
    if (confirm) AlertDialog(onDismissRequest = { confirm = false },
        title = { Heading("Reset poker stats?") },
        text = { Text("Your results, coach grades, hand history and the bots' reads on you are erased. Drill scores are kept.") },
        confirmButton = {
            TextButton({
                confirm = false
                lab.progress.reset()
                lab.history.clear()
                lab.stats.resetAll()
                lab.saveStats()
                nav?.changed()
            }) { Text("Reset", color = red) }
        },
        dismissButton = { TextButton({ confirm = false }) { Text("Cancel") } })
}

@Composable
private fun ResultsChart(values: List<Double>) {
    val lo = minOf(0.0, values.min())
    val hi = maxOf(0.0, values.max())
    val span = (hi - lo).takeIf { it > 0 } ?: 1.0
    androidx.compose.foundation.Canvas(Modifier.fillMaxWidth().height(140.dp)) {
        fun y(v: Double) = (size.height * (1 - (v - lo) / span)).toFloat()
        drawLine(line, androidx.compose.ui.geometry.Offset(0f, y(0.0)), androidx.compose.ui.geometry.Offset(size.width, y(0.0)), 1f)
        val step = size.width / (values.size - 1)
        for (i in 1 until values.size)
            drawLine(mint, androidx.compose.ui.geometry.Offset(step * (i - 1), y(values[i - 1])),
                androidx.compose.ui.geometry.Offset(step * i, y(values[i])), 3f)
    }
    Row {
        Text(signed(values.last()) + " bb", color = if (values.last() >= 0) mint else red, fontSize = 12.sp)
        Spacer(Modifier.weight(1f))
        Text("last ${values.size} hands", color = muted, fontSize = 12.sp)
    }
}

@Composable
internal fun PokerHand(lab: PokerData, index: Int) {
    val r = lab.history.hands.getOrNull(index) ?: return
    val bb = maxOf(1, r.bb)
    val net = r.heroNet().toDouble() / bb
    val fourColor = lab.settings.fourColor
    PokerScroll {
        Row {
            Text("Blinds ${r.sb}/${r.bb}", Modifier.weight(1f), color = muted)
            Text((if (net >= 0) "+" else "") + fixedText(net, 1) + " bb", color = if (net >= 0) mint else red, fontWeight = FontWeight.Bold)
        }
        Sheet {
            Label("BOARD")
            CardRow(r.board, 44.dp, slots = 5, fourColor = fourColor)
        }
        Sheet {
            Label("PLAYERS")
            for (p in r.players) {
                val hero = p.seat == r.heroSeat
                val shown = r.showdownNames[p.seat]
                val hole = if (hero || shown != null || lab.settings.revealInReview) p.hole.toList() else listOf(-1, -1)
                val pnet = (r.nets[p.seat] ?: 0).toDouble() / bb
                Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    Text(p.position, Modifier.width(44.dp), color = muted, fontSize = 12.sp)
                    CardRow(hole, 20.dp, fourColor = fourColor)
                    Column(Modifier.weight(1f)) {
                        Text(p.name + (if (p.profile.isNotEmpty()) " · " + profile(p.profile).label else ""),
                            fontWeight = if (hero) FontWeight.Bold else FontWeight.Normal, maxLines = 1, overflow = TextOverflow.Ellipsis)
                        if (shown != null) Text(shown, fontSize = 11.sp, color = muted)
                    }
                    Text((if (pnet > 0) "+" else "") + fixedText(pnet, 1), color = if (pnet > 0) mint else if (pnet < 0) red else muted)
                }
            }
        }
        Sheet {
            Label("ACTION")
            r.steps.forEachIndexed { i, s ->
                val hero = s.seat == r.heroSeat
                Text(s.label + "   (pot ${s.potTotal()})", fontWeight = if (hero) FontWeight.Bold else FontWeight.Normal,
                    color = if (hero) ink else muted, fontSize = 13.sp)
                for (d in r.decisions.filter { it.step == i }) {
                    val tone = gradeTone(d.grade.ordinal)
                    val loss = if (d.hasEvLoss) d.evLossBB else 0.0
                    Column(Modifier.fillMaxWidth().clip(RoundedCornerShape(8.dp)).background(line.copy(alpha = .5f))
                        .border(1.dp, tone, RoundedCornerShape(8.dp)).padding(7.dp), verticalArrangement = Arrangement.spacedBy(2.dp)) {
                        Text(gradeLabel(d.grade) + (if (loss > 0.05) "  ·  best was " + d.bestLabel + " (cost " + fixedText(loss, 1) + " bb)" else ""),
                            color = tone, fontWeight = FontWeight.Bold, fontSize = 12.sp)
                        for (l in d.lines) Text("• $l", fontSize = 12.sp, color = muted)
                    }
                }
            }
        }
    }
}

@Composable
private fun Choices(title: String, labels: List<String>, selected: Int, columns: Int = 2, pick: (Int) -> Unit) {
    Text(title, color = muted)
    Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
        for (row in labels.indices.chunked(columns)) Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
            for (i in row) Pill(labels[i], i == selected, Modifier.weight(1f)) { pick(i) }
            repeat(columns - row.size) { Spacer(Modifier.weight(1f)) }
        }
    }
}

@Composable
private fun Toggle(text: String, on: Boolean, change: (Boolean) -> Unit) {
    Row(verticalAlignment = Alignment.CenterVertically) {
        Text(text, Modifier.weight(1f))
        Switch(on, change)
    }
}

@Composable
internal fun PokerSettings(lab: PokerData, nav: PokerNav?) {
    var version by remember { mutableIntStateOf(0) }
    fun set(key: String, value: Any, redraw: Boolean = true) {
        lab.settings.set(key, value)
        lab.saveSettings()
        if (redraw) version++
        nav?.changed()
    }
    key(version) {
        val s = lab.settings
        PokerScroll {
            Text("Table changes (opponents, stacks, mode) apply from the next new game.", color = muted)
            Sheet {
                Label("GAME")
                Choices("Format", listOf("Cash game", "Tournament"), if (s.mode == "tournament") 1 else 0) {
                    set("mode", if (it == 1) "tournament" else "cash")
                }
                Text("Opponents", color = muted)
                Row(verticalAlignment = Alignment.CenterVertically) {
                    var n by remember { mutableFloatStateOf(s.numOpponents.toFloat()) }
                    Slider(n, { n = it }, Modifier.weight(1f), valueRange = 1f..8f, steps = 6,
                        onValueChangeFinished = { set("numOpponents", Math.round(n)) })
                    Text("${Math.round(n)}", Modifier.width(24.dp), fontWeight = FontWeight.Bold, textAlign = TextAlign.End)
                }
                Choices("Opponent line-up", lineups.map { it.label.substringBefore(" (") }, lineups.indexOfFirst { it.key == s.lineup }) {
                    set("lineup", lineups[it].key)
                }
                lineups.firstOrNull { it.key == s.lineup }?.let { l ->
                    Text(l.label + ": " + l.seats.joinToString(", ") { profile(it).label }, color = muted, fontSize = 12.sp)
                }
                val stacks = listOf(20, 40, 100, 200)
                Choices("Starting stack (big blinds)", stacks.map { "$it" }, stacks.indexOf(s.startingStackBB), 4) { set("startingStackBB", stacks[it]) }
                Toggle("Rebuy automatically when broke (cash)", s.autoRebuy) { set("autoRebuy", it) }
                Toggle("Deal the next hand automatically", s.autoDeal) { set("autoDeal", it) }
                val speeds = listOf("relaxed", "normal", "fast")
                Choices("Speed", listOf("Relaxed", "Normal", "Fast"), speeds.indexOf(s.speed), 3) { set("speed", speeds[it]) }
            }
            Sheet {
                Label("COACH")
                val modes = listOf("all", "mistakes", "off")
                Choices("Grade my decisions", listOf("Every one", "Mistakes", "Off"), modes.indexOf(s.coachMode), 3) { set("coachMode", modes[it]) }
                Toggle("Beginner help (plain language)", s.beginnerMode) { set("beginnerMode", it) }
                Toggle("Show the suggested move", s.showSuggestion) { set("showSuggestion", it) }
                Toggle("Show equity when players are all-in", s.allInEquity) { set("allInEquity", it) }
            }
            Sheet {
                Label("TABLE")
                Toggle("Show opponent stats (VPIP / PFR / AF)", s.showHud) { set("showHud", it) }
                Toggle("Show each bot's playing style", s.revealProfiles) { set("revealProfiles", it) }
                Toggle("Show everyone's cards (practice mode)", s.showAllCards) { set("showAllCards", it) }
                Toggle("Four-colour deck", s.fourColor) { set("fourColor", it) }
                Toggle("Show all cards in hand history", s.revealInReview) { set("revealInReview", it) }
                Text("Your name", color = muted)
                var name by remember { mutableStateOf(s.heroName) }
                BasicTextField(name, { name = it.take(16); set("heroName", name, false) },
                    Modifier.fillMaxWidth().clip(shape).background(base).border(1.dp, line, shape).padding(12.dp),
                    singleLine = true, textStyle = TextStyle(color = ink, fontSize = 16.sp), cursorBrush = SolidColor(mint))
            }
        }
    }
}
