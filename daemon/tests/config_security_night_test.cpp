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
    return 0;
}
