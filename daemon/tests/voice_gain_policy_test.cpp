#include "hw/voice_gain_policy.hpp"
#include <cassert>

int main() {
    using namespace openstation;
    // Representative levels measured on a Max: ambient ~55, soft voice ~150.
    const float trigger = vqe_speech_trigger(55.0f, 0.8f);
    assert(64.0f < trigger);
    assert(150.0f > trigger);
    assert(vqe_max_speech_gain(0.8f) > 1.62f);
    assert(vqe_idle_gain_cap(0.8f) < vqe_max_speech_gain(0.8f));
    assert(vqe_idle_gain_cap(0.1f) >= 0.85f);
    // The follow-up timer ignores ordinary amplified room noise but sees speech.
    const float deadline_threshold = dialogue_activity_threshold(80.0f);
    assert(100.0f < deadline_threshold);
    assert(240.0f > deadline_threshold);
    assert(dialogue_activity_threshold(0.0f) >= 95.0f);
    // Quick-command capture stays responsive even when processed room noise rises.
    assert(quick_command_activity_threshold(80.0f) < 130.0f);
    assert(quick_command_activity_threshold(300.0f) <= 260.0f);
    assert(quick_command_activity_threshold(0.0f) >= 95.0f);
    assert(vqe_max_speech_gain(0.85f) >= 3.5f);
    assert(vqe_max_speech_gain(0.85f) <= 4.3f);
    assert(vqe_idle_gain_cap(0.85f) >= 1.5f);
    assert(vqe_idle_gain_cap(0.85f) <= 1.95f);
    // Quiet ambient fluctuations (~135 RMS on ~100 floor) must not trigger high speech AGC.
    assert(vqe_speech_trigger(100.0f, 0.85f) > 170.0f);
    // Real VQE room floor (~220 RMS) must stay below trigger in idle silence.
    const float room_trigger = vqe_speech_trigger(220.0f, 0.85f);
    assert(220.0f < room_trigger);
    assert(500.0f > room_trigger);
}
