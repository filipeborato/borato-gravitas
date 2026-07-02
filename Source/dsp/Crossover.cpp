#include "Crossover.h"
#include <cmath>

// ============================================================================
//  Crossover implementation
// ============================================================================

void Crossover::prepare (double sampleRate, int maxChannels)
{
    sampleRate_  = sampleRate;
    maxChannels_ = maxChannels;

    for (auto& xv : xovers)
    {
        for (int stage = 0; stage < 2; ++stage)
        {
            xv.lpState[stage].assign (static_cast<size_t> (maxChannels), BiquadState{});
            xv.hpState[stage].assign (static_cast<size_t> (maxChannels), BiquadState{});
        }
    }

    dirty_ = true;
    recomputeCoeffs();
}

void Crossover::reset()
{
    for (auto& xv : xovers)
        for (int stage = 0; stage < 2; ++stage)
            for (int ch = 0; ch < maxChannels_; ++ch)
            {
                xv.lpState[stage][static_cast<size_t> (ch)] = {};
                xv.hpState[stage][static_cast<size_t> (ch)] = {};
            }
}

void Crossover::setSampleRate (double sampleRate) noexcept
{
    sampleRate_ = sampleRate;
    dirty_      = true;
    reset();
}

void Crossover::setFrequencies (float f1Hz, float f2Hz, float f3Hz) noexcept
{
    // Clamp to safe range (avoid Nyquist violations).
    auto nyq = static_cast<float> (sampleRate_ * 0.5 - 1.0);
    freq_[0] = juce::jlimit (20.f, nyq, f1Hz);
    freq_[1] = juce::jlimit (20.f, nyq, f2Hz);
    freq_[2] = juce::jlimit (20.f, nyq, f3Hz);
    dirty_   = true;
}

void Crossover::processSample (float input, int channel, float bandOut[numBands]) noexcept
{
    if (dirty_)
        recomputeCoeffs();

    // Crossover 0 (f1): LP -> band0 region, HP -> rest
    // Crossover 1 (f2): LP of rest -> band1 region, HP -> rest
    // Crossover 2 (f3): LP of rest2 -> band2, HP -> band3

    auto ch = static_cast<size_t> (channel);

    // --- XOVER 0 (freq[0]) ---
    // 4th-order LR = two cascaded 2nd-order Butterworth
    float lp0 = processBiquad (input,  xovers[0].lpState[0][ch], coeffs[0].lp);
    lp0        = processBiquad (lp0,   xovers[0].lpState[1][ch], coeffs[0].lp);
    float hp0 = processBiquad (input,  xovers[0].hpState[0][ch], coeffs[0].hp);
    hp0        = processBiquad (hp0,   xovers[0].hpState[1][ch], coeffs[0].hp);

    // Band 0 = low output of xover 0
    bandOut[0] = lp0;

    // --- XOVER 1 (freq[1]) applied to hp0 ---
    float lp1 = processBiquad (hp0,   xovers[1].lpState[0][ch], coeffs[1].lp);
    lp1        = processBiquad (lp1,   xovers[1].lpState[1][ch], coeffs[1].lp);
    float hp1 = processBiquad (hp0,   xovers[1].hpState[0][ch], coeffs[1].hp);
    hp1        = processBiquad (hp1,   xovers[1].hpState[1][ch], coeffs[1].hp);

    // Band 1 = low output of xover 1
    bandOut[1] = lp1;

    // --- XOVER 2 (freq[2]) applied to hp1 ---
    float lp2 = processBiquad (hp1,   xovers[2].lpState[0][ch], coeffs[2].lp);
    lp2        = processBiquad (lp2,   xovers[2].lpState[1][ch], coeffs[2].lp);
    float hp2 = processBiquad (hp1,   xovers[2].hpState[0][ch], coeffs[2].hp);
    hp2        = processBiquad (hp2,   xovers[2].hpState[1][ch], coeffs[2].hp);

    // Band 2 = low of xover 2, Band 3 = high of xover 2
    bandOut[2] = lp2;
    bandOut[3] = hp2;
}

// ============================================================================
void Crossover::recomputeCoeffs() noexcept
{
    for (int i = 0; i < 3; ++i)
    {
        computeButterworth2LP (static_cast<double> (freq_[i]), sampleRate_, coeffs[static_cast<size_t> (i)].lp);
        computeButterworth2HP (static_cast<double> (freq_[i]), sampleRate_, coeffs[static_cast<size_t> (i)].hp);
    }
    dirty_ = false;
}

// 2nd-order Butterworth LP via bilinear transform.
// Transfer function: H(s) = 1 / (s^2 + sqrt(2)*s + 1)  mapped to digital.
void Crossover::computeButterworth2LP (double fc, double sr, BiquadCoeffs& c) noexcept
{
    // Pre-warped cutoff.
    const double w0  = 2.0 * juce::MathConstants<double>::pi * fc / sr;
    const double k   = std::tan (w0 * 0.5);
    const double k2  = k * k;
    const double sq2 = juce::MathConstants<double>::sqrt2;
    const double norm = 1.0 / (1.0 + sq2 * k + k2);

    c.b0 = static_cast<float> (k2 * norm);
    c.b1 = static_cast<float> (2.0 * k2 * norm);
    c.b2 = c.b0;
    c.a1 = static_cast<float> (2.0 * (k2 - 1.0) * norm);
    c.a2 = static_cast<float> ((1.0 - sq2 * k + k2) * norm);
}

// 2nd-order Butterworth HP via bilinear transform.
void Crossover::computeButterworth2HP (double fc, double sr, BiquadCoeffs& c) noexcept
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

// Direct-form II transposed biquad: y = b0*x + s1
//   s1 = b1*x - a1*y + s2
//   s2 = b2*x - a2*y
float Crossover::processBiquad (float x, BiquadState& st, const BiquadCoeffs& c) noexcept
{
    float y  = c.b0 * x + st.s1;
    st.s1 = c.b1 * x - c.a1 * y + st.s2;
    st.s2 = c.b2 * x - c.a2 * y;
    return y;
}
