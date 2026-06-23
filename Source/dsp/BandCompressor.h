#pragma once

#include <JuceHeader.h>
#include "SidechainProcessor.h"

// ============================================================================
//  BandCompressor — per-band gain computer + mode-shaped ballistics
//
//  Signal flow (per sample, per band):
//    sidechain level (linear from SidechainProcessor)
//    -> convert to dB -> gain computer (threshold/ratio/knee)
//    -> mode-adjusted ballistics (attack/release, per Mode)
//    -> output: gainDb (≤ 0 dB) applied to the wet band signal
//
//  Modes shape ballistics/knee behaviour (musically distinct, not physical):
//    Clean   : textbook feed-forward, hard knee, neutral ballistics
//    Opto    : soft knee x2, program-dependent release (longer with more GR)
//    FET     : very fast attack, slight overshoot on transients (gain dip)
//    Vari-Mu : ratio follows level (mild at low GR, higher ratio at high GR)
//    VCA     : tight attack/release, hard knee, punchy
//    Crush   : extreme ratio clamp above threshold, brick-wall feel
//
//  All state is pre-allocated. No heap in process path.
// ============================================================================
class BandCompressor
{
public:
    enum class Mode { Clean = 0, Opto = 1, FET = 2, VariMu = 3, VCA = 4, Crush = 5 };

    void prepare (double sampleRate);
    void reset();

    // Parameter setters — call per block before process.
    void setThreshold (float dB)   noexcept { threshold_ = dB; }
    void setRatio     (float r)    noexcept { ratio_     = std::max (1.f, r); }
    void setKnee      (float dB)   noexcept { knee_      = std::max (0.f, dB); }
    void setAttack    (float ms)   noexcept;
    void setRelease   (float ms)   noexcept;
    void setMakeup    (float dB)   noexcept { makeup_    = dB; }
    void setMode      (Mode m)     noexcept { mode_      = m; }

    // Process one sample: scLevel = linear detector output, dry = band signal.
    // Returns wet sample after compression + makeup gain.
    // outGainDb is written with the gain reduction dB (≤ 0) for metering.
    float processSample (float scLevel, float drySample, float& outGainDb) noexcept;

    // Current smoothed gain reduction in dB (≤ 0) for display.
    float currentGainDb() const noexcept { return gainDb_; }

private:
    // Gain computer: computes target gain from level (both in dB).
    float gainComputer (float levelDb) const noexcept;

    double sampleRate_ { 44100.0 };
    float  threshold_  { -24.f };
    float  ratio_      { 3.f };
    float  knee_       { 6.f };
    float  makeup_     { 0.f };
    Mode   mode_       { Mode::Clean };

    float  attackMs_   { 12.f };
    float  releaseMs_  { 120.f };
    float  attackC_    { 0.f };
    float  releaseC_   { 0.f };

    // Smoothed gain state (dB), initialised to 0 (unity).
    float  gainDb_     { 0.f };

    // FET mode: overshoot accumulator
    float  fetOvershoot_ { 0.f };
    float  fetDecayC_    { 0.f };

    // Opto mode: program-dependent release (longer under heavy GR)
    float  optoReleaseC_ { 0.f };

    void recomputeCoeffs() noexcept;
};
