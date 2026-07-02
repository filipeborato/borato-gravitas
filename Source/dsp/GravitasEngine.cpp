#include "GravitasEngine.h"
#include <cmath>

// ============================================================================
//  GravitasEngine — implementation
// ============================================================================

GravitasEngine::GravitasEngine()
{
    // Nothing to do here — all init in prepare().
}

// ============================================================================
void GravitasEngine::prepare (double sampleRate, int maxSamplesPerBlock)
{
    sampleRate_        = sampleRate;
    maxSamplesPerBlock_ = maxSamplesPerBlock;

    // ---- Smoothers ----
    inputTrimSm.prepare (sampleRate);  inputTrimSm.reset (0.f);
    globalMixSm.prepare (sampleRate);  globalMixSm.reset (62.f);
    outputSm.prepare    (sampleRate);  outputSm.reset    (0.f);
    scHpfSm.prepare     (sampleRate);  scHpfSm.reset     (120.f);
    scTiltSm.prepare    (sampleRate);  scTiltSm.reset    (0.f);

    for (int b = 0; b < kNumBands; ++b)
    {
        const auto& def = GravitasParams::bandDefaults[(size_t) b];
        bandSm[(size_t) b].threshold.prepare (sampleRate);
        bandSm[(size_t) b].threshold.reset (def.thresholdDb);
        bandSm[(size_t) b].ratio.prepare (sampleRate);
        bandSm[(size_t) b].ratio.reset (def.ratio);
        bandSm[(size_t) b].knee.prepare (sampleRate);
        bandSm[(size_t) b].knee.reset (def.kneeDb);
        bandSm[(size_t) b].attack.prepare (sampleRate);
        bandSm[(size_t) b].attack.reset (12.f);
        bandSm[(size_t) b].release.prepare (sampleRate);
        bandSm[(size_t) b].release.reset (120.f);
        bandSm[(size_t) b].makeup.prepare (sampleRate);
        bandSm[(size_t) b].makeup.reset (0.f);
        bandSm[(size_t) b].mix.prepare (sampleRate);
        bandSm[(size_t) b].mix.reset (def.mix * 100.f);
    }

    // ---- Crossover ----
    crossover.prepare (sampleRate, 2); // stereo

    // ---- Band DSP ----
    for (auto& band : bands)
    {
        band.sc.prepare     (sampleRate);
        band.comp.prepare   (sampleRate);
        band.matter.prepare (sampleRate);
    }

    // ---- Per-band working buffers ----
    // Worst case: the inner path runs inside the 4x-oversampled domain.
    for (auto& buf : bandBufs)
        buf.setSize (2, maxSamplesPerBlock * 4, false, true, true); // keep existing, clear, don't reallocate if same size

    // ---- Oversampling ----
    // Polyphase IIR halfband: lowest latency, fine for a compressor wet path.
    oversampling2x = std::make_unique<juce::dsp::Oversampling<float>> (
        2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
    oversampling4x = std::make_unique<juce::dsp::Oversampling<float>> (
        2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);

    oversampling2x->initProcessing (static_cast<size_t> (maxSamplesPerBlock));
    oversampling4x->initProcessing (static_cast<size_t> (maxSamplesPerBlock));

    // ---- Metering ----
    meterInL.prepare   (sampleRate);
    meterInR.prepare   (sampleRate);
    meterOutL.prepare  (sampleRate);
    meterOutR.prepare  (sampleRate);
    for (auto& m : meterBandGr)   { m.prepare (sampleRate); m.val = 0.f; }
    meterGlobalGr.prepare          (sampleRate); meterGlobalGr.val = 0.f;

    prevOsMode = 0;
}

// ============================================================================
void GravitasEngine::reset()
{
    crossover.reset();
    for (auto& band : bands)
    {
        band.sc.reset();
        band.comp.reset();
        band.matter.reset();
    }
    if (oversampling2x) oversampling2x->reset();
    if (oversampling4x) oversampling4x->reset();

    meterInL.reset(); meterInR.reset();
    meterOutL.reset(); meterOutR.reset();
    // GR meters rest at 0 dB (no reduction), not the -100 dBFS level-meter floor.
    for (auto& m : meterBandGr) { m.reset(); m.val = 0.f; }
    meterGlobalGr.reset(); meterGlobalGr.val = 0.f;
}

// ============================================================================
//  Main process — called every processBlock
// ============================================================================
void GravitasEngine::process (juce::AudioBuffer<float>& buffer,
                               juce::AudioProcessorValueTreeState& apvts,
                               GravitasMeterState& meterState)
{
    const int numSamples = buffer.getNumSamples();
    const int numCh      = buffer.getNumChannels();
    if (numSamples == 0 || numCh == 0)
        return;

    // ---- Cache parameter pointers on first call ----
    // getRawParameterValue returns a stable pointer — safe to cache.
    if (pInputTrim == nullptr)
    {
        using namespace GravitasParams;
        pInputTrim  = apvts.getRawParameterValue (inputTrim);
        pGlobalMix  = apvts.getRawParameterValue (globalMix);
        pOutput     = apvts.getRawParameterValue (output);
        pBypass     = apvts.getRawParameterValue (bypass);
        pOversample = apvts.getRawParameterValue (oversample);
        pMode       = apvts.getRawParameterValue (mode);
        pMatter     = apvts.getRawParameterValue (matter);
        pScHpf      = apvts.getRawParameterValue (scHpf);
        pScTilt     = apvts.getRawParameterValue (scTilt);
        pScListen   = apvts.getRawParameterValue (scListen);
        pScDetector = apvts.getRawParameterValue (scDetector);
        pXover1     = apvts.getRawParameterValue (xover1);
        pXover2     = apvts.getRawParameterValue (xover2);
        pXover3     = apvts.getRawParameterValue (xover3);

        for (int b = 0; b < kNumBands; ++b)
        {
            const auto& ids = bandIds[(size_t) b];
            bandPtrs[(size_t) b].threshold = apvts.getRawParameterValue (ids.threshold);
            bandPtrs[(size_t) b].ratio     = apvts.getRawParameterValue (ids.ratio);
            bandPtrs[(size_t) b].knee      = apvts.getRawParameterValue (ids.knee);
            bandPtrs[(size_t) b].attack    = apvts.getRawParameterValue (ids.attack);
            bandPtrs[(size_t) b].release   = apvts.getRawParameterValue (ids.release);
            bandPtrs[(size_t) b].makeup    = apvts.getRawParameterValue (ids.makeup);
            bandPtrs[(size_t) b].mix       = apvts.getRawParameterValue (ids.mix);
            bandPtrs[(size_t) b].on        = apvts.getRawParameterValue (ids.on);
        }
    }

    // ---- Read global parameters ----
    const bool bypass    = (*pBypass > 0.5f);
    // osMode: 0=Off, 1=2x, 2=4x
    const int  osMode    = juce::jlimit (0, 2, static_cast<int> (*pOversample + 0.5f));
    const int  modeIdx   = static_cast<int> (*pMode       + 0.5f);
    const int  matterIdx = static_cast<int> (*pMatter     + 0.5f);
    const int  detIdx    = static_cast<int> (*pScDetector + 0.5f);
    const bool scListen  = (*pScListen > 0.5f);

    // ---- Bypass ----
    if (bypass)
    {
        // Update input meters only, publish silence on GR meters.
        for (int s = 0; s < numSamples; ++s)
        {
            float inL = (numCh > 0) ? std::abs (buffer.getSample (0, s)) : 0.f;
            float inR = (numCh > 1) ? std::abs (buffer.getSample (1, s)) : inL;
            meterInL.process (inL);
            meterInR.process (inR);
        }
        meterState.inL.store  (meterInL.val,  std::memory_order_relaxed);
        meterState.inR.store  (meterInR.val,  std::memory_order_relaxed);
        meterState.outL.store (meterInL.val,  std::memory_order_relaxed);
        meterState.outR.store (meterInR.val,  std::memory_order_relaxed);
        for (int b = 0; b < kNumBands; ++b)
            meterState.bandGr[(size_t) b].store (0.f, std::memory_order_relaxed);
        meterState.globalGr.store (0.f, std::memory_order_relaxed);
        return;
    }

    // ---- Oversample mode change: re-prepare the inner path at the new rate ----
    // The crossover and all band DSP run inside the oversampled domain, so
    // their coefficients must be derived from the effective rate. All these
    // prepare() calls are alloc-free (coefficient recompute + state reset),
    // which keeps this safe on the audio thread.
    if (osMode != prevOsMode)
    {
        const double effRate = sampleRate_ * static_cast<double> (1 << osMode);

        crossover.setSampleRate (effRate);
        for (auto& band : bands)
        {
            band.sc.prepare     (effRate);
            band.comp.prepare   (effRate);
            band.matter.prepare (effRate);
        }

        if (osMode == 1 && oversampling2x) oversampling2x->reset();
        if (osMode == 2 && oversampling4x) oversampling4x->reset();

        prevOsMode = osMode;
    }

    // ---- Global param smoothing (block-rate: advance by numSamples per call) ----
    float inputTrimDb  = inputTrimSm.processBlock (*pInputTrim, numSamples);
    float globalMixPct = globalMixSm.processBlock (*pGlobalMix, numSamples);
    float outputDb     = outputSm.processBlock    (*pOutput,    numSamples);
    float scHpfHz      = scHpfSm.processBlock     (*pScHpf,     numSamples);
    float scTiltDb     = scTiltSm.processBlock     (*pScTilt,    numSamples);

    float inputTrimLin = juce::Decibels::decibelsToGain (inputTrimDb);
    float globalMixLin = globalMixPct * 0.01f;
    float outputLin    = juce::Decibels::decibelsToGain (outputDb);

    // ---- Update crossover freqs ----
    crossover.setFrequencies (*pXover1, *pXover2, *pXover3);

    // ---- Update sidechain params ----
    // The detector HPF must never reach above a band's own lower edge, or it
    // guts that band's signal from its own detector (e.g. the default 120 Hz
    // HPF would erase the LOW band, which lives below the first crossover, so
    // LOW could never self-detect or compress). Clamp per band to its low edge.
    const float bandLowEdge[kNumBands] = { 20.0f, *pXover1, *pXover2, *pXover3 };
    auto detectorMode = static_cast<SidechainProcessor::DetectorMode> (detIdx);
    for (int b = 0; b < kNumBands; ++b)
    {
        bands[(size_t) b].sc.setHpfFreq  (juce::jmin (scHpfHz, bandLowEdge[b]));
        bands[(size_t) b].sc.setTilt     (scTiltDb);
        bands[(size_t) b].sc.setDetector (detectorMode);
    }

    // ---- Update mode/matter for all bands ----
    auto compMode   = static_cast<BandCompressor::Mode> (modeIdx);
    auto matterMode = static_cast<MatterStage::Mode>    (matterIdx);
    for (auto& band : bands)
    {
        band.comp.setMode   (compMode);
        band.matter.setMode (matterMode);
    }

    // ---- Update per-band compressor params ----
    std::array<bool,  kNumBands> bandOn {};
    std::array<float, kNumBands> bandMixLin {};
    for (int b = 0; b < kNumBands; ++b)
    {
        updateBandParams (apvts, b, numSamples);
        bandOn [(size_t) b] = (*bandPtrs[(size_t) b].on > 0.5f);
        bandMixLin[(size_t) b] = bandSm[(size_t) b].mix.processBlock (*bandPtrs[(size_t) b].mix, numSamples) * 0.01f;
    }

    // ---- Measure input levels ----
    for (int s = 0; s < numSamples; ++s)
    {
        float inL = (numCh > 0) ? std::abs (buffer.getSample (0, s)) : 0.f;
        float inR = (numCh > 1) ? std::abs (buffer.getSample (1, s)) : inL;
        meterInL.process (inL * inputTrimLin);
        meterInR.process (inR * inputTrimLin);
    }

    // ---- Apply input trim directly to the buffer ----
    if (std::abs (inputTrimDb) > 0.01f)
    {
        for (int ch = 0; ch < numCh; ++ch)
            buffer.applyGain (ch, 0, numSamples, inputTrimLin);
    }

    // ---- Inner path (split -> compress -> mix), optionally oversampled ----
    {
        juce::dsp::AudioBlock<float> block (buffer);

        if (osMode == 0)
        {
            processInner (block, bandOn, bandMixLin, globalMixLin, scListen);
        }
        else
        {
            auto& os      = (osMode == 1) ? *oversampling2x : *oversampling4x;
            auto  osBlock = os.processSamplesUp (block);
            processInner (osBlock, bandOn, bandMixLin, globalMixLin, scListen);
            os.processSamplesDown (block);
        }
    }

    // ---- Output trim ----
    if (std::abs (outputDb) > 0.01f)
        buffer.applyGain (outputLin);

    // ---- Safety soft-clip (+18 dBFS hard limit) ----
    // Prevent any runaway signal from reaching the output.
    {
        constexpr float kLimit = 8.f; // ~+18 dBFS; softer above 1.0 (-0 dBFS clip point)
        for (int ch = 0; ch < numCh; ++ch)
        {
            float* p = buffer.getWritePointer (ch);
            for (int s = 0; s < numSamples; ++s)
            {
                float x = p[s];
                // Soft-clip with drive = kLimit: maps large values to [-1/kLimit * kLimit, ...]
                // Range: tanh-like, bounded to (-1, 1).
                p[s] = x / (1.f + std::abs (x / kLimit));
            }
        }
    }

    // ---- Metering ----
    for (int s = 0; s < numSamples; ++s)
    {
        meterOutL.process (std::abs (buffer.getSample (0, s)));
        meterOutR.process ((numCh > 1) ? std::abs (buffer.getSample (1, s)) : 0.f);
    }

    if (scListen)
    {
        // Sidechain audition: no meaningful gain reduction to display.
        for (int b = 0; b < kNumBands; ++b)
            meterState.bandGr[(size_t) b].store (0.f, std::memory_order_relaxed);
        meterState.globalGr.store (0.f, std::memory_order_relaxed);
    }
    else
    {
        // GR meters update once per block, but relC is a per-sample pole —
        // advance it by the block length so the release stays wall-clock
        // correct (same fix as Smoother::processBlock). All GR ballistics
        // share the same relC, so one pow covers band + global meters.
        const float relBlk = std::pow (meterGlobalGr.relC,
                                       static_cast<float> (numSamples));

        // Per-band GR metering with ballistic smoothing.
        for (int b = 0; b < kNumBands; ++b)
        {
            // bandGrAccum is in dB (≤ 0); convert to a peak-style ballistic.
            float grDb  = bandGrAccum[(size_t) b];
            // For GR meters: more negative = more reduction = "higher" on the meter.
            // We track the most-negative (highest GR) value.
            auto& m = meterBandGr[(size_t) b];
            // Use magnitude for ballistic, negate for store.
            float grMag = std::abs (grDb); // 0 = no reduction
            if (-grMag < m.val)
                m.val = -grMag;
            else
                m.val = relBlk * m.val; // decay toward 0
            meterState.bandGr[(size_t) b].store (m.val, std::memory_order_relaxed);
        }

        // Global GR: average across active bands.
        float avgGr = globalGrAccum / static_cast<float> (kNumBands);
        if (avgGr < meterGlobalGr.val)
            meterGlobalGr.val = avgGr;
        else
            meterGlobalGr.val = relBlk * meterGlobalGr.val;
        meterState.globalGr.store (meterGlobalGr.val, std::memory_order_relaxed);
    }

    meterState.inL.store  (meterInL.val,  std::memory_order_relaxed);
    meterState.inR.store  (meterInR.val,  std::memory_order_relaxed);
    meterState.outL.store (meterOutL.val, std::memory_order_relaxed);
    meterState.outR.store (meterOutR.val, std::memory_order_relaxed);
}

// ============================================================================
//  Inner path — crossover split, per-band compression + matter, parallel and
//  global mix. Runs at the effective (possibly oversampled) rate on `block`.
// ============================================================================
void GravitasEngine::processInner (juce::dsp::AudioBlock<float>& block,
                                    const std::array<bool,  kNumBands>& bandOn,
                                    const std::array<float, kNumBands>& bandMixLin,
                                    float globalMixLin,
                                    bool  scListen)
{
    const int numSamples = static_cast<int> (block.getNumSamples());
    const int numCh      = static_cast<int> (juce::jmin (block.getNumChannels(), (size_t) 2));

    // ---- Crossover split ----
    for (int b = 0; b < kNumBands; ++b)
        bandBufs[(size_t) b].clear();

    for (int ch = 0; ch < numCh; ++ch)
    {
        const float* src = block.getChannelPointer ((size_t) ch);
        float bandSamples[kNumBands];

        for (int s = 0; s < numSamples; ++s)
        {
            crossover.processSample (src[s], ch, bandSamples);
            for (int b = 0; b < kNumBands; ++b)
                bandBufs[(size_t) b].setSample (ch, s, bandSamples[b]);
        }
    }

    // ---- Per-band parallel compression ----
    for (int b = 0; b < kNumBands; ++b)
        bandGrAccum[(size_t) b] = 0.f;
    globalGrAccum = 0.f;

    // The block was consumed by the split above; it now becomes the output
    // accumulator: sum over bands of [ dry * (1 - mix) + wet * mix ]. The dry
    // splits stay untouched in bandBufs for the global-mix reconstruction.
    block.clear();

    for (int b = 0; b < kNumBands; ++b)
    {
        auto& band    = bands[(size_t) b];
        auto& bbuf    = bandBufs[(size_t) b];
        float mixLin  = bandMixLin[(size_t) b];
        float grAccum = 0.f;
        int   grCount = 0;

        if (!bandOn[(size_t) b])
        {
            // Band disabled — pass dry through at full mix (no compression).
            for (int ch = 0; ch < numCh; ++ch)
            {
                const float* src = bbuf.getReadPointer (ch);
                float*       dst = block.getChannelPointer ((size_t) ch);
                for (int s = 0; s < numSamples; ++s)
                    dst[s] += src[s];
            }
            continue;
        }

        // Compress + matter per sample, stereo-linked sidechain (average L+R).
        for (int s = 0; s < numSamples; ++s)
        {
            float scL    = (numCh > 0) ? bbuf.getSample (0, s) : 0.f;
            float scR    = (numCh > 1) ? bbuf.getSample (1, s) : scL;
            float scMono = (scL + scR) * 0.5f;

            float scLevel = band.sc.processSample (scMono);
            float grDb    = 0.f;

            for (int ch = 0; ch < numCh; ++ch)
            {
                float  drySample = bbuf.getSample (ch, s);
                float  wetSample = band.comp.processSample (scLevel, drySample, grDb);
                float* dst       = block.getChannelPointer ((size_t) ch);

                if (scListen)
                {
                    // SC listen: output the sidechain signal.
                    dst[s] += scLevel;
                }
                else
                {
                    // Matter colouration on the wet path only, then band mix.
                    float matteredWet = band.matter.processSample (wetSample);
                    dst[s] += drySample * (1.f - mixLin) + matteredWet * mixLin;
                }
            }

            grAccum += grDb;
            ++grCount;
        }

        // Per-band GR metering: average GR over block.
        float avgGr = (grCount > 0) ? (grAccum / static_cast<float> (grCount)) : 0.f;
        bandGrAccum[(size_t) b] = avgGr;
        globalGrAccum += avgGr;
    }

    if (scListen)
    {
        // Scale by number of bands to avoid summing 4x.
        block.multiplyBy (1.f / static_cast<float> (kNumBands));
        return;
    }

    // ---- Global mix: blend the wet sum with the reconstructed dry sum ----
    // The LR crossover sums flat, so re-summing the untouched dry splits in
    // bandBufs recovers the (post-trim) input.
    if (globalMixLin < 0.9999f)
    {
        for (int ch = 0; ch < numCh; ++ch)
        {
            float* outPtr = block.getChannelPointer ((size_t) ch);
            for (int s = 0; s < numSamples; ++s)
            {
                float dry = 0.f;
                for (int b = 0; b < kNumBands; ++b)
                    dry += bandBufs[(size_t) b].getSample (ch, s);
                outPtr[s] = outPtr[s] * globalMixLin + dry * (1.f - globalMixLin);
            }
        }
    }
}

// ============================================================================
int GravitasEngine::getLatencySamplesForMode (int osMode) const noexcept
{
    if (osMode == 1 && oversampling2x != nullptr)
        return juce::roundToInt (oversampling2x->getLatencyInSamples());
    if (osMode == 2 && oversampling4x != nullptr)
        return juce::roundToInt (oversampling4x->getLatencyInSamples());
    return 0;
}

// ============================================================================
void GravitasEngine::updateBandParams (juce::AudioProcessorValueTreeState& /*apvts*/, int b, int numSamples)
{
    auto  idx  = static_cast<size_t> (b);
    auto& sm   = bandSm[idx];
    auto& ptrs = bandPtrs[idx];
    auto& comp = bands[idx].comp;

    comp.setThreshold (sm.threshold.processBlock (*ptrs.threshold, numSamples));
    comp.setRatio     (sm.ratio.processBlock     (*ptrs.ratio,     numSamples));
    comp.setKnee      (sm.knee.processBlock      (*ptrs.knee,      numSamples));
    comp.setAttack    (sm.attack.processBlock    (*ptrs.attack,    numSamples));
    comp.setRelease   (sm.release.processBlock   (*ptrs.release,   numSamples));
    comp.setMakeup    (sm.makeup.processBlock    (*ptrs.makeup,    numSamples));
}
