import androidx.compose.foundation.*
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp

internal val mint = Color(0xff34f5c5)
internal val blue = Color(0xff4da8ff)
internal val amber = Color(0xffffb454)
internal val red = Color(0xffff5c7a)
internal val ink = Color(0xffe6f1ff)
internal val muted = Color(0xffa9b8ce)
internal val base = Color(0xff111a2e)
internal val panel = Color(0xf017223a)
internal val line = Color(0xff2b3d5e)
internal val mono = FontFamily.Monospace
internal val shape = RoundedCornerShape(12.dp)

internal fun timeText(n: Int) = "${n / 60}:${(n % 60).toString().padStart(2, '0')}"
internal fun scoreText(n: Double) = if (n == n.toInt().toDouble()) n.toInt().toString() else
    java.lang.String.format(java.util.Locale.ROOT, "%.1f", n)

@Composable
internal fun Sheet(modifier: Modifier = Modifier, content: @Composable ColumnScope.() -> Unit) {
    Column(modifier.fillMaxWidth().clip(shape).background(panel).border(1.dp, line, shape).padding(15.dp),
        verticalArrangement = Arrangement.spacedBy(9.dp), content = content)
}

@Composable
internal fun Label(text: String, tint: Color = muted) {
    Text(text, color = tint, fontFamily = mono, fontSize = 12.sp, fontWeight = FontWeight.Bold, letterSpacing = 0.7.sp)
}

@Composable
internal fun Heading(text: String) {
    Text(text, fontSize = 18.sp, fontWeight = FontWeight.Bold, color = ink)
}

@Composable
internal fun Action(text: String, modifier: Modifier = Modifier, primary: Boolean = false, enabled: Boolean = true,
                    onClick: () -> Unit) = PaddedAction(text, modifier, primary, enabled, 10.dp, onClick)

// A button with less padding, for rows of short labels on a phone.
@Composable
internal fun Chip(text: String, modifier: Modifier = Modifier, primary: Boolean = false, enabled: Boolean = true,
                  onClick: () -> Unit) = PaddedAction(text, modifier, primary, enabled, 2.dp, onClick)

@Composable
private fun PaddedAction(text: String, modifier: Modifier, primary: Boolean, enabled: Boolean,
                         padding: androidx.compose.ui.unit.Dp, onClick: () -> Unit) {
    Button(onClick, modifier.heightIn(min = 50.dp), enabled, shape,
        colors = ButtonDefaults.buttonColors(containerColor = if (primary) mint else panel,
            contentColor = if (primary) base else ink), border = BorderStroke(1.dp, if (primary) mint else line),
        contentPadding = PaddingValues(padding)) {
        Text(text, fontWeight = FontWeight.Bold, textAlign = TextAlign.Center, maxLines = if (padding < 10.dp) 1 else Int.MAX_VALUE)
    }
}

@Composable
internal fun Scroll(content: @Composable ColumnScope.() -> Unit) {
    Column(Modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(bottom = 16.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp), content = content)
}

