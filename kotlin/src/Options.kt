@file:OptIn(ExperimentalJsExport::class)

import kotlin.math.abs
import kotlin.math.ln
import kotlin.math.sqrt

// Options Basics: payoffs, parity, spreads, straddles, delta and the Greeks,
// as five-choice questions built from named mistakes.
@JsExport
class OptionsQuestion internal constructor(
    val text: String, val choices: Array<String>, val correct: Int, val explanation: String, val category: Int,
    val tier: Int, internal val variant: Int = 0
) {
    val answer get() = choices[correct]
    val categoryName get() = optionsCategoryName(category)
    internal fun withVariant(v: Int) = OptionsQuestion(text, choices, correct, explanation, category, tier, v)
}

@JsExport
fun optionsCategoryName(category: Int) = listOf("Payoffs", "Intrinsic & time value", "Put-call parity", "Spreads",
    "Straddles & strangles", "Straddle rule of thumb", "Delta & hedging", "Greeks & price bounds").getOrElse(category) { "" }

internal fun optionsCategoryTier(category: Int) = when (category) {
    0, 1 -> 1
    2, 3, 4 -> 2
    else -> 3
}

internal fun optionsVariantCount(category: Int) = listOf(8, 6, 7, 19, 9, 5, 9, 6)[category]

internal fun formatOptionsNumber(value: Double) = formatStatsNumber(value)
internal fun callPayoff(spot: Double, strike: Double) = maxOf(0.0, spot - strike)
internal fun putPayoff(spot: Double, strike: Double) = maxOf(0.0, strike - spot)
internal fun normalCdf(x: Double) = 1.0 - normalUpperTail(x)

internal fun bsCall(spot: Double, strike: Double, sigma: Double, years: Double): Double {
    val vol = sigma * sqrt(maxOf(0.0, years))
    if (vol <= 0 || spot <= 0 || strike <= 0) return callPayoff(spot, strike)
    val d1 = (ln(spot / strike) + vol * vol / 2) / vol
    return spot * normalCdf(d1) - strike * normalCdf(d1 - vol)
}

internal fun bsPut(spot: Double, strike: Double, sigma: Double, years: Double) = bsCall(spot, strike, sigma, years) - spot + strike
internal fun straddleApprox(spot: Double, sigma: Double, years: Double) = 0.8 * sigma * spot * sqrt(maxOf(0.0, years))

private const val minus = "−"
private const val times = "×"
private const val root = "√"
private const val sigmaSign = "σ"
private const val about = "≈"

private fun n(v: Double) = formatOptionsNumber(v)
private fun n(v: Int) = formatOptionsNumber(v.toDouble())
private fun i2s(v: Int) = formatOptionsNumber(v.toDouble())
private fun pct(fraction: Double) = formatOptionsNumber(fraction * 100) + "%"
private fun maxText(a: Double, b: Double) = "max(" + n(a) + " $minus " + n(b) + ", 0)"
private fun maxText(a: Int, b: Int) = maxText(a.toDouble(), b.toDouble())

private fun Draws.half(lo: Double, hi: Double) = lo + 0.5 * int(0, cLround((hi - lo) * 2).toInt())
private fun Draws.half(lo: Int, hi: Int) = half(lo.toDouble(), hi.toDouble())

// "an 80-strike call", "an at-the-money call", "a 180-strike put".
private fun article(word: String): String {
    if (word.isEmpty()) return "a"
    val c = word[0]
    val length = word.indexOfFirst { it !in '0'..'9' }.let { if (it < 0) word.length else it }
    val spoken = c == '8' || ((length == 2 || length == 5) && (word.startsWith("11") || word.startsWith("18")))
    if (length > 0) return if (spoken) "an" else "a"
    return if (c in "aeiouAEIOU") "an" else "a"
}

private fun capitalised(text: String) = if (text.isNotEmpty() && text[0] in 'a'..'z') text[0].uppercaseChar() + text.substring(1) else text

private class OptionStyle(var grid: Double = 0.01, var gap: Double = 0.0, var step: Double = 1.0,
                    var allowNegative: Boolean = false, var suffix: String = "")

private fun Draws.place(answer: String, wrong: List<String>): Pair<Array<String>, Int> {
    val correct = int(0, 4)
    val choices = wrong.toMutableList()
    choices.add(correct, answer)
    return choices.toTypedArray() to correct
}

private fun Draws.numeric(category: Int, text: String, explanation: String, answer: Double, mistakes0: List<Double>,
                          style: OptionStyle = OptionStyle()): OptionsQuestion {
    fun snap(v: Double) = cRound(v / style.grid) * style.grid
    fun label(v: Double) = formatOptionsNumber(v) + style.suffix
    val a = snap(answer)
    val taken = mutableListOf(a)
    val labels = mutableListOf<String>()
    fun tryAdd(v0: Double) {
        if (labels.size >= 4 || !v0.isFinite()) return
        val v = snap(v0)
        if (!style.allowNegative && v < 0) return
        if (taken.any { abs(it - v) < maxOf(style.gap, style.grid * 0.5) }) return
        val s = label(v)
        if (s == label(a) || s in labels) return
        taken.add(v)
        labels.add(s)
    }
    val mistakes = mistakes0.toMutableList()
    shuffle(mistakes)
    for (m in mistakes) tryAdd(m)
    var k = 1
    while (labels.size < 4 && k < 1000) {
        val sign = if (chance(0.5)) 1.0 else -1.0
        tryAdd(a + sign * k * style.step)
        tryAdd(a - sign * k * style.step)
        k++
    }
    val (choices, correct) = place(label(a), labels)
    return OptionsQuestion(text, choices, correct, explanation, category, optionsCategoryTier(category))
}

private fun Draws.textChoices(category: Int, text: String, explanation: String, answer: String,
                              wrong0: List<String>): OptionsQuestion {
    val wrong = wrong0.toMutableList()
    shuffle(wrong)
    val picked = mutableListOf<String>()
    for (w in wrong) if (w != answer && w !in picked && picked.size < 4) picked.add(w)
    val (choices, correct) = place(answer, picked)
    return OptionsQuestion(text, choices, correct, explanation, category, optionsCategoryTier(category))
}

private fun d(v: Int) = v.toDouble()

