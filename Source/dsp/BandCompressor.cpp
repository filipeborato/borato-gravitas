#include "BandCompressor.h"
#include <cmath>

// ============================================================================
//  BandCompressor implementation
// ============================================================================

void BandCompressor::prepare (double sampleRate)
{
    sampleRate_ = sampleRate;
    recomputeCoeffs();
    reset();
}

void BandCompressor::reset()
{
    gainDb_       = 0.f;
    fetOvershoot_ = 0.f;
}

void BandCompressor::setAttack (float ms) noexcept
{
    attackMs_ = std::max (0.01f, ms);
    recomputeCoeffs();
}

void BandCompressor::setRelease (float ms) noexcept
{
    releaseMs_ = std::max (1.f, ms);
    recomputeCoeffs();
}

void BandCompressor::recomputeCoeffs() noexcept
{
    attackC_      = std::exp (-1.0  / (attackMs_  * 0.001 * sampleRate_));
    releaseC_     = std::exp (-1.0  / (releaseMs_ * 0.001 * sampleRate_));
    // FET overshoot decays slightly faster than attack (adds punch transient artefact)
    fetDecayC_    = std::exp (-1.0  / (attackMs_  * 0.001 * sampleRate_ * 0.3));
    // Opto slow release: 3x the normal release time at maximum GR
    optoReleaseC_ = std::exp (-1.0  / (releaseMs_ * 0.001 * sampleRate_ * 3.0));
}

// ============================================================================
//  Gain computer — soft-knee feed-forward
//
//  Standard soft-knee compressor formula (Giannoulis et al.):
//  If levelDb <  threshold - knee/2  => 0 dB gain reduction
//  If levelDb >  threshold + knee/2  => (1/ratio - 1) * (levelDb - threshold)
//  In between (soft knee)            => linear interpolation in the knee zone
// ============================================================================
float BandCompressor::gainComputer (float levelDb) const noexcept
{
    float thr    = threshold_;
    float ratio  = ratio_;
    float kHalf  = knee_ * 0.5f;

    float overshoot = levelDb - thr;

    if (knee_ > 0.f && overshoot > -kHalf && overshoot < kHalf)
    {
        // Soft-knee blend
        float t   = (overshoot + kHalf) / knee_; // 0..1
        float cGr = (1.f / ratio - 1.f) * t * t * 0.5f; // smooth entry
        return cGr * (levelDb - (thr - kHalf)); // GR in dB (≤ 0)
    }

    if (overshoot >= kHalf)
        return (1.f / ratio - 1.f) * overshoot;

    return 0.f; // below threshold
}

// ============================================================================
//  processSample
// ============================================================================
float BandCompressor::processSample (float scLevel, float drySample, float& outGainDb) noexcept
{
    // Convert sidechain level to dB — guard against 0/subnormal
    float scDb = (scLevel > 1e-9f) ? juce::Decibels::gainToDecibels (scLevel) : -120.f;

    // Base gain reduction from gain computer
    float targetGr = gainComputer (scDb); // ≤ 0

    // --- Mode-specific ballistics/shaping ---
    float attackC  = attackC_;
    float relC     = releaseC_;

    switch (mode_)
    {
        case Mode::Clean:
            // Standard: symmetric coefficients, hard-knee effective
            break;

        case Mode::Opto:
        {
            // Soft knee already wider by design (set from GUI).
            // Program-dependent release: heavier GR -> slower release.
            float grMag = std::abs (gainDb_); // current GR magnitude
            float optoBlend = juce::jlimit (0.f, 1.f, grMag / 12.f); // 0 at 0dB, 1 at 12dB
            relC = releaseC_ * (1.f - optoBlend) + optoReleaseC_ * optoBlend;
            break;
        }

        case Mode::FET:
        {
            // Very fast attack (2x faster effective), adds slight overshoot dip
            // on transients to emulate transformer saturation effect.
            attackC = attackC_ * attackC_; // square = twice as fast decay toward target
            // Overshoot: small additional gain dip on fast transients
            float newGr   = targetGr;
            float grDelta = newGr - gainDb_;
            if (grDelta < -0.5f) // sudden gain reduction jump -> add overshoot
                fetOvershoot_ += grDelta * 0.3f;
            // Decay overshoot back toward 0
            fetOvershoot_ *= fetDecayC_;
            targetGr += fetOvershoot_; // extra dip (always ≤ 0)
            break;
        }

        case Mode::VariMu:
        {
            // Ratio rises with level above threshold (variable-mu behaviour).
            // At low GR: use original ratio, at heavy GR: up to ratio * 2.5
            float grMag   = std::abs (gainDb_);
            float mu      = juce::jlimit (0.f, 1.f, grMag / 20.f);
            float varRatio = ratio_ * (1.f + 1.5f * mu);
            float savedRatio = ratio_;
            // Temporarily use modified ratio
            const_cast<BandCompressor*> (this)->ratio_ = varRatio;
            targetGr = gainComputer (scDb);
            const_cast<BandCompressor*> (this)->ratio_ = savedRatio;
            // Slower attack — characteristically sluggish
            attackC = attackC_ * attackC_ * attackC_; // 3x slower
            relC    = releaseC_;
            break;
        }

        case Mode::VCA:
        {
            // Very tight: 3x faster attack and release, punchy
            double base = 1.0 - static_cast<double> (attackC_);
            attackC = static_cast<float> (1.0 - base * 3.0);
            attackC = juce::jlimit (0.f, 0.9999f, attackC);
            base = 1.0 - static_cast<double> (releaseC_);
            relC  = static_cast<float> (1.0 - base * 3.0);
            relC  = juce::jlimit (0.f, 0.9999f, relC);
            break;
        }

        case Mode::Crush:
        {
            // Near brick-wall above threshold: effectively infinite ratio.
            // Realised as ratio * 30 (but capped to avoid log(0) issues).
            float savedRatio = ratio_;
            const_cast<BandCompressor*> (this)->ratio_ = std::min (ratio_ * 30.f, 100.f);
            targetGr = gainComputer (scDb);
            const_cast<BandCompressor*> (this)->ratio_ = savedRatio;
            // Instant attack, fast release
            attackC = 0.f; // instantaneous
            break;
        }
    }

    // Clamp targetGr to safe range (never positive from here)
    targetGr = std::min (0.f, targetGr);

    // Smooth gain via ballistic: attack when target < current (more reduction),
    // release when target > current (less reduction).
    if (targetGr < gainDb_)
        gainDb_ = attackC  * gainDb_ + (1.f - attackC)  * targetGr;
    else
        gainDb_ = relC     * gainDb_ + (1.f - relC)     * targetGr;

    // Apply makeup
    float totalGainDb = gainDb_ + makeup_;
    outGainDb = gainDb_; // report raw GR (≤ 0)

    return drySample * juce::Decibels::decibelsToGain (totalGainDb);
}
