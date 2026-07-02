#pragma once

#include <JuceHeader.h>

// ============================================================================
//  Crossover — 4-band Linkwitz-Riley crossover bank
//
//  Three crossover frequencies produce four bands: LOW, LOW-MID, HIGH-MID, HIGH.
//  Each crossover is a 4th-order L-R pair (two cascaded 2nd-order Butterworth
//  LP/HP). L-R filters preserve flat summed magnitude and correct phase.
//
//  Real-time safety: all state is pre-allocated. Coefficients are recomputed
//  only when frequencies change (dirty flag + per-block check). No allocation
//  in processSample().
// ============================================================================
class Crossover
{
public:
    static constexpr int numBands = 4;

    // Call once from prepareToPlay. Allocates filter state for up to maxChannels.
    void prepare (double sampleRate, int maxChannels);

    // Reset filter state (call on stream restart).
    void reset();

    // Alloc-free sample-rate change (e.g. when the oversampling factor flips).
    // Safe on the audio thread: recomputes coefficients lazily and clears the
    // already-allocated filter state.
    void setSampleRate (double sampleRate) noexcept;

    // Process one sample for one channel. Splits into 4 band outputs.
    // bandOut[0..3] = LOW, LOW-MID, HIGH-MID, HIGH
    void processSample (float input, int channel, float bandOut[numBands]) noexcept;

    // Update crossover frequencies — safe to call from any thread since it just
    // sets floats read in processSample (no allocation). Recomputes coefficients
    // on next processSample call.
    void setFrequencies (float f1Hz, float f2Hz, float f3Hz) noexcept;

private:
    // 4th-order LR = two cascaded 2nd-order Butterworth stages.
    // We store two biquad states per crossover per channel (LP and HP each).
    // Layout: [xover index 0..2][stage 0..1][channel][LP state / HP state]
    //
    // Biquad direct-form II transposed: state[0], state[1] per section.
    struct BiquadState
    {
        float s1 { 0.f }, s2 { 0.f };
    };

    // Per-crossover: 2 LP biquads + 2 HP biquads, per channel.
    struct XoverState
    {
        // [stage][channel]
        std::vector<BiquadState> lpState[2]; // low-pass path
        std::vector<BiquadState> hpState[2]; // high-pass path
    };

    std::array<XoverState, 3> xovers;

    // Biquad coefficients (b0,b1,b2,a1,a2) — same per channel.
    struct BiquadCoeffs
    {
        float b0 { 1.f }, b1 { 0.f }, b2 { 0.f }, a1 { 0.f }, a2 { 0.f };
    };

    struct XoverCoeffs
    {
        BiquadCoeffs lp; // Butterworth LP
        BiquadCoeffs hp; // Butterworth HP
    };

    std::array<XoverCoeffs, 3> coeffs;

    double sampleRate_    { 44100.0 };
    int    maxChannels_   { 0 };
    float  freq_[3]       { 120.f, 800.f, 5000.f };
    bool   dirty_         { true };

    void recomputeCoeffs() noexcept;

    // Compute 2nd-order Butterworth LP/HP coefficients.
    static void computeButterworth2LP (double fc, double sr, BiquadCoeffs& c) noexcept;
    static void computeButterworth2HP (double fc, double sr, BiquadCoeffs& c) noexcept;

    // Process one biquad (direct-form II transposed) in-place.
    static float processBiquad (float x, BiquadState& st, const BiquadCoeffs& c) noexcept;
};
