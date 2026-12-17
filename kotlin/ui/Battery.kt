import androidx.compose.foundation.*
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.draw.clip

private val partRules = listOf(
    "Combine all four numbers with + − × ÷ to make the target. Tap a number, an operation, then another number: " +
        "the two become one. Every step must be a whole number, not below zero. Undo steps back; Skip gives a new " +
        "puzzle. 12.5 points a solve.",
    "A code appears with four near copies of it. Tap the one that matches exactly: look-alike characters (S and 5, " +
        "O and 0, B and 8) and swapped neighbours are the traps. +4 for a right answer, −4 for a wrong one.",
    "A figure is hidden. It has a shape, a colour and a fill. Build a guess and you are told how many of the three " +
        "it shares with the hidden one. Find it in as few guesses as you can: 6 points for a first-guess find, one " +
        "fewer for each extra guess. Then the next one.",
    "Eight balloons. Each pump adds a point to the balloon; each balloon bursts at a random pump from 1 to 32. Bank " +
        "it to keep its points; a burst loses them. Stopping around 16 is best on average.",
    "Tap inside the window. Every hit moves it and makes it smaller; a miss makes it a step bigger again. 2.5 points " +
        "a hit."
)

private val opSigns = listOf("+" to "+", "−" to "-", "×" to "*", "÷" to "/")

// One part's raw result and the line shown under its score.
private class PartResult(val raw: Double, val detail: String)

@Composable
private fun TargetPart(stream: PracticeRandom, flash: (String, Boolean) -> Unit, report: (PartResult) -> Unit) {
    var puzzle by remember { mutableStateOf(targetPuzzle(stream)) }
    var tiles by remember(puzzle) { mutableStateOf(puzzle.numbers.toList()) }
    val history = remember(puzzle) { mutableStateListOf<List<Int>>() }
    var pick by remember(puzzle) { mutableIntStateOf(-1) }
    var op by remember(puzzle) { mutableStateOf("") }
    var solved by remember { mutableIntStateOf(0) }
    var skipped by remember { mutableIntStateOf(0) }
    SideEffect { report(PartResult(solved.toDouble(), "$solved solved, $skipped skipped")) }
    fun restart() {
        tiles = puzzle.numbers.toList()
        history.clear()
        pick = -1
        op = ""
    }
    fun tap(i: Int) {
        if (pick < 0 || op.isEmpty()) {
            pick = if (pick == i) -1 else i
            return
        }
        if (i == pick) {
            pick = -1
            op = ""
            return
        }
        val v = targetCombine(tiles[pick], tiles[i], op)
        if (v < 0) {
            flash(if (op == "/") "Not a whole number" else "Below zero", false)
            return
        }
        history.add(tiles)
        val next = tiles.filterIndexed { k, _ -> k != pick && k != i }.toMutableList()
        next.add(minOf(pick, i), v)
        tiles = next
        pick = -1
        op = ""
        if (tiles.size == 1) {
            if (tiles[0] == puzzle.target) {
                solved++
                flash("Solved! $solved", true)
                puzzle = targetPuzzle(stream)
            } else {
                flash("${tiles[0]} is not ${puzzle.target}: try again", false)
                restart()
            }
        }
    }
    Heading("Make ${puzzle.target}")
    Label("SOLVED $solved   ·   USE ALL FOUR NUMBERS")
    Row(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
        tiles.forEachIndexed { i, n -> Action(n.toString(), Modifier.weight(1f).height(64.dp), pick == i) { tap(i) } }
    }
    Row(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
        for ((sign, code) in opSigns)
            Action(sign, Modifier.weight(1f), op == code, pick >= 0) { op = code }
    }
    Row(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
        Action("Undo", Modifier.weight(1f), enabled = history.isNotEmpty()) {
            tiles = history.removeAt(history.lastIndex)
            pick = -1
            op = ""
        }
        Action("Skip", Modifier.weight(1f)) {
            skipped++
            flash("One way: ${puzzle.solution}", false)
            puzzle = targetPuzzle(stream)
        }
    }
}

@Composable
private fun CodePart(stream: PracticeRandom, flash: (String, Boolean) -> Unit, report: (PartResult) -> Unit) {
    var item by remember { mutableStateOf(codeItem(stream)) }
    var right by remember { mutableIntStateOf(0) }
    var wrong by remember { mutableIntStateOf(0) }
    SideEffect { report(PartResult((right - wrong).toDouble(), "$right right, $wrong wrong")) }
    Label("FIND THIS CODE   ·   $right RIGHT   ·   $wrong WRONG")
    Text(item.code, fontFamily = mono, fontSize = 30.sp, modifier = Modifier.fillMaxWidth())
    item.choices.forEachIndexed { i, code ->
        Action(code, Modifier.fillMaxWidth()) {
            if (i == item.correct) {
                right++
                flash("✓", true)
            } else {
                wrong++
                flash("✕  It was ${item.choices[item.correct]}", false)
            }
            item = codeItem(stream)
        }
    }
}

