package com.openstation.launcher

import java.util.Locale

internal object YandexSearchMatcher {
    private val fillerTokens = setOf(
        "трек", "песню", "песня", "композицию", "музыку",
        "включи", "включить", "поставь", "сыграй", "пожалуйста"
    )

    private val variantTags = listOf(
        "karaoke", "караоке", "tribute", "instrumental", "инструментал",
        "8d audio", "ringtone", "nightcore", "slowed", "reverb"
    )

    private val ruToLatin = mapOf(
        'а' to "a", 'б' to "b", 'в' to "v", 'г' to "g", 'д' to "d",
        'е' to "e", 'ё' to "e", 'ж' to "zh", 'з' to "z", 'и' to "i",
        'й' to "y", 'к' to "k", 'л' to "l", 'м' to "m", 'н' to "n",
        'о' to "o", 'п' to "p", 'р' to "r", 'с' to "s", 'т' to "t",
        'у' to "u", 'ф' to "f", 'х' to "h", 'ц' to "ts", 'ч' to "ch",
        'ш' to "sh", 'щ' to "sch", 'ъ' to "", 'ы' to "y", 'ь' to "",
        'э' to "e", 'ю' to "yu", 'я' to "ya"
    )

    internal fun toLatinBasic(input: String): String {
        val sb = StringBuilder(input.length)
        for (ch in input.lowercase(Locale.ROOT)) {
            val mapped = ruToLatin[ch]
            if (mapped != null) sb.append(mapped) else sb.append(ch)
        }
        return sb.toString()
    }

    internal fun tokenizeQuery(rawQuery: String): List<String> {
        return rawQuery.lowercase(Locale.ROOT)
            .split(Regex("[\\s.,!?:\"'();\\-]+"))
            .filter { it.length >= 2 && it !in fillerTokens }
    }

    private fun hayHasToken(hay: String, hayLat: String, tok: String): Boolean {
        if (hay.contains(tok)) return true
        if (tok.length >= 5) {
            val stem = tok.substring(0, tok.length - 2)
            if (stem.length >= 4 && hay.contains(stem)) return true
        }
        val tokLat = toLatinBasic(tok)
        return tokLat.length >= 3 && hayLat.contains(tokLat)
    }

    fun matchesQuery(title: String, artists: String, rawQuery: String): Boolean {
        val tokens = tokenizeQuery(rawQuery)
        if (tokens.isEmpty()) return true
        val tLow = title.lowercase(Locale.ROOT)
        val aLow = artists.lowercase(Locale.ROOT)
        val tLat = toLatinBasic(tLow)
        val comb = "$tLow $aLow"
        val combLat = toLatinBasic(comb)

        var titleHits = 0
        var totalHits = 0
        for (tok in tokens) {
            if (hayHasToken(tLow, tLat, tok)) {
                titleHits++
                totalHits++
            } else if (hayHasToken(comb, combLat, tok)) {
                totalHits++
            }
        }
        if (totalHits == 0) return false
        if (tokens.size >= 3 && titleHits == 0) return false
        return true
    }

    fun scoreTrack(track: YmTrack, rawQuery: String): Int {
        val tokens = tokenizeQuery(rawQuery)
        val tLow = track.title.lowercase(Locale.ROOT)
        val aLow = track.artists.lowercase(Locale.ROOT)
        val tLat = toLatinBasic(tLow)
        val aLat = toLatinBasic(aLow)
        val comb = "$tLow $aLow"
        val qNorm = tokens.joinToString(" ")

        var score = 0
        if (qNorm.isNotEmpty() && tLow == qNorm) score += 220

        var matched = 0
        for (tok in tokens) {
            if (hayHasToken(tLow, tLat, tok)) {
                score += 45
                matched++
            } else if (hayHasToken(aLow, aLat, tok)) {
                score += 35
                matched++
            }
        }
        if (tokens.isNotEmpty() && matched == tokens.size) {
            score += 110
        }
        for (tag in variantTags) {
            if (comb.contains(tag) && !qNorm.contains(tag)) {
                score -= 150
            }
        }
        return score
    }

    fun sortByRelevance(tracks: List<YmTrack>, rawQuery: String): List<YmTrack> {
        if (tracks.size <= 1 || tokenizeQuery(rawQuery).isEmpty()) return tracks
        return tracks.withIndex()
            .sortedWith(
                compareByDescending<IndexedValue<YmTrack>> { scoreTrack(it.value, rawQuery) }
                    .thenBy { it.index }
            )
            .map { it.value }
    }
}
