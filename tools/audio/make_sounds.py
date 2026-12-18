"""Generates the sound effects: godot/sounds/<name>.wav. Needs numpy.

    python tools/audio/make_sounds.py [name ...]   (default: all)

A sound is a list of voices mixed together: (wave, from Hz, to Hz, seconds, volume, options).
For noise the "pitch" is how often it changes: high hisses, low rumbles. Options: attack
(seconds), delay (seconds), curve (higher: fades faster at first).
A recorded file can replace a sound later; then drop its recipe here.
"""
import sys
import wave
from pathlib import Path

import numpy as np

OUT = Path(__file__).resolve().parents[2] / "godot" / "sounds"
RATE = 22050

SOUNDS = {
    "swing": [("noise", 2600, 7000, 0.12, 0.35, {"attack": 0.04})],
    "swing_heavy": [("noise", 900, 5200, 0.26, 0.55, {"attack": 0.08}), ("sine", 220, 90, 0.22, 0.3, {})],
    "hit": [("square", 320, 90, 0.09, 0.35, {}), ("noise", 5200, 900, 0.08, 0.5, {"curve": 3})],
    "hit_heavy": [("sine", 170, 45, 0.28, 0.9, {}), ("noise", 3600, 300, 0.18, 0.6, {"curve": 3})],
    "kill": [("square", 520, 70, 0.2, 0.3, {}), ("noise", 2200, 250, 0.25, 0.5, {"delay": 0.02}),
             ("triangle", 660, 1320, 0.12, 0.3, {"delay": 0.06})],
    "hurt": [("square", 210, 60, 0.26, 0.45, {}), ("noise", 1500, 200, 0.2, 0.5, {})],
    "dead": [("triangle", 440, 55, 1.0, 0.6, {"curve": 1}), ("noise", 700, 90, 0.8, 0.3, {"delay": 0.1})],
    "dodge": [("noise", 1200, 4200, 0.18, 0.3, {"attack": 0.05})],
    "charged": [("triangle", 660, 660, 0.09, 0.4, {}), ("triangle", 990, 990, 0.22, 0.45, {"delay": 0.07})],
    "shoot": [("square", 700, 240, 0.12, 0.25, {}), ("noise", 3000, 1200, 0.07, 0.3, {})],
    "reflect": [("triangle", 1500, 2100, 0.16, 0.5, {}), ("square", 750, 1050, 0.06, 0.2, {})],
    "slam": [("sine", 120, 32, 0.45, 1.0, {}), ("noise", 1600, 110, 0.35, 0.7, {"curve": 3})],
    "throw": [("noise", 3800, 1500, 0.16, 0.3, {}), ("triangle", 300, 720, 0.14, 0.25, {})],
    "hook": [("square", 180, 360, 0.07, 0.35, {}), ("noise", 2600, 700, 0.06, 0.4, {})],
    "wave": [("triangle", 196, 196, 0.35, 0.5, {}), ("triangle", 294, 294, 0.6, 0.5, {"delay": 0.18})],
    "clear": [("triangle", 523, 523, 0.14, 0.45, {}), ("triangle", 659, 659, 0.14, 0.45, {"delay": 0.11}),
              ("triangle", 784, 784, 0.4, 0.5, {"delay": 0.22})],
    "plant": [("noise", 900, 300, 0.09, 0.45, {"curve": 3}), ("sine", 160, 90, 0.08, 0.4, {})],
    "water": [("noise", 2400, 5200, 0.22, 0.3, {"attack": 0.05}), ("sine", 620, 980, 0.07, 0.2, {"delay": 0.06}),
              ("sine", 820, 1240, 0.07, 0.2, {"delay": 0.14})],
    "harvest": [("noise", 1800, 700, 0.06, 0.4, {}), ("triangle", 440, 880, 0.1, 0.45, {"delay": 0.03})],
    "feed": [("noise", 700, 350, 0.14, 0.45, {}), ("triangle", 392, 784, 0.16, 0.35, {"delay": 0.06})],
    "coin": [("square", 988, 988, 0.05, 0.22, {}), ("square", 1319, 1319, 0.2, 0.25, {"delay": 0.05})],
    "refuse": [("square", 180, 150, 0.12, 0.3, {})],
    "morning": [("triangle", 392, 392, 0.2, 0.4, {}), ("triangle", 523, 523, 0.2, 0.4, {"delay": 0.15}),
                ("triangle", 659, 659, 0.2, 0.4, {"delay": 0.3}), ("triangle", 784, 784, 0.6, 0.45, {"delay": 0.45})],
    "pickup": [("triangle", 700, 1150, 0.08, 0.35, {})],
    "eat": [("noise", 1500, 500, 0.06, 0.5, {}), ("noise", 1500, 500, 0.06, 0.5, {"delay": 0.1}),
            ("triangle", 523, 784, 0.16, 0.35, {"delay": 0.17})],
    "door": [("noise", 260, 120, 0.4, 0.6, {"attack": 0.05}), ("triangle", 262, 392, 0.4, 0.35, {"delay": 0.2})],
    "upgrade": [("square", 1400, 1350, 0.12, 0.3, {}), ("square", 1400, 1350, 0.12, 0.3, {"delay": 0.2}),
                ("triangle", 784, 1568, 0.5, 0.45, {"delay": 0.4})],
    "crank": [("noise", 500, 260, 0.05, 0.4, {}), ("square", 140, 110, 0.04, 0.2, {})],
    "slip": [("noise", 900, 3000, 0.3, 0.4, {}), ("sine", 200, 50, 0.35, 0.7, {"delay": 0.2})],
    "burst": [("sine", 240, 60, 0.22, 0.7, {}), ("noise", 1100, 4200, 0.4, 0.55, {"curve": 2})],
    "block": [("square", 1180, 1120, 0.14, 0.25, {}), ("triangle", 1770, 1700, 0.22, 0.35, {}),
              ("noise", 5000, 2000, 0.04, 0.4, {})],
    # The hammer: a slow, low breath as it goes up, a thud that shakes the floor, and the crunch of
    # something it sent flying.
    "heave": [("noise", 400, 1400, 0.24, 0.35, {"attack": 0.16, "curve": 1}), ("sine", 90, 140, 0.24, 0.3, {"attack": 0.12})],
    "smash": [("sine", 110, 38, 0.4, 1.0, {}), ("noise", 2400, 160, 0.3, 0.75, {"curve": 3}),
              ("square", 240, 150, 0.05, 0.3, {})],
    "crash": [("noise", 3200, 400, 0.18, 0.7, {"curve": 2}), ("sine", 200, 70, 0.2, 0.7, {}),
              ("noise", 1600, 300, 0.1, 0.5, {"delay": 0.06})],
    # Skills, M4. Brace: feet set down with a thud and a ring; guard: the blow glances off; root: wood creaks up.
    "brace": [("sine", 150, 70, 0.18, 0.7, {}), ("triangle", 880, 860, 0.28, 0.25, {"delay": 0.04, "curve": 2})],
    "guard": [("triangle", 1320, 1250, 0.26, 0.4, {}), ("noise", 4200, 1800, 0.08, 0.35, {}),
              ("sine", 200, 120, 0.12, 0.5, {})],
    "root": [("noise", 300, 900, 0.35, 0.5, {"attack": 0.12, "curve": 1}), ("square", 70, 110, 0.32, 0.25, {"attack": 0.1}),
             ("noise", 2200, 600, 0.06, 0.35, {"delay": 0.3})],
    "step_menu": [("square", 620, 620, 0.03, 0.2, {})],
    # A copper saucepan knocked over in the kitchen: a hollow knock, a ring, and a smaller wobble after it.
    "clonk": [("sine", 190, 150, 0.3, 0.8, {}), ("triangle", 760, 720, 0.6, 0.25, {"curve": 2}),
              ("noise", 1400, 300, 0.05, 0.5, {}), ("sine", 230, 180, 0.18, 0.45, {"delay": 0.22}),
              ("triangle", 900, 860, 0.3, 0.12, {"delay": 0.22, "curve": 2})],
    # The Rootmother. Each cue has its own shape, so that one can tell them apart without looking:
    # a root creaks as it rises, cracks down like a whip, catches fire with a breathy whoomph, is chopped,
    # sizzles away when it burned, squeaks as it grows back, rustles before it sweeps; the basket thuds.
    "creak": [("square", 95, 70, 0.5, 0.22, {"attack": 0.2, "curve": 1}), ("noise", 180, 420, 0.5, 0.35, {"attack": 0.25, "curve": 1}),
              ("triangle", 140, 120, 0.4, 0.2, {"attack": 0.15, "delay": 0.1})],
    "lash": [("noise", 4800, 900, 0.1, 0.6, {"curve": 3}), ("sine", 140, 40, 0.35, 0.95, {"delay": 0.03}),
             ("noise", 900, 120, 0.3, 0.5, {"delay": 0.04, "curve": 3})],
    "ignite": [("noise", 300, 2600, 0.45, 0.55, {"attack": 0.12, "curve": 1}), ("sine", 80, 160, 0.4, 0.4, {"attack": 0.1}),
               ("noise", 5000, 3000, 0.25, 0.15, {"delay": 0.2})],
    "sever": [("noise", 2600, 500, 0.12, 0.7, {"curve": 3}), ("square", 260, 90, 0.16, 0.35, {}),
              ("noise", 1200, 300, 0.2, 0.4, {"delay": 0.08})],
    "sizzle": [("noise", 6000, 4200, 0.9, 0.4, {"attack": 0.02, "curve": 1}), ("triangle", 600, 180, 0.7, 0.3, {"delay": 0.05}),
               ("sine", 110, 50, 0.5, 0.6, {})],
    "regrow": [("triangle", 160, 520, 0.6, 0.35, {"attack": 0.3, "curve": 1}), ("noise", 400, 1500, 0.6, 0.3, {"attack": 0.4, "curve": 1}),
               ("square", 330, 700, 0.12, 0.15, {"delay": 0.5})],
    "rustle": [("noise", 1500, 3500, 0.5, 0.4, {"attack": 0.3, "curve": 1}), ("noise", 300, 600, 0.5, 0.3, {"attack": 0.3, "curve": 1})],
    "thud": [("sine", 150, 90, 0.12, 0.6, {}), ("noise", 700, 300, 0.08, 0.4, {})],
    "pop": [("sine", 330, 70, 0.22, 0.95, {"curve": 3}), ("noise", 2300, 450, 0.12, 0.45, {"curve": 2}),
            ("triangle", 510, 250, 0.22, 0.33, {"delay": 0.03})],
    "rage": [("square", 90, 55, 1.1, 0.35, {"attack": 0.2, "curve": 1}), ("noise", 300, 120, 1.1, 0.5, {"attack": 0.15, "curve": 1}),
             ("sine", 70, 40, 1.0, 0.6, {"attack": 0.1})],
}


