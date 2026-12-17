import java.io.File
import java.time.LocalDate
import kotlin.io.path.createTempDirectory
import kotlin.test.*

class PracticeTest {
    private val notebook = Notebook(File(createTempDirectory().toFile(), "test.properties"))

    @Test fun papersAndLessons() {
        assertEquals(55, modes.map { it.key }.toSet().size)
        assertEquals(48, lessons.size)
        assertEquals(lessons.size, lessons.distinctBy { it.id }.size)
        assertTrue(searchLessons("variance").isNotEmpty())
        for (name in formats.keys + listOf("daily", "matrix", "stats", "eighty", "orderbook", "options",
            "probability", "counting", "wholenumbers", "fairprice", "sequences-hard", "sizeup", "sequences", "arrows")) {
            val cards = questions(name, PracticeRandom("42"), notebook)
            assertTrue(cards.isNotEmpty(), name)
            val plan = planFor(name, cards.size)
            val round = Round(name, cards, plan, 10L)
            for (card in cards) {
                assertTrue(card.prompt.isNotBlank(), name)
                if (card.options.isNotEmpty()) assertEquals(1, card.options.count { it == card.answer }, name)
                round.revealed = true
                round.submit(card.answer, 11L)
            }
            assertTrue(round.complete)
            assertEquals(cards.size, round.correct)
            if (name in formats) assertEquals(10.0, round.history)
        }
        val day = LocalDate.of(2026, 12, 16)
        assertEquals(30, daily(day).size)
        assertEquals(daily(day), daily(day))
        assertNotEquals(daily(day), daily(day.plusDays(1)))
    }

    // The Daily Workout from 1 December 2026 for 40 days, as the native generators made it.
    @Test fun dailyMatchesNative() {
        val out = StringBuilder()
        for (i in 0 until 40) for (c in daily(LocalDate.of(2026, 12, 1).plusDays(i.toLong()))) {
            out.append(c.topic + "|" + (if (c.topic in bookTopics) "BOOK" else c.prompt) + "|" + c.answer + "|" +
                c.options.joinToString("") { "$it;" } + "|" + c.why + "\n")
        }
        assertEquals(968047457, out.toString().hashCode())
    }

    @Test fun generatedPapers() {
        for (key in listOf("orderbook", "options", "stats", "matrix", "fairprice", "probability", "counting", "wholenumbers",
            "sequences-hard", "estimates")) repeat(5) { seed ->
            val cards = questions(key, PracticeRandom("${seed + 3}"), notebook)
            if (key != "estimates") assertEquals(cards.size, cards.distinctBy { it.prompt }.size, key)
            for (card in cards) {
                if (card.options.isNotEmpty()) {
                    assertEquals(if (key == "orderbook" || key == "options" || key == "stats" || key == "matrix" || key == "fairprice") 5
                        else card.options.size, card.options.distinct().size, key)
                    assertTrue(card.answer in card.options, key)
                } else assertTrue(card.accepts(card.answer), key + ": " + card.answer)
                if (key == "matrix") {
                    val grid = card.prompt.split(' ')
                    assertEquals(8, grid.size)
                    assertTrue((grid + card.options).all { it.matches(Regex("[0-4][1-4][0-2][0-3][0-3]")) })
                }
            }
        }
    }

    @Test fun deadlinesAndGrading() {
        val items = List(5) { Card("math", "1/2", "0.5") }
        val round = Round("test", items, Plan(3, 5, 2, 4, true), 0)
        round.submit("0.5", 50)
        assertTrue(round.answers.isEmpty())
        round.revealed = true
        round.submit("1/2", 500)
        round.submit(null, 600)
        round.submit("0.5", 2000)
        assertTrue(round.second)
        assertFalse(round.revealed)
        assertEquals(3, round.answers.size)
        assertEquals(1, round.skipped)
        assertEquals(1, round.correct)
        assertFalse(round.answers.last().reached)
        round.expire(6000)
        assertTrue(round.complete)
        assertEquals(3, round.answers.count { !it.reached })
        assertFalse(items.first().accepts("5,0%"))
        assertFalse(items.first().accepts("0/0"))
        val estimate = Card("Estimate", "An estimate", "25%", tolerance = .5, loose = 1.0)
        assertTrue(estimate.accepts("24.5"))
        assertTrue(estimate.accepts("25.5%"))
        assertTrue(Response(estimate, "26", true).close)
        assertFalse(Response(estimate, "26.01", true).close)
    }

