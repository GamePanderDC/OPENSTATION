package com.openstation.launcher

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

class YandexSearchMatcherTest {

    private fun track(id: String, title: String, artists: String) = YmTrack(
        id = id,
        realId = id,
        title = title,
        artists = artists,
        album = "",
        albumId = "",
        coverUri = "",
        durationMs = 180_000L,
        available = true
    )

    @Test
    fun rejectsUnrelatedTrackForSpecificSongQuery() {
        assertFalse(
            YandexSearchMatcher.matchesQuery(
                "На чиле (feat. Егор Крид, The Limba, blago white, OG Buda, Тимати, SODA LUV, Гуф)",
                "Джиган, ЕГОР КРИД, The Limba, blago white, OG Buda, SODA LUV",
                "Скинь ножки SQWOZ BAB"
            )
        )
        assertTrue(
            YandexSearchMatcher.matchesQuery(
                "СКИНЬ НОЖКИ",
                "SQWOZ BAB, Satyr",
                "Скинь ножки SQWOZ BAB"
            )
        )
        assertTrue(
            YandexSearchMatcher.matchesQuery(
                "Кукушка",
                "Кино",
                "Кукушку Виктор Цой"
            )
        )
        assertFalse(
            YandexSearchMatcher.matchesQuery(
                "Тапиока",
                "SQWOZ BAB",
                "Скинь ножки SQWOZ BAB"
            )
        )
    }

    @Test
    fun ranksOriginalAboveKaraokeAndRemix() {
        val ranked = YandexSearchMatcher.sortByRelevance(
            listOf(
                track("1", "Скинь ножки (Karaoke Version)", "Karaoke Studio"),
                track("2", "На чиле", "Джиган"),
                track("3", "СКИНЬ НОЖКИ", "SQWOZ BAB, Satyr")
            ),
            "Скинь ножки SQWOZ BAB"
        )
        assertEquals("3", ranked.first().id)
    }
}