def voice(kind, start, end, seconds, volume, options, rng):
    count = int(seconds * RATE)
    time = np.arange(count) / RATE
    pitch = start * (end / start) ** (time / seconds)
    phase = np.cumsum(pitch) / RATE
    if kind == "sine":
        sound = np.sin(phase * 2 * np.pi)
    elif kind == "triangle":
        sound = 4 * np.abs(phase % 1 - 0.5) - 1
    elif kind == "square":
        sound = np.where(phase % 1 < 0.5, 1.0, -1.0)
    else:
        values = rng.uniform(-1, 1, int(phase[-1]) + 2)
        sound = values[phase.astype(int)]
    attack = options.get("attack", 0.002)
    envelope = np.minimum(time / attack, 1.0) * (1 - time / seconds) ** options.get("curve", 2)
    return np.concatenate([np.zeros(int(options.get("delay", 0) * RATE)), sound * envelope * volume])


def main(names):
    OUT.mkdir(parents=True, exist_ok=True)
    for name, voices in SOUNDS.items():
        if names and name not in names:
            continue
        rng = np.random.default_rng(7)
        parts = [voice(*v, rng) for v in voices]
        mix = np.zeros(max(map(len, parts)))
        for part in parts:
            mix[:len(part)] += part
        mix *= 0.85 / max(0.85, np.abs(mix).max())
        with wave.open(str(OUT / (name + ".wav")), "wb") as file:
            file.setnchannels(1)
            file.setsampwidth(2)
            file.setframerate(RATE)
            file.writeframes((mix * 32767).astype("<i2").tobytes())
        print(name)


if __name__ == "__main__":
    main(sys.argv[1:])
