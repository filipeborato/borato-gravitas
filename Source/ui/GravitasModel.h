#pragma once

#include <JuceHeader.h>
#include "../PluginParameters.h"
#include <array>
#include <cmath>

// ============================================================================
//  BORATO GRAVITAS — shared multiband model
//
//  Single source of truth for the dynamic transfer display. Every UI component
//  (tabs, curve, readout strip) reads the same band table and the same
//  compressor transfer math so the picture is always internally consistent.
//
//  The visual band table (colours, names) is static. The dynamic voicing
//  (threshold / ratio / knee / mix / GR) is pulled live from the APVTS via
//  bandsFromState(); a static default snapshot mirrors the reference mock and
//  is used before any processor is available.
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

    // Static band identity (name + colour). Colours follow the brief:
    // LOW amber, LOW-MID cyan, HIGH-MID purple, HIGH light-gold.
    struct BandIdentity { const char* name; juce::uint32 colour; };
    inline const std::array<BandIdentity, numBands>& bandIdentities()
    {
        static const std::array<BandIdentity, numBands> table { {
            { "LOW",      0xFFF5A623 },
            { "LOW-MID",  0xFF35C6C0 },
            { "HIGH-MID", 0xFFB07CE0 },
            { "HIGH",     0xFFE8C75A },
        } };
        return table;
    }

    using BandTable = std::array<BandInfo, numBands>;

    // Default voicing snapshot, mirroring assets/mock.png. Used before audio.
    inline const BandTable& bands()
    {
        static const BandTable table { {
            { "LOW",      0xFFF5A623, -24.0f, 3.4f, 9.0f, 0.68f, -5.6f },
            { "LOW-MID",  0xFF35C6C0, -18.0f, 2.6f, 7.0f, 0.54f, -4.1f },
            { "HIGH-MID", 0xFFB07CE0, -12.0f, 2.9f, 8.0f, 0.49f, -3.7f },
            { "HIGH",     0xFFE8C75A,  -6.0f, 3.8f, 6.0f, 0.61f, -5.0f },
        } };
        return table;
    }

    // Build a live band table from the parameter state. Threshold / ratio /
    // knee / mix are read from the APVTS; grDb is supplied separately (from the
    // meter bridge) by the caller and defaults to 0.
    inline BandTable bandsFromState(const juce::AudioProcessorValueTreeState& apvts,
                                    const float* bandGrDb = nullptr)
    {
        BandTable t {};
        for (int i = 0; i < numBands; ++i)
        {
            const auto& ids = GravitasParams::bandIds[(size_t) i];
            const auto& id  = bandIdentities()[(size_t) i];

            auto get = [&apvts](const char* pid, float fallback)
            {
                if (auto* p = apvts.getRawParameterValue(pid))
                    return p->load();
                return fallback;
            };

            const auto& def = GravitasParams::bandDefaults[(size_t) i];
            // The 'mix' parameter is stored 0..100 (%); BandInfo.mix is 0..1.
            t[(size_t) i] = BandInfo {
                id.name, id.colour,
                get(ids.threshold, def.thresholdDb),
                get(ids.ratio,     def.ratio),
                get(ids.knee,      def.kneeDb),
                get(ids.mix,       def.mix * 100.0f) * 0.01f,
                bandGrDb != nullptr ? bandGrDb[i] : 0.0f
            };
        }
        return t;
    }

    inline juce::Colour bandColour(int index)
    {
        if (index < 0 || index >= numBands)
            return juce::Colour(0xFFF5A623); // master / fallback = amber
        return juce::Colour(bandIdentities()[(size_t) index].colour);
    }

    inline juce::String bandName(int index)
    {
        if (index == masterIndex) return "MASTER";
        if (index < 0 || index >= numBands) return "MASTER";
        return bandIdentities()[(size_t) index].name;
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