private fun Draws.payoff(variant: Int): OptionsQuestion {
    if (variant >= 4) return payoffMore(variant)
    val strike = 5 * int(7, 36)
    val isCall = chance(0.5)
    val itm = chance(0.65)
    val dd = int(1, 15)
    val spot = strike + if (isCall == itm) dd else -dd
    val own = if (isCall) callPayoff(d(spot), d(strike)) else putPayoff(d(spot), d(strike))
    val other = if (isCall) putPayoff(d(spot), d(strike)) else callPayoff(d(spot), d(strike))
    val raw = d(if (isCall) spot - strike else strike - spot)
    val premium = half(1, 12)
    val name = if (isCall) "call" else "put"
    val option = i2s(strike) + "-strike " + name
    val atExpiry = " At expiry the stock is at " + i2s(spot) + "."
    val rule = "A $name pays " + (if (isCall) "max(S $minus K, 0) = " + maxText(spot, strike)
    else "max(K $minus S, 0) = " + maxText(strike, spot)) + " = " + n(own) + " at expiry."
    val style = OptionStyle(allowNegative = true)
    val cat = 0
    return when (variant) {
        0 -> numeric(cat, "You are long " + article(option) + " " + option + "." + atExpiry + " What is the payoff?", rule, own,
            listOf(other, raw, -own, abs(raw), own + 5), style)
        1 -> numeric(cat, "You are short " + article(option) + " " + option + "." + atExpiry + " What is your payoff, leaving out the premium?",
            rule + " The seller pays that, so the payoff is " + n(-own) + ".", -own, listOf(own, -other, -raw, raw, -abs(raw)), style)
        2 -> numeric(cat, "You paid " + n(premium) + " for " + article(option) + " " + option + "." + atExpiry + " What is your profit?",
            rule + " Take off the " + n(premium) + " you paid: " + n(own) + " $minus " + n(premium) + " = " + n(own - premium) + ".",
            own - premium, listOf(own, own + premium, other - premium, premium - own, raw - premium), style)
        else -> numeric(cat, "You sold " + article(option) + " " + option + " for " + n(premium) + "." + atExpiry + " What is your profit?",
            rule + " You keep the " + n(premium) + " you received and pay what the option is worth: " + n(premium) + " $minus " +
                n(own) + " = " + n(premium - own) + ".",
            premium - own, listOf(-own, premium + own, premium - other, own - premium, premium - raw), style)
    }
}

private fun Draws.intrinsicValue(variant: Int): OptionsQuestion {
    if (variant >= 3) return intrinsicMore(variant)
    val cat = 1
    val strike = 5 * int(7, 36)
    val isCall = chance(0.5)
    val itm = chance(0.65)
    val dd = int(1, 15)
    val spot = strike + if (isCall == itm) dd else -dd
    val own = if (isCall) callPayoff(d(spot), d(strike)) else putPayoff(d(spot), d(strike))
    val name = if (isCall) "call" else "put"
    val option = i2s(strike) + "-strike " + name
    val timeValue = half(0.5, 6.0)
    val price = own + timeValue
    val intrinsic = "Intrinsic value is what the option would pay if exercised now: " +
        (if (isCall) "max(S $minus K, 0) = " + maxText(spot, strike) else "max(K $minus S, 0) = " + maxText(strike, spot)) +
        " = " + n(own) + "."
    return when (variant) {
        0 -> numeric(cat, "The stock is at " + i2s(spot) + ". " + capitalised(article(option)) + " " + option + " costs " + n(price) +
            ". What is its time value?",
            intrinsic + " Time value is the rest of the price: " + n(price) + " $minus " + n(own) + " = " + n(timeValue) + ".",
            timeValue, listOf(price, own, price - abs(spot - strike), price + own, d(abs(spot - strike))))
        1 -> numeric(cat, "The stock is at " + i2s(spot) + ". " + capitalised(article(option)) + " " + option + " costs " + n(price) +
            ". What is its intrinsic value?",
            intrinsic + " The other " + n(timeValue) + " of the price is time value.",
            own, listOf(price, timeValue, if (own > 0) 0.0 else d(abs(spot - strike)), own + 1))
        else -> {
            val dist = i2s(dd)
            val answer = if (itm) "In the money, intrinsic value $dist" else "Out of the money, intrinsic value 0"
            textChoices(cat, "The stock is at " + i2s(spot) + ". " + capitalised(article(option)) + " " + option + " is:",
                (if (isCall) "A call is in the money when the stock is above the strike."
                else "A put is in the money when the stock is below the strike.") + " " + intrinsic,
                answer, listOf("In the money, intrinsic value $dist", "Out of the money, intrinsic value 0",
                    "In the money, intrinsic value 0", "Out of the money, intrinsic value $dist", "At the money, intrinsic value 0"))
        }
    }
}

private fun Draws.putCallParity(variant: Int): OptionsQuestion {
    if (variant >= 5) return parityMore(variant)
    val cat = 2
    val strike = 5 * int(8, 36)
    val spot = strike + int(-10, 10)
    val sk = d(spot - strike)
    val intro = "No interest. The stock is at " + i2s(spot) + "; the " + i2s(strike) + "-strike call and put have the same expiry."
    val parity = "Put-call parity: C $minus P = S $minus K"
    val style = OptionStyle(step = 0.5)
    return when (variant) {
        0 -> {
            val put = maxOf(0.0, -sk) + half(1, 8)
            val call = put + sk
            numeric(cat, intro + " The call costs " + n(call) + ". What should the put cost?",
                parity + ", so P = C $minus S + K = " + n(call) + " $minus " + i2s(spot) + " + " + i2s(strike) + " = " + n(put) + ".",
                put, listOf(call + sk, call, abs(sk), call + abs(sk), put + 1), style)
        }
        1 -> {
            val put = maxOf(0.0, -sk) + half(1, 8)
            val call = put + sk
            numeric(cat, intro + " The put costs " + n(put) + ". What should the call cost?",
                parity + ", so C = P + S $minus K = " + n(put) + " + " + i2s(spot) + " $minus " + i2s(strike) + " = " + n(call) + ".",
                call, listOf(put - sk, put, abs(sk), put + abs(sk), call + 1), style)
        }
        2 -> {
            val discount = int(1, 5)
            val pv = strike - discount
            val ss = d(spot - pv)
            val put = maxOf(0.0, -ss) + half(1, 8)
            val call = put + ss
            numeric(cat, "The stock is at " + i2s(spot) + ". " + capitalised(article(i2s(strike))) + " " + i2s(strike) +
                "-strike put costs " + n(put) + ". With interest, " + i2s(strike) + " paid at expiry is worth " + i2s(pv) +
                " today. What should the call with the same strike and expiry cost?",
                "With interest, parity uses the present value of the strike: C $minus P = S $minus PV(K). So C = " + n(put) + " + " +
                    i2s(spot) + " $minus " + i2s(pv) + " = " + n(call) + ".",
                call, listOf(put + sk, put - ss, put - sk, call + discount * 2, put), style)
        }
        3 -> {
            val put = maxOf(0.0, -sk) + half(1, 8)
            val call = put + sk
            numeric(cat, "No interest. The " + i2s(strike) + "-strike call costs " + n(call) + " and the put with the same " +
                "strike and expiry costs " + n(put) + ". Where is the stock?",
                parity + ", so S = C $minus P + K = " + n(call) + " $minus " + n(put) + " + " + i2s(strike) + " = " + i2s(spot) + ".",
                d(spot), listOf(strike - call + put, strike + call + put, d(strike), strike - call - put), style)
        }
        else -> {
            val timeValue = half(3, 8)
            val put = maxOf(0.0, -sk) + timeValue
            val gap = half(1.0, 2.5)
            val callRich = chance(0.5)
            val call = put + sk + if (callRich) gap else -gap
            val rich = if (callRich) "Sell the call, buy the put, buy the stock" else "Buy the call, sell the put, sell the stock"
            val wrong = mutableListOf("No trade: the prices are fair")
            for (c in 0..1) for (p in 0..1) for (s in 0..1)
                wrong.add((if (c == 1) "Sell" else "Buy") + " the call, " + (if (p == 1) "sell" else "buy") + " the put, " +
                    (if (s == 1) "sell" else "buy") + " the stock")
            textChoices(cat, intro + " The call costs " + n(call) + " and the put " + n(put) + ". Which trade locks in a riskless profit?",
                parity + " = " + n(sk) + ", but here C $minus P = " + n(call - put) + ". The call is " +
                    (if (callRich) "too dear" else "too cheap") + " against the put. " +
                    (if (callRich) "Selling the call and buying the put is a short stock at " + i2s(strike) + "; buy the stock to cover it."
                    else "Buying the call and selling the put is a long stock at " + i2s(strike) + "; sell the stock against it.") +
                    " You lock in " + n(gap) + " per share.",
                rich, wrong)
        }
    }
}