private class Guess(val shape: Int, val colour: Int, val fill: Int, val matches: Int)

private fun figureCode(shape: Int, colour: Int, fill: Int) = "${shape}1$fill${colour}0"

@Composable
private fun FigurePart(stream: PracticeRandom, flash: (String, Boolean) -> Unit, report: (PartResult) -> Unit) {
    var hidden by remember { mutableStateOf(hiddenFigure(stream)) }
    var shape by remember { mutableIntStateOf(0) }
    var colour by remember { mutableIntStateOf(0) }
    var fill by remember { mutableIntStateOf(0) }
    val guesses = remember { mutableStateListOf<Guess>() }
    var found by remember { mutableIntStateOf(0) }
    var points by remember { mutableIntStateOf(0) }
    var total by remember { mutableIntStateOf(0) }
    SideEffect { report(PartResult(points.toDouble(), "$found found in $total guesses")) }
    Label("FOUND $found   ·   $points POINTS   ·   GUESS ${guesses.size + 1}")
    Row(horizontalArrangement = Arrangement.spacedBy(10.dp), verticalAlignment = Alignment.CenterVertically) {
        Figure(figureCode(shape, colour, fill), Modifier.size(84.dp))
        Text("Build a guess: shape, colour and fill.", Modifier.weight(1f))
    }
    for (row in 0..2) {
        val count = if (row == 2) 3 else 4
        val chosen = listOf(shape, colour, fill)[row]
        Row(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
            for (v in 0 until count) {
                val preview = when (row) {
                    0 -> figureCode(v, colour, fill)
                    1 -> figureCode(shape, v, fill)
                    else -> figureCode(shape, colour, v)
                }
                Figure(preview, Modifier.weight(1f).height(52.dp)
                    .border(if (chosen == v) 2.dp else 0.dp, if (chosen == v) mint else line, androidx.compose.foundation.shape.RoundedCornerShape(12.dp))
                    .clickable {
                        when (row) {
                            0 -> shape = v
                            1 -> colour = v
                            else -> fill = v
                        }
                    })
            }
        }
    }
    Action("Guess", Modifier.fillMaxWidth(), true) {
        val m = figureMatches(BatteryFigure(shape, colour, fill), hidden)
        total++
        guesses.add(0, Guess(shape, colour, fill, m))
        if (m == 3) {
            val p = figurePoints(guesses.size)
            points += p
            found++
            flash("Found in ${guesses.size}  ·  +$p", true)
            hidden = hiddenFigure(stream)
            guesses.clear()
        }
    }
    guesses.forEach {
        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(10.dp)) {
            Figure(figureCode(it.shape, it.colour, it.fill), Modifier.size(34.dp))
            Text("${it.matches} of 3 match", color = if (it.matches == 0) red else if (it.matches == 2) amber else ink)
        }
    }
}

@Composable
private fun BalloonPart(stream: PracticeRandom, flash: (String, Boolean) -> Unit, report: (PartResult) -> Unit,
                        over: () -> Unit) {
    val bursts = remember { burstPoints(stream, 8) }
    var index by remember { mutableIntStateOf(0) }
    var pumps by remember { mutableIntStateOf(0) }
    var banked by remember { mutableIntStateOf(0) }
    var burst by remember { mutableIntStateOf(0) }
    SideEffect { report(PartResult(banked.toDouble(), "$banked banked from $index balloons, $burst burst")) }
    fun next() {
        pumps = 0
        index++
        if (index >= bursts.size) {
            report(PartResult(banked.toDouble(), "$banked banked from $index balloons, $burst burst"))
            over()
        }
    }
    Label("BALLOON ${minOf(index + 1, 8)} / 8   ·   BANKED $banked")
    Box(Modifier.fillMaxWidth().height(200.dp), contentAlignment = Alignment.Center) {
        val grow = 60 + 4 * pumps
        Box(Modifier.size(grow.dp).clip(androidx.compose.foundation.shape.CircleShape).background(red.copy(alpha = 0.85f)),
            contentAlignment = Alignment.Center) { Text("$pumps", fontSize = 22.sp, color = ink) }
    }
    Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
        Action("Pump", Modifier.weight(1f).height(56.dp), true, index < bursts.size) {
            pumps++
            if (pumps >= bursts[index]) {
                burst++
                flash("Burst at $pumps! Lost it", false)
                next()
            }
        }
        Action("Bank $pumps", Modifier.weight(1f).height(56.dp), enabled = pumps > 0 && index < bursts.size) {
            banked += pumps
            flash("+$pumps  (it would have burst at ${bursts[index]})", true)
            next()
        }
    }
}

