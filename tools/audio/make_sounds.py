"""Generates the sound effects: godot/sounds/<name>.wav. Needs numpy.

    python tools/audio/make_sounds.py

A sound is a list of voices mixed together: (wave, from Hz, to Hz, seconds, volume, options).
For noise the "pitch" is how often it changes: high hisses, low rumbles. Options: attack
(seconds), delay (seconds), curve (higher: fades faster at first).
A recorded file can replace a sound later; then drop its recipe here.
"""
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
    "step_menu": [("square", 620, 620, 0.03, 0.2, {})],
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


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    for name, voices in SOUNDS.items():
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
    main()
