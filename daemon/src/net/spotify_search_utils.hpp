#pragma once

#include "assistant/assistant_intents.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace openstation {

struct SpotifySearchCandidateView {
    std::string title;
    std::string artist;
    int popularity = 0;
    bool playable = true;
};

namespace detail {

inline size_t utf8_codepoint_count(const std::string& s) {
    size_t n = 0;
    for (unsigned char c : s) {
        if ((c & 0xC0) != 0x80) ++n;
    }
    return n;
}

inline std::vector<std::string> split_clean_tokens(const std::string& raw) {
    std::vector<std::string> tokens;
    std::string cur;
    auto flush = [&]() {
        auto is_trim = [](unsigned char ch) {
            return ch == '.' || ch == ',' || ch == '!' || ch == '?' ||
                   ch == ':' || ch == ';' || ch == '"' || ch == '\'' ||
                   ch == '(' || ch == ')' || ch == '-';
        };
        while (!cur.empty() && is_trim(static_cast<unsigned char>(cur.front()))) cur.erase(cur.begin());
        while (!cur.empty() && is_trim(static_cast<unsigned char>(cur.back()))) cur.pop_back();
        if (!cur.empty()) {
            tokens.push_back(std::move(cur));
            cur.clear();
        }
    };
    for (unsigned char ch : raw) {
        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
            flush();
        } else {
            cur.push_back(static_cast<char>(ch));
        }
    }
    flush();
    return tokens;
}

inline std::string join_tokens(const std::vector<std::string>& toks, size_t start, size_t end) {
    std::string out;
    for (size_t i = start; i < end && i < toks.size(); ++i) {
        if (!out.empty()) out.push_back(' ');
        out += toks[i];
    }
    return out;
}

inline bool is_spotify_filler_token(const std::string& tok_lower) {
    return tok_lower == "трек" || tok_lower == "песню" || tok_lower == "песня" ||
           tok_lower == "композицию" || tok_lower == "музыку" ||
           tok_lower == "включи" || tok_lower == "включить" ||
           tok_lower == "поставь" || tok_lower == "сыграй" ||
           tok_lower == "пожалуйста" || tok_lower == "спотифай" || tok_lower == "spotify";
}

} // namespace detail

inline std::vector<std::string> build_spotify_search_candidates(const std::string& raw_query) {
    auto raw_tokens = detail::split_clean_tokens(raw_query);
    if (raw_tokens.empty()) return {};

    std::vector<std::string> tokens;
    tokens.reserve(raw_tokens.size());
    for (const auto& t : raw_tokens) {
        if (!detail::is_spotify_filler_token(utf8_to_lower_ru(t))) {
            tokens.push_back(t);
        }
    }
    if (tokens.empty()) tokens = raw_tokens;

    std::vector<std::string> out;
    auto push_unique = [&](const std::string& q) {
        if (q.empty()) return;
        std::string ql = utf8_to_lower_ru(q);
        for (const auto& existing : out) {
            if (utf8_to_lower_ru(existing) == ql) return;
        }
        out.push_back(q);
    };

    // 1. Exact cleaned query
    push_unique(detail::join_tokens(tokens, 0, tokens.size()));

    // 2. Drop tiny clipped trailing stub (<= 2 codepoints like "ба") if >= 2 tokens
    if (tokens.size() >= 2 && detail::utf8_codepoint_count(tokens.back()) <= 2) {
        push_unique(detail::join_tokens(tokens, 0, tokens.size() - 1));
    }

    // 3. Multi-word track + artist queries often have ASR-garbled artist tail: try core prefix/suffix pairs
    if (tokens.size() >= 3) {
        push_unique(detail::join_tokens(tokens, 0, tokens.size() - 1));
        push_unique(detail::join_tokens(tokens, 0, 2));
        push_unique(detail::join_tokens(tokens, tokens.size() - 2, tokens.size()));
    }

    // 4. Filter out very short (<= 2 char) filler/noise fragments across the whole phrase
    if (tokens.size() >= 2) {
        std::vector<std::string> long_toks;
        for (const auto& t : tokens) {
            if (detail::utf8_codepoint_count(t) >= 3) long_toks.push_back(t);
        }
        if (!long_toks.empty() && long_toks.size() < tokens.size()) {
            push_unique(detail::join_tokens(long_toks, 0, long_toks.size()));
        }
    }

    return out;
}

inline int score_spotify_candidate(const SpotifySearchCandidateView& item, const std::string& query) {
    int score = std::clamp(item.popularity, 0, 100);
    if (!item.playable) score -= 500;

    const std::string t_low = utf8_to_lower_ru(item.title);
    const std::string a_low = utf8_to_lower_ru(item.artist);
    const std::string combined = t_low + " " + a_low;
    const std::string q_low = utf8_to_lower_ru(detail::join_tokens(detail::split_clean_tokens(query), 0, 16));

    if (!q_low.empty() && t_low == q_low) score += 220;

    const auto q_toks = detail::split_clean_tokens(q_low);
    int matched = 0;
    for (const auto& qt : q_toks) {
        if (qt.size() < 2) continue;
        if (t_low.find(qt) != std::string::npos) {
            score += 45;
            ++matched;
        } else if (a_low.find(qt) != std::string::npos) {
            score += 35;
            ++matched;
        }
    }
    if (!q_toks.empty() && matched == static_cast<int>(q_toks.size())) {
        score += 110;
    }

    static constexpr const char* kVariantTags[] = {
        "karaoke", "караоке", "tribute", "instrumental", "инструментал",
        "8d audio", "ringtone", "nightcore", "slowed", "reverb"
    };
    for (const char* tag : kVariantTags) {
        if (combined.find(tag) != std::string::npos && q_low.find(tag) == std::string::npos) {
            score -= 150;
        }
    }
    return score;
}

