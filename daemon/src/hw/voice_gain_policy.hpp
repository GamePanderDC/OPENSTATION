#pragma once
#include <algorithm>

namespace openstation {
// VQE already suppresses echo, noise, and beamforms 7 mics. Keep idle noise near
// unity and lift moderately only when real speech rises clearly above the floor.
inline float vqe_max_speech_gain(float sensitivity) {
    return 1.5f + 2.7f * std::clamp(sensitivity, 0.1f, 1.0f);
}
inline float vqe_idle_gain_cap(float sensitivity) {
    return std::clamp(1.55f + 0.35f * std::clamp(sensitivity, 0.1f, 1.0f), 1.55f, 1.90f);
}
inline float vqe_speech_trigger(float floor, float sensitivity) {
    return std::clamp(floor, 35.0f, 190.0f) * (1.76f - std::clamp(sensitivity, 0.1f, 1.0f) * 0.14f) + 34.0f;
}
inline float dialogue_activity_threshold(float processed_noise) {
    return std::clamp(processed_noise * 1.65f + 35.0f, 110.0f, 480.0f);
}
inline float quick_command_activity_threshold(float processed_noise) {
    return std::clamp(processed_noise * 1.32f + 16.0f, 95.0f, 240.0f);
}
}
