#include "SidechainProcessor.h"
#include <cmath>

void SidechainProcessor::prepare (double sampleRate)
{
    sampleRate_ = sampleRate;
    hpfDirty_   = true;
    tiltDirty_  = true;

    // Peak: attack ~0.1 ms, release ~50 ms
    attackC_  = std::exp (-1.0 / (0.0001  * sampleRate));
    peakRelC_ = std::exp (-1.0 / (0.050   * sampleRate));
    // RMS: ~50 ms window
    rmsC_     = std::exp (-1.0 / (0.050   * sampleRate));

    reset();
    recomputeHpf();
    recomputeTilt();
}

void SidechainProcessor::reset()
{
    hpfState  = {};
    tiltState = {};
    peakEnv_  = 0.f;
    rmsEnv_   = 0.f;
}

void SidechainProcessor::setHpfFreq (float hz) noexcept
{
    if (hz != hpfHz_) { hpfHz_ = hz; hpfDirty_ = true; }
}

void SidechainProcessor::setTilt (float dB) noexcept
{
    if (dB != tiltDb_) { tiltDb_ = dB; tiltDirty_ = true; }
}

float SidechainProcessor::processSample (float x) noexcept
{
    if (hpfDirty_)  recomputeHpf();
    if (tiltDirty_) recomputeTilt();

    // 1. HPF
    x = processBiquad (x, hpfState, hpfCoeffs);

    // 2. Tilt (only meaningful when tiltDb_ != 0, but cost is constant)
    x = processFirstOrder (x, tiltState, tiltCoeffs);

    // 3. Detector
    float absX = std::abs (x);

    // Peak envelope
    float pCoeff = (absX > peakEnv_) ? attackC_ : peakRelC_;
    peakEnv_ = pCoeff * peakEnv_ + (1.f - pCoeff) * absX;

    // RMS envelope (mean-square, sqrt deferred to hybrid)
    float sq = x * x;
    rmsEnv_  = rmsC_ * rmsEnv_ + (1.f - rmsC_) * sq;

    switch (detectorMode_)
    {
        case DetectorMode::Peak:
            return peakEnv_;
        case DetectorMode::RMS:
            return std::sqrt (std::max (rmsEnv_, 0.f));
        case DetectorMode::Hybrid:
        default:
            return std::sqrt (peakEnv_ * std::sqrt (std::max (rmsEnv_, 0.f)));
    }
}

// ============================================================================
void SidechainProcessor::recomputeHpf() noexcept
{
    auto hz = static_cast<double> (juce::jlimit (20.f, static_cast<float> (sampleRate_ * 0.499), hpfHz_));
    computeButterworth2HP (hz, sampleRate_, hpfCoeffs);
    hpfDirty_ = false;
}

// Tilt EQ: first-order shelving shelf.
// Gain at DC = +tiltDb/2, gain at Nyquist = -tiltDb/2.
// Implemented as: y[n] = b0*x[n] + b1*x[n-1] - a1*y[n-1]  (first-order)
// We use a single allpass blended approach: output = (1 + tilt) * input + tilt * hp
// Simplified: first-order shelf with hinge at 1kHz.
void SidechainProcessor::recomputeTilt() noexcept
{
    // Map tiltDb to a shelving gain. Positive tilt = more highs.
    // We implement as a first-order low-shelf at 1 kHz.
    // shelf gain at low freqs = +tiltDb/2, at high freqs = -tiltDb/2.
    // Use a first-order pole at 1kHz.
    double fc   = 1000.0;
    double w0   = 2.0 * juce::MathConstants<double>::pi * fc / sampleRate_;
    double alpha = std::tan (w0 * 0.5);

    // Low-shelf gain in linear
    double gainLin = juce::Decibels::decibelsToGain (static_cast<double> (tiltDb_) * 0.5);

    // Simple first-order: shelves below fc by gainLin, unity above.
    // H(z) = (gainLin + alpha) / (1 + alpha) * (1 + z^-1) / (1 + ((gainLin - 1)/(gainLin + 1)) * z^-1)
    // Simplified direct form for first-order low-shelf:
    double b0 = (gainLin + alpha) / (1.0 + alpha);
    double b1 = (gainLin - alpha) / (1.0 + alpha);
    double a1 = (1.0 - alpha)     / (1.0 + alpha);

    tiltCoeffs.b0 = static_cast<float> (b0);
    tiltCoeffs.b1 = static_cast<float> (b1);
    tiltCoeffs.a1 = static_cast<float> (-a1); // stored negated (sign convention: y = b0*x + b1*x_prev + a1*y_prev)
    tiltDirty_ = false;
}

// ============================================================================
void SidechainProcessor::computeButterworth2HP (double fc, double sr, BiquadCoeffs& c) noexcept
{
    const double w0  = 2.0 * juce::MathConstants<double>::pi * fc / sr;
    const double k   = std::tan (w0 * 0.5);
    const double k2  = k * k;
    const double sq2 = juce::MathConstants<double>::sqrt2;
    const double norm = 1.0 / (1.0 + sq2 * k + k2);

    c.b0 = static_cast<float> (norm);
    c.b1 = static_cast<float> (-2.0 * norm);
    c.b2 = c.b0;
    c.a1 = static_cast<float> (2.0 * (k2 - 1.0) * norm);
    c.a2 = static_cast<float> ((1.0 - sq2 * k + k2) * norm);
}

float SidechainProcessor::processBiquad (float x, BiquadState& st, const BiquadCoeffs& c) noexcept
{
    float y  = c.b0 * x + st.s1;
    st.s1 = c.b1 * x - c.a1 * y + st.s2;
    st.s2 = c.b2 * x - c.a2 * y;
    return y;
}

// First-order: y[n] = b0*x[n] + b1*x_prev - a1*y_prev
// tiltCoeffs.a1 is stored as -a1 (i.e. the actual additive term)
float SidechainProcessor::processFirstOrder (float x, FirstOrderState& st, const TiltCoeffs& c) noexcept
{
    // State stores last input (for transposed form: s = b1*x_prev + a1*y_prev feedback)
    float y = c.b0 * x + st.s;
    st.s   = c.b1 * x + c.a1 * y;  // a1 already negated for additive use
    return y;
}
