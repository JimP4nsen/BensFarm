"""Cuts the game's piano out of DustyKeys' Grand: its six velocity layers (3, 6, 9, 12, 14, 16 of the Salamander
Grand Piano's 16), every third key and the dampers' noise, from DustyKeys' Resources/Multisamples.

    python -I tools/audio/make_grand.py [DustyKeys/Resources/Multisamples]

Writes godot/sounds/grand/: FLAC at 32 kHz (the music's mix rate), no note longer than 4 s (the last 0.4 s
fade out), and index.txt as MusicSynth.load_piano reads it. Piano: Salamander Grand Piano by Alexander Holm,
CC BY 3.0.
"""
import os
import sys

import numpy as np
import soundfile as sf
from scipy.signal import resample_poly

SOURCE = r"D:\Projekte\VstExperiments\DustyKeys\Resources\Multisamples"
OUT = os.path.join(os.path.dirname(__file__), "..", "..", "godot", "sounds", "grand")
LAYERS = [3, 6, 9, 12, 14, 16]
RATE = 32000
MAX_SECONDS = 4.0
FADE_SECONDS = 0.4


def cut(path, out_path):
    data, rate = sf.read(path, dtype="float32", always_2d=True)
    if rate != RATE:
        data = resample_poly(data, RATE, rate, axis=0).astype("float32")
    keep = int(MAX_SECONDS * RATE)
    if len(data) > keep:
        data = data[:keep].copy()
        fade = int(FADE_SECONDS * RATE)
        data[-fade:] *= np.linspace(1.0, 0.0, fade, dtype="float32")[:, None]
    sf.write(out_path, data, RATE, subtype="PCM_16", format="FLAC")


def main():
    source = sys.argv[1] if len(sys.argv) > 1 else SOURCE
    os.makedirs(OUT, exist_ok=True)
    lines = []
    for line in open(os.path.join(source, "Index.txt")):
        fields = line.split()
        if len(fields) != 5:
            continue
        kind, name, key, layer, tune = fields
        if kind == "note" and int(layer) not in LAYERS:
            continue
        cut(os.path.join(source, name), os.path.join(OUT, name))
        lines.append(line.strip())
    with open(os.path.join(OUT, "index.txt"), "w") as f:
        f.write("\n".join(lines) + "\n")
    size = sum(os.path.getsize(os.path.join(OUT, n)) for n in os.listdir(OUT))
    print("%d files, %.1f MB" % (len(lines), size / 1e6))


main()