private fun Draws.spreads(variant: Int): OptionsQuestion {
    val cat = 3
    val style = OptionStyle(step = 0.5)
    if (variant >= 16) {
        val k = 5 * int(8, 30)
        val w = if (chance(0.5)) 5 else 10
        val c = half(0.5, w - 0.5)
        val intro = "Butterfly: buy one " + i2s(k - w) + " call, sell two " + i2s(k) + " calls and buy one " + i2s(k + w) +
            " call, same expiry, for a net cost of " + n(c) + ". "
        val pays = "It pays nothing outside " + i2s(k - w) + "–" + i2s(k + w) + " and most, " + i2s(w) + ", at " + i2s(k) + "."
        if (variant == 16) return numeric(cat, intro + "What is the most you can make?",
            pays + " Take off the cost: " + i2s(w) + " $minus " + n(c) + " = " + n(w - c) + ".",
            w - c, listOf(d(w), w + c, c, 2.0 * w - c), style)
        if (variant == 17) return numeric(cat, intro + "What is the lower breakeven at expiry?",
            pays + " Above " + i2s(k - w) + " it pays the stock minus " + i2s(k - w) + ", which covers the " + n(c) + " at " +
                i2s(k - w) + " + " + n(c) + " = " + n(k - w + c) + ".",
            k - w + c, listOf(k - c, k - w - c, k + w - c, d(k - w)), style)
        val spot = k + int(-w - 5, w + 5)
        val pays0 = maxOf(0.0, d(w - abs(spot - k)))
        style.allowNegative = true
        return numeric(cat, intro + "At expiry the stock is at " + i2s(spot) + ". What is your profit or loss?",
            pays + " At " + i2s(spot) + " it pays " + n(pays0) + "; less the " + n(c) + " it cost: " + n(pays0 - c) + ".",
            pays0 - c, listOf(pays0, -c, pays0 + c, w - c, c - pays0), style)
    }
    val structure = variant / 4
    val ask = variant % 4
    val width = if (chance(0.5)) 5 else 10
    val low = 5 * int(6, 34)
    val high = low + width
    val net = half(1.0, width - 1.0)
    val cheap = half(0.5, 6.0)
    val dear = cheap + net
    val debit = structure < 2
    val calls = structure == 0 || structure == 2
    val names = listOf("Bull call spread", "Bear put spread", "Bear call spread", "Bull put spread")
    val dearStrike = if (calls) low else high
    val cheapStrike = if (calls) high else low
    val kindName = if (calls) " call" else " put"
    val legs = if (debit) "buy the " + i2s(dearStrike) + kindName + " for " + n(dear) + " and sell the " + i2s(cheapStrike) + kindName + " for " + n(cheap)
    else "sell the " + i2s(dearStrike) + kindName + " for " + n(dear) + " and buy the " + i2s(cheapStrike) + kindName + " for " + n(cheap)
    val cost = if (debit) "The spread costs " + n(dear) + " $minus " + n(cheap) + " = " + n(net) + "."
    else "You take in " + n(dear) + " $minus " + n(cheap) + " = " + n(net) + "."
    val intro = names[structure] + ": " + legs + ", same expiry. "
    val maxProfit = if (debit) width - net else net
    val maxLoss = if (debit) net else width - net
    val be = if (calls) low + net else high - net
    return when (ask) {
        0 -> numeric(cat, intro + "What is the most you can make?",
            cost + if (debit) " At best it pays the gap between the strikes, " + i2s(width) + ", so the most you make is " + i2s(width) +
                " $minus " + n(net) + " = " + n(maxProfit) + "."
            else " At best both options expire worthless and you keep all of it: " + n(net) + ".",
            maxProfit, listOf(d(width), width + net, if (debit) net else width - net, dear, width - dear), style)
        1 -> numeric(cat, intro + "What is the most you can lose?",
            cost + if (debit) " If both options expire worthless you lose all of it: " + n(net) + "."
            else " At worst you pay out the gap between the strikes, " + i2s(width) + ", so you lose " + i2s(width) + " $minus " +
                n(net) + " = " + n(maxLoss) + ".",
            maxLoss, listOf(d(width), dear, if (debit) width - net else net, dear + cheap, width + net), style)
        2 -> numeric(cat, intro + "At what stock price at expiry do you break even?",
            cost + if (calls) " The stock must be " + n(net) + " above " + i2s(low) + " for the " + i2s(low) + " call to be worth that: " +
                i2s(low) + " + " + n(net) + " = " + n(be) + "."
            else " The stock must be " + n(net) + " below " + i2s(high) + " for the " + i2s(high) + " put to be worth that: " +
                i2s(high) + " $minus " + n(net) + " = " + n(be) + ".",
            be, if (calls) listOf(low - net, high + net, high - net, low + dear) else listOf(high + net, low - net, low + net, high - dear),
            style)
        else -> {
            val spot = low + int(-5, width + 5)
            val inside = if (calls) minOf(d(width), d(maxOf(0, spot - low))) else minOf(d(width), d(maxOf(0, high - spot)))
            val pnl = if (debit) inside - net else net - inside
            style.allowNegative = true
            numeric(cat, intro + "At expiry the stock is at " + i2s(spot) + ". What is your profit or loss?",
                cost + " At " + i2s(spot) + " the spread is worth " + n(inside) + " (between 0 and " + i2s(width) + "). " +
                    (if (debit) "Profit = " + n(inside) + " $minus " + n(net) else "Profit = " + n(net) + " $minus " + n(inside)) +
                    " = " + n(pnl) + ".",
                pnl, listOf(inside, -pnl, if (debit) inside + net else net + inside, maxProfit, -maxLoss), style)
        }
    }
}

