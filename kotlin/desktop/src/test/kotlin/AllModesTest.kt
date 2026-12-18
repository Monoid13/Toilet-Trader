import androidx.compose.ui.test.*
import java.io.File
import kotlin.io.path.createTempDirectory
import kotlin.test.Test
import kotlin.test.assertTrue

// Opens every practice mode from the home screen, starts it, taps around and leaves.
@OptIn(ExperimentalTestApi::class)
class AllModesTest {
    @Test fun everyModeStartsAndLeaves() = runComposeUiTest(testTimeout = kotlin.time.Duration.parse("10m")) {
        val folder = createTempDirectory().toFile()
        val data = Notebook(File(folder, "practice.properties"))
        data.put("ask", "no")
        setContent { TraderApp(data, ::desktopImage) }
        val skip = setOf("‹", "End", "Practice", "Learn", "Study", "Progress")
        var visited = 0
        for (mode in modes.filter { it.key != "poker" && it.key != "daily" && it.key != "review" }) {
            val tile = onAllNodes(hasText(mode.short) and hasClickAction()).onFirst()
            runCatching { tile.performScrollTo() }
            println("MODE ${mode.key}")
            tile.performClick()
            assertTrue(onAllNodesWithText(mode.title).fetchSemanticsNodes().isNotEmpty(), mode.key)
            onAllNodes(hasText("Start", substring = true) and hasClickAction()).onFirst().performClick()
            repeat(6) { round ->
                mainClock.advanceTimeBy(700)
                val buttons = onAllNodes(hasClickAction()).fetchSemanticsNodes().filter { n ->
                    val text = (if (n.config.contains(androidx.compose.ui.semantics.SemanticsProperties.Text)) n.config[androidx.compose.ui.semantics.SemanticsProperties.Text].joinToString("") else "")
                    text.isNotEmpty() && text !in skip
                }
                if (buttons.isNotEmpty()) {
                    val pick = buttons[(round * 7 + mode.key.length) % buttons.size]
                    onAllNodes(hasClickAction()).filter(SemanticsMatcher("id") { it.id == pick.id }).onFirst().performClick()
                }
            }
            if (onAllNodesWithText("End").fetchSemanticsNodes().isNotEmpty()) onNodeWithText("End").performClick()
            while (onAllNodesWithText("‹").fetchSemanticsNodes().isNotEmpty()) onNodeWithText("‹").performClick()
            onNodeWithText("Toilet Trader").assertExists()
            visited++
        }
        assertTrue(visited >= 50, "visited $visited")
        folder.deleteRecursively()
    }
}
