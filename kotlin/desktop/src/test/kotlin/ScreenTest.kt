import androidx.compose.foundation.background
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.ImageComposeScene
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import java.io.File
import kotlin.io.path.createTempDirectory
import kotlin.test.Test
import kotlin.test.assertTrue

@OptIn(androidx.compose.ui.ExperimentalComposeUiApi::class)
class ScreenTest {
    @Test fun renderScreens() {
        val data = Notebook(File(createTempDirectory().toFile(), "preview.properties"))
        data.store(Card("Recall", "15 × 7", "105"), false)
        data.store(Card("Algebra", "15 × 7", "105"), true)
        data.record("zetamac", 26.0)
        val images = listOf("scene-portrait.jpg", "scene-landscape.jpg", "icon.png").associateWith(::desktopImage)
        for ((w, h) in listOf(360 to 720, 1050 to 660)) {
            val folder = File("build/screens/$w").apply { mkdirs() }
            val scene = ImageComposeScene(w, h) {}
            fun capture(name: String, page: @Composable () -> Unit) {
                scene.setContent {
                    MaterialTheme(colorScheme = darkColorScheme(primary = mint, onSurface = ink)) {
                        Surface(Modifier.fillMaxSize(), color = base, contentColor = ink) {
                            Box(Modifier.fillMaxSize(), contentAlignment = androidx.compose.ui.Alignment.TopCenter) {
                                if (name == "home") page() else Box(Modifier.widthIn(max = 672.dp).fillMaxSize().padding(16.dp)) { page() }
                            }
                        }
                    }
                }
                scene.render().close()
                scene.render().use { img ->
                    img.encodeToData()!!.use { bytes ->
                        assertTrue(bytes.size > 1000, name)
                        File(folder, "$name.png").writeBytes(bytes.bytes)
                    }
                }
            }
            try {
                capture("home") { TraderApp(data, images::getValue) }
                capture("learn") { Library(data) {} }
                capture("lesson") { LessonView(lessons.first(), data, {}, {}) }
                capture("progress") { Progress(data) }
                capture("study") { Study(data) }
                capture("results") { Results(GameResult(3.0, "Round complete"), {}, {}) }
                for (part in 0..4) capture("battery-$part") { Battery(PracticeRandom("7"), {}, part, "play") }
                val lab = pokerData(data)
                val nav = PokerNav()
                for ((i, ready) in listOf(false, true).withIndex()) {
                    val game = holdem.GameController(lab, holdem.Rng(21L + i))
                    lab.settings.speed = "instant"
                    game.newGame()
                    var now = 0.0
                    var acted = 0
                    fun step() {
                        now += 50
                        game.update(now)
                        if (game.st.awaitingHero && !(ready && acted >= 5)) {
                            val l = game.table!!.legal()
                            game.heroAct(holdem.Action(if (l.toCall > 0) holdem.Act.Call else holdem.Act.Check))
                            acted++
                        }
                    }
                    while (acted < 3 + i * 2) step()
                    while (!(if (ready) game.st.awaitingHero else game.st.handOver)) step()
                    lab.settings.speed = "normal"
                    capture(if (ready) "poker-table" else "poker-hand-over") { PokerTable(lab, nav, preset = game) }
                }
                capture("poker-stats") { PokerStats(lab, nav) }
                capture("poker-hand") { PokerHand(lab, lab.history.hands.size - 1) }
                capture("poker-learn") { PokerLearn(lab, nav) }
                capture("poker-chapter") { PokerChapter(lab, nav, 1) }
                capture("poker-ranges") { PokerRanges() }
                capture("poker-settings") { PokerSettings(lab, nav) }
                for (k in holdem.DrillKind.entries) capture("poker-drill-${k.name.lowercase()}") { PokerDrill(lab, nav, holdem.drillInfo(k).key, holdem.Rng(5)) }
                for (mode in modes) {
                    capture("setup-${mode.key}") { Setup(mode, data) {} }
                    capture(mode.key) { Play(mode, data) {} }
                }
            } finally {
                scene.close()
            }
        }
    }
}