@Composable
private fun WindowPart(stream: PracticeRandom, report: (PartResult) -> Unit) {
    var level by remember { mutableIntStateOf(0) }
    var hits by remember { mutableIntStateOf(0) }
    var misses by remember { mutableIntStateOf(0) }
    var side by remember { mutableDoubleStateOf(windowSide(0)) }
    var spot by remember { mutableStateOf(windowSpot(stream, side)) }
    SideEffect {
        report(PartResult(hits.toDouble(), "$hits " + (if (hits == 1) "hit, " else "hits, ") + "$misses " +
            if (misses == 1) "miss" else "misses"))
    }
    Label("HITS $hits   ·   MISSES $misses")
    Canvas(Modifier.fillMaxWidth().aspectRatio(1f).background(panel, shape).pointerInput(Unit) {
        detectTapGestures { point ->
            val area = size.width.toFloat()
            val half = (side * area / 2).toFloat()
            val cx = (spot.x * area).toFloat()
            val cy = (spot.y * size.height).toFloat()
            if (point.x in cx - half..cx + half && point.y in cy - half..cy + half) {
                hits++
                level++
                side = windowSide(level)
                spot = windowSpot(stream, side)
            } else {
                misses++
                level = maxOf(0, level - 1)
                side = windowSide(level)
            }
        }
    }) {
        val s = (side * size.width).toFloat()
        drawRect(blue.copy(alpha = 0.35f), Offset((spot.x * size.width).toFloat() - s / 2, (spot.y * size.height).toFloat() - s / 2), Size(s, s))
        drawRect(blue, Offset((spot.x * size.width).toFloat() - s / 2, (spot.y * size.height).toFloat() - s / 2), Size(s, s),
            style = androidx.compose.ui.graphics.drawscope.Stroke(2.dp.toPx()))
    }
}

// Battery: five short games back to back, each scored out of 100.
@Composable
internal fun Battery(stream: PracticeRandom, done: Finish, firstPart: Int = 0, firstStep: String = "intro") {
    var part by remember { mutableIntStateOf(firstPart) }
    var step by remember { mutableStateOf(firstStep) }
    val scores = remember { mutableStateListOf<Pair<Int, String>>() }
    var message by remember { mutableStateOf<Pair<String, Boolean>?>(null) }
    val latest = remember { mutableStateOf(PartResult(0.0, "")) }
    fun endPart() {
        if (step != "play") return
        val r = latest.value
        scores.add(batteryScore(part, r.raw) to r.detail)
        message = null
        step = "done"
    }
    fun next() {
        if (part == 4) {
            val total = scores.sumOf { it.first }
            done(GameResult(total.toDouble(), "Out of 500\n" + scores.mapIndexed { i, s ->
                batteryName(i) + "  " + s.first + " / 100  ·  " + s.second
            }.joinToString("\n")))
        } else {
            part++
            latest.value = PartResult(0.0, "")
            step = "intro"
        }
    }
    LaunchedEffect(message) {
        if (message != null) {
            kotlinx.coroutines.delay(1400)
            message = null
        }
    }
    key(part, step) {
        Scroll {
            Row {
                Label("${part + 1} / 5   ·   ${batteryName(part).uppercase()}", mint)
                Spacer(Modifier.weight(1f))
                Label("TOTAL ${scores.sumOf { it.first }}")
            }
            when (step) {
                "intro" -> Sheet {
                    Label("GAME ${part + 1}", blue)
                    Heading(batteryName(part) + "   ·   " + timeText(batterySeconds(part)))
                    Text(partRules[part])
                    Action("Go", Modifier.fillMaxWidth(), true) { step = "play" }
                }
                "done" -> Sheet {
                    Label(batteryName(part).uppercase(), mint)
                    Heading("${scores.last().first} / 100")
                    Text(scores.last().second)
                    Action(if (part == 4) "See results" else "Next game", Modifier.fillMaxWidth(), true, onClick = ::next)
                }
                else -> {
                    Clock(batterySeconds(part)) { endPart() }
                    val report = { r: PartResult -> latest.value = r }
                    val flash = { text: String, good: Boolean -> message = text to good }
                    when (part) {
                        0 -> TargetPart(stream, flash, report)
                        1 -> CodePart(stream, flash, report)
                        2 -> FigurePart(stream, flash, report)
                        3 -> BalloonPart(stream, flash, report, ::endPart)
                        else -> WindowPart(stream, report)
                    }
                    message?.let { (text, good) -> Text(text, color = if (good) mint else red, fontWeight = androidx.compose.ui.text.font.FontWeight.Bold) }
                }
            }
        }
    }
}