inline size_t pick_best_spotify_candidate(const std::vector<SpotifySearchCandidateView>& items,
                                          const std::string& query) {
    if (items.empty()) return 0;
    size_t best_idx = 0;
    int best_score = score_spotify_candidate(items[0], query);
    for (size_t i = 1; i < items.size(); ++i) {
        int s = score_spotify_candidate(items[i], query);
        if (s > best_score) {
            best_score = s;
            best_idx = i;
        }
    }
    return best_idx;
}

namespace detail {

inline std::string utf8_prefix_cps(const std::string& s, size_t max_cps) {
    size_t i = 0;
    size_t cps = 0;
    while (i < s.size() && cps < max_cps) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        size_t clen = (c < 0x80) ? 1 : ((c & 0xE0) == 0xC0) ? 2 : ((c & 0xF0) == 0xE0) ? 3 : 4;
        if (i + clen > s.size()) break;
        i += clen;
        ++cps;
    }
    return s.substr(0, i);
}

inline std::string ru_to_latin_basic(const std::string& lower_utf8) {
    static constexpr const char* kMap[] = {
        "a", "b", "v", "g", "d", "e", "zh", "z",
        "i", "y", "k", "l", "m", "n", "o", "p",
        "r", "s", "t", "u", "f", "h", "ts", "ch",
        "sh", "sch", "", "y", "", "e", "yu", "ya"
    };
    std::string out;
    out.reserve(lower_utf8.size());
    for (size_t i = 0; i < lower_utf8.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(lower_utf8[i]);
        if (c == 0xD0 && i + 1 < lower_utf8.size()) {
            unsigned char c2 = static_cast<unsigned char>(lower_utf8[i + 1]);
            if (c2 >= 0xB0 && c2 <= 0xBF) {
                out += kMap[c2 - 0xB0];
                ++i;
                continue;
            }
        } else if (c == 0xD1 && i + 1 < lower_utf8.size()) {
            unsigned char c2 = static_cast<unsigned char>(lower_utf8[i + 1]);
            if (c2 >= 0x80 && c2 <= 0x8F) {
                out += kMap[16 + (c2 - 0x80)];
                ++i;
                continue;
            } else if (c2 == 0x91) {
                out += "e";
                ++i;
                continue;
            }
        }
        out.push_back(static_cast<char>(c));
    }
    return out;
}

} // namespace detail

inline bool track_matches_query(const std::string& title,
                                const std::string& artist,
                                const std::string& raw_query) {
    auto q_toks = detail::split_clean_tokens(raw_query);
    if (q_toks.empty()) return true;

    std::vector<std::string> sig;
    for (const auto& t : q_toks) {
        std::string tl = utf8_to_lower_ru(t);
        if (detail::is_spotify_filler_token(tl)) continue;
        if (detail::utf8_codepoint_count(tl) >= 2) {
            sig.push_back(std::move(tl));
        }
    }
    if (sig.empty()) return true;

    const std::string t_low = utf8_to_lower_ru(title);
    const std::string a_low = utf8_to_lower_ru(artist);
    const std::string comb = t_low + " " + a_low;
    const std::string comb_lat = detail::ru_to_latin_basic(comb);

    auto hay_has = [](const std::string& hay, const std::string& hay_lat, const std::string& tok) -> bool {
        if (hay.find(tok) != std::string::npos) return true;
        const size_t cps = detail::utf8_codepoint_count(tok);
        if (cps >= 5) {
            const std::string stem = detail::utf8_prefix_cps(tok, cps - 2);
            if (stem.size() >= 4 && hay.find(stem) != std::string::npos) return true;
        }
        const std::string lat = detail::ru_to_latin_basic(tok);
        if (lat.size() >= 3 && hay_lat.find(lat) != std::string::npos) return true;
        return false;
    };

    int title_hits = 0;
    int total_hits = 0;
    const std::string t_lat = detail::ru_to_latin_basic(t_low);
    for (const auto& tok : sig) {
        if (hay_has(t_low, t_lat, tok)) {
            ++title_hits;
            ++total_hits;
        } else if (hay_has(comb, comb_lat, tok)) {
            ++total_hits;
        }
    }
    if (total_hits == 0) return false;
    // If the user requested a multi-word track+artist (3+ tokens), ensure at least
    // one significant word also matched the track title (not just a random other song by an artist).
    if (sig.size() >= 3 && title_hits == 0) return false;
    return true;
}

} // namespace openstation
