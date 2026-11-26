#pragma once

#include <charconv>
#include <string>
#include <string_view>

namespace openstation {

enum class QuickCommand {
    None,
    Louder,
    Quieter,
    Next,
    Previous,
    Play,
    Pause,
    Stop,
    Like,
    Dislike,
    StopAlarm,
    StopTimer,
    NightModeOn,
    NightModeOff,
    VideoNext,
    VideoPrevious,
    VideoStop,
    Seek,
    Home,
    YouTube,
    YouTubeSearch
};

struct QuickAction {
    QuickCommand command = QuickCommand::None;
    int seconds = 0;
    std::string query;
};

struct QuickPhrase {
    std::string_view text;
    QuickCommand command;
};

inline constexpr QuickPhrase kQuickPhrases[] = {
    {"громче", QuickCommand::Louder},
    {"погромче", QuickCommand::Louder},
    {"сделай громче", QuickCommand::Louder},
    {"сделай погромче", QuickCommand::Louder},
    {"громче сделай", QuickCommand::Louder},
    {"погромче сделай", QuickCommand::Louder},
    {"прибавь громкость", QuickCommand::Louder},
    {"прибавь звук", QuickCommand::Louder},
    {"увеличь громкость", QuickCommand::Louder},
    {"громкость выше", QuickCommand::Louder},
    {"звук громче", QuickCommand::Louder},
    {"звук погромче", QuickCommand::Louder},
    {"чуть громче", QuickCommand::Louder},
    {"чуть погромче", QuickCommand::Louder},
    {"тише", QuickCommand::Quieter},
    {"потише", QuickCommand::Quieter},
    {"сделай тише", QuickCommand::Quieter},
    {"сделай потише", QuickCommand::Quieter},
    {"тише сделай", QuickCommand::Quieter},
    {"потише сделай", QuickCommand::Quieter},
    {"убавь громкость", QuickCommand::Quieter},
    {"убавь звук", QuickCommand::Quieter},
    {"уменьши громкость", QuickCommand::Quieter},
    {"уменьши звук", QuickCommand::Quieter},
    {"громкость ниже", QuickCommand::Quieter},
    {"звук тише", QuickCommand::Quieter},
    {"звук потише", QuickCommand::Quieter},
    {"чуть тише", QuickCommand::Quieter},
    {"чуть потише", QuickCommand::Quieter},
    {"дальше", QuickCommand::Next},
    {"дальше трек", QuickCommand::Next},
    {"следующий", QuickCommand::Next},
    {"следующая", QuickCommand::Next},
    {"следующее", QuickCommand::Next},
    {"следующий трек", QuickCommand::Next},
    {"следующая песня", QuickCommand::Next},
    {"следующую песню", QuickCommand::Next},
    {"включи следующий", QuickCommand::Next},
    {"включи следующий трек", QuickCommand::Next},
    {"включи следующую песню", QuickCommand::Next},
    {"переключи", QuickCommand::Next},
    {"переключи трек", QuickCommand::Next},
    {"пропусти", QuickCommand::Next},
    {"пропусти трек", QuickCommand::Next},
    {"скип", QuickCommand::Next},
    {"скипни", QuickCommand::Next},
    {"следующее видео", QuickCommand::VideoNext},
    {"дальше видео", QuickCommand::VideoNext},
    {"назад", QuickCommand::Previous},
    {"назад трек", QuickCommand::Previous},
    {"предыдущий", QuickCommand::Previous},
    {"предыдущая", QuickCommand::Previous},
    {"предыдущее", QuickCommand::Previous},
    {"предыдущий трек", QuickCommand::Previous},
    {"предыдущая песня", QuickCommand::Previous},
    {"предыдущую песню", QuickCommand::Previous},
    {"включи предыдущий", QuickCommand::Previous},
    {"включи предыдущий трек", QuickCommand::Previous},
    {"верни трек", QuickCommand::Previous},
    {"предыдущее видео", QuickCommand::VideoPrevious},
    {"играй", QuickCommand::Play},
    {"продолжай", QuickCommand::Play},
    {"продолжи", QuickCommand::Play},
    {"продолжить", QuickCommand::Play},
    {"продолжим", QuickCommand::Play},
    {"продолжи музыку", QuickCommand::Play},
    {"продолжай музыку", QuickCommand::Play},
    {"продолжай трек", QuickCommand::Play},
    {"возобнови", QuickCommand::Play},
    {"возобновить", QuickCommand::Play},
    {"сними с паузы", QuickCommand::Play},
    {"включи музыку", QuickCommand::Play},
    {"включай", QuickCommand::Play},
    {"пауза", QuickCommand::Pause},
    {"паузу", QuickCommand::Pause},
    {"на паузу", QuickCommand::Pause},
    {"поставь на паузу", QuickCommand::Pause},
    {"поставь паузу", QuickCommand::Pause},
    {"поставь музыку на паузу", QuickCommand::Pause},
    {"приостанови", QuickCommand::Pause},
    {"приостанови музыку", QuickCommand::Pause},
    {"стоп", QuickCommand::Stop},
    {"хватит", QuickCommand::Stop},
    {"замолчи", QuickCommand::Stop},
    {"прекрати", QuickCommand::Stop},
    {"останови", QuickCommand::Stop},
    {"останови музыку", QuickCommand::Stop},
    {"остановим музыку", QuickCommand::Stop},
    {"выключи музыку", QuickCommand::Stop},
    {"лайк", QuickCommand::Like},
    {"поставь лайк", QuickCommand::Like},
    {"мне нравится", QuickCommand::Like},
    {"добавь в избранное", QuickCommand::Like},
    {"дизлайк", QuickCommand::Dislike},
    {"поставь дизлайк", QuickCommand::Dislike},
    {"не нравится", QuickCommand::Dislike},
    {"выключи будильник", QuickCommand::StopAlarm},
    {"стоп будильник", QuickCommand::StopAlarm},
    {"отключи будильник", QuickCommand::StopAlarm},
    {"отмени таймер", QuickCommand::StopTimer},
    {"выключи таймер", QuickCommand::StopTimer},
    {"стоп таймер", QuickCommand::StopTimer},
    {"включи ночной режим", QuickCommand::NightModeOn},
    {"ночной режим", QuickCommand::NightModeOn},
    {"выключи ночной режим", QuickCommand::NightModeOff},
    {"отключи ночной режим", QuickCommand::NightModeOff},
    {"останови видео", QuickCommand::VideoStop},
    {"домой", QuickCommand::Home},
    {"на главный экран", QuickCommand::Home},
    {"открой ютуб", QuickCommand::YouTube},
    {"открой youtube", QuickCommand::YouTube},
    {"открой смарттуб", QuickCommand::YouTube},
};

inline bool take_prefix(std::string_view& text, std::string_view prefix) {
    if (text.substr(0, prefix.size()) != prefix) return false;
    text.remove_prefix(prefix.size());
    return true;
}

inline bool take_suffix(std::string_view& text, std::string_view suffix) {
    if (text.size() < suffix.size() || text.substr(text.size() - suffix.size()) != suffix) return false;
    text.remove_suffix(suffix.size());
    return true;
}

inline int quick_duration_number(std::string_view text) {
    if (text.empty()) return 0;
    int value = 0;
    const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    if (result.ec == std::errc{} && result.ptr == text.data() + text.size()) return value;
    constexpr std::string_view units[] = {
        "", "один", "два", "три", "четыре", "пять", "шесть", "семь", "восемь", "девять",
        "десять", "одиннадцать", "двенадцать", "тринадцать", "четырнадцать",
        "пятнадцать", "шестнадцать", "семнадцать", "восемнадцать", "девятнадцать",
    };
    if (text == "одну") return 1;
    if (text == "две") return 2;
    for (int i = 1; i < 20; ++i) if (text == units[i]) return i;
    constexpr std::string_view tens[] = {"двадцать", "тридцать", "сорок", "пятьдесят"};
    for (int i = 0; i < 4; ++i) {
        if (text == tens[i]) return (i + 2) * 10;
        auto rest = text;
        if (!take_prefix(rest, tens[i]) || !take_prefix(rest, " ")) continue;
        for (int unit = 1; unit < 10; ++unit) if (rest == units[unit]) return (i + 2) * 10 + unit;
    }
    return 0;
}

inline int quick_seek_seconds(std::string_view text) {
    if (!take_prefix(text, "перемотай ") && !take_prefix(text, "прокрути ")) return 0;
    int direction = 0;
    if (take_prefix(text, "назад ")) direction = -1;
    else if (take_prefix(text, "вперед ") || take_prefix(text, "вперёд ")) direction = 1;
    else if (take_suffix(text, " назад")) direction = -1;
    else if (take_suffix(text, " вперед") || take_suffix(text, " вперёд")) direction = 1;
    if (direction == 0 || !take_prefix(text, "на ")) return 0;
    int unit = 1;
    if (take_suffix(text, " минуту") || take_suffix(text, " минуты") || take_suffix(text, " минут")) {
        unit = 60;
    } else if (!take_suffix(text, " секунду") && !take_suffix(text, " секунды") &&
               !take_suffix(text, " секунд")) {
        if (text == "минуту") return direction * 60;
        if (text == "секунду") return direction;
        return 0;
    }
    const int number = quick_duration_number(text);
    if (number < 1 || number > 600 / unit) return 0;
    return direction * number * unit;
}

inline QuickAction quick_command_from_transcript(std::string_view transcript) {
    while (!transcript.empty() &&
           (transcript.front() == ' ' || transcript.front() == '"' || transcript.front() == '\'')) {
        transcript.remove_prefix(1);
    }
    while (!transcript.empty() &&
           (transcript.back() == ' ' || transcript.back() == '.' || transcript.back() == '!' ||
            transcript.back() == '?' || transcript.back() == ',' ||
            transcript.back() == '"' || transcript.back() == '\'')) {
        transcript.remove_suffix(1);
    }
    std::string norm;
    norm.reserve(transcript.size());
    for (size_t i = 0; i < transcript.size(); ++i) {
        const unsigned char b = static_cast<unsigned char>(transcript[i]);
        if (b == 0xD1 && i + 1 < transcript.size() && static_cast<unsigned char>(transcript[i + 1]) == 0x91) {
            norm.push_back(static_cast<char>(0xD0));
            norm.push_back(static_cast<char>(0xB5));
            ++i;
            continue;
        }
        if (b == ' ' || b == '\t') {
            if (!norm.empty() && norm.back() != ' ') norm.push_back(' ');
            continue;
        }
        norm.push_back(transcript[i]);
    }
    std::string_view sv = norm;
    take_prefix(sv, "алиса ");
    take_prefix(sv, "алиса, ");
    take_prefix(sv, "пожалуйста ");
    take_suffix(sv, " пожалуйста");
    for (const auto& phrase : kQuickPhrases) {
        if (sv == phrase.text) return {phrase.command, 0, {}};
    }
    if (const int seconds = quick_seek_seconds(transcript); seconds != 0)
        return {QuickCommand::Seek, seconds, {}};
    auto query = sv;
    const bool play_video = take_prefix(query, "включи на ");
    if ((play_video || take_prefix(query, "найди на ")) &&
        (take_prefix(query, "ютубе ") || take_prefix(query, "ютуби ") || take_prefix(query, "youtube ")) &&
        !query.empty() && query.size() <= 240) {
        return {play_video ? QuickCommand::YouTube : QuickCommand::YouTubeSearch, 0, std::string(query)};
    }
    return {};
}

} // namespace openstation
