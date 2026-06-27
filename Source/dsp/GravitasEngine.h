#pragma once

#include <JuceHeader.h>
#include <array>
#include "../PluginParameters.h"
#include "../MeterState.h"
#include "Crossover.h"
#include "SidechainProcessor.h"
#include "BandCompressor.h"
#include "MatterStage.h"

// ============================================================================
//  GravitasEngine — top-level DSP engine
//
//  Owns:
//    - Crossover bank (4-band Linkwitz-Riley split)
//    - Per-band: SidechainProcessor + BandCompressor + MatterStage
//    - juce::dsp::Oversampling (Off/2x/4x) wrapping the compression path
//    - Metering ballistics writing to GravitasMeterState
//
//  Called by BoratoGravitasAudioProcessor:
//    prepare(sampleRate, maxBlockSize) — from prepareToPlay
//    reset()                           — on stream restart
//    process(buffer, apvts, meterState) — from processBlock
//
//  Real-time guarantee: no allocation/locks inside process().
//  Parameters are read via getRawParameterValue (atomic float*), smoothed
//  per block with a 1-pole lowpass (5 ms time constant).
// ============================================================================
class GravitasEngine
{
public:
    GravitasEngine();

    void prepare (double sampleRate, int maxSamplesPerBlock);
    void reset();

    // Main entry point from processBlock.
    // Reads all parameters from apvts, processes buffer in-place, updates meters.
    void process (juce::AudioBuffer<float>& buffer,
                  juce::AudioProcessorValueTreeState& apvts,
                  GravitasMeterState& meterState);

private:
    static constexpr int kNumBands = GravitasParams::numBands;

    // ---- Oversampling ----
    // Independent OS objects per band: each band's filter state must not leak
    // into adjacent bands, so we can't share a single object across 4 streams.
    std::array<std::unique_ptr<juce::dsp::Oversampling<float>>, kNumBands> os2x;
    std::array<std::unique_ptr<juce::dsp::Oversampling<float>>, kNumBands> os4x;

    // ---- DSP modules ----
    Crossover crossover;

    struct Band
    {
        SidechainProcessor sc;
        BandCompressor     comp;
        MatterStage        matter;
    };
    std::array<Band, kNumBands> bands;

    // ---- Working buffers (pre-allocated in prepare) ----
    // Per-band stereo split buffers — size = 2 * maxSamplesPerBlock
    // Stored as a flat array: [band][channel * maxBlock + sample]
    // Using juce::AudioBuffer<float> (pre-allocated, no realloc in process)
    std::array<juce::AudioBuffer<float>, kNumBands> bandBufs; // each [2 ch x maxBlock]
    juce::AudioBuffer<float> overBuf; // oversampled buffer for inner path

    int   maxSamplesPerBlock_ { 0 };
    double sampleRate_        { 44100.0 };

    // ---- Parameter smoothers (1-pole LP, ~5ms) ----
    // One smoother per raw parameter that needs smoothing in the audio path.
    struct Smoother
    {
        float current { 0.f };
        float coeff   { 0.f };   // per-sample pole (= exp(-1/(sr*T)))

        void prepare (double sr, float timeSec = 0.005f)
        {
            coeff = std::exp (-1.0f / static_cast<float> (sr * static_cast<double> (timeSec)));
        }

        // Single-sample step — use inside per-sample loops.
        float process (float target) noexcept
        {
            current = coeff * current + (1.f - coeff) * target;
            return current;
        }

        // Block-rate step: advances the smoother by exactly `numSamples` samples
        // in one call, so convergence time is wall-clock-correct regardless of
        // block size.  coeff^N is computed with std::pow (cheap, called once per
        // block per smoother — not in the inner sample loop).
        float processBlock (float target, int numSamples) noexcept
        {
            const float c = std::pow (coeff, static_cast<float> (numSamples));
            current = c * current + (1.f - c) * target;
            return current;
        }

        void reset (float v) noexcept { current = v; }
    };

    Smoother inputTrimSm;
    Smoother globalMixSm;
    Smoother outputSm;

    // Per-band smoothers
    struct BandSmoothers
    {
        Smoother threshold, ratio, knee, attack, release, makeup, mix;
    };
    std::array<BandSmoothers, kNumBands> bandSm;

    Smoother scHpfSm;
    Smoother scTiltSm;

    // ---- Metering ballistics ----
    // Simple peak-hold + fast-release for display (80 ms release)
    struct MeterBallistic
    {
        float val   { -100.f };
        float relC  { 0.f };

        void prepare (double sr)
        {
            relC = std::exp (-1.0 / (0.080 * sr));
        }
        float process (float peak) noexcept
        {
            float db = (peak > 1e-9f) ? juce::Decibels::gainToDecibels (peak) : -100.f;
            if (db > val)
                val = db;
            else
                val = relC * val + (1.f - relC) * (-100.f);
            return val;
        }
        void reset() noexcept { val = -100.f; }
    };

    MeterBallistic meterInL, meterInR, meterOutL, meterOutR;
    std::array<MeterBallistic, kNumBands> meterBandGr; // tracks GR magnitude (use negated for dB≤0 display)
    MeterBallistic meterGlobalGr;

    // Per-band GR accumulators (averaged over block)
    std::array<float, kNumBands> bandGrAccum {};
    float globalGrAccum { 0.f };

    // ---- Internal processing ----
    // Inner compression path (may run at 2x/4x sample rate inside oversampling).
    void processInner (juce::AudioBuffer<float>& buf,
                       float inputTrimLin,
                       int   osMode,
                       int   activeBands,
                       const std::array<bool, kNumBands>& bandOn,
                       SidechainProcessor::DetectorMode detectorMode,
                       bool  scListen);

    // Reads all per-band params into their smoothers (block-rate step) and pushes to DSP modules.
    void updateBandParams (juce::AudioProcessorValueTreeState& apvts, int band, int numSamples);

    // Cached raw param pointers (set in prepare, stable for lifetime).
    std::atomic<float>* pInputTrim   { nullptr };
    std::atomic<float>* pGlobalMix   { nullptr };
    std::atomic<float>* pOutput      { nullptr };
    std::atomic<float>* pBypass      { nullptr };
    std::atomic<float>* pOversample  { nullptr };
    std::atomic<float>* pMode        { nullptr };
    std::atomic<float>* pMatter      { nullptr };
    std::atomic<float>* pScHpf       { nullptr };
    std::atomic<float>* pScTilt      { nullptr };
    std::atomic<float>* pScListen    { nullptr };
    std::atomic<float>* pScDetector  { nullptr };
    std::atomic<float>* pXover1      { nullptr };
    std::atomic<float>* pXover2      { nullptr };
    std::atomic<float>* pXover3      { nullptr };

    struct BandParamPtrs
    {
        std::atomic<float>* threshold { nullptr };
        std::atomic<float>* ratio     { nullptr };
        std::atomic<float>* knee      { nullptr };
        std::atomic<float>* attack    { nullptr };
        std::atomic<float>* release   { nullptr };
        std::atomic<float>* makeup    { nullptr };
        std::atomic<float>* mix       { nullptr };
        std::atomic<float>* on        { nullptr };
    };
    std::array<BandParamPtrs, kNumBands> bandPtrs;

    // Previous oversample mode to detect changes (requires re-prepare).
    int prevOsMode { 0 };
    double lastSampleRate { 0.0 };
    int    lastMaxBlock   { 0 };
};
