#pragma once

#include <atomic>
#include <array>

// ============================================================================
//  Live metering bridge  (SHARED CONTRACT)
//
//  Written by the audio thread (DSP engine), read by the editor on a timer.
//  Plain atomics only — no locks, no allocation. All levels are dBFS peaks
//  already smoothed/ballistic-shaped by the DSP before publishing; gain
//  reduction values are in dB and are <= 0.
//
//  This struct is frozen during the parallel build-out. The DSP work fills the
//  values; the GUI work consumes them. Neither side should change the layout
//  without coordinating.
// ============================================================================
struct GravitasMeterState
{
    static constexpr int numBands = 4;

    // Input / output peak levels, dBFS (silence ~= -100).
    std::atomic<float> inL  { -100.0f };
    std::atomic<float> inR  { -100.0f };
    std::atomic<float> outL { -100.0f };
    std::atomic<float> outR { -100.0f };

    // Per-band gain reduction, dB (<= 0).
    std::array<std::atomic<float>, numBands> bandGr {};

    // Integrated/global gain reduction, dB (<= 0).
    std::atomic<float> globalGr { 0.0f };
};
