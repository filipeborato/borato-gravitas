#pragma once

#include <JuceHeader.h>
#include <array>
#include <cmath>

// ============================================================================
//  BORATO GRAVITAS — shared multiband model
//
//  Single source of truth for the dynamic transfer display. Every UI component
//  (tabs, curve, readout strip) reads the same band table and the same
//  compressor transfer math so the picture is always internally consistent.
//
//  This first pass drives the visuals from a static table that reproduces the
//  reference mock. When the DSP is wired up, these fields become live readouts
//  pulled from the processor — the drawing code does not need to change.
// ============================================================================

namespace Gravitas
{
    // Four frequency bands plus a derived MASTER / GLOBAL view (not a band).
    static constexpr int numBands = 4;
    static constexpr int masterIndex = numBands; // tab index for MASTER

    // Plot domain, in dB. X = input level, Y = output level.
    static constexpr float dbMin = -60.0f;
    static constexpr float dbMax = 12.0f;

    struct BandInfo
    {
        const char*  name;        // "LOW", "LOW-MID", ...
        juce::uint32 colour;      // ARGB band accent
        float        thresholdDb; // knee centre
        float        ratio;       // > 1 : downward compression
        float        kneeDb;      // total soft-knee width
        float        mix;         // 0..1 parallel blend
        float        grDb;        // displayed gain reduction (<= 0)
    };

    // Colours follow the brief: LOW amber, LOW-MID cyan, HIGH-MID purple,
    // HIGH light-gold. Values/readouts mirror assets/mock.png.
    inline const std::array<BandInfo, numBands>& bands()
    {
        static const std::array<BandInfo, numBands> table { {
            { "LOW",      0xFFF5A623, -24.0f, 3.4f, 9.0f, 0.68f, -5.6f },
            { "LOW-MID",  0xFF35C6C0, -18.0f, 2.6f, 7.0f, 0.54f, -4.1f },
            { "HIGH-MID", 0xFFB07CE0, -12.0f, 2.9f, 8.0f, 0.49f, -3.7f },
            { "HIGH",     0xFFE8C75A,  -6.0f, 3.8f, 6.0f, 0.61f, -5.0f },
        } };
        return table;
    }

    inline juce::Colour bandColour(int index)
    {
        if (index < 0 || index >= numBands)
            return juce::Colour(0xFFF5A623); // master / fallback = amber
        return juce::Colour(bands()[(size_t) index].colour);
    }

    inline juce::String bandName(int index)
    {
        if (index == masterIndex) return "MASTER";
        if (index < 0 || index >= numBands) return "MASTER";
        return bands()[(size_t) index].name;
    }

    // ------------------------------------------------------------------------
    //  Soft-knee downward compressor static curve (dB in -> dB out).
    //  Classic Zölzer/Reiss formulation; continuous across the knee.
    // ------------------------------------------------------------------------
    inline float compressDb(float xDb, float thresholdDb, float ratio, float kneeDb)
    {
        const float over = xDb - thresholdDb;
        const float halfKnee = 0.5f * kneeDb;

        if (kneeDb > 0.0f && over > -halfKnee && over < halfKnee)
        {
            const float t = over + halfKnee;                       // 0 .. knee
            return xDb + (1.0f / ratio - 1.0f) * (t * t) / (2.0f * kneeDb);
        }
        if (over <= -halfKnee)
            return xDb;                                            // below knee: unity
        return thresholdDb + over / ratio;                         // above knee
    }

    inline float dbToGain(float db) { return std::pow(10.0f, db * 0.05f); }
    inline float gainToDb(float g)  { return 20.0f * std::log10(juce::jmax(1.0e-6f, g)); }

    // Parallel blend: physically mix dry + wet in the linear domain, return dB.
    inline float parallelBlendDb(float xDb, const BandInfo& b)
    {
        const float wet = compressDb(xDb, b.thresholdDb, b.ratio, b.kneeDb);
        const float lin = (1.0f - b.mix) * dbToGain(xDb) + b.mix * dbToGain(wet);
        return gainToDb(lin);
    }

    inline float wetDb(float xDb, const BandInfo& b)
    {
        return compressDb(xDb, b.thresholdDb, b.ratio, b.kneeDb);
    }
}