    @Test fun storageAndReview() {
        val file = File(createTempDirectory().toFile(), "nested/practice.properties")
        val book = Notebook(file)
        val date = LocalDate.of(2026, 12, 16)
        book.record("daily", 28.5, date)
        book.record("daily", 0.0, date)
        book.record("daily", 20.0, date.plusDays(1))
        book.store(Card("Quiz", "2 × 3", "6", "3 + 3", listOf("6", "8")), false, date)
        val reload = Notebook(file)
        assertEquals(2, reload.streak(date.plusDays(2)))
        assertEquals(listOf(20.0, 28.5), reload.scores("daily"))
        assertTrue(reload.cards(false, date).isEmpty())
        val card = reload.cards(false, date.plusDays(1)).single()
        assertEquals("2 × 3", card.prompt)
        assertEquals(listOf("6", "8"), card.options)
        for (offset in listOf(1L, 4L, 11L)) {
            assertTrue(reload.cards(false, date.plusDays(offset - 1)).isEmpty())
            assertEquals(card, reload.cards(false, date.plusDays(offset)).single())
            reload.schedule(card.id, true, date.plusDays(offset))
        }
        assertTrue(reload.cards(false, early = true).isEmpty())
    }

    @Test fun numericalExercises() {
        val rng = Draws(PracticeRandom("108"))
        for (c in rng.sums(1000)) {
            val (left, op, right) = c.prompt.split(" ")
            val a = left.toInt()
            val b = right.toInt()
            val n = c.answer.toInt()
            assertTrue(when (op) {
                "+" -> n - a == b
                "−" -> n + b == a
                "×" -> n % a == 0 && n / a == b
                else -> n * b == a
            })
        }
        repeat(100) {
            val round = rng.positionRound(it % 3 + 1)
            assertEquals(round.fills.sumOf { f -> (round.mark - f.price).toLong() * f.side * f.qty }.toDouble(), round.pnl)
            assertEquals(2, gradePositionPnl(round.pnl, round.pnl))
            assertEquals(1, gradePositionPnl(round.pnl, round.pnl + 2))
            val item = rng.codeItem()
            assertEquals(4, item.choices.distinct().size)
            assertEquals(item.code, item.choices[item.correct])
        }
        assertEquals(50, rangeScore(false, 10.0, 20.0, 20.0))
        assertEquals(0, rangeScore(false, 10.0, 20.0, 21.0))
        assertEquals(90, rangeScore(true, 1.0, 2.0, 1.0))
        assertEquals(67, rangeScore(true, 1.0, 10.0, 5.0))
        assertEquals(76, rangeScore(true, 1.0, 2.0, 2.2))
        assertEquals(2500000.0, quantity("2.5M"))
        listOf("NaN", "3kk", "-1", "0", "M").forEach { assertNull(quantity(it)) }
        val etf = EtfSim(PracticeRandom("9"))
        repeat(480) {
            etf.tick()
            for (i in 0..3) assertTrue(etf.bid(i) < etf.ask(i))
        }
        val spread = etf.ask(0) - etf.bid(0)
        repeat(10) { assertTrue(etf.trade(0, true)) }
        assertFalse(etf.trade(0, true))
        assertEquals(-spread * 10.0 / 2, etf.pnlAtMid)
        repeat(10) { assertTrue(etf.trade(0, false)) }
        assertEquals(etf.pnlAtMid, etf.pnlIfClosed)
    }
}
