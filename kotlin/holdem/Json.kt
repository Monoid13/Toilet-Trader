package holdem

// A small JSON value with a parser and writer, enough for the poker save files.
sealed class Json {
    object Null : Json()
    class Bool(val v: Boolean) : Json()
    class Num(val v: Double) : Json()
    class Str(val v: String) : Json()
    class Arr(val items: MutableList<Json> = mutableListOf()) : Json()
    class Obj(val fields: LinkedHashMap<String, Json> = LinkedHashMap()) : Json()

    operator fun get(key: String): Json = (this as? Obj)?.fields?.get(key) ?: Null
    fun arr(): List<Json> = (this as? Arr)?.items ?: emptyList()
    fun obj(): Map<String, Json> = (this as? Obj)?.fields ?: emptyMap()
    fun num(def: Double = 0.0) = (this as? Num)?.v ?: def
    fun int(def: Int = 0) = (this as? Num)?.v?.toInt() ?: def
    fun bool(def: Boolean = false) = (this as? Bool)?.v ?: def
    fun str(def: String = "") = (this as? Str)?.v ?: def

    fun dump(): String = StringBuilder().also { write(it) }.toString()

    private fun write(sb: StringBuilder) {
        when (this) {
            Null -> sb.append("null")
            is Bool -> sb.append(v)
            is Num -> if (v.isFinite() && v == Math.rint(v) && Math.abs(v) < 1e15) sb.append(v.toLong()) else if (v.isFinite()) sb.append(v) else sb.append("null")
            is Str -> quote(v, sb)
            is Arr -> {
                sb.append('[')
                items.forEachIndexed { i, x -> if (i > 0) sb.append(','); x.write(sb) }
                sb.append(']')
            }
            is Obj -> {
                sb.append('{')
                var first = true
                for ((k, x) in fields) {
                    if (!first) sb.append(',')
                    first = false
                    quote(k, sb)
                    sb.append(':')
                    x.write(sb)
                }
                sb.append('}')
            }
        }
    }

    companion object {
        fun of(v: Any?): Json = when (v) {
            null -> Null
            is Json -> v
            is Boolean -> Bool(v)
            is Number -> Num(v.toDouble())
            is String -> Str(v)
            is Iterable<*> -> Arr(v.map { of(it) }.toMutableList())
            is IntArray -> Arr(v.map { Num(it.toDouble()) }.toMutableList())
            is Map<*, *> -> Obj(LinkedHashMap<String, Json>().also { m -> for ((k, x) in v) m[k.toString()] = of(x) })
            else -> Str(v.toString())
        }

        fun obj(vararg pairs: Pair<String, Any?>) = Obj(LinkedHashMap<String, Json>().also { m -> for ((k, v) in pairs) m[k] = of(v) })

        private fun quote(s: String, sb: StringBuilder) {
            sb.append('"')
            for (c in s) when (c) {
                '"' -> sb.append("\\\"")
                '\\' -> sb.append("\\\\")
                '\n' -> sb.append("\\n")
                '\r' -> sb.append("\\r")
                '\t' -> sb.append("\\t")
                else -> if (c < ' ') sb.append(String.format("\\u%04x", c.code)) else sb.append(c)
            }
            sb.append('"')
        }

        fun parse(text: String): Json = try {
            Parser(text).run { val v = value(); v }
        } catch (e: Exception) {
            Null
        }
    }

    private class Parser(val s: String) {
        var i = 0
        fun ws() { while (i < s.length && s[i].isWhitespace()) i++ }
        fun value(): Json {
            ws()
            if (i >= s.length) throw IllegalArgumentException("end")
            return when (s[i]) {
                '{' -> {
                    i++
                    val m = LinkedHashMap<String, Json>()
                    ws()
                    if (s[i] == '}') { i++; return Obj(m) }
                    while (true) {
                        ws()
                        val k = string()
                        ws()
                        expect(':')
                        m[k] = value()
                        ws()
                        if (s[i] == ',') { i++; continue }
                        expect('}')
                        return Obj(m)
                    }
                    @Suppress("UNREACHABLE_CODE") Null
                }
                '[' -> {
                    i++
                    val a = mutableListOf<Json>()
                    ws()
                    if (s[i] == ']') { i++; return Arr(a) }
                    while (true) {
                        a.add(value())
                        ws()
                        if (s[i] == ',') { i++; continue }
                        expect(']')
                        return Arr(a)
                    }
                    @Suppress("UNREACHABLE_CODE") Null
                }
                '"' -> Str(string())
                't' -> { word("true"); Bool(true) }
                'f' -> { word("false"); Bool(false) }
                'n' -> { word("null"); Null }
                else -> {
                    val start = i
                    while (i < s.length && (s[i].isDigit() || s[i] in "+-.eE")) i++
                    Num(s.substring(start, i).toDouble())
                }
            }
        }

        fun expect(c: Char) {
            if (s[i] != c) throw IllegalArgumentException("expected $c")
            i++
        }

        fun word(w: String) {
            if (!s.startsWith(w, i)) throw IllegalArgumentException("expected $w")
            i += w.length
        }

        fun string(): String {
            expect('"')
            val sb = StringBuilder()
            while (s[i] != '"') {
                val c = s[i++]
                if (c != '\\') { sb.append(c); continue }
                when (val e = s[i++]) {
                    'n' -> sb.append('\n')
                    'r' -> sb.append('\r')
                    't' -> sb.append('\t')
                    'b' -> sb.append('\b')
                    'f' -> sb.append('\u000c')
                    'u' -> { sb.append(s.substring(i, i + 4).toInt(16).toChar()); i += 4 }
                    else -> sb.append(e)
                }
            }
            i++
            return sb.toString()
        }
    }
}
