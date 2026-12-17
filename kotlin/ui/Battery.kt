import androidx.compose.foundation.*
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.delay
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.input.pointer.pointerInput
import kotlin.math.pow
import kotlin.math.roundToInt

internal fun combine(a: Int, op: String, b: Int): Int? = when (op) {
    "+" -> a + b
    "−" -> (a - b).takeIf { it >= 0 }
    "×" -> a * b
    "÷" -> if (b != 0 && a % b == 0) a / b else null
    else -> null
}

internal fun Draws.target(): Pair<List<Int>, Int> {
    while (true) {
        val numbers = List(4) { int(1, 12) }
        val result = numbers.reduce { a, b -> combine(a, pick(listOf("+", "−", "×", "÷")), b) ?: (a + b) }
        if (result in 10..99 && result != numbers.sum()) return numbers to result
    }
}

@Composable
private fun Target(rng: Draws, solved: () -> Unit) {
    var puzzle by remember { mutableStateOf(rng.target()) }
    var numbers by remember(puzzle) { mutableStateOf(puzzle.first) }
    var first by remember { mutableIntStateOf(-1) }
    var op by remember { mutableStateOf("") }
    Heading("Make ${puzzle.second} using all four numbers")
    Text("Choose a number, an operation and a second number. Use whole numbers throughout.")
    Row(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
        numbers.forEachIndexed { i, n ->
            Action(n.toString(), Modifier.weight(1f), first == i) {
                if (first == -1 || op.isEmpty()) first = i
                else if (i != first) {
                    val value = combine(numbers[first], op, n)
                    if (value != null) {
                        numbers = numbers.filterIndexed { j, _ -> j != i && j != first } + value
                        if (numbers.singleOrNull() == puzzle.second) {
                            solved()
                            puzzle = rng.target()
                            numbers = puzzle.first
                        }
                    }
                    first = -1
                    op = ""
                }
            }
        }
    }
    Row(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
        for (symbol in listOf("+", "−", "×", "÷"))
            Action(symbol, Modifier.weight(1f), op == symbol, first >= 0) { op = symbol }
    }
    Action("Reset") { numbers = puzzle.first; op = ""; first = -1 }
}

internal fun Draws.codes(): Pair<String, List<String>> {
    val alphabet = "S5B8O0I1Z2G6"
    val digits = List(9) { int(0, alphabet.lastIndex) }
    val code = digits.map { alphabet[it] }.joinToString("")
    val indices = digits.indices.toMutableList().also { shuffle(it) }
    val options = indices.take(3).map { i ->
        code.replaceRange(i, i + 1, alphabet[digits[i] xor 1].toString())
    }.toMutableList()
    options.add(code)
    shuffle(options)
    return code to options
}

@Composable
private fun CodeMatch(rng: Draws, answer: (Int) -> Unit) {
    var puzzle by remember { mutableStateOf(rng.codes()) }
    Label("FIND THE EXACT MATCH")
    Text(puzzle.first, fontFamily = mono, fontSize = 26.sp)
    puzzle.second.forEach { code ->
        Action(code, Modifier.fillMaxWidth()) {
            answer(if (code == puzzle.first) 1 else -1)
            puzzle = rng.codes()
        }
    }
}

@Composable
private fun Hidden(rng: Draws, found: (Int) -> Unit) {
    val attributes = listOf(listOf("○", "□", "△", "◇"), listOf("Green", "Blue", "Gold", "Red"), listOf("Solid", "Open", "Striped"))
    fun draw() = attributes.map { rng.int(0, it.lastIndex) }
    var target by remember { mutableStateOf(draw()) }
    var guess by remember { mutableStateOf(listOf(0, 0, 0)) }
    val log = remember { mutableStateListOf<String>() }
    Heading("Identify the hidden figure")
    Text("Match its shape, colour and fill. Each guess tells you how many properties match.")
    attributes.forEachIndexed { i, names ->
        Row(horizontalArrangement = Arrangement.spacedBy(4.dp)) {
            names.forEachIndexed { j, title ->
                Action(title, Modifier.weight(1f), guess[i] == j) { guess = guess.toMutableList().also { it[i] = j } }
            }
        }
    }
    Action("Guess") {
        val matches = guess.indices.count { guess[it] == target[it] }
        if (matches == 3) {
            found(maxOf(1, 6 - log.size))
            log.clear()
            target = draw()
        } else log.add(0, guess.indices.joinToString("  ") { attributes[it][guess[it]] } + "   ·   $matches / 3")
    }
    log.forEach { Text(it) }
}

@Composable
private fun WindowGame(rng: Draws, score: Int, answer: (Int) -> Unit) {
    var x by remember { mutableFloatStateOf(.5f) }
    var y by remember { mutableFloatStateOf(.5f) }
    val ratio = maxOf(.035, .32 * .9.pow(score.coerceAtLeast(0))).toFloat()
    Heading("Tap inside the green square")
    Canvas(Modifier.fillMaxWidth().aspectRatio(1f).background(panel).pointerInput(ratio) {
        detectTapGestures { point ->
            val side = size.width * ratio
            val hit = point.x - x * (size.width - side) in 0f..side &&
                point.y - y * (size.height - side) in 0f..side
            answer(if (hit) 1 else -1)
            x = rng.real(0.0, 1.0).toFloat()
            y = rng.real(0.0, 1.0).toFloat()
        }
    }) {
        val side = size.width * ratio
        drawRect(mint, Offset(x * (size.width - side), y * (size.height - side)), Size(side, side))
    }
}

@Composable
internal fun Battery(stream: PracticeRandom, done: Finish) {
    val rng = remember { Draws(stream) }
    var stage by remember { mutableIntStateOf(0) }
    val scores = remember { mutableStateListOf<Int>() }
    key(stage) {
        var raw by remember { mutableIntStateOf(0) }
        val points = (raw * listOf(12.5, 4.0, 100.0 / 24, 2.5)[stage]).roundToInt().coerceIn(0, 100)
        Scroll {
            Clock(listOf(120, 75, 120, 45)[stage]) {
                scores.add(points)
                if (stage == 3) done(GameResult(scores.sum().toDouble(), "Out of 400   ·   " + scores.joinToString(" / ")))
                else stage++
            }
            Label("STAGE ${stage + 1} / 4   ·   $points / 100")
            when (stage) {
                0 -> Target(rng) { raw++ }
                1 -> CodeMatch(rng) { raw += it }
                2 -> Hidden(rng) { raw += it }
                3 -> WindowGame(rng, raw) { raw = maxOf(0, raw + it) }
            }
        }
    }
}
