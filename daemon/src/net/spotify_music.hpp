#pragma once

#include "utils/json_min.hpp"
#include "web/http_ws_server.hpp"

#include <atomic>
#include <chrono>
#include <mutex>
#include <string>

namespace openstation {

class SpotifyMusic {
public:
    explicit SpotifyMusic(const std::atomic<bool>& shutdown);
    HttpResponse handle(const HttpRequest& request);
    void pause_if_playing();

    bool is_linked();
    std::string provider() const;
    bool set_provider(const std::string& next, std::string* err_out = nullptr);
    json::Value poll_playback();
    bool play_query(const std::string& query, json::Value* out_item = nullptr, const std::string& content_type = "track");
    bool play_liked(json::Value* out_item = nullptr);
    bool like_current(bool save_track, std::string* out_title = nullptr);
    bool execute_simple_command(const std::string& action);

private:
    using Clock = std::chrono::steady_clock;
    std::string resolve_target_device();
    HttpResponse begin(const json::Value& input);
    HttpResponse finish(const std::string& state, const std::string& code);
    HttpResponse status();
    HttpResponse browse(const json::Value& input);
    HttpResponse command(const json::Value& input);
    int exchange(const std::string& client, const std::string& form, bool refresh);
    int api(const std::string& path, json::Value& output, const char* method = "GET",
            const std::string& body = "");
    bool save(const std::string& provider, const std::string& client, const std::string& refresh) const;

    const std::atomic<bool>& shutdown_;
    std::mutex mutex_;
    std::string provider_ = "yandex";
    std::string client_;
    std::string refresh_;
    std::string access_;
    std::string pending_client_;
    std::string pending_state_;
    std::string pending_verifier_;
    Clock::time_point pending_until_{};
    Clock::time_point access_until_{};
    Clock::time_point player_retry_at_{};
    Clock::time_point catalog_retry_at_{};
    Clock::time_point status_until_{};
    Clock::time_point active_playback_until_{};
    json::Value playback_;
    std::string saved_track_;
    std::string checked_track_;
    std::string target_device_id_;
    int playback_status_ = 204;
};

} // namespace openstation
