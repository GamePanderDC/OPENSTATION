#pragma once

#include "assistant/assistant_intents.hpp"
#include "assistant/quick_commands.hpp"

#include <algorithm>
#include <cstdlib>
#include <string>

namespace openstation {

enum class OfflineIntentKind {
    None,
    Quick,
    SetVolume,
    ShowTime,
    ScreenWake,
    ScreenSleep,
    RestartDaemon,
    BluetoothEnable,
    BluetoothDisable,
    MicMute
};

struct OfflineVoiceIntent {
    OfflineIntentKind kind = OfflineIntentKind::None;
    QuickAction quick;
    int volume_percent = -1;
};

namespace detail {

inline int parse_offline_ru_number(const std::string& lower_cmd) {
    // Prefer explicit ASCII digits 0..100
    for (size_t i = 0; i < lower_cmd.size(); ++i) {
        if (lower_cmd[i] >= '0' && lower_cmd[i] <= '9') {
            char* endp = nullptr;
            long val = std::strtol(lower_cmd.c_str() + i, &endp, 10);
            if (endp != lower_cmd.c_str() + i) {
                return std::clamp(static_cast<int>(val), 0, 100);
            }
        }
    }
    struct WordNum { const char* word; int val; };
    static constexpr WordNum kWords[] = {
        {"максимум", 100}, {"на полную", 100}, {"сто", 100},
        {"девяносто", 90}, {"восемьдесят", 80}, {"семьдесят", 70},
        {"шестьдесят", 60}, {"пятьдесят", 50}, {"сорок", 40},
        {"тридцать", 30}, {"двадцать", 20}, {"пятнадцать", 15},
        {"десять", 10}, {"пять", 5}, {"ноль", 0}
    };
    for (const auto& w : kWords) {
        if (lower_cmd.find(w.word) != std::string::npos) return w.val;
    }
    return -1;
}

} // namespace detail

inline OfflineVoiceIntent match_offline_voice_intent(const std::string& raw_transcript) {
    OfflineVoiceIntent out;
    std::string lower = utf8_to_lower_ru(raw_transcript);
    std::string cmd = strip_wake_prefix(lower);
    if (cmd.empty()) return out;

    QuickAction qa = quick_command_from_transcript(cmd);
    if (qa.command != QuickCommand::None) {
        out.kind = OfflineIntentKind::Quick;
        out.quick = std::move(qa);
        return out;
    }

    auto has = [&](const char* needle) { return cmd.find(needle) != std::string::npos; };

    if ((has("громкост") || has("звук")) && !has("громче") && !has("тише")) {
        int pct = detail::parse_offline_ru_number(cmd);
        if (pct >= 0) {
            out.kind = OfflineIntentKind::SetVolume;
            out.volume_percent = pct;
            return out;
        }
    }

    if (has("который час") || has("сколько врем") || has("текущее врем") ||
        cmd == "время" || has("подскажи врем")) {
        out.kind = OfflineIntentKind::ShowTime;
        return out;
    }

    if (has("перезагрузи демон") || has("перезапусти демон") || has("рестарт демон")) {
        out.kind = OfflineIntentKind::RestartDaemon;
        return out;
    }

    if (has("выключи экран") || has("погаси экран") || has("усыпи экран")) {
        out.kind = OfflineIntentKind::ScreenSleep;
        return out;
    }
    if (has("включи экран") || has("разбуди экран")) {
        out.kind = OfflineIntentKind::ScreenWake;
        return out;
    }

    if (has("включи блютуз") || has("режим блютуз")) {
        out.kind = OfflineIntentKind::BluetoothEnable;
        return out;
    }
    if (has("выключи блютуз") || has("отключи блютуз")) {
        out.kind = OfflineIntentKind::BluetoothDisable;
        return out;
    }

    if (has("выключи микрофон") || has("отключи микрофон")) {
        out.kind = OfflineIntentKind::MicMute;
        return out;
    }

    return out;
}

} // namespace openstation