private fun Draws.straddles(variant: Int): OptionsQuestion {
    if (variant >= 5) return straddlesMore(variant)
    val cat = 4
    val call = half(1.5, 9.0)
    val put = half(1.5, 9.0)
    val total = call + put
    val style = OptionStyle(step = 0.5)
    if (variant < 3) {
        val strike = 5 * int(8, 36)
        val intro = "You buy the " + i2s(strike) + " straddle: the call for " + n(call) + " and the put for " + n(put) + ". "
        val paid = "You paid " + n(call) + " + " + n(put) + " = " + n(total) + " in all."
        return when (variant) {
            0 -> numeric(cat, intro + "What is the upper breakeven at expiry?",
                paid + " Above the strike only the call pays, so the stock must rise to " + i2s(strike) + " + " + n(total) + " = " +
                    n(strike + total) + ".",
                strike + total, listOf(strike + call, strike + put, strike - total, strike + total + 1), style)
            1 -> numeric(cat, intro + "What is the lower breakeven at expiry?",
                paid + " Below the strike only the put pays, so the stock must fall to " + i2s(strike) + " $minus " + n(total) + " = " +
                    n(strike - total) + ".",
                strike - total, listOf(strike - put, strike - call, strike + total, strike - total - 1), style)
            else -> {
                val sign = if (chance(0.5)) 1 else -1
                val spot = strike + sign * int(1, 20)
                val move = d(abs(spot - strike))
                style.allowNegative = true
                numeric(cat, intro + "At expiry the stock is at " + i2s(spot) + ". What is your profit?",
                    paid + " At expiry the straddle pays the distance from the strike, " + n(move) + ". Profit = " + n(move) + " $minus " +
                        n(total) + " = " + n(move - total) + ".",
                    move - total, listOf(move, move + total, total - move, spot - strike - total), style)
            }
        }
    }
    val low = 5 * int(8, 34)
    val high = low + 10
    val intro = "You buy a strangle: the " + i2s(low) + " put for " + n(put) + " and the " + i2s(high) + " call for " + n(call) + ". "
    val paid = "You paid " + n(total) + " in all."
    if (variant == 3) return numeric(cat, intro + "What is the upper breakeven at expiry?",
        paid + " Above " + i2s(high) + " only the call pays, so the stock must reach " + i2s(high) + " + " + n(total) + " = " +
            n(high + total) + ".",
        high + total, listOf(high + call, low + total, high - total, high + put), style)
    return numeric(cat, intro + "What is the lower breakeven at expiry?",
        paid + " Below " + i2s(low) + " only the put pays, so the stock must fall to " + i2s(low) + " $minus " + n(total) + " = " +
            n(low - total) + ".",
        low - total, listOf(low - put, high - total, low + total, low - call), style)
}

private class Horizon(val years: Double, val name: String, val root: String)

private val horizons = listOf(Horizon(1.0, "one-year", "1"), Horizon(0.25, "three-month", "0.5"),
    Horizon(1.0 / 12, "one-month", "0.29"), Horizon(1.0 / 52, "one-week", "0.139"))

private fun Draws.straddleRule(variant: Int): OptionsQuestion {
    if (variant >= 2) return straddleRuleMore(variant)
    val cat = 5
    val vols = listOf(0.15, 0.2, 0.25, 0.3, 0.4, 0.5)
    val spot = 10 * int(5, 20)
    val sigma = pick(vols)
    val rule = "The rule of thumb: an at-the-money straddle costs about 0.8 $times $sigmaSign $times S $times ${root}T."
    if (variant == 0) {
        val h = pick(horizons)
        val price = straddleApprox(d(spot), sigma, h.years)
        val style = OptionStyle()
        style.grid = if (price >= 5) 0.5 else 0.1
        style.gap = maxOf(style.grid, price * 0.12)
        style.step = maxOf(style.gap, price * 0.25)
        val rounded = cRound(price / style.grid) * style.grid
        return numeric(cat, "The stock is at " + i2s(spot) + " and implied volatility is " + pct(sigma) + ". Roughly what does the " +
            h.name + " at-the-money straddle cost?",
            rule + " Here ${root}T $about " + h.root + ", so 0.8 $times " + n(sigma) + " $times " + i2s(spot) + " $times " + h.root +
                " $about " + n(price) + (if (abs(rounded - price) > 0.005) ", so about " + n(rounded) else "") + ".",
            price, listOf(price * 1.25, price * 0.5, 0.8 * sigma * spot * h.years, 0.8 * sigma * spot, price * 2), style)
    }
    val h = horizons[int(0, 1)]
    val price = straddleApprox(d(spot), sigma, h.years)
    val rt = sqrt(h.years)
    return numeric(cat, "The stock is at " + i2s(spot) + " and the " + h.name + " at-the-money straddle costs " + n(price) +
        ". Roughly what implied volatility is that?",
        rule + " Turn it round: $sigmaSign $about straddle / (0.8 $times S $times ${root}T) = " + n(price) + " / (0.8 $times " +
            i2s(spot) + " $times " + h.root + ") = " + pct(sigma) + ".",
        sigma * 100, listOf(100 * price / spot, 100 * price / (0.8 * spot), 100 * price / (0.8 * spot * h.years), sigma * 200,
            sigma * 50, 100 * price / (0.8 * spot) * rt),
        OptionStyle(grid = 1.0, gap = 3.0, step = 5.0, suffix = "%"))
}

