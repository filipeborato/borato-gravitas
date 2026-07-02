# BORATO GRAVITAS
**MULTIBAND PARALLEL CHARACTER COMPRESSOR**

![BORATO GRAVITAS](assets/ui_screenshot.png)

**Manufacturer:** Borato Company
**Series/Identity:** WEIGHT • DENSITY • MOVEMENT

**BORATO GRAVITAS** is a multiband parallel character compressor for mixing and mastering, built around a large central **Multiband Gravity Field** — a dynamic transfer-curve display that shows input-vs-output compression behaviour per band.

Rather than a single compressor with a mix knob, Gravitas treats parallel compression as an instrument. The signal is split into four frequency bands; in each band a preserved **dry path** keeps movement, transients and clarity, while a **wet path** is compressed and coloured to add weight, density and sustain. The dry and wet are blended per band and then under a global master mix. The shaded "gravity" region between the dry reference and each compressed curve visualises the energy being pulled in by compression.

It belongs to a conceptual family of Borato plugins: **Borato EQ** (tone), **Borato 224** (space), **Borato Morphium** (matter/resonance) and **Borato Gravitas** (weight & dynamics).

---

## Features

- **Multiband Parallel Compression**: Four bands — **LOW**, **LOW-MID**, **HIGH-MID**, **HIGH** — split by three Linkwitz-Riley crossovers, each with an independent compressor and its own parallel blend. A **MASTER / GLOBAL** view integrates the whole picture.
- **Multiband Gravity Field** (the heart of the UI): a live **Dynamic Transfer Curve** (input dB → output dB) showing, per band, a dry/reference diagonal, the compressed (wet) curve, a parallel-blend line, the threshold/knee and a shaded gain-reduction region. The selected band's threshold node is **draggable** directly on the curve (horizontal → threshold, vertical → ratio).
- **Character Modes**: `Clean`, `Opto`, `FET`, `Vari-Mu`, `VCA`, `Crush` — distinct detector ballistics and knee/harmonic behaviour, from transparent glue to extreme parallel crush.
- **Matter Stage** (the Borato signature, applied to the wet path): `Transparent`, `Iron`, `Tube`, `Tape`, `Dust` — transformer weight, tube warmth, tape density or lo-fi texture, without touching the dry transient path.
- **Sidechain**: detector high-pass (HPF), tilt, `LISTEN` audition, and `Peak / RMS / Hybrid` detection.
- **Oversampling**: `Off / 2x / 4x` — the whole inner path (crossover split, per-band compression, parallel mix) runs inside the oversampled domain; resampler latency is reported to the host.
- **Presets**: 6 factory presets (Init, Dark Glue Bass, Master Bus Glue, Drum Weight, Vocal Density, Parallel Crush) plus user presets saved as XML under `Documents/Borato Company/Gravitas/Presets`. The header-bar widget steps through them (`<` / `>`) and clicking the preset name opens the load / Save As… / Delete menu.
- **A/B & Undo**: header `A/B` switches between two full-state compare slots (Shift+click copies the current state to the other slot); `UNDO` steps back through parameter edits (Shift+click redoes), with each knob gesture grouped as one step.
- **Per-band & Global Controls**: an 8-knob row (Input, Threshold, Ratio, Attack, Release, Knee, Makeup, Mix) that follows the selected band, plus per-band and global GR / Mix / Output readouts and Input/Output metering.
- **High-Quality UI**: premium, dark, vectorial aesthetic rendered purely via JUCE procedural drawing (no static PNG backgrounds).

---

## Architecture

The source is split into two clearly-separated workstreams that meet through a small frozen contract:

