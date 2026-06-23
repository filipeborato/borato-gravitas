#pragma once

#include <JuceHeader.h>

// ============================================================================
//  SidechainProcessor — detector signal conditioning
//
//  Applied to a (mono-summed) band signal before the level detector:
//    1. High-pass filter (scHpf, 2nd-order Butterworth) — removes DC/rumble
//    2. Tilt EQ (scTilt dB) — shelving tilt around 1 kHz
//
//  Then computes a level estimate per the scDetector mode:
//    Peak   : |x| tracked with fast attack (0.1 ms) / slow release (50 ms)
//    RMS    : square mean with ~50 ms window (equivalent 1-pole IIR)
//    Hybrid : geometric mean of Peak and RMS outputs
//
//  Output is linear amplitude (always >= 0). The compressor converts to dB.
//  All state pre-allocated; no allocation in process().
// ============================================================================
class SidechainProcessor
{
public:
    enum class DetectorMode { Peak = 0, RMS = 1, Hybrid = 2 };

    void prepare (double sampleRate);
    void reset();

    // Update parameters — safe to call per-block before process().
    void setHpfFreq   (float hz)   noexcept;
    void setTilt      (float dB)   noexcept;
    void setDetector  (DetectorMode mode) noexcept { detectorMode_ = mode; }

    // Process mono sidechain sample, returns detector level (linear, >= 0).
    float processSample (float x) noexcept;

private:
    // HPF — 2nd-order Butterworth direct-form II transposed
    struct BiquadCoeffs { float b0, b1, b2, a1, a2; };
    struct BiquadState  { float s1 { 0.f }, s2 { 0.f }; };

    BiquadCoeffs hpfCoeffs {};
    BiquadState  hpfState  {};
    float        hpfHz_    { 120.f };
    bool         hpfDirty_ { true };

    // Tilt EQ — 1st-order shelving pair (low-shelf + hi-shelf)
    // Realised as a single first-order difference equation with gain at 0 Hz
    // and complementary gain at Nyquist, crossing at 1 kHz.
    struct FirstOrderState { float s { 0.f }; };
    struct TiltCoeffs { float b0, b1, a1; };

    TiltCoeffs    tiltCoeffs {};
    FirstOrderState tiltState {};
    float         tiltDb_    { 0.f };
    bool          tiltDirty_ { true };

    // Detector state
    DetectorMode detectorMode_ { DetectorMode::RMS };
    float        peakEnv_  { 0.f }; // peak envelope
    float        rmsEnv_   { 0.f }; // mean-square envelope
    float        attackC_  { 0.f }; // peak attack coefficient
    float        peakRelC_ { 0.f }; // peak release coefficient
    float        rmsC_     { 0.f }; // RMS time-constant coefficient

    double sampleRate_ { 44100.0 };

    void recomputeHpf()  noexcept;
    void recomputeTilt() noexcept;

    static void computeButterworth2HP (double fc, double sr, BiquadCoeffs& c) noexcept;
    static float processBiquad (float x, BiquadState& st, const BiquadCoeffs& c) noexcept;
    static float processFirstOrder (float x, FirstOrderState& st, const TiltCoeffs& c) noexcept;
};