private fun Draws.delta(variant: Int): OptionsQuestion {
    if (variant >= 5) return deltaMore(variant)
    val cat = 6
    return when (variant) {
        0 -> {
            val deltas = listOf(0.2, 0.25, 0.3, 0.4, 0.45, 0.6, 0.7, 0.75, 0.8)
            val count = 10 * int(1, 5)
            val dd = pick(deltas)
            val calls = chance(0.6)
            val hedge = count * dd
            numeric(cat, if (calls) "You buy " + i2s(count) + " calls, each on one share, with delta " + n(dd) +
                ". How many shares do you sell to be delta neutral?"
            else "You buy " + i2s(count) + " puts, each on one share, with delta " + minus + n(dd) +
                ". How many shares do you buy to be delta neutral?",
                (if (calls) "Long calls gain when the stock rises: " else "Long puts lose when the stock rises: ") +
                    "the position's delta is " + i2s(count) + " $times " + (if (calls) "" else minus) + n(dd) + " = " +
                    (if (calls) "" else minus) + n(hedge) + " shares. " + (if (calls) "Sell " else "Buy ") + n(hedge) + " shares to cancel it.",
                hedge, listOf(count * (1 - dd), d(count), hedge * 2, hedge / 2), OptionStyle(step = 1.0))
        }
        1 -> {
            val callDelta = 0.05 * int(3, 17)
            numeric(cat, "A call has delta " + n(callDelta) + ". What is the delta of the put with the same strike and expiry?",
                "Call delta $minus put delta = 1 (from put-call parity: C $minus P = S $minus K, and S has delta 1). So the put's delta is " +
                    n(callDelta) + " $minus 1 = " + n(callDelta - 1) + ".",
                callDelta - 1, listOf(1 - callDelta, -callDelta, callDelta, callDelta + 1), OptionStyle(allowNegative = true, step = 0.05))
        }
        2 -> {
            val calls = 10 * int(1, 4)
            val puts = 10 * int(1, 4)
            val callDelta = 0.1 * int(3, 8)
            val putDelta = -0.1 * int(2, 7)
            val shortPuts = chance(0.5)
            val sharesSign = if (chance(0.5)) 1 else -1
            val shares = sharesSign * 5 * int(1, 6)
            val putSide = (if (shortPuts) -1 else 1) * puts * putDelta
            val total = calls * callDelta + putSide + shares
            val sharesText = if (shares > 0) "long " + i2s(shares) + " shares" else "short " + i2s(-shares) + " shares"
            numeric(cat, "You are long " + i2s(calls) + " calls with delta " + n(callDelta) + ", " + (if (shortPuts) "short " else "long ") +
                i2s(puts) + " puts with delta " + n(putDelta) + ", and " + sharesText + ". What is your total delta, in shares?",
                "Add up quantity $times delta, with short positions negative. Calls: " + i2s(calls) + " $times " + n(callDelta) + " = " +
                    n(calls * callDelta) + ". Puts: " + (if (shortPuts) minus else "") + i2s(puts) + " $times " + n(putDelta) + " = " +
                    n(putSide) + ". Shares: " + n(shares) + ". Total " + n(total) + ".",
                total, listOf(calls * callDelta - putSide + shares, calls * callDelta + putSide, calls * callDelta + abs(putSide) + shares, -total),
                OptionStyle(allowNegative = true))
        }
        3 -> {
            val dd = 0.05 * int(2, 18)
            val shown = if (abs(dd - 0.5) < 1e-9) 0.35 else dd
            val isPut = chance(0.35)
            numeric(cat, "A short-dated " + (if (isPut) "put" else "call") + " has delta " + (if (isPut) minus else "") + n(shown) +
                ". Roughly what is the chance it expires in the money?",
                "A handy approximation: the size of an option's delta is roughly the chance it ends in the money. So about " + pct(shown) + ".",
                shown * 100, listOf(100 * (1 - shown), 50.0, 50 * shown, minOf(100.0, 200 * shown)),
                OptionStyle(grid = 1.0, gap = 8.0, step = 10.0, suffix = "%"))
        }
        else -> {
            val where = int(0, 2)
            val names = listOf("deep in-the-money", "at-the-money", "far out-of-the-money")
            val answers = listOf("About 1", "About 0.5", "About 0")
            val why = listOf("A deep in-the-money call moves almost one for one with the stock: it will almost surely be exercised.",
                "An at-the-money call has delta close to 0.5: it is about as likely to end in the money as not.",
                "A far out-of-the-money call barely moves with the stock: it will almost surely expire worthless.")
            textChoices(cat, "What is the delta of " + article(names[where]) + " " + names[where] + " call that expires soon?",
                why[where], answers[where], listOf("About 1", "About 0.5", "About 0", "About 0.25", "About 0.75", "About ${minus}0.5"))
        }
    }
}

private fun signs(gamma: Boolean, theta: Boolean, vega: Boolean): String {
    fun s(plus: Boolean) = if (plus) "+" else minus
    return "Gamma " + s(gamma) + ", theta " + s(theta) + ", vega " + s(vega)
}

private fun Draws.greeksBounds(variant: Int): OptionsQuestion {
    if (variant >= 2) return greeksMore(variant)
    val cat = 7
    if (variant == 0) {
        val positions = listOf("a long straddle", "a short straddle", "a long call", "a long put",
            "a short put", "a short call", "a long strangle", "a short strangle")
        val which = int(0, 7)
        val isLong = "long" in positions[which]
        val wrong = mutableListOf<String>()
        for (g in 0..1) for (t in 0..1) for (v in 0..1) wrong.add(signs(g == 1, t == 1, v == 1))
        return textChoices(cat, "What are the signs of gamma, theta and vega for " + positions[which] + "?",
            if (isLong) "Owning options means long gamma and long vega (you gain from big moves and from higher volatility), " +
                "paid for with time decay: theta is negative."
            else "Selling options is the other side: short gamma and short vega (big moves and rising volatility hurt), " +
                "but time decay pays you: theta is positive.",
            signs(isLong, !isLong, isLong), wrong)
    }
    val spot = 10 * int(6, 15)
    val lo = spot - 10
    val hi = spot + 10
    fun callText(k: Int, price: Double) = i2s(k) + " call at " + n(price)
    fun putText(k: Int, price: Double) = i2s(k) + " put at " + n(price)
    val fine = listOf(
        callText(lo, 10 + half(1, 4)),
        putText(hi, 10 + half(1, 4)),
        callText(spot, half(3, 7)),
        putText(lo, half(0.5, 2.0)),
        i2s(lo) + " and " + i2s(spot) + " calls at 13 and 6",
        i2s(lo) + ", " + i2s(spot) + ", " + i2s(hi) + " calls at 14, 7, 3")
    val over = half(1, 5)
    val bad = listOf(
        callText(lo, spot + over) to "A call can never cost more than the stock: buying the stock instead is always at least as good.",
        putText(spot, spot + over) to "A put can never cost more than its strike: the most it can ever pay is the strike.",
        (i2s(lo) + " and " + i2s(spot) + " calls at 6 and 8") to ("A call with a higher strike can never cost more: it pays less in every case. Buy the " +
            i2s(lo) + " call and sell the " + i2s(spot) + " call for a credit that can never lose."),
        (i2s(lo) + ", " + i2s(spot) + ", " + i2s(hi) + " calls at 14, 9, 2") to ("The butterfly (buy one " + i2s(lo) + " call, sell two " +
            i2s(spot) + " calls, buy one " + i2s(hi) + " call) never pays less than 0, but here it costs 14 $minus 18 + 2 = ${minus}2: " +
            "you are paid to own it."),
        callText(spot - 20, 15.0) to ("The call is below its intrinsic value of " + i2s(spot) + " $minus " + i2s(spot - 20) +
            " = 20: buy it, sell the stock and exercise."),
        (i2s(lo) + " and " + i2s(spot) + " calls at 20 and 6") to "Two calls 10 apart can differ in price by at most 10, the most the spread between them can pay.",
        (i2s(spot) + " call at 6 for one month, 5 for three months") to ("With no interest a longer-dated call is worth at least the " +
            "shorter one with the same strike: it has every right the short one has, for longer. Buy the three-month call and sell " +
            "the one-month call."),
        (i2s(lo) + " and " + i2s(spot) + " puts at 2 and 14") to "Two puts 10 apart can differ in price by at most 10: the put spread between them never pays more than 10.",
        putText(hi, 5.0) to ("The put is below its intrinsic value of " + i2s(hi) + " $minus " + i2s(spot) +
            " = 10: buy it, buy the stock and exercise."))
    val (text, why) = pick(bad)
    return textChoices(cat, "The stock is at " + i2s(spot) + ", no interest, all options have the same expiry unless a quote says " +
        "otherwise. Which of these prices is impossible without an arbitrage? (Judge each answer on its own.)", why, text, fine)
}

