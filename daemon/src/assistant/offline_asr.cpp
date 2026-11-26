#include "assistant/offline_asr.hpp"
#include "assistant/wake_word_tokens.hpp"
#include "sherpa_onnx/c-api.h"
#include "utils/logger.hpp"
#include <algorithm>
#include <cmath>
#include <dlfcn.h>
#include <type_traits>

namespace openstation {
struct OfflineAsr::Impl {
    void* ort = nullptr;
    void* lib = nullptr;
    const SherpaOnnxOnlineRecognizer* recognizer = nullptr;
    decltype(&SherpaOnnxCreateOnlineRecognizer) create = nullptr;
    decltype(&SherpaOnnxDestroyOnlineRecognizer) destroy = nullptr;
    decltype(&SherpaOnnxCreateOnlineStream) create_stream = nullptr;
    decltype(&SherpaOnnxDestroyOnlineStream) destroy_stream = nullptr;
    decltype(&SherpaOnnxOnlineStreamAcceptWaveform) accept = nullptr;
    decltype(&SherpaOnnxOnlineStreamInputFinished) finish = nullptr;
    decltype(&SherpaOnnxIsOnlineStreamReady) ready = nullptr;
    decltype(&SherpaOnnxDecodeOnlineStream) decode = nullptr;
    decltype(&SherpaOnnxGetOnlineStreamResult) result = nullptr;
    decltype(&SherpaOnnxDestroyOnlineRecognizerResult) destroy_result = nullptr;
    bool ort_owned = false;
    bool lib_owned = false;
    std::vector<float> samples_buf;
    ~Impl() {
        if (recognizer && destroy) destroy(recognizer);
        if (lib && lib_owned) dlclose(lib);
        if (ort && ort_owned) dlclose(ort);
    }
};

OfflineAsr::OfflineAsr() : impl_(new Impl) {}
OfflineAsr::~OfflineAsr() = default;

void OfflineAsr::unload() {
    std::lock_guard<std::mutex> lock(mutex_);
    impl_ = std::make_unique<Impl>();
}

bool OfflineAsr::is_ready() const {
    std::lock_guard<std::mutex> lock(const_cast<std::mutex&>(mutex_));
    return impl_ && impl_->recognizer != nullptr;
}

bool OfflineAsr::initialize(std::string& error) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (impl_->recognizer) return true;
    auto next = std::make_unique<Impl>();
    next->ort = dlopen("/data/local/openstation/lib/libonnxruntime.so", RTLD_NOLOAD | RTLD_GLOBAL);
    if (!next->ort) {
        next->ort = dlopen("/data/local/openstation/lib/libonnxruntime.so", RTLD_NOW | RTLD_GLOBAL);
        next->ort_owned = (next->ort != nullptr);
    }
    if (!next->ort) { error = "Не удалось загрузить библиотеку распознавания"; return false; }
    next->lib = dlopen("/data/local/openstation/lib/libsherpa-onnx-c-api.so", RTLD_NOLOAD);
    if (!next->lib) {
        next->lib = dlopen("/data/local/openstation/lib/libsherpa-onnx-c-api.so", RTLD_NOW | RTLD_LOCAL);
        next->lib_owned = (next->lib != nullptr);
    }
    if (!next->lib) { error = "Не удалось загрузить движок распознавания"; return false; }
    auto symbol = [&](auto& dst, const char* name) {
        dst = reinterpret_cast<std::decay_t<decltype(dst)>>(dlsym(next->lib, name));
        return dst != nullptr;
    };
    if (!symbol(next->create,"SherpaOnnxCreateOnlineRecognizer") ||
        !symbol(next->destroy,"SherpaOnnxDestroyOnlineRecognizer") ||
        !symbol(next->create_stream,"SherpaOnnxCreateOnlineStream") ||
        !symbol(next->destroy_stream,"SherpaOnnxDestroyOnlineStream") ||
        !symbol(next->accept,"SherpaOnnxOnlineStreamAcceptWaveform") ||
        !symbol(next->finish,"SherpaOnnxOnlineStreamInputFinished") ||
        !symbol(next->ready,"SherpaOnnxIsOnlineStreamReady") ||
        !symbol(next->decode,"SherpaOnnxDecodeOnlineStream") ||
        !symbol(next->result,"SherpaOnnxGetOnlineStreamResult") ||
        !symbol(next->destroy_result,"SherpaOnnxDestroyOnlineRecognizerResult")) {
        error = "Версия движка не поддерживает распознавание речи"; return false;
    }
    auto build_quick_hotwords = []() -> std::string {
        SentencePieceTokenizer tok;
        if (!tok.load_tokens_file("/data/local/openstation/models/ru-vosk-small/tokens.txt")) return {};
        static const char* const kHotPhrases[] = {
            "громче", "погромче", "сделай громче", "тише", "потише", "сделай тише",
            "дальше", "следующий", "следующий трек", "следующая", "переключи", "пропусти",
            "назад", "предыдущий", "предыдущий трек", "пауза", "на паузу", "приостанови",
            "продолжи", "продолжай", "продолжить", "продолжим", "возобнови", "играй",
            "стоп", "хватит", "останови музыку", "лайк", "дизлайк", "мне нравится", "не нравится",
            "домой", "ночной режим", "выключи ночной режим",
            "выключи будильник", "стоп будильник", "отмени таймер", "стоп таймер",
            "перемотай вперед", "перемотай назад"
        };
        std::string out;
        for (const char* phrase : kHotPhrases) {
            const auto toks = tok.tokenize_phrase(phrase);
            if (toks.empty()) continue;
            for (size_t i = 0; i < toks.size(); ++i) {
                if (i > 0) out.push_back(' ');
                out += toks[i];
            }
            out.push_back('\n');
        }
        return out;
    };

