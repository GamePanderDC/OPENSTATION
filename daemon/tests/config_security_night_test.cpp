#include "config.hpp"
#include "utils/json_min.hpp"

#include <cassert>

using namespace openstation;

int main() {
    DaemonConfig cfg;
    json::Value patch;
    const std::string raw = R"({
        "location": {
            "autoDetect": true,
            "city": "Краснодар",
            "timezone": "Europe/Moscow"
        },
        "nightMode": {
            "enabled": true,
            "startHour": 23,
            "endHour": 7,
            "assistantVolumeCap": 25,
            "dimLeds": true,
            "quietWakeWord": true
        },
        "security": {
            "authEnabled": true,
            "accessPin": "1234"
        },
        "alarms": [
            {
                "id": 1,
                "time": "7:05",
                "days": [true, true, true, true, true, false, false],
                "label": "Утро",
                "enabled": true,
                "sound": "spotify",
                "fadeIn": true,
                "morningBriefing": true
            }
        ]
    })";
    assert(json::Parser::parse(raw, patch));
    cfg.from_json(patch);
    cfg.sanitize_and_validate();

    assert(cfg.location.city == "Краснодар");
    assert(cfg.location.timezone == "Europe/Moscow");
    assert(cfg.night_mode.enabled);
    assert(cfg.night_mode.start_hour == 23);
    assert(cfg.night_mode.end_hour == 7);
    assert(cfg.night_mode.assistant_volume_cap == 25);
    assert(cfg.night_mode.dim_leds);
    assert(cfg.night_mode.quiet_wake_word);
    assert(cfg.security.auth_enabled);
    assert(cfg.security.access_pin == "1234");
    assert(cfg.alarms.size() == 1);
    assert(cfg.alarms[0].time == "07:05");
    assert(cfg.alarms[0].sound == "spotify");
    assert(cfg.alarms[0].fade_in);
    assert(cfg.alarms[0].morning_briefing);

    json::Value out = cfg.to_json();
    assert(out["nightMode"]["assistantVolumeCap"].as_int() == 25);
    assert(out["alarms"].arr_val.size() == 1);
    assert(out["alarms"].arr_val[0]["sound"].as_str() == "spotify");
    assert(out["alarms"].arr_val[0]["fadeIn"].as_bool());
    assert(out["alarms"].arr_val[0]["morningBriefing"].as_bool());

    // Bounds clamping
    DaemonConfig bounds;
    json::Value bpatch;
    assert(json::Parser::parse(R"({"nightMode":{"startHour":99,"endHour":-5,"assistantVolumeCap":2}})", bpatch));
    bounds.from_json(bpatch);
    assert(bounds.night_mode.start_hour == 23);
    assert(bounds.night_mode.end_hour == 0);
    assert(bounds.night_mode.assistant_volume_cap == 10);

    // Wake-word default & bounds clamping
    assert(cfg.assistant.kws_threshold >= 0.44f && cfg.assistant.kws_threshold <= 0.46f);
    assert(cfg.assistant.kws_score >= 0.94f && cfg.assistant.kws_score <= 0.96f);
    DaemonConfig ww_bounds;
    json::Value ww_patch;
    assert(json::Parser::parse(R"({"assistant":{"kwsThreshold":1.5,"kwsScore":0.02}})", ww_patch));
    ww_bounds.from_json(ww_patch);
    assert(ww_bounds.assistant.kws_threshold <= 0.99f && ww_bounds.assistant.kws_threshold >= 0.98f);
    assert(ww_bounds.assistant.kws_score >= 0.09f && ww_bounds.assistant.kws_score <= 0.11f);

    // UTF-8 safe memoryNotes truncation (multibyte Cyrillic must never split mid-codepoint)
    DaemonConfig utf8_cfg;
    std::string long_ru;
    for (int i = 0; i < 40; ++i) long_ru += "Чайник_кипит_";  // > 400 bytes of 2-byte UTF-8 + ASCII
    json::Value utf8_patch;
    assert(json::Parser::parse(std::string(R"({"assistant":{"memoryNotes":[")") + long_ru + R"("]}})", utf8_patch));
    utf8_cfg.from_json(utf8_patch);
    assert(utf8_cfg.assistant.memory_notes.size() == 1);
    const std::string& truncated = utf8_cfg.assistant.memory_notes[0];
    assert(!truncated.empty() && truncated.size() <= 320);
    // Validate every UTF-8 sequence in truncated string
    for (size_t i = 0; i < truncated.size();) {
        unsigned char c = static_cast<unsigned char>(truncated[i]);
        size_t len = (c < 0x80) ? 1 : ((c & 0xE0) == 0xC0) ? 2 : ((c & 0xF0) == 0xE0) ? 3 : ((c & 0xF8) == 0xF0) ? 4 : 0;
        assert(len > 0 && i + len <= truncated.size());
        for (size_t j = 1; j < len; ++j) {
            assert((static_cast<unsigned char>(truncated[i + j]) & 0xC0) == 0x80);
        }
        i += len;
    }
    return 0;
}