@Composable
internal fun TraderApp(data: Notebook, image: (String) -> ImageBitmap,
                       handleBack: @Composable ((() -> Unit)?) -> Unit = {}) {
    var tab by remember { mutableStateOf("Practice") }
    var selected by remember { mutableStateOf<Mode?>(null) }
    var lesson by remember { mutableStateOf<Lesson?>(null) }
    var playing by remember { mutableStateOf(false) }
    var confirm by remember { mutableStateOf(false) }
    var attempt by remember { mutableIntStateOf(0) }
    var results by remember { mutableStateOf<GameResult?>(null) }
    val poker = remember { PokerNav() }
    val homeScroll = rememberScrollState()
    fun open(mode: Mode) {
        poker.stack.clear()
        selected = mode
        playing = false
        results = null
    }
    fun start() {
        results = null
        playing = true
        attempt++
    }
    fun back() {
        when {
            selected?.key == "poker" && poker.back() -> {}
            playing -> if (data.read("ask", "yes") == "yes") confirm = true else playing = false
            selected != null -> { selected = null; results = null }
            lesson != null -> lesson = null
            else -> tab = "Practice"
        }
    }
    val nested = selected != null || lesson != null
    handleBack(if (nested || tab != "Practice") ::back else null)
    MaterialTheme(colorScheme = darkColorScheme(primary = mint, onPrimary = base, background = base,
        surface = panel, onSurface = ink, onBackground = ink, onSurfaceVariant = muted, outline = line)) {
        Surface(Modifier.fillMaxSize(), color = base, contentColor = ink) {
            AppFrame(image) {
                Column(Modifier.fillMaxSize(), horizontalAlignment = Alignment.CenterHorizontally) {
                    Row(Modifier.fillMaxWidth().background(base.copy(alpha = 0.9f)).height(54.dp).padding(horizontal = 12.dp),
                        verticalAlignment = Alignment.CenterVertically) {
                        if (nested) TextButton(::back, Modifier.width(48.dp)) { Text("‹", fontSize = 27.sp) }
                        Text((if (selected?.key == "poker") poker.stack.lastOrNull()?.title else null) ?: selected?.title ?: lesson?.title ?: if (tab == "Practice") "Toilet Trader" else tab,
                            Modifier.weight(1f), fontWeight = FontWeight.Bold, fontSize = 20.sp, maxLines = 1,
                            overflow = androidx.compose.ui.text.style.TextOverflow.Ellipsis)
                        if (playing) TextButton(::back) { Text("End", color = muted) }
                    }
                    Box(Modifier.weight(1f).widthIn(max = 672.dp).fillMaxWidth().padding(16.dp)) {
                        val mode = selected
                        val result = results
                        when {
                            mode != null && mode.key == "poker" -> PokerLab(data, poker)
                            mode != null && result != null -> Results(result, ::start, ::back)
                            mode != null && playing -> key(attempt) {
                                Play(mode, data) { outcome ->
                                    if (playing) {
                                        if (outcome.save) data.record(mode.key, outcome.history)
                                        results = outcome
                                        playing = false
                                        confirm = false
                                    }
                                }
                            }
                            mode != null -> Setup(mode, data, ::start)
                            lesson != null -> LessonView(lesson!!, data, { lesson = it }, ::open)
                            tab == "Learn" -> Library(data) { lesson = it }
                            tab == "Study" -> Study(data)
                            tab == "Progress" -> Progress(data)
                            else -> Home(data, homeScroll, ::open)
                        }
                    }
                    if (!nested) Row(Modifier.fillMaxWidth().background(base), horizontalArrangement = Arrangement.Center) {
                        for ((title, glyph) in listOf("Practice" to "▦", "Learn" to "∫", "Study" to "?", "Progress" to "↗")) {
                            val color = if (tab == title) mint else muted
                            Column(Modifier.weight(1f).clickable { tab = title }.padding(vertical = 10.dp),
                                horizontalAlignment = Alignment.CenterHorizontally) {
                                Text(glyph, fontWeight = FontWeight.Bold, fontSize = 21.sp, color = color)
                                Text(title, color = color, fontSize = 12.sp)
                            }
                        }
                    }
                }
            }
        }
        if (confirm) AlertDialog(onDismissRequest = { confirm = false },
            title = { Heading("Leave this round?") },
            text = { Text("Your unfinished attempt will be discarded.") },
            confirmButton = { TextButton({ playing = false; confirm = false }) { Text("Leave", color = red) } },
            dismissButton = { TextButton({ confirm = false }) { Text("Keep playing") } })
    }
}

@Composable
private fun AppFrame(image: (String) -> ImageBitmap, content: @Composable () -> Unit) {
    BoxWithConstraints(Modifier.fillMaxSize().safeDrawingPadding()) {
        val bg = if (maxWidth > maxHeight) "scene-landscape.jpg" else "scene-portrait.jpg"
        Image(remember(bg) { image(bg) }, null, Modifier.fillMaxSize(), contentScale = ContentScale.Crop)
        Box(Modifier.fillMaxSize().background(Color(0x79070b1a)))
        content()
    }
}

@Composable
private fun Home(data: Notebook, scroll: ScrollState, open: (Mode) -> Unit) {
    BoxWithConstraints {
        val cols = (maxWidth.value / 81).toInt().coerceIn(3, 6)
        Column(Modifier.fillMaxWidth().verticalScroll(scroll), verticalArrangement = Arrangement.spacedBy(12.dp)) {
            Row(Modifier.height(IntrinsicSize.Min), horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                for (item in modes.take(2)) {
                    val daily = item.key == "daily"
                    Sheet(Modifier.weight(1f).fillMaxHeight().clickable { open(item) }) {
                        Label(if (daily) "☀  TODAY" else "↺  REVIEW", item.tint)
                        Text(if (daily) "Daily workout" else "Mistakes", fontWeight = FontWeight.Bold, fontSize = 15.sp)
                        Text(if (daily) "${data.streak()} day streak" else "${data.cards(false).size} due",
                            fontSize = 13.sp, color = muted)
                    }
                }
            }
            for ((group, items) in modes.drop(2).groupBy { it.group }) {
                Spacer(Modifier.height(1.dp))
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Label(group, ink)
                    Spacer(Modifier.width(10.dp))
                    HorizontalDivider(Modifier.weight(1f), color = line)
                }
                for (row in items.chunked(cols)) Row {
                    for (m in row) Column(Modifier.weight(1f).clip(shape).clickable { open(m) }.padding(3.dp),
                        horizontalAlignment = Alignment.CenterHorizontally) {
                        Box(Modifier.size(57.dp).clip(RoundedCornerShape(16.dp))
                            .background(Brush.verticalGradient(listOf(m.tint.copy(alpha = .26f), panel)))
                            .border(1.dp, m.tint.copy(alpha = .48f), RoundedCornerShape(16.dp)),
                            contentAlignment = Alignment.Center) {
                            Text(m.glyph, fontSize = if (m.glyph.length > 2) 15.sp else 24.sp,
                                color = m.tint, fontWeight = FontWeight.Bold)
                        }
                        Spacer(Modifier.height(6.dp))
                        Text(m.short, color = ink, fontWeight = FontWeight.Medium, fontSize = 12.sp,
                            lineHeight = 15.sp, textAlign = TextAlign.Center)
                    }
                    repeat(cols - row.size) { Spacer(Modifier.weight(1f)) }
                }
            }
        }
    }
}
