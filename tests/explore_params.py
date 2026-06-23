"""Introspect the Borato Gravitas VST3 parameters via a pedalboard host."""
import os
import sys
from pedalboard import load_plugin

VST = os.path.abspath(os.path.join(
    os.path.dirname(__file__), "..",
    r"build/BoratoGravitas_artefacts/Release/VST3/BORATO GRAVITAS.vst3/Contents/x86_64-win/BORATO GRAVITAS.vst3"))

if not os.path.exists(VST):
    print("VST3 not found:", VST)
    sys.exit(1)

p = load_plugin(VST)
print("Loaded:", p.name)
print("Parameters exposed by the plugin:\n")
for key, param in p.parameters.items():
    try:
        rng = getattr(param, "range", None)
        val = getattr(param, "raw_value", None)
        print(f"  {key:24s} value={val!r:>10}  range={rng}")
    except Exception as e:  # noqa
        print(f"  {key:24s}  <err {e}>")
