#pragma once

#include <JuceHeader.h>

// ============================================================================
//  MatterStage — Borato character colouration on the wet path
//
//  Applied per-band to the compressed wet signal before parallel mix.
//  Each mode adds a distinct spectral/harmonic character:
//
//    Transparent : pass-through (unity, no colouration)
//    Iron        : gentle 2nd-order high-shelf boost (+1.5dB @8kHz) + soft clip
//                  to emulate transformer iron saturation / presence edge
//    Tube        : 2nd harmonic saturation via asymmetric soft-clip + LF warmth
//                  (low-shelf +1dB @120Hz)
//    Tape        : HF loss (1st-order LP @12kHz) + light 3rd harmonic saturation
//                  (symmetric soft-clip); classic tape compression-in-the-texture
//    Dust        : aggressive asymmetric clip + strong LF cut (HP @80Hz) for
//                  lo-fi "crushed dust" character
//
//  All filters are 1st-order shelves/HPF or 2nd-order biquads — no allocation.
//  Saturation is implemented as gain-compensated waveshapers — no instability.
// ============================================================================
class MatterStage
{
public:
    enum class Mode { Transparent = 0, Iron = 1, Tube = 2, Tape = 3, Dust = 4 };

    void prepare (double sampleRate);
    void reset();

    void setMode (Mode m) noexcept { mode_ = m; }

    // Process one sample on the wet path.
    float processSample (float x) noexcept;

private:
    Mode mode_ { Mode::Transparent };

    // Biquad for 2nd-order shelves (Iron, Tube)
    struct BiquadCoeffs { float b0, b1, b2, a1, a2; };
    struct BiquadState  { float s1 { 0.f }, s2 { 0.f }; };

    // First-order for tape LP and dust HP
    struct FO_Coeffs { float b0, b1, a1; };
    struct FO_State  { float s { 0.f }; };

    // Iron: high-shelf biquad
    BiquadCoeffs ironShelfCoeffs {};
    BiquadState  ironShelfState  {};

    // Tube: low-shelf biquad
    BiquadCoeffs tubeShelfCoeffs {};
    BiquadState  tubeShelfState  {};

    // Tape: 1st-order LP
    FO_Coeffs tapeLpCoeffs {};
    FO_State  tapeLpState  {};

    // Dust: 1st-order HP
    FO_Coeffs dustHpCoeffs {};
    FO_State  dustHpState  {};

    double sampleRate_ { 44100.0 };

    void precomputeCoeffs (double sr);

    static float processBiquad   (float x, BiquadState& st, const BiquadCoeffs& c) noexcept;
    static float processFirstOrder (float x, FO_State& st, const FO_Coeffs& c) noexcept;

    // Waveshapers — all output in [-1, 1] range for a +/-1 input.
    // Note: these are applied after any shelf; the signal may be larger.
    // We use soft-clip formulations that saturate gradually.

    // Symmetric soft-clip: x / (1 + |x|)  scaled to preserve ~unity at small signals
    static float softClipSym (float x, float drive) noexcept;
    // Asymmetric: positive half uses stronger curve (2nd harmonic generation)
    static float softClipAsym (float x, float drive) noexcept;

    static void computeHighShelfBiquad (double fc, double gainDb, double sr, BiquadCoeffs& c) noexcept;
    static void computeLowShelfBiquad  (double fc, double gainDb, double sr, BiquadCoeffs& c) noexcept;
    static void computeFirstOrderLP (double fc, double sr, FO_Coeffs& c) noexcept;
    static void computeFirstOrderHP (double fc, double sr, FO_Coeffs& c) noexcept;
};
