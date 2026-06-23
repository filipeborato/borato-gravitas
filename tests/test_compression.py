"""
Host-emulation tests for Borato Gravitas (VST3) using pedalboard.

These set parameters DIRECTLY on the plugin (bypassing the GUI), so they
isolate the DSP: if compression does not happen here, the bug is in the DSP;
if it does, the bug is in the GUI parameter binding.

Run:  .venv/Scripts/python -m pytest tests/test_compression.py -v -s
"""
import os
import math
import numpy as np
import pytest
from pedalboard import load_plugin

SR = 48000
VST = os.path.abspath(os.path.join(
    os.path.dirname(__file__), "..",
    r"build/BoratoGravitas_artefacts/Release/VST3/BORATO GRAVITAS.vst3/Contents/x86_64-win/BORATO GRAVITAS.vst3"))

BANDS = ["low", "low_mid", "high_mid", "high"]


def fresh_plugin():
    if not os.path.exists(VST):
        pytest.skip(f"VST3 not built at {VST}")
    return load_plugin(VST)


def noise(seconds=1.0, level_db=-6.0, seed=0):
    rng = np.random.default_rng(seed)
    n = int(SR * seconds)
    x = rng.standard_normal(n).astype(np.float32)
    x /= np.max(np.abs(x)) + 1e-9
    x *= 10 ** (level_db / 20.0)
    return np.vstack([x, x])  # stereo (2, n)


def tone(freq, seconds=1.0, level_db=-6.0):
    n = int(SR * seconds)
    t = np.arange(n) / SR
    x = (np.sin(2 * np.pi * freq * t) * (10 ** (level_db / 20.0))).astype(np.float32)
    return np.vstack([x, x])


# A representative frequency inside each band (default crossovers 120/800/5000 Hz).
BAND_FREQ = {"low": 60.0, "low_mid": 350.0, "high_mid": 2000.0, "high": 9000.0}


def rms_db(audio, skip=0.5):
    """RMS in dBFS of the steady-state tail (skip first `skip` fraction)."""
    n = audio.shape[-1]
    tail = audio[..., int(n * skip):]
    r = math.sqrt(float(np.mean(tail.astype(np.float64) ** 2)) + 1e-20)
    return 20 * math.log10(r + 1e-12)


def set_all_bands(p, threshold, ratio, mix=100.0, makeup=0.0, knee=2.0):
    for b in BANDS:
        setattr(p, f"{b}_threshold_db", threshold)
        setattr(p, f"{b}_ratio", ratio)
        setattr(p, f"{b}_mix", mix)
        setattr(p, f"{b}_makeup_db", makeup)
        setattr(p, f"{b}_knee_db", knee)
        setattr(p, f"{b}_on", True)


def neutral(p):
    """Neutralise character so measurements reflect compression only."""
    p.input_db = 0.0
    p.output_db = 0.0
    p.global_mix = 100.0
    p.bypass = False
    p.sc_listen = False
    try:
        p.mode = "Clean"
        p.matter = "Transparent"
        p.detector = "RMS"
    except Exception:
        pass


def test_params_exist():
    p = fresh_plugin()
    keys = set(p.parameters.keys())
    for b in BANDS:
        for suf in ("threshold_db", "ratio", "knee_db", "attack_ms",
                    "release_ms", "makeup_db", "mix", "on"):
            assert f"{b}_{suf}" in keys, f"missing {b}_{suf}"
    for g in ("input_db", "global_mix", "output_db", "mode", "matter"):
        assert g in keys, f"missing {g}"


def test_no_compression_is_transparent():
    """threshold=0, ratio=1 -> output level ~= input level."""
    p = fresh_plugin()
    neutral(p)
    set_all_bands(p, threshold=0.0, ratio=1.0)
    x = noise()
    y = p(x, SR)
    din, dout = rms_db(x), rms_db(y)
    print(f"\n[transparent] in={din:.2f} dB  out={dout:.2f} dB  delta={dout-din:+.2f} dB")
    assert abs(dout - din) < 2.0, "Expected near-unity output with ratio=1"


def test_heavy_compression_reduces_level():
    """threshold=-50, ratio=20, full wet -> output must be clearly quieter."""
    p = fresh_plugin()
    neutral(p)
    set_all_bands(p, threshold=-50.0, ratio=20.0, mix=100.0)
    x = noise()
    y = p(x, SR)
    din, dout = rms_db(x), rms_db(y)
    print(f"\n[heavy] in={din:.2f} dB  out={dout:.2f} dB  GR={dout-din:+.2f} dB")
    # With -50 threshold, 20:1, a -6 dB signal should lose well over 10 dB.
    assert dout < din - 8.0, f"Expected strong gain reduction, got {dout-din:+.2f} dB"


def test_threshold_sweep_monotonic():
    """Lowering threshold should monotonically reduce output level."""
    results = []
    for thr in (0.0, -12.0, -24.0, -40.0):
        p = fresh_plugin()
        neutral(p)
        set_all_bands(p, threshold=thr, ratio=10.0, mix=100.0)
        y = p(noise(), SR)
        results.append((thr, rms_db(y)))
    print("\n[sweep] " + "  ".join(f"thr={t}->{d:.2f}dB" for t, d in results))
    levels = [d for _, d in results]
    assert levels[0] > levels[-1] + 6.0, f"Threshold has little effect: {levels}"
    for a, b in zip(levels, levels[1:]):
        assert b <= a + 1.0, f"Non-monotonic threshold response: {levels}"


def test_single_band_threshold_affects_output():
    """Each band's own threshold must change the output for a tone in that band.

    A broadband signal can't isolate a band (the louder bands mask it), so we
    drive each band with a sine inside its range and measure that tone.
    """
    for b, freq in BAND_FREQ.items():
        sig = tone(freq)

        p = fresh_plugin()
        neutral(p)
        set_all_bands(p, threshold=0.0, ratio=12.0, mix=100.0)  # open: no GR
        base = rms_db(p(sig, SR))

        p2 = fresh_plugin()
        neutral(p2)
        set_all_bands(p2, threshold=0.0, ratio=12.0, mix=100.0)
        setattr(p2, f"{b}_threshold_db", -45.0)  # only this band compresses
        delta = rms_db(p2(sig, SR)) - base
        print(f"\n[band {b} @ {freq:.0f} Hz] threshold -45 changes output by {delta:+.2f} dB")
        assert delta < -3.0, f"Band '{b}' threshold had no effect ({delta:+.2f} dB)"
