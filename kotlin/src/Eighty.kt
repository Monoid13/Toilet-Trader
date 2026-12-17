@file:OptIn(ExperimentalJsExport::class)

@JsExport
class CategoryResult(val name: String, val total: Int) {
    var correct = 0
    var wrong = 0
    var skipped = 0
}

@JsExport
class MissedSum(val text: String, val answer: String, val given: String)

@JsExport
class EightySession(stream: PracticeRandom) {
    private val paper = Draws(stream).arithmeticItems(80)
    private val missed = mutableListOf<MissedSum>()
    val breakdown = paper.groupBy { it.category }.entries.sortedBy { it.key }
        .map { CategoryResult(it.value.first().categoryName, it.value.size) }.toTypedArray()
    val mistakes get() = missed.toTypedArray()
    val total get() = paper.size
    val index get() = correct + wrong + skipped
    private val current get() = paper.getOrNull(index)
    val question get() = current?.text ?: ""
    val categoryName get() = current?.categoryName ?: ""
    val correctChoice get() = current?.correct ?: -1
    val choices get() = current?.choices?.toTypedArray() ?: emptyArray<String>()
    var correct = 0
        private set
    var wrong = 0
        private set
    var skipped = 0
        private set

    fun score(negativeMarking: Boolean) = correct - if (negativeMarking) wrong else 0

    fun submit(choice: Int): String {
        val item = current ?: return ""
        val category = breakdown[item.category]
        return when (choice) {
            -1 -> {
                skipped++
                category.skipped++
                missed.add(MissedSum(item.text, item.answer, ""))
                "skipped"
            }
            item.correct -> {
                correct++
                category.correct++
                "correct"
            }
            in item.choices.indices -> {
                wrong++
                category.wrong++
                missed.add(MissedSum(item.text, item.answer, item.choices[choice]))
                "wrong"
            }
            else -> ""
        }
    }
}
