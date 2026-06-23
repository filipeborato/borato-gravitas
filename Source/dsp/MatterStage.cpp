#include "MatterStage.h"
#include <cmath>

void MatterStage::prepare (double sampleRate)
{
    sampleRate_ = sampleRate;
    precomputeCoeffs (sampleRate);
    reset();
}

void MatterStage::reset()
{
    ironShelfState = {};
    tubeShelfState = {};
    tapeLpState    = {};
    dustHpState    = {};
}

void MatterStage::precomputeCoeffs (double sr)
{
    // Iron: +1.5 dB high-shelf at 8 kHz (presence edge)
    computeHighShelfBiquad (8000.0, 1.5, sr, ironShelfCoeffs);

    // Tube: +1.0 dB low-shelf at 120 Hz (warmth)
    computeLowShelfBiquad (120.0, 1.0, sr, tubeShelfCoeffs);

    // Tape: 1st-order LP at 12 kHz (HF rolloff)
    computeFirstOrderLP (12000.0, sr, tapeLpCoeffs);

    // Dust: 1st-order HP at 80 Hz (thin, lo-fi)
    computeFirstOrderHP (80.0, sr, dustHpCoeffs);
}

float MatterStage::processSample (float x) noexcept
{
    switch (mode_)
    {
        case Mode::Transparent:
            return x;

        case Mode::Iron:
        {
            // High-shelf -> soft asymmetric clip (iron saturation)
            float y = processBiquad (x, ironShelfState, ironShelfCoeffs);
            // Light asymmetric saturation, drive = 1.5 (moderate)
            y = softClipAsym (y, 1.5f);
            // Compensate for shelf boost loudness
            return y * juce::Decibels::decibelsToGain (-0.8f);
        }

        case Mode::Tube:
        {
            // Low-shelf (warmth) -> asymmetric soft-clip (2nd harmonic)
            float y = processBiquad (x, tubeShelfState, tubeShelfCoeffs);
            y = softClipAsym (y, 2.0f);
            return y * juce::Decibels::decibelsToGain (-0.5f);
        }

        case Mode::Tape:
        {
            // Symmetric soft-clip first (tape saturation) -> HF loss
            float y = softClipSym (x, 1.8f);
            y = processFirstOrder (y, tapeLpState, tapeLpCoeffs);
            return y;
        }

        case Mode::Dust:
        {
            // HP (thin) -> aggressive asymmetric clip
            float y = processFirstOrder (x, dustHpState, dustHpCoeffs);
            y = softClipAsym (y, 4.0f); // heavy drive = lo-fi crush
            return y * 0.85f; // slight level trim
        }

        default:
            return x;
    }
}

// ============================================================================
//  Waveshapers
// ============================================================================

// Symmetric: f(x) = tanh(drive * x) / tanh(drive)  — unity gain at small x
float MatterStage::softClipSym (float x, float drive) noexcept
{
    // Use a cheap polynomial approximation of tanh for the inner loop.
    // tanh(x) ~ x * (1 - x^2/3) for |x| < 1 (fine for drive < 2)
    // For larger drives, use the sigmoid formulation: x/(1+|x|)
    float dx = drive * x;
    // Saturation: x / (1 + |x|) is stable, bounded to (-1,1)
    float sat = dx / (1.f + std::abs (dx));
    // Normalise so that gain at x->0 is 1
    // derivative at 0: drive / (1+0)^2 = drive -> normalise by drive
    return sat / drive;
}

// Asymmetric: positive half harder clip (2nd harmonic content)
// Negative half uses softer curve.
float MatterStage::softClipAsym (float x, float drive) noexcept
{
    if (x >= 0.f)
    {
        // Harder positive: f(x) = x / (1 + drive*x), normalised
        float dx = drive * x;
        float sat = dx / (1.f + dx);
        return sat / drive;
    }
    else
    {
        // Softer negative: use drive * 0.5 effectively
        float dx = (drive * 0.5f) * (-x);
        float sat = dx / (1.f + dx);
        return -sat / (drive * 0.5f);
    }
}

// ============================================================================
//  Filter coefficient calculations
// ============================================================================