| Layer | Location | Responsibility |
|-------|----------|----------------|
| **Shared contract** | `Source/PluginParameters.*`, `Source/MeterState.h`, `Source/PresetManager.*` | All parameter IDs/ranges, the lock-free metering bridge (per-band & global gain reduction, I/O levels) and the factory/user preset flow. |
| **DSP engine** | `Source/dsp/` (`Crossover`, `SidechainProcessor`, `BandCompressor`, `MatterStage`, `GravitasEngine`) + `Source/PluginProcessor.*` | Real-time-safe multiband parallel compression; reads the APVTS, writes the meters. |
| **GUI** | `Source/ui/` + `Source/PluginEditor.*` | The Gravity Field display, meters, knob row, Mode/Matter/Sidechain panels; binds to the APVTS and reads the meters. |

Each domain registers its own files via `Source/dsp/Sources.cmake` and `Source/ui/Sources.cmake`, which `CMakeLists.txt` includes.

---

## Building from Source

Built with [CMake](https://cmake.org/) and the [JUCE Framework](https://juce.com/). Supports Windows, macOS, and Linux. Formats: **Standalone**, **VST3**, **AU** (macOS).

### Prerequisites
- CMake (3.22 or higher)
- A C++20 compatible compiler (MSVC 2022+ / VS 2026, Clang 14+, GCC 11+)
- Git (to fetch JUCE if no local checkout is present)

JUCE is located in this order: an explicit `-DGRAVITAS_JUCE_SOURCE_DIR=...`, then a local `C:/JUCE` checkout, then `find_package(JUCE)`, and finally — if `-DGRAVITAS_FETCH_JUCE=ON` — a shallow clone of JUCE 8.0.12.

### Windows

1. Clone the repository:
   ```bash
   git clone https://github.com/filipeborato/borato-gravitas.git
   cd borato-gravitas
   ```
2. Configure the project (use `Visual Studio 18 2026` if installed, otherwise `Visual Studio 17 2022`):
   ```bash
   cmake -B build -G "Visual Studio 18 2026" -A x64 -DGRAVITAS_FETCH_JUCE=ON
   ```
3. Build the plugin:
   ```bash
   cmake --build build --config Release
   ```
   *Artefacts are generated under `build/BoratoGravitas_artefacts/Release/` (VST3, Standalone).*

**Without CMake:** `BoratoGravitas.jucer` at the project root can be opened directly in the [Projucer](https://juce.com/discover/projucer) (JUCE 8.0.12+, local `C:\JUCE` checkout) and re-saved to generate a Visual Studio 2026 solution under `Builds/VisualStudio2026/` — useful for building/debugging straight from Visual Studio without configuring CMake. If you're on Visual Studio 2022, change the exporter in the Projucer before saving.

### macOS

1. Clone the repository:
   ```bash
   git clone https://github.com/filipeborato/borato-gravitas.git
   cd borato-gravitas
   ```
2. Configure the project (Universal Binary for Intel/Apple Silicon):
   ```bash
   cmake -B build -G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DGRAVITAS_FETCH_JUCE=ON
   ```
3. Build the plugin:
   ```bash
   cmake --build build --config Release
   ```
   *The AU and VST3 plugins are generated under `build/BoratoGravitas_artefacts/Release/`.*

### Linux (Ubuntu / Debian)

1. Install JUCE dependencies:
   ```bash
   sudo apt-get update
   sudo apt-get install build-essential cmake pkg-config libfreetype6-dev libx11-dev libxinerama-dev libxrandr-dev libxcursor-dev libxcomposite-dev libasound2-dev libjack-jackd2-dev
   ```
2. Clone the repository:
   ```bash
   git clone https://github.com/filipeborato/borato-gravitas.git
   cd borato-gravitas
   ```
3. Configure and build:
   ```bash
   cmake -B build -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release -DGRAVITAS_FETCH_JUCE=ON
   cmake --build build
   ```
   *The VST3 plugin is generated under `build/BoratoGravitas_artefacts/Release/VST3/`.*

---

## Status

The full UI, the multiband parallel DSP engine (including real 2x/4x oversampling), the preset system, A/B compare and undo history are implemented and wired together.

---

*Designed and Developed by Borato Company.*
