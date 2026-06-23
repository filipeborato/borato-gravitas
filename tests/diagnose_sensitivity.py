"""
Per-parameter sensitivity probe: vary each parameter across its range (holding
all else at a fixed neutral state) and report how much the output level moves.
A parameter with ~0 dB spread is being ignored by the DSP.
"""
import os
import math
import numpy as np
from pedalboard import load_plugin

SR = 48000
VST = os.path.abspath(os.path.join(
    os.path.dirname(__file__), "..",
    r"build/BoratoGravitas_artefacts/Release/VST3/BORATO GRAVITAS.vst3/Contents/x86_64-win/BORATO GRAVITAS.vst3"))


def noise(seconds=0.7, level_db=-6.0, seed=1):
    rng = np.random.default_rng(seed)
    n = int(SR * seconds)
    x = rng.standard_normal(n).astype(np.float32)
    x /= np.max(np.abs(x)) + 1e-9
    x *= 10 ** (level_db / 20.0)
    return np.vstack([x, x])


def rms_db(a, skip=0.5):
    n = a.shape[-1]
    t = a[..., int(n * skip):]
    return 20 * math.log10(math.sqrt(float(np.mean(t.astype(np.float64) ** 2)) + 1e-20) + 1e-12)


def neutral(p):
    # A *compressing* baseline: thresholds low enough that every band is over
    # threshold, so ratio / mix / global_mix actually have something to act on.
    # sc_hpf at minimum so the detector isn't gutted for any band.
    p.input_db = 0.0; p.output_db = 0.0; p.global_mix = 100.0
    p.bypass = False; p.sc_listen = False
    p.sc_hpf_hz = 20.0
    for b in ("low", "low_mid", "high_mid", "high"):
        setattr(p, f"{b}_on", True)
        setattr(p, f"{b}_mix", 100.0)
        setattr(p, f"{b}_makeup_db", 0.0)
        setattr(p, f"{b}_ratio", 8.0)
        setattr(p, f"{b}_threshold_db", -40.0)
        setattr(p, f"{b}_knee_db", 2.0)
    try:
        p.mode = "Clean"; p.matter = "Transparent"; p.detector = "RMS"
    except Exception:
        pass


def spread(param, values):
    outs = []
    for v in values:
        p = load_plugin(VST)
        neutral(p)
        setattr(p, param, v)
        outs.append(rms_db(p(noise(), SR)))
    return min(outs), max(outs), max(outs) - min(outs), outs


x = noise()
print(f"VST: {os.path.basename(VST)}")
print(f"input RMS = {rms_db(x):.2f} dBFS\n")
print(f"{'parameter':22s} {'spread':>7s}   {'min':>7s} {'max':>7s}   verdict")
print("-" * 70)

probes = [
    ("low_threshold_db",   [0.0, -20.0, -40.0, -55.0]),
    ("low_ratio",          [1.0, 4.0, 12.0, 20.0]),
    ("low_knee_db",        [0.0, 6.0, 18.0, 24.0]),
    ("low_makeup_db",      [-12.0, 0.0, 6.0, 12.0]),
    ("low_mix",            [0.0, 50.0, 100.0]),
    ("high_threshold_db",  [0.0, -20.0, -40.0, -55.0]),
    ("high_ratio",         [1.0, 4.0, 12.0, 20.0]),
    ("global_mix",         [0.0, 50.0, 100.0]),
    ("output_db",          [-12.0, 0.0, 12.0]),
    ("input_db",           [-12.0, 0.0, 12.0]),
]

for name, vals in probes:
    lo, hi, sp, outs = spread(name, vals)
    verdict = "DEAD" if sp < 0.5 else ("ok" if sp > 2.0 else "weak")
    series = " ".join(f"{o:.1f}" for o in outs)
    print(f"{name:22s} {sp:6.2f}dB   {lo:7.2f} {hi:7.2f}   {verdict:5s} [{series}]")