// High-shelf biquad (Audio EQ Cookbook)
void MatterStage::computeHighShelfBiquad (double fc, double gainDb, double sr, BiquadCoeffs& c) noexcept
{
    double A  = std::pow (10.0, gainDb / 40.0); // sqrt of linear gain
    double w0 = 2.0 * juce::MathConstants<double>::pi * fc / sr;
    double cosW = std::cos (w0);
    double sinW = std::sin (w0);
    double alpha = sinW / (2.0 * juce::MathConstants<double>::sqrt2);

    double b0 =  A * ((A + 1.0) + (A - 1.0) * cosW + 2.0 * std::sqrt (A) * alpha);
    double b1 = -2.0 * A * ((A - 1.0) + (A + 1.0) * cosW);
    double b2 =  A * ((A + 1.0) + (A - 1.0) * cosW - 2.0 * std::sqrt (A) * alpha);
    double a0 =       (A + 1.0) - (A - 1.0) * cosW + 2.0 * std::sqrt (A) * alpha;
    double a1 =  2.0 * ((A - 1.0) - (A + 1.0) * cosW);
    double a2 =        (A + 1.0) - (A - 1.0) * cosW - 2.0 * std::sqrt (A) * alpha;

    c.b0 = static_cast<float> (b0 / a0);
    c.b1 = static_cast<float> (b1 / a0);
    c.b2 = static_cast<float> (b2 / a0);
    c.a1 = static_cast<float> (a1 / a0);
    c.a2 = static_cast<float> (a2 / a0);
}

// Low-shelf biquad (Audio EQ Cookbook)
void MatterStage::computeLowShelfBiquad (double fc, double gainDb, double sr, BiquadCoeffs& c) noexcept
{
    double A  = std::pow (10.0, gainDb / 40.0);
    double w0 = 2.0 * juce::MathConstants<double>::pi * fc / sr;
    double cosW = std::cos (w0);
    double sinW = std::sin (w0);
    double alpha = sinW / (2.0 * juce::MathConstants<double>::sqrt2);

    double b0 =  A * ((A + 1.0) - (A - 1.0) * cosW + 2.0 * std::sqrt (A) * alpha);
    double b1 =  2.0 * A * ((A - 1.0) - (A + 1.0) * cosW);
    double b2 =  A * ((A + 1.0) - (A - 1.0) * cosW - 2.0 * std::sqrt (A) * alpha);
    double a0 =       (A + 1.0) + (A - 1.0) * cosW + 2.0 * std::sqrt (A) * alpha;
    double a1 = -2.0 * ((A - 1.0) + (A + 1.0) * cosW);
    double a2 =        (A + 1.0) + (A - 1.0) * cosW - 2.0 * std::sqrt (A) * alpha;

    c.b0 = static_cast<float> (b0 / a0);
    c.b1 = static_cast<float> (b1 / a0);
    c.b2 = static_cast<float> (b2 / a0);
    c.a1 = static_cast<float> (a1 / a0);
    c.a2 = static_cast<float> (a2 / a0);
}

// First-order LP: H(z) = (1-a)/(1 - a*z^-1)  (single-pole)
void MatterStage::computeFirstOrderLP (double fc, double sr, FO_Coeffs& c) noexcept
{
    double w  = 2.0 * juce::MathConstants<double>::pi * fc / sr;
    double a  = std::exp (-w);
    c.b0 = static_cast<float> (1.0 - a);
    c.b1 = 0.f;
    c.a1 = static_cast<float> (-a); // stored as positive coefficient for subtraction
}

// First-order HP: H(z) = (1+a)/2 * (1 - z^-1) / (1 - a*z^-1)
void MatterStage::computeFirstOrderHP (double fc, double sr, FO_Coeffs& c) noexcept
{
    double w = 2.0 * juce::MathConstants<double>::pi * fc / sr;
    double a = std::exp (-w);
    double b = (1.0 + a) * 0.5;
    c.b0 = static_cast<float> ( b);
    c.b1 = static_cast<float> (-b);
    c.a1 = static_cast<float> (-a);
}

// ============================================================================
//  Filter process functions
// ============================================================================

float MatterStage::processBiquad (float x, BiquadState& st, const BiquadCoeffs& c) noexcept
{
    float y  = c.b0 * x + st.s1;
    st.s1 = c.b1 * x - c.a1 * y + st.s2;
    st.s2 = c.b2 * x - c.a2 * y;
    return y;
}

// Transposed direct-form I for first-order: y = b0*x + s, s_next = b1*x - a1*y
float MatterStage::processFirstOrder (float x, FO_State& st, const FO_Coeffs& c) noexcept
{
    float y = c.b0 * x + st.s;
    st.s    = c.b1 * x - c.a1 * y;
    return y;
}