private fun Draws.payoffMore(variant: Int): OptionsQuestion {
    val cat = 0
    val style = OptionStyle(allowNegative = true)
    return when (variant) {
        4 -> {
            val strike = 5 * int(7, 36)
            val bought = strike - int(1, 10)
            val premium = half(1, 6)
            val spot = strike + int(-15, 15)
            val owed = callPayoff(d(spot), d(strike))
            val profit = (spot - bought) - owed + premium
            numeric(cat, "You bought the stock at " + i2s(bought) + " and sold the " + i2s(strike) + " call for " + n(premium) +
                ". At expiry the stock is at " + i2s(spot) + ". What is your profit?",
                "Stock: " + i2s(spot) + " $minus " + i2s(bought) + " = " + n(spot - bought) + ". The call you sold costs you " +
                    maxText(spot, strike) + " = " + n(owed) + ". Plus the premium: " + n(spot - bought) + " $minus " + n(owed) + " + " +
                    n(premium) + " = " + n(profit) + ".",
                profit, listOf(spot - bought + premium, (spot - bought) - owed, (spot - bought) + owed + premium, owed, profit - 2 * premium), style)
        }
        5 -> {
            val bought = 5 * int(8, 36)
            val strike = bought - 5 * int(0, 2)
            val premium = half(1, 6)
            val spot = bought + int(-20, 15)
            val paid = putPayoff(d(spot), d(strike))
            val profit = (spot - bought) + paid - premium
            numeric(cat, "You bought the stock at " + i2s(bought) + " and the " + i2s(strike) + " put for " + n(premium) +
                ". At expiry the stock is at " + i2s(spot) + ". What is your profit?",
                "Stock: " + n(spot - bought) + ". The put pays " + maxText(strike, spot) + " = " + n(paid) + ". Less the premium: " +
                    n(spot - bought) + " + " + n(paid) + " $minus " + n(premium) + " = " + n(profit) + ".",
                profit, listOf(spot - bought - premium, (spot - bought) + paid, (spot - bought) - paid - premium, paid - premium, -premium), style)
        }
        6 -> {
            val strike = 5 * int(7, 36)
            val isCall = chance(0.5)
            val pays = int(1, 15)
            val spot = if (isCall) strike + pays else strike - pays
            numeric(cat, "A long " + i2s(strike) + "-strike " + (if (isCall) "call" else "put") + " pays " + i2s(pays) +
                " at expiry. Where is the stock?",
                (if (isCall) "A call pays the amount the stock is above the strike: " + i2s(strike) + " + " + i2s(pays)
                else "A put pays the amount the stock is below the strike: " + i2s(strike) + " $minus " + i2s(pays)) + " = " + i2s(spot) + ".",
                d(spot), listOf(d(if (isCall) strike - pays else strike + pays), d(pays), d(strike),
                    d(if (isCall) strike + 2 * pays else strike - 2 * pays)), OptionStyle())
        }
        else -> {
            val low = 5 * int(7, 34)
            val width = if (chance(0.5)) 5 else 10
            val high = low + width
            val spot = low + int(-5, width + 8)
            val payoff = minOf(d(width), d(maxOf(0, spot - low)))
            numeric(cat, "Long the " + i2s(low) + " call, short the " + i2s(high) + " call; at expiry the stock is at " + i2s(spot) +
                ". What does the spread pay?",
                "The long call pays " + maxText(spot, low) + ", the short call costs " + maxText(spot, high) + ": together between 0 and " +
                    i2s(width) + ", here " + n(payoff) + ".",
                payoff, listOf(d(spot - low), d(width), callPayoff(d(spot), d(high)), d(high - spot)), style)
        }
    }
}

private fun Draws.intrinsicMore(variant: Int): OptionsQuestion {
    val cat = 1
    return when (variant) {
        3 -> {
            val spot = 5 * int(10, 30)
            val isCall = chance(0.5)
            val depth = 5 * int(1, 3)
            val name = if (isCall) " call" else " put"
            val sign = if (isCall) 1 else -1
            val answer = "The " + i2s(spot - sign * depth) + name
            val wrong = (0 until 4).map { "The " + i2s(spot + sign * 5 * it) + name }
            textChoices(cat, "The stock is at " + i2s(spot) + ". Which of these is in the money?",
                (if (isCall) "A call is in the money when its strike is below the stock price; at " + i2s(spot)
                else "A put is in the money when its strike is above the stock price; at " + i2s(spot)) +
                    " the option is exactly at the money, which is not in the money.",
                answer, wrong)
        }
        4 -> {
            val contracts = int(2, 20)
            val strike = 5 * int(7, 36)
            val spot = strike + int(1, 15)
            val total = contracts * 100.0 * (spot - strike)
            numeric(cat, "You hold " + i2s(contracts) + " call contracts, each on 100 shares, with strike " + i2s(strike) +
                ". The stock is at " + i2s(spot) + ". What is their total intrinsic value in dollars?",
                "Each share is worth " + i2s(spot) + " $minus " + i2s(strike) + " = " + i2s(spot - strike) + "; " + i2s(contracts) +
                    " $times 100 shares $times " + i2s(spot - strike) + " = $" + n(total) + ".",
                total, listOf(contracts * (spot - strike) * 1.0, total * 10, 100.0 * (spot - strike), total / 2),
                OptionStyle(grid = 1.0, step = 100.0))
        }
        else -> {
            val strike = 5 * int(7, 36)
            val spot = strike + int(3, 15)
            val gap = half(0.5, 2.5)
            val price = (spot - strike) - gap
            numeric(cat, "The stock is at " + i2s(spot) + " and the " + i2s(strike) + " call is offered at " + n(price) +
                ". What riskless profit per share do you make by buying it, selling the stock and exercising?",
                "Exercising buys the stock at " + i2s(strike) + " to cover the sale at " + i2s(spot) + ": " + i2s(spot - strike) +
                    " in all, for an option that cost " + n(price) + ". Profit " + n(gap) + ".",
                gap, listOf(d(spot - strike), price, gap * 2, gap + 1), OptionStyle(step = 0.5))
        }
    }
}

private fun Draws.parityMore(variant: Int): OptionsQuestion {
    val cat = 2
    val strike = 5 * int(8, 36)
    val k = i2s(strike)
    if (variant == 5) {
        val positions = listOf("long the call and short the put", "short the call and long the put",
            "long the stock and long the put", "long the stock and short the call")
        val which = int(0, 3)
        val all = listOf("Long stock at $k", "Short stock at $k", "A $k call plus $k in cash", "A short $k put plus $k in cash")
        val wrong = all.filterIndexed { i, _ -> i != which }.toMutableList()
        wrong.add("A long $k straddle")
        wrong.add("$k in cash")
        val why = listOf("At expiry the call pays above the strike and the short put costs you below it: either way you end up " +
            "buying the stock at the strike.",
            "The short call and long put mean you sell the stock at the strike whatever happens.",
            "Put-call parity: S + P = C + K. The stock with a put below it behaves like a call plus cash.",
            "Put-call parity: S $minus C = K $minus P. A covered call is a short put plus cash.")
        return textChoices(cat, "No interest; the $k-strike options have the same expiry. Being " + positions[which] + " is the same as:",
            why[which], all[which], wrong)
    }
    val spot = strike + int(-10, 10)
    val sk = d(spot - strike)
    val put = maxOf(0.0, -sk) + half(1, 8)
    val call = put + sk
    return numeric(cat, "No interest. The stock is at " + i2s(spot) + " and the $k-strike call costs " + n(call) +
        ". What does the $k straddle (the call plus the put, same expiry) cost?",
        "Parity gives the put: P = C $minus S + K = " + n(put) + ". Straddle = C + P = 2C $minus (S $minus K) = " + n(call + put) + ".",
        call + put, listOf(2 * call, call + sk, 2 * call + sk, call), OptionStyle(step = 0.5))
}

