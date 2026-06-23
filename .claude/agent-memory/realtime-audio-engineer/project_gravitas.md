---
name: project-gravitas
description: Borato Gravitas plugin — multiband parallel character compressor, JUCE 8, C++20, VST3/AU/Standalone
metadata:
  type: project
---

Borato Gravitas is a multiband parallel character compressor plugin (Borato Company).
Stack: JUCE 8 (local checkout at C:/JUCE), C++20, VST3/AU/Standalone targets.
Worktree: `C:\Users\filipe\projects\borato-gravitas-dsp` (branch: `dsp-engine`).

**Why:** Parallel streams: DSP workstream owns `Source/dsp/` and `Source/PluginProcessor.*`; GUI workstream owns `Source/ui/` and `Source/PluginEditor.*`. Do not cross streams.

**How to apply:** Always work in the `-dsp` worktree. Never touch `Source/ui/` or `Source/PluginEditor.*`. When adding DSP files, register them in `Source/dsp/Sources.cmake` only.

## DSP Engine Architecture (implemented as of 2026-06-22)

Signal flow:
```
Input -> inputTrim -> Crossover (3x LR 4th-order) -> 4 bands
  Per band:
    Dry path                     Wet path:
                                   Sidechain HPF + Tilt -> Detector (Peak/RMS/Hybrid)
                                   -> BandCompressor (threshold/ratio/knee/atk/rel + mode ballistics)
                                   -> MatterStage (per-band wet colouration)
    Parallel band mix (dry*(1-mix) + wet*mix)
-> Band Sum -> globalMix master blend -> outputTrim -> safety soft-clip
```

## Files owned by DSP workstream

- `Source/dsp/Crossover.h/.cpp` — 4-band LR crossover (3 x 4th-order = 2 cascaded 2nd-order Butterworth biquads per crossover, direct-form II transposed). Coefficients recomputed lazily on dirty flag.
- `Source/dsp/SidechainProcessor.h/.cpp` — HPF (2nd-order Butterworth) + 1st-order tilt shelf + Peak/RMS/Hybrid detector. Stereo-linked by averaging L+R before detector.
- `Source/dsp/BandCompressor.h/.cpp` — Gain computer (soft-knee, Giannoulis formula) + mode-shaped ballistics (Clean/Opto/FET/Vari-Mu/VCA/Crush). See modes section below.
- `Source/dsp/MatterStage.h/.cpp` — Per-band wet colouration (Transparent/Iron/Tube/Tape/Dust). Each uses shelving filters + gain-compensated waveshaper.
- `Source/dsp/GravitasEngine.h/.cpp` — Top-level: parameter pointer caching, block-rate smoothers (1-pole 5ms), crossover update, per-band process loop, globalMix blend, safety soft-clip, metering.
- `Source/PluginProcessor.h/.cpp` — Holds `GravitasEngine engine` as private member; calls `engine.prepare()` from `prepareToPlay` and `engine.process()` from `processBlock`.

## Mode behaviours (BandCompressor)
- Clean: textbook feed-forward, no ballistic modification
- Opto: program-dependent release (blends to 3x slower at 12dB GR)
- FET: 2x faster effective attack, transient overshoot on sudden GR jump (~30% extra dip, decays fast)
- Vari-Mu: ratio scales up to 2.5x at 20dB GR; 3x slower attack
- VCA: 3x tighter attack+release (punchy)
- Crush: ratio * 30 (near brick-wall), instantaneous attack

## Matter stage behaviours
- Transparent: pass-through
- Iron: 2nd-order high-shelf +1.5dB @8kHz -> asymmetric soft-clip (presence/air)
- Tube: 2nd-order low-shelf +1dB @120Hz -> asymmetric soft-clip (warmth, 2nd harmonic)
- Tape: symmetric soft-clip -> 1st-order LP @12kHz (HF loss, density)
- Dust: 1st-order HP @80Hz -> aggressive asymmetric clip drive=4 (lo-fi)

## Metering
GravitasMeterState filled per block: inL/inR/outL/outR use 80ms-release peak ballistic. bandGr[4] tracks most-negative GR per band (decays toward 0). globalGr = average across bands.

## Oversampling
juce::dsp::Oversampling objects (2x and 4x) are instantiated and init'd in prepare(). The osMode parameter is read but the actual oversampling wrapping is stubbed (marked [[maybe_unused]]). Inner compression path runs at base sample rate.

## Build
```
cmake -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --target BoratoGravitas_Standalone --config Release
```
Builds clean in Release, zero warnings as of 2026-06-22.
