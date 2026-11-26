#include "net/spotify_search_utils.hpp"

#include <cassert>
#include <vector>

int main() {
    using openstation::SpotifySearchCandidateView;
    {
        auto cands = openstation::build_spotify_search_candidates("трек Скинь ножки сквозь баб");
        assert(!cands.empty());
        assert(cands[0] == "Скинь ножки сквозь баб");
        bool has_two_word = false;
        for (const auto& c : cands) {
            if (c == "Скинь ножки") has_two_word = true;
        }
        assert(has_two_word);
    }
    {
        auto cands = openstation::build_spotify_search_candidates("Скиножки ба");
        assert(cands.size() >= 2);
        assert(cands[0] == "Скиножки ба");
        assert(cands[1] == "Скиножки");
    }
    {
        std::vector<SpotifySearchCandidateView> items = {
            {"Скинь ножки (Karaoke Version)", "Karaoke Studio", 65, true},
            {"СКИНЬ НОЖКИ", "SQWOZ BAB, Satyr", 58, true},
            {"Скинь ножки (Slowed + Reverb)", "RemixGuy", 70, true},
        };
        assert(openstation::pick_best_spotify_candidate(items, "Скинь ножки SQWOZ BAB") == 1);
    }
    {
        assert(openstation::track_matches_query("СКИНЬ НОЖКИ", "SQWOZ BAB, Satyr", "Скинь ножки SQWOZ BAB"));
        assert(!openstation::track_matches_query(
            "На чиле (feat. Егор Крид, The Limba, blago white, OG Buda, Тимати, SODA LUV, Гуф)",
            "Джиган, ЕГОР КРИД, The Limba, blago white, OG Buda, SODA LUV",
            "Скинь ножки SQWOZ BAB"));
        assert(openstation::track_matches_query("Кукушка", "Кино", "Кукушку Виктор Цой"));
        assert(!openstation::track_matches_query("Тапиока", "SQWOZ BAB", "Скинь ножки SQWOZ BAB"));
        assert(openstation::track_matches_query("bad guy", "Billie Eilish", "Билли Айлиш"));
    }
    return 0;
}