private fun Draws.straddlesMore(variant: Int): OptionsQuestion {
    val cat = 4
    val call = half(1.5, 9.0)
    val put = half(1.5, 9.0)
    val total = call + put
    val style = OptionStyle(step = 0.5)
    if (variant == 5 || variant == 6) {
        val strike = 5 * int(8, 36)
        val intro = "You sell the " + i2s(strike) + " straddle: the call for " + n(call) + " and the put for " + n(put) + ". "
        if (variant == 5) return numeric(cat, intro + "What is the most you can make?",
            "You keep the whole premium, " + n(total) + ", if the stock ends exactly at " + i2s(strike) + ".",
            total, listOf(call, put, 2 * total, maxOf(call, put)), style)
        val spot = strike + int(-20, 20)
        val move = d(abs(spot - strike))
        style.allowNegative = true
        return numeric(cat, intro + "At expiry the stock is at " + i2s(spot) + ". What is your profit or loss?",
            "You took in " + n(total) + " and pay out the distance from the strike, " + n(move) + ": " + n(total) + " $minus " + n(move) +
                " = " + n(total - move) + ".",
            total - move, listOf(move - total, total, total + move, -move), style)
    }
    if (variant == 7) {
        val low = 5 * int(8, 34)
        val high = low + 10
        val spot = low + int(-15, 25)
        val pays = putPayoff(d(spot), d(low)) + callPayoff(d(spot), d(high))
        style.allowNegative = true
        return numeric(cat, "You buy a strangle: the " + i2s(low) + " put for " + n(put) + " and the " + i2s(high) + " call for " + n(call) +
            ". At expiry the stock is at " + i2s(spot) + ". What is your profit or loss?",
            "It pays " + n(pays) + " at " + i2s(spot) + " (nothing between " + i2s(low) + " and " + i2s(high) + "), less the " + n(total) +
                " paid: " + n(pays - total) + ".",
            pays - total, listOf(pays, -total, total - pays, pays + total, abs(spot - (low + high) / 2.0) - total), style)
    }
    val strike = 5 * int(8, 36)
    val movePct = 100.0 * total / strike
    return numeric(cat, "The " + i2s(strike) + " straddle costs " + n(total) + ". By what percentage must the stock move by expiry for a " +
        "buyer to break even?",
        "It must move by the premium, " + n(total) + ": " + n(total) + " / " + i2s(strike) + " = " + n(cRound(movePct * 10) / 10) + "%.",
        movePct, listOf(100.0 * call / strike, 200.0 * total / strike, 50.0 * total / strike, total),
        OptionStyle(grid = 0.1, gap = 0.3, step = 0.5, suffix = "%"))
}

private fun Draws.straddleRuleMore(variant: Int): OptionsQuestion {
    val cat = 5
    return when (variant) {
        2 -> {
            val vols = listOf(16, 20, 24, 32, 40, 48)
            val spot = 10 * int(5, 20)
            val vol = pick(vols)
            val move = spot * vol / 1600.0
            numeric(cat, "The stock is at " + i2s(spot) + " and its volatility is " + i2s(vol) + "% a year. Roughly how far does it move " +
                "in a day (one standard deviation)?",
                "There are about 256 trading days, and ${root}256 = 16: daily vol $about " + i2s(vol) + "% / 16 = " + n(vol / 16.0) +
                    "%, so " + n(vol / 16.0) + "% of " + i2s(spot) + " = " + n(move) + ".",
                move, listOf(spot * vol / 25200.0, spot * vol / 100.0, spot * vol / 1200.0, move * 16 / 100.0 * 16, move * 2),
                OptionStyle(gap = maxOf(0.01, move * 0.1), step = maxOf(0.05, move * 0.25)))
        }
        3 -> {
            val price = int(2, 10)
            val which = int(0, 2)
            val months = listOf(4, 9)
            if (which < 2) {
                val m = months[which]
                val rt = if (m == 4) 2.0 else 3.0
                numeric(cat, "The one-month at-the-money straddle costs " + i2s(price) + ". Roughly what does the " + i2s(m) +
                    "-month one cost (same volatility)?",
                    "Straddles grow with ${root}T: " + root + i2s(m) + " = " + n(rt) + ", so about " + i2s(price) + " $times " + n(rt) +
                        " = " + n(price * rt) + ".",
                    price * rt, listOf(price * 1.0 * m, price / rt, d(price), price * (m / 2.0)), OptionStyle(grid = 0.1, gap = 0.5))
            } else {
                val week = price * sqrt(12.0 / 52.0)
                numeric(cat, "The one-month at-the-money straddle costs " + i2s(price) + ". Roughly what does the one-week one cost (same volatility)?",
                    "Straddles grow with ${root}T: a week is about 12/52 of a month, and $root(12/52) $about 0.48, so about " +
                        n(cRound(week * 10) / 10) + ".",
                    week, listOf(price / 4.0, price * 12.0 / 52.0, d(price), price / 2.0 + 1), OptionStyle(grid = 0.1, gap = 0.2))
            }
        }
        else -> {
            val moves = listOf(0.5, 1.0, 1.5, 2.0, 2.5, 3.0)
            val dd = pick(moves)
            numeric(cat, "A stock typically moves about " + n(dd) + "% a day (one standard deviation). Roughly what is its annual volatility?",
                "Annual vol $about daily vol $times ${root}256 = " + n(dd) + "% $times 16 = " + n(16 * dd) + "%.",
                16 * dd, listOf(dd * 252, dd * 12, dd * sqrt(52.0), dd * 100, dd * 4), OptionStyle(grid = 1.0, gap = 3.0, step = 5.0, suffix = "%"))
        }
    }
}

