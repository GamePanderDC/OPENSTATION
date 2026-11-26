#include "assistant/offline_commands.hpp"

#include <cassert>

int main() {
    using openstation::OfflineIntentKind;
    using openstation::QuickCommand;

    {
        auto i = openstation::match_offline_voice_intent("Алиса, пауза");
        assert(i.kind == OfflineIntentKind::Quick);
        assert(i.quick.command == QuickCommand::Pause);
    }
    {
        auto i = openstation::match_offline_voice_intent("Алиса, громкость на 15");
        assert(i.kind == OfflineIntentKind::SetVolume);
        assert(i.volume_percent == 15);
    }
    {
        auto i = openstation::match_offline_voice_intent("громкость пятьдесят");
        assert(i.kind == OfflineIntentKind::SetVolume);
        assert(i.volume_percent == 50);
    }
    {
        auto i = openstation::match_offline_voice_intent("Алиса, сколько время?");
        assert(i.kind == OfflineIntentKind::ShowTime);
    }
    {
        auto i = openstation::match_offline_voice_intent("перезагрузи демон");
        assert(i.kind == OfflineIntentKind::RestartDaemon);
    }
    {
        auto i = openstation::match_offline_voice_intent("выключи экран");
        assert(i.kind == OfflineIntentKind::ScreenSleep);
    }
    {
        auto i = openstation::match_offline_voice_intent("включи экран");
        assert(i.kind == OfflineIntentKind::ScreenWake);
    }
    {
        auto i = openstation::match_offline_voice_intent("привет как погода на марсе");
        assert(i.kind == OfflineIntentKind::None);
    }
    return 0;
}
