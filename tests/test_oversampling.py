"""
Host-emulation tests for the oversampling stage (Off / 2x / 4x).

The whole inner path (crossover split -> per-band compression -> parallel mix)
runs inside the oversampled domain, so switching modes must not change the
audible behaviour beyond small resampling differences: output stays non-silent,
compression depth stays comparable, and the signals stay strongly correlated.

Run:  .venv/Scripts/python -m pytest tests/test_oversampling.py -v -s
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
OS_MODES = ["Off", "2x", "4x"]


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
    return np.vstack([x, x])


def rms_db(audio, skip=0.5):
    n = audio.shape[-1]
    tail = audio[..., int(n * skip):]
    r = math.sqrt(float(np.mean(tail.astype(np.float64) ** 2)) + 1e-20)
    return 20 * math.log10(r + 1e-12)


def configured(os_mode):
    """Plugin with a clearly-compressing setup and the given OS mode."""
    p = fresh_plugin()
    p.input_db = 0.0
    p.output_db = 0.0
    p.global_mix = 100.0
    p.bypass = False
    p.sc_listen = False
    p.mode = "Clean"
    p.matter = "Transparent"
    p.detector = "RMS"
    p.oversampling = os_mode
    for b in BANDS:
        setattr(p, f"{b}_threshold_db", -40.0)
        setattr(p, f"{b}_ratio", 10.0)
        setattr(p, f"{b}_mix", 100.0)
        setattr(p, f"{b}_makeup_db", 0.0)
        setattr(p, f"{b}_knee_db", 2.0)
        setattr(p, f"{b}_on", True)
    return p


def test_os_param_exists():
    p = fresh_plugin()
    assert "oversampling" in p.parameters
    valid = p.parameters["oversampling"].valid_values
    for mode in OS_MODES:
        assert mode in valid, f"missing OS choice {mode}"


def test_all_modes_compress_and_stay_consistent():
    """Each OS mode must (a) produce signal, (b) still compress, and
    (c) land within a small tolerance of the OS-Off output level."""
    x = noise()
    din = rms_db(x)
    levels = {}
    for mode in OS_MODES:
        y = configured(mode)(x, SR)
        dout = rms_db(y)
        levels[mode] = dout
        peak = float(np.max(np.abs(y)))
        print(f"\n[OS {mode}] in={din:.2f} dB  out={dout:.2f} dB  "
              f"GR={dout-din:+.2f} dB  peak={peak:.4f}")
        assert peak > 1e-4, f"OS {mode}: output is silent"
        assert dout < din - 5.0, f"OS {mode}: compression vanished ({dout-din:+.2f} dB)"

    for mode in ("2x", "4x"):
        diff = abs(levels[mode] - levels["Off"])
        assert diff < 1.5, (f"OS {mode} deviates {diff:.2f} dB from OS Off "
                            f"({levels[mode]:.2f} vs {levels['Off']:.2f})")


def band_spectrum_db(sig, n_bands=24, fmin=100.0, fmax=16000.0):
    """Log-spaced band magnitudes (dB) of the steady-state tail.

    Waveform correlation is useless here: the polyphase-IIR resamplers rotate
    phase heavily near Nyquist, decorrelating the top octave of white noise
    even though the programme is identical. Magnitude spectra are robust.
    """
    tail = sig[len(sig) // 2:].astype(np.float64)
    spec = np.abs(np.fft.rfft(tail * np.hanning(len(tail))))
    freqs = np.fft.rfftfreq(len(tail), 1.0 / SR)
    edges = np.geomspace(fmin, fmax, n_bands + 1)
    out = []
    for lo, hi in zip(edges[:-1], edges[1:]):
        m = (freqs >= lo) & (freqs < hi)
        p = float(np.mean(spec[m] ** 2)) if np.any(m) else 0.0
        out.append(10 * math.log10(p + 1e-20))
    return np.array(out)


def test_oversampled_spectrum_matches_off():
    """2x/4x must be the same programme as Off: log-band magnitude spectra
    (100 Hz - 16 kHz) may not deviate by more than a few dB in any band."""
    x = noise()
    ref = band_spectrum_db(configured("Off")(x, SR)[0])
    for mode in ("2x", "4x"):
        cur = band_spectrum_db(configured(mode)(x, SR)[0])
        worst = float(np.max(np.abs(cur - ref)))
        print(f"\n[OS {mode}] worst band deviation vs Off = {worst:.2f} dB")
        assert worst < 3.0, f"OS {mode}: spectrum deviates {worst:.2f} dB from OS Off"