    const std::string hotwords = build_quick_hotwords();
    SherpaOnnxOnlineRecognizerConfig c{};
    c.feat_config.sample_rate = 16000;
    c.feat_config.feature_dim = 80;
    c.model_config.transducer.encoder = "/data/local/openstation/models/ru-vosk-small/encoder.int8.onnx";
    c.model_config.transducer.decoder = "/data/local/openstation/models/ru-vosk-small/decoder.onnx";
    c.model_config.transducer.joiner = "/data/local/openstation/models/ru-vosk-small/joiner.int8.onnx";
    c.model_config.tokens = "/data/local/openstation/models/ru-vosk-small/tokens.txt";
    c.model_config.num_threads = 1;
    c.model_config.provider = "cpu";
    if (!hotwords.empty()) {
        c.decoding_method = "modified_beam_search";
        c.max_active_paths = 6;
        c.hotwords_score = 2.0f;
        c.hotwords_buf = hotwords.c_str();
        c.hotwords_buf_size = static_cast<int32_t>(hotwords.size());
        next->recognizer = next->create(&c);
    }
    if (!next->recognizer) {
        c.decoding_method = "greedy_search";
        c.max_active_paths = 4;
        c.hotwords_score = 0.0f;
        c.hotwords_buf = nullptr;
        c.hotwords_buf_size = 0;
        next->recognizer = next->create(&c);
    }
    if (!next->recognizer) { error = "Не удалось загрузить модель распознавания речи"; return false; }
    LOGI("OfflineAsr", "Initialized (method=%s, hotwords=%zuB)",
         c.decoding_method ? c.decoding_method : "?", hotwords.size());
    next->samples_buf.resize(1600);
    impl_ = std::move(next);
    error.clear();
    return true;
}

bool OfflineAsr::recognize(const std::vector<int16_t>& pcm, std::string& text, std::string& error) {
    std::lock_guard<std::mutex> lock(mutex_);
    text.clear();
    if (!impl_->recognizer) { error = "Модель распознавания не загружена"; return false; }
    if (pcm.empty() || pcm.size() > 16000U * 60U) { error = "Недопустимая длина записи"; return false; }
    const auto* stream = impl_->create_stream(impl_->recognizer);
    if (!stream) { error = "Не удалось начать распознавание"; return false; }
    auto& samples = impl_->samples_buf;
    if (samples.size() != 1600) samples.resize(1600);
    // Normalize per-utterance gain so quiet distant commands feed strong features without clipping.
    double mean = 0.0;
    double sum_sq = 0.0;
    float peak_abs = 0.0f;
    for (int16_t s : pcm) mean += static_cast<double>(s);
    mean /= static_cast<double>(pcm.size());
    for (int16_t s : pcm) {
        const float v = static_cast<float>(s) - static_cast<float>(mean);
        const float a = std::abs(v);
        if (a > peak_abs) peak_abs = a;
        sum_sq += static_cast<double>(v) * v;
    }
    const float rms = static_cast<float>(std::sqrt(sum_sq / static_cast<double>(pcm.size())));
    float norm_gain = 1.0f;
    if (peak_abs > 64.0f) {
        const float peak_cap = 23000.0f / peak_abs;
        const float rms_target = 4500.0f / std::max(rms, 80.0f);
        norm_gain = std::clamp(std::min(peak_cap, rms_target), 1.0f, 12.0f);
    }
    const float mean_f = static_cast<float>(mean);
    const float scale = norm_gain / 32768.0f;
    for (size_t off = 0; off < pcm.size(); off += samples.size()) {
        const size_t count = std::min(samples.size(), pcm.size() - off);
        for (size_t i = 0; i < count; ++i) {
            samples[i] = std::clamp((static_cast<float>(pcm[off + i]) - mean_f) * scale, -0.95f, 0.95f);
        }
        impl_->accept(stream, 16000, samples.data(), static_cast<int32_t>(count));
        while (impl_->ready(impl_->recognizer, stream)) impl_->decode(impl_->recognizer, stream);
    }
    // The streaming encoder needs trailing right-context to flush the final syllable cleanly.
    static const float kZeroTail[8000]{};
    impl_->accept(stream, 16000, kZeroTail, 8000);
    impl_->finish(stream);
    while (impl_->ready(impl_->recognizer, stream)) impl_->decode(impl_->recognizer, stream);
    const auto* result = impl_->result(impl_->recognizer, stream);
    if (result && result->text) text = result->text;
    if (result) impl_->destroy_result(result);
    impl_->destroy_stream(stream);
    error.clear();
    return true;
}
}