private fun Draws.deltaMore(variant: Int): OptionsQuestion {
    val cat = 6
    return when (variant) {
        5 -> {
            val deltaTwentieths = int(4, 12)
            val gammaHundredths = int(1, 10)
            var move = int(1, 5)
            while (move > 1 && deltaTwentieths * 5 + gammaHundredths * move > 95) --move
            val dd = deltaTwentieths * 0.05
            val g = gammaHundredths * 0.01
            val next = dd + g * move
            numeric(cat, "A call has delta " + n(dd) + " and gamma " + n(g) + ". The stock rises " + i2s(move) + ". Roughly what is its delta now?",
                "Gamma is how much delta changes per 1 the stock moves: " + n(dd) + " + " + n(g) + " $times " + i2s(move) + " = " + n(next) + ".",
                next, listOf(dd + g, dd - g * move, dd * move, g * move), OptionStyle(step = 0.01))
        }
        6 -> {
            val count = 10 * int(1, 10)
            val dd = 0.1 * int(2, 8)
            val move = half(0.5, 3.0)
            val pnl = count * dd * move
            numeric(cat, "You are long " + i2s(count) + " calls, each on one share, with delta " + n(dd) + ". The stock rises " + n(move) +
                ". Roughly how much do you make?",
                "Delta is the shares-equivalent: " + i2s(count) + " $times " + n(dd) + " = " + n(count * dd) + " shares, $times " + n(move) +
                    " = " + n(pnl) + ".",
                pnl, listOf(count * move, count * dd, dd * move, count * (1 - dd) * move), OptionStyle(step = 1.0))
        }
        7 -> {
            val dd = 0.05 * int(6, 14)
            numeric(cat, "The call in a straddle has delta " + n(dd) + ". What is the delta of the straddle (the call plus the put)?",
                "The put's delta is " + n(dd) + " $minus 1 = " + n(dd - 1) + "; together " + n(dd) + " + (" + n(dd - 1) + ") = 2 $times " +
                    n(dd) + " $minus 1 = " + n(2 * dd - 1) + ".",
                2 * dd - 1, listOf(1.0, 0.0, 2 * dd, 1 - 2 * dd, dd - 1, dd), OptionStyle(allowNegative = true, step = 0.05))
        }
        else -> {
            val count = 10 * int(2, 10)
            val before = int(4, 14)
            var step = int(-4, 3)
            if (step >= 0) ++step
            val d1 = 0.05 * before
            val d2 = 0.05 * (before + step)
            val trade = count * (d2 - d1)
            numeric(cat, "You are long " + i2s(count) + " calls (one share each) and short shares to stay delta neutral. Delta moves from " +
                n(d1) + " to " + n(d2) + ". How many more shares do you sell? (A negative answer means buy back.)",
                "The hedge is " + i2s(count) + " $times delta shares short: " + n(count * d1) + " before, " + n(count * d2) + " now, so sell " +
                    n(trade) + ".",
                trade, listOf(count * d2, count * d1, -trade, count * (d1 + d2)), OptionStyle(allowNegative = true, step = 1.0))
        }
    }
}

private fun Draws.greeksMore(variant: Int): OptionsQuestion {
    val cat = 7
    return when (variant) {
        2 -> {
            val greeks = listOf("Delta", "Gamma", "Theta", "Vega", "Rho")
            val meaning = listOf("how much an option's price moves for a 1 move in the stock",
                "how fast an option's delta changes as the stock moves", "how much value an option loses as a day passes",
                "how much an option's price moves for a 1-point change in implied volatility",
                "how much an option's price moves when interest rates change")
            val which = int(0, 4)
            val wrong = mutableListOf("Lambda")
            for (i in 0 until 5) if (i != which) wrong.add(greeks[i])
            textChoices(cat, "Which Greek measures " + meaning[which] + "?", greeks[which] + " is " + meaning[which] + ".", greeks[which], wrong)
        }
        3 -> {
            val vega = 0.05 * int(2, 10)
            val points = int(2, 5)
            numeric(cat, "An option has vega " + n(vega) + " (per volatility point). Implied volatility rises " + i2s(points) +
                " points. Roughly how much does its price rise?",
                "Vega is the change per point: " + n(vega) + " $times " + i2s(points) + " = " + n(vega * points) + ".",
                vega * points, listOf(vega, d(points), vega / points, vega * points * 2), OptionStyle(step = 0.05))
        }
        4 -> {
            val theta = 0.01 * int(2, 15)
            val days = int(3, 10)
            numeric(cat, "An option has theta " + minus + n(theta) + " a day. Roughly how much value does it lose over " + i2s(days) +
                " days, if nothing else changes?",
                "Theta is the loss per day: " + n(theta) + " $times " + i2s(days) + " = " + n(theta * days) + ".",
                theta * days, listOf(theta, theta * days * 2, theta * sqrt(days.toDouble()), theta * (days - 1) + 1), OptionStyle(step = 0.05))
        }
        else -> {
            val strike = 5 * int(8, 30)
            val style = OptionStyle(step = 5.0)
            if (chance(0.5)) {
                val spot = strike + 5 * int(-4, 4)
                numeric(cat, "The stock is at " + i2s(spot) + ". What is the most the " + i2s(strike) + " put could ever be worth?",
                    "A put pays K $minus S at most, and S can't go below 0: it is never worth more than its strike, " + i2s(strike) + ".",
                    d(strike), listOf(d(spot), d(abs(strike - spot)), d(strike + spot), strike / 2.0), style)
            } else {
                val spot = strike + 5 * int(1, 4)
                numeric(cat, "No interest. The stock is at " + i2s(spot) + ". What is the least the " + i2s(strike) + " call can be worth?",
                    "Never less than its intrinsic value: you could exercise it at once. " + maxText(spot, strike) + " = " + i2s(spot - strike) + ".",
                    d(spot - strike), listOf(0.0, d(spot), d(strike), d(spot + strike)), style)
            }
        }
    }
}

internal fun Draws.optionsQuestion(category: Int, variant: Int = int(0, optionsVariantCount(category) - 1)): OptionsQuestion {
    val q = when (category) {
        0 -> payoff(variant)
        1 -> intrinsicValue(variant)
        2 -> putCallParity(variant)
        3 -> spreads(variant)
        4 -> straddles(variant)
        5 -> straddleRule(variant)
        6 -> delta(variant)
        else -> greeksBounds(variant)
    }
    return q.withVariant(variant)
}

@JsExport
fun optionsPaper(stream: PracticeRandom, count0: Int = 20): Array<OptionsQuestion> {
    val rng = Draws(stream)
    val count = maxOf(0, count0)
    val first = cLround(count * 0.3).toInt()
    val second = cLround(count * 0.4).toInt()
    val sizes = listOf(first, second, count - first - second)
    val tiers = listOf(listOf(0, 1), listOf(2, 3, 4), listOf(5, 6, 7))
    val paper = mutableListOf<OptionsQuestion>()
    val templates = mutableSetOf<Pair<Int, Int>>()
    val texts = mutableSetOf<String>()
    for (t in tiers.indices) {
        val cats = tiers[t].toMutableList()
        rng.shuffle(cats)
        val plan = MutableList(sizes[t]) { cats[it % cats.size] }
        rng.shuffle(plan)
        for (c in plan) {
            var q = rng.optionsQuestion(c)
            var tries = 0
            while (tries < 20 && ((c to q.variant) in templates || q.text in texts)) {
                q = rng.optionsQuestion(c)
                tries++
            }
            templates.add(c to q.variant)
            texts.add(q.text)
            paper.add(q)
        }
    }
    return paper.toTypedArray()
}
