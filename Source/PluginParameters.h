#pragma once

#include <JuceHeader.h>
#include <array>

// ============================================================================
//  BORATO GRAVITAS — parameter model  (SHARED CONTRACT)
//
//  Multiband parallel character compressor. This header is the single source
//  of truth for every parameter ID and is consumed by BOTH the DSP engine and
//  the editor. Treat it as frozen during the parallel build-out: neither the
//  DSP nor the GUI work should change IDs/ranges here without coordinating.
//
//  Band order matches the UI band tabs: LOW, LOW-MID, HIGH-MID, HIGH.
//  The four bands are split by three Linkwitz-Riley crossovers.
// ============================================================================

namespace GravitasParams
{
    static constexpr int numBands = 4;

    // Per-band parameter IDs. The knob row edits the currently selected band.
    struct BandIds
    {
        const char* threshold;
        const char* ratio;
        const char* knee;
        const char* attack;
        const char* release;
        const char* makeup;
        const char* mix;
        const char* on;
        const char* displayName;
    };

    inline constexpr std::array<BandIds, numBands> bandIds { {
        { "lowThreshold",  "lowRatio",  "lowKnee",  "lowAttack",  "lowRelease",  "lowMakeup",  "lowMix",  "lowOn",  "LOW"      },
        { "lmThreshold",   "lmRatio",   "lmKnee",   "lmAttack",   "lmRelease",   "lmMakeup",   "lmMix",   "lmOn",   "LOW-MID"  },
        { "hmThreshold",   "hmRatio",   "hmKnee",   "hmAttack",   "hmRelease",   "hmMakeup",   "hmMix",   "hmOn",   "HIGH-MID" },
        { "highThreshold", "highRatio", "highKnee", "highAttack", "highRelease", "highMakeup", "highMix", "highOn", "HIGH"     },
    } };

    // Default per-band voicing (also feeds the static UI preview before audio
    // is running). thr / ratio / knee / mix(0..1).
    struct BandDefaults { float thresholdDb, ratio, kneeDb, mix; };
    inline constexpr std::array<BandDefaults, numBands> bandDefaults { {
        { -24.0f, 3.4f, 9.0f, 0.68f },
        { -18.0f, 2.6f, 7.0f, 0.54f },
        { -12.0f, 2.9f, 8.0f, 0.49f },
        {  -6.0f, 3.8f, 6.0f, 0.61f },
    } };

    // Crossover frequencies between the four bands.
    static constexpr auto xover1 = "xover1"; // LOW | LOW-MID
    static constexpr auto xover2 = "xover2"; // LOW-MID | HIGH-MID
    static constexpr auto xover3 = "xover3"; // HIGH-MID | HIGH

    // Global controls.
    static constexpr auto inputTrim = "inputTrim"; // pre-split input gain
    static constexpr auto globalMix = "globalMix"; // master parallel blend
    static constexpr auto output    = "output";    // post makeup / output trim
    static constexpr auto bypass     = "bypass";
    static constexpr auto oversample = "oversample"; // choice: Off / 2x / 4x

    // Compressor character mode + Matter (Borato signature) colour stage.
    static constexpr auto mode   = "mode";   // Clean/Opto/FET/Vari-Mu/VCA/Crush
    static constexpr auto matter = "matter"; // Transparent/Iron/Tube/Tape/Dust

    // Sidechain.
    static constexpr auto scHpf      = "scHpf";      // detector high-pass (Hz)
    static constexpr auto scTilt     = "scTilt";     // detector tilt (dB)
    static constexpr auto scListen   = "scListen";   // audition sidechain
    static constexpr auto scDetector = "scDetector"; // choice: Peak/RMS/Hybrid

    inline const juce::StringArray modeChoices()
        { return { "Clean", "Opto", "FET", "Vari-Mu", "VCA", "Crush" }; }
    inline const juce::StringArray matterChoices()
        { return { "Transparent", "Iron", "Tube", "Tape", "Dust" }; }
    inline const juce::StringArray detectorChoices()
        { return { "Peak", "RMS", "Hybrid" }; }
    inline const juce::StringArray osChoices()
        { return { "Off", "2x", "4x" }; }
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
