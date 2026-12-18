import androidx.compose.ui.test.*
import java.io.File
import kotlin.io.path.createTempDirectory
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertTrue

// Clicks through Hold'em Lab like a player: hands at the table, every drill, the course, ranges,
// stats, a replayed hand and settings, then checks what was saved.
@OptIn(ExperimentalTestApi::class)
class PokerPlayTest {
    private fun ComposeUiTest.pump(ms: Long = 100) {
        mainClock.advanceTimeBy(ms)
        Thread.sleep(15)
        waitForIdle()
    }

    private fun ComposeUiTest.has(text: String, substring: Boolean = false) =
        onAllNodesWithText(text, substring = substring).fetchSemanticsNodes().isNotEmpty()

    private val raiseButton = (hasText("Raise to ", substring = true) or hasText("Bet ", substring = true) or hasText("All-in ", substring = true)) and hasClickAction()
    private val callButton = (hasText("Check", substring = true) or hasText("Call ", substring = true)) and hasClickAction()
    private val foldButton = hasText("Fold", substring = true) and hasClickAction()

    private fun ComposeUiTest.tap(text: String) {
        val node = onAllNodes(hasText(text) and hasClickAction()).onFirst()
        runCatching { node.performScrollTo() }
        node.performClick()
    }

    private fun ComposeUiTest.back() = tap("‹")

    @Test fun playThroughHoldemLab() = runComposeUiTest {
        val folder = createTempDirectory().toFile()
        val data = Notebook(File(folder, "practice.properties"))
        val lab = pokerData(data)
        lab.settings.speed = "instant"
        setContent { TraderApp(data, ::desktopImage) }

        tap("Hold'em")
        tap("Play")

        var clicks = 0
        var raises = 0
        var guard = 0
        while (lab.history.hands.size < 12 && guard++ < 20000) {
            pump()
            val raise = onAllNodes(raiseButton).fetchSemanticsNodes()
            val call = onAllNodes(callButton).fetchSemanticsNodes()
            if (call.isNotEmpty()) {
                if (clicks % 4 == 3 && raise.isNotEmpty()) {
                    onAllNodes(raiseButton).onFirst().performClick()
                    raises++
                } else if (clicks % 7 == 5 && onAllNodes(foldButton and isEnabled()).fetchSemanticsNodes().isNotEmpty()) onNode(foldButton).performClick()
                else onAllNodes(callButton).onFirst().performClick()
                clicks++
            } else if (has("Rebuy", true)) onNodeWithText("Rebuy", substring = true).performClick()
        }
        assertTrue(lab.history.hands.size >= 12, "hands played: ${lab.history.hands.size}")
        assertTrue(clicks > 10 && raises > 0, "clicks $clicks raises $raises")
        assertTrue(lab.progress.totals().decisions >= clicks - 1)
        // The coach graded something and the "What should I do?" hint works when it is our turn.
        while (onAllNodes(callButton).fetchSemanticsNodes().isEmpty()) pump()
        if (has("What should I do?")) tap("What should I do?")
        onNodeWithText("Suggested:", substring = true).assertExists()
        tap("New game")
        onNodeWithText("Start a new game?").assertExists()
        onAllNodesWithText("New game").onLast().performClick()
        back()

        // Drills: answer one of each kind and move on to the next question.
        tap("Drills")
        for (title in listOf("Preflop decisions", "Equity estimation", "Pot odds & bet math", "Counting outs", "Read the showdown")) {
            onNodeWithText(title).performScrollTo().performClick()
            when (title) {
                "Preflop decisions" -> tap("Fold")
                "Equity estimation", "Counting outs" -> tap("Submit")
                "Pot odds & bet math" -> onAllNodesWithText("%", substring = true).filter(hasClickAction()).onFirst().performClick()
                else -> tap("Player 1")
            }
            onNodeWithText("Score", substring = true).assertExists()
            tap("Next question")
            onNodeWithText("Next question").assertDoesNotExist()
            back()
        }
        assertEquals(5, lab.progress.drills.size)
        back()

        // Learn: read two chapters in a row and follow a drill link.
        tap("Learn")
        onNodeWithText("0 of 12 chapters read").assertExists()
        tap("1. Welcome to poker")
        tap("Mark read · next chapter")
        onNodeWithText("The ten hands, best to worst").assertExists()
        tap("Practise: Read the showdown drill")
        onNodeWithText("Who wins at showdown?").assertExists()
        back()
        tap("Mark read · next chapter")
        back()
        onNodeWithText("2 of 12 chapters read").assertExists()
        back()

        // Ranges: switch seats.
        tap("Opening ranges")
        tap("BTN")
        onNodeWithText("Open-raise", substring = true).assertTextContains("BTN", substring = true)
        back()

        // Stats and a replayed hand.
        tap("Stats & hand history")
        onNodeWithText("Hands").assertExists()
        onAllNodesWithText("#", substring = true).filter(hasClickAction()).onFirst().performScrollTo().performClick()
        onNodeWithText("ACTION").performScrollTo().assertExists()
        back()
        back()

        // Settings are saved to disk.
        tap("Settings")
        tap("Tournament")
        tap("Shark tank")
        back()
        onNodeWithText("TOURNAMENT").assertExists()
        val saved = holdem.PokerData(holdem.PokerFiles(File(folder, "poker"))).also { it.load() }
        assertEquals("tournament", saved.settings.mode)
        assertEquals("sharks", saved.settings.lineup)
        assertEquals(lab.history.hands.size, saved.history.hands.size)
        assertEquals(2, saved.progress.learnRead.size)
        assertTrue(saved.progress.hands.size >= 12)
        back()
        onNodeWithText("Toilet Trader").assertExists()
        folder.deleteRecursively()
    }
}
