"""Generates the sound effects: godot/sounds/<name>.wav. Needs numpy and scipy.

    python tools/audio/make_sounds.py [name ...]   (default: all)

A sound is a list of voices mixed together: (wave, from Hz, to Hz, seconds, volume, options).
For noise the "pitch" is how often it changes: high hisses, low rumbles. Options: attack
(seconds), delay (seconds), curve (higher: fades faster at first), tune (True: this voice is the tune).

The sounds join the music, which is in F minor pentatonic (F Ab Bb C Eb, godot/scripts/music.gd): every steady
pitch is a note of it, hz("Eb6"). A sound with tune voices also gets <name>_rest.wav without them: the game plays
the tune on the music's piano in the chord one hears (Sfx.STINGS) and only the rest as a file. When the music
changes its key, change the notes here and Sfx.TONAL with it.
A recorded file can replace a sound later; then drop its recipe here.

Loudness: each sound is scaled to the level of its tier (LOUDNESS), measured as the loudest 100 ms through the
K-weighting of loudness meters (ITU-R BS.1770), so that a dense noise and a thin tone of one tier sound as loud.
The levels are in dB of the file; the game plays them 8 dB lower (Sfx.VOLUME_DB). The music (tools/render_music.gd,
measured the same way) is about -25 dB most of the time and -20 at its louder moments: a hit should sit in the
music, not on top of it (owner, 2026-12-18).
"""
import sys
import wave
from pathlib import Path

import numpy as np
from scipy.signal import lfilter

OUT = Path(__file__).resolve().parents[2] / "godot" / "sounds"
RATE = 22050
NOTES = {"C": 0, "Db": 1, "D": 2, "Eb": 3, "E": 4, "F": 5, "Gb": 6, "G": 7, "Ab": 8, "A": 9, "Bb": 10, "B": 11}


def hz(note, cents=0):
    """"Ab5" -> Hz, optionally bent by cents (a ring that sags a little)."""
    midi = NOTES[note[:-1]] + 12 * (int(note[-1]) + 1)
    return 440 * 2 ** ((midi - 69 + cents / 100) / 12)


TUNE = {"tune": True}


def spoon_taps(pitch, times, volumes, echoes=()):
    """A spoon on metal or china: per tap a click and a ring, with the bowl's inharmonic overtone (2.76 times up),
    too quiet to have a key of its own. echoes: (seconds later, volume) of the whole tap."""
    voices = []
    for start, volume in zip(times, volumes):
        for later, echo in ((0.0, 1.0), *echoes):
            delay, v = start + later, volume * echo
            voices += [("noise", 9000, 6000, 0.012, 0.5 * v, {"delay": delay}),
                       ("sine", pitch, pitch * 0.995, 0.45, 0.35 * v, {"delay": delay, "curve": 3}),
                       ("sine", pitch * 2.76, pitch * 2.75, 0.18, 0.1 * v, {"delay": delay, "curve": 4})]
    return voices


def chain(times, volume):
    """Links of a heavy chain running over an edge: each a click and a dull clink, none with a key of its own."""
    voices = []
    for i, start in enumerate(times):
        pitch = 1650 + 370 * (i * 5 % 4)
        voices += [("noise", 6500, 3000, 0.03, 0.5 * volume, {"delay": start, "curve": 3}),
                   ("triangle", pitch, pitch * 0.96, 0.07, 0.25 * volume, {"delay": start, "curve": 3}),
                   ("sine", 190, 130, 0.05, 0.3 * volume, {"delay": start})]
    return voices


# The tiers, in dB of the file (see above): what must be heard over a fight, most sounds, the frequent small ones
# of work and fight, and those that come with every press of a button.
TIERS = {"loud": -13, "normal": -16, "soft": -19, "quiet": -22}
LOUDNESS = {
    **dict.fromkeys(["hurt", "dead", "rage", "slam", "lash", "smash", "hit_heavy", "burst", "slip", "lock", "jam"], "loud"),
    **dict.fromkeys(["swing_heavy", "plant", "water", "harvest", "feed", "eat", "throw", "shoot", "crank", "regrow",
                     "refuse", "pickup", "hook", "door", "coin", "charged", "thud", "root", "spoon", "snip", "jet", "haul"], "soft"),
    **dict.fromkeys(["swing", "dodge", "step_menu", "heave", "spoon_far"], "quiet"),
}  # the rest: normal
PEAK = 0.85

SOUNDS = {
    "swing": [("noise", 2600, 7000, 0.12, 0.35, {"attack": 0.04})],
    "swing_heavy": [("noise", 900, 5200, 0.26, 0.55, {"attack": 0.08}), ("sine", 220, 90, 0.22, 0.3, {})],
    "hit": [("square", 320, 90, 0.09, 0.35, {}), ("noise", 5200, 900, 0.08, 0.5, {"curve": 3})],
    "hit_heavy": [("sine", 170, 45, 0.28, 0.9, {}), ("noise", 3600, 300, 0.18, 0.6, {"curve": 3})],
    "kill": [("square", 520, 70, 0.2, 0.3, {}), ("noise", 2200, 250, 0.25, 0.5, {"delay": 0.02}),
             ("triangle", hz("F5"), hz("F6"), 0.12, 0.3, {"delay": 0.06})],
    "hurt": [("square", 210, 60, 0.26, 0.45, {}), ("noise", 1500, 200, 0.2, 0.5, {})],
    "dead": [("triangle", hz("C5"), hz("C2"), 1.0, 0.6, {"curve": 1}), ("noise", 700, 90, 0.8, 0.3, {"delay": 0.1})],
    "dodge": [("noise", 1200, 4200, 0.18, 0.3, {"attack": 0.05})],
    "charged": [("triangle", hz("C5"), hz("C5"), 0.09, 0.4, TUNE), ("triangle", hz("F5"), hz("F5"), 0.22, 0.45, {"delay": 0.07, **TUNE})],
    "shoot": [("square", 700, 240, 0.12, 0.25, {}), ("noise", 3000, 1200, 0.07, 0.3, {})],
    "reflect": [("triangle", hz("F6"), hz("C7"), 0.16, 0.5, {}), ("square", hz("F5"), hz("C6"), 0.06, 0.2, {})],
    "slam": [("sine", 120, 32, 0.45, 1.0, {}), ("noise", 1600, 110, 0.35, 0.7, {"curve": 3})],
    "throw": [("noise", 3800, 1500, 0.16, 0.3, {}), ("triangle", 300, 720, 0.14, 0.25, {})],
    "hook": [("square", 180, 360, 0.07, 0.35, {}), ("noise", 2600, 700, 0.06, 0.4, {})],
    "wave": [("triangle", hz("F3"), hz("F3"), 0.35, 0.5, TUNE), ("triangle", hz("C4"), hz("C4"), 0.6, 0.5, {"delay": 0.18, **TUNE})],
    "clear": [("triangle", hz("F5"), hz("F5"), 0.14, 0.45, TUNE), ("triangle", hz("Ab5"), hz("Ab5"), 0.14, 0.45, {"delay": 0.11, **TUNE}),
              ("triangle", hz("C6"), hz("C6"), 0.4, 0.5, {"delay": 0.22, **TUNE})],
    "plant": [("noise", 900, 300, 0.09, 0.45, {"curve": 3}), ("sine", 160, 90, 0.08, 0.4, {})],
    "water": [("noise", 2400, 5200, 0.22, 0.3, {"attack": 0.05}), ("sine", 620, 980, 0.07, 0.2, {"delay": 0.06}),
              ("sine", 820, 1240, 0.07, 0.2, {"delay": 0.14})],  # drops, too quick to have a key
    "harvest": [("noise", 1800, 700, 0.06, 0.4, {}), ("triangle", hz("F4"), hz("F5"), 0.1, 0.45, {"delay": 0.03, **TUNE})],
    "feed": [("noise", 700, 350, 0.14, 0.45, {}), ("triangle", hz("Ab4"), hz("Ab5"), 0.16, 0.35, {"delay": 0.06, **TUNE})],
    "coin": [("square", hz("C6"), hz("C6"), 0.05, 0.22, TUNE), ("square", hz("F6"), hz("F6"), 0.2, 0.25, {"delay": 0.05, **TUNE})],
    "refuse": [("square", 180, 150, 0.12, 0.3, {})],
    "morning": [("triangle", hz("C5"), hz("C5"), 0.2, 0.4, TUNE), ("triangle", hz("F5"), hz("F5"), 0.2, 0.4, {"delay": 0.15, **TUNE}),
                ("triangle", hz("Ab5"), hz("Ab5"), 0.2, 0.4, {"delay": 0.3, **TUNE}),
                ("triangle", hz("C6"), hz("C6"), 0.6, 0.45, {"delay": 0.45, **TUNE})],
    "pickup": [("triangle", hz("F5"), hz("C6"), 0.08, 0.35, TUNE)],
    "eat": [("noise", 1500, 500, 0.06, 0.5, {}), ("noise", 1500, 500, 0.06, 0.5, {"delay": 0.1}),
            ("triangle", hz("C5"), hz("F5"), 0.16, 0.35, {"delay": 0.17, **TUNE})],
    "door": [("noise", 260, 120, 0.4, 0.6, {"attack": 0.05}), ("triangle", hz("C4"), hz("F4"), 0.4, 0.35, {"delay": 0.2, **TUNE})],
    "upgrade": [("square", hz("F6"), hz("F6", -60), 0.12, 0.3, {}), ("square", hz("F6"), hz("F6", -60), 0.12, 0.3, {"delay": 0.2}),
                ("triangle", hz("F5"), hz("F6"), 0.5, 0.45, {"delay": 0.4, **TUNE})],
    "crank": [("noise", 500, 260, 0.05, 0.4, {}), ("square", 140, 110, 0.04, 0.2, {})],
    "slip": [("noise", 900, 3000, 0.3, 0.4, {}), ("sine", 200, 50, 0.35, 0.7, {"delay": 0.2})],
    "burst": [("sine", 240, 60, 0.22, 0.7, {}), ("noise", 1100, 4200, 0.4, 0.55, {"curve": 2})],
    "block": [("square", hz("Eb6"), hz("Eb6", -90), 0.14, 0.25, {}), ("triangle", hz("Bb6"), hz("Bb6", -70), 0.22, 0.35, {}),
              ("noise", 5000, 2000, 0.04, 0.4, {})],
    # The hammer: a slow, low breath as it goes up, a thud that shakes the floor, and the crunch of
    # something it sent flying.
    "heave": [("noise", 400, 1400, 0.24, 0.35, {"attack": 0.16, "curve": 1}), ("sine", 90, 140, 0.24, 0.3, {"attack": 0.12})],
    "smash": [("sine", 110, 38, 0.4, 1.0, {}), ("noise", 2400, 160, 0.3, 0.75, {"curve": 3}),
              ("square", 240, 150, 0.05, 0.3, {})],
    "crash": [("noise", 3200, 400, 0.18, 0.7, {"curve": 2}), ("sine", 200, 70, 0.2, 0.7, {}),
              ("noise", 1600, 300, 0.1, 0.5, {"delay": 0.06})],
    # Skills, M4. Brace: feet set down with a thud and a ring; guard: the blow glances off; root: wood creaks up.
    "brace": [("sine", 150, 70, 0.18, 0.7, {}), ("triangle", hz("Bb5"), hz("Bb5", -40), 0.28, 0.25, {"delay": 0.04, "curve": 2})],
    "guard": [("triangle", hz("C6"), hz("C6", -90), 0.26, 0.4, {}), ("noise", 4200, 1800, 0.08, 0.35, {}),
              ("sine", 200, 120, 0.12, 0.5, {})],
    "root": [("noise", 300, 900, 0.35, 0.5, {"attack": 0.12, "curve": 1}), ("square", 70, 110, 0.32, 0.25, {"attack": 0.1}),
             ("noise", 2200, 600, 0.06, 0.35, {"delay": 0.3})],
    "step_menu": [("square", hz("Eb5"), hz("Eb5"), 0.03, 0.2, {})],
    # A copper saucepan knocked over in the kitchen: a hollow knock, a ring, and a smaller wobble after it.
    "clonk": [("sine", 190, 150, 0.3, 0.8, {}), ("triangle", hz("F5"), hz("F5", -90), 0.6, 0.25, {"curve": 2}),
              ("noise", 1400, 300, 0.05, 0.5, {}), ("sine", 230, 180, 0.18, 0.45, {"delay": 0.22}),
              ("triangle", hz("Bb5"), hz("Bb5", -80), 0.3, 0.12, {"delay": 0.22, "curve": 2})],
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
    # A root stops following Ben: from now on the band on the floor is where it comes down. A dry tick of wood
    # pulled taut, short, so that it is over before the lash; the cue matters more than the creak before it.
    "lock": [("noise", 7000, 3500, 0.025, 0.8, {}), ("square", 420, 380, 0.05, 0.3, {}),
             ("triangle", hz("C5"), hz("C5", -30), 0.22, 0.35, {"delay": 0.01, "curve": 3})],
    # The Drowned Mill. The grindstone rolls: a rumble as long as its way across the room, with the unevenness of the
    # flags in it, and the chain paying out. It jams on a frame: stone into wood, then the chain snaps taut and hums.
    # He hauls it back link by link. The water snail's jet spits; flipped, it leaves the water and its shell knocks twice.
    "roll": [("noise", 260, 150, 0.95, 0.9, {"attack": 0.06, "curve": 1}), ("sine", 62, 48, 0.95, 0.7, {"attack": 0.05, "curve": 1}),
             *[("sine", 105, 60, 0.09, 0.45 - 0.04 * i, {"delay": 0.1 * i + 0.05}) for i in range(8)],
             *chain([0.0, 0.07, 0.15, 0.24, 0.34], 0.25)],
    "jam": [("sine", 125, 36, 0.4, 1.0, {}), ("noise", 2600, 260, 0.22, 0.8, {"curve": 3}), ("square", 230, 120, 0.07, 0.35, {}),
            *chain([0.1, 0.13], 0.8), ("triangle", hz("F3"), hz("F3", -40), 0.7, 0.35, {"delay": 0.13, "curve": 2}),
            ("triangle", hz("C5"), hz("C5", -40), 0.5, 0.15, {"delay": 0.13, "curve": 2})],
    "haul": [*chain([0.0, 0.13, 0.25, 0.39, 0.51, 0.65, 0.77, 0.91], 0.7),
             ("noise", 200, 260, 1.1, 0.4, {"attack": 0.2, "curve": 1})],
    "jet": [("noise", 1600, 5600, 0.26, 0.5, {"attack": 0.02, "curve": 1}), ("sine", 260, 620, 0.09, 0.4, {})],
    "flip": [("noise", 1200, 4200, 0.28, 0.45, {"attack": 0.03}), ("sine", 300, 760, 0.12, 0.45, {}),
             ("sine", 420, 330, 0.12, 0.7, {"delay": 0.2}), ("noise", 2600, 900, 0.03, 0.5, {"delay": 0.2}),
             ("sine", 470, 370, 0.09, 0.4, {"delay": 0.31})],
    # M5c, the sound pass. Lunch's spoon on its own copper lid: two taps that ring.
    "spoon": spoon_taps(hz("C7"), [0.0, 0.16], [1.0, 0.75]),
    # The spoon below the well: somebody eats from a bowl far down, and the shaft answers each tap twice.
    "spoon_far": spoon_taps(hz("F6"), [0.0, 0.2, 0.31], [0.8, 1.0, 0.6], echoes=((0.23, 0.4), (0.46, 0.18))),
    # The hedge grows in the night, "slowly, like a ship": a long creak of wood and a breath of leaves.
    "grow": [("square", 72, 56, 1.8, 0.2, {"attack": 0.6, "curve": 1}), ("noise", 180, 480, 1.8, 0.35, {"attack": 0.7, "curve": 1}),
             ("triangle", 128, 96, 1.3, 0.22, {"attack": 0.5, "delay": 0.35, "curve": 1}),
             ("noise", 2000, 3600, 1.1, 0.14, {"attack": 0.5, "delay": 0.7, "curve": 1})],
    # Ben cuts the gate: two snips of the shears and the leaves giving way.
    "snip": [("noise", 6500, 2600, 0.05, 0.6, {}), ("square", 900, 620, 0.03, 0.2, {}),
             ("noise", 6500, 2600, 0.05, 0.55, {"delay": 0.22}), ("square", 860, 600, 0.03, 0.2, {"delay": 0.22}),
             ("noise", 1400, 3000, 0.45, 0.3, {"attack": 0.2, "delay": 0.32, "curve": 1})],
    # The gate is open and the farm's music comes back with it: the latch, and a rising figure (Sfx.STINGS).
    "gate": [("noise", 4200, 2000, 0.03, 0.5, {}), ("square", 300, 260, 0.04, 0.2, {}),
             ("triangle", hz("F4"), hz("F4"), 0.15, 0.4, {"delay": 0.05, **TUNE}),
             ("triangle", hz("Ab4"), hz("Ab4"), 0.15, 0.4, {"delay": 0.2, **TUNE}),
             ("triangle", hz("C5"), hz("C5"), 0.15, 0.4, {"delay": 0.35, **TUNE}),
             ("triangle", hz("F5"), hz("F5"), 0.7, 0.45, {"delay": 0.5, **TUNE})],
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


def k_weighted(x):
    """The signal through BS.1770's pre-filter: a high shelf of +4 dB from 1.5 kHz and a high-pass at 38 Hz."""
    def biquad(f, q, shelf_db=None):
        w = 2 * np.pi * f / RATE
        alpha, c = np.sin(w) / (2 * q), np.cos(w)
        if shelf_db is None:
            b, a = [(1 + c) / 2, -(1 + c), (1 + c) / 2], [1 + alpha, -2 * c, 1 - alpha]
        else:
            g = 10 ** (shelf_db / 40)
            r = 2 * np.sqrt(g) * alpha
            b = [g * ((g + 1) + (g - 1) * c + r), -2 * g * ((g - 1) + (g + 1) * c), g * ((g + 1) + (g - 1) * c - r)]
            a = [(g + 1) - (g - 1) * c + r, 2 * ((g - 1) - (g + 1) * c), (g + 1) - (g - 1) * c - r]
        return np.array(b) / a[0], np.array(a) / a[0]
    return lfilter(*biquad(38, 0.5), lfilter(*biquad(1500, 0.7071, 4), x))


def loudness(x):
    """dB of the loudest 100 ms, K-weighted."""
    w = min(len(x), int(RATE * 0.1))
    return 10 * np.log10(np.convolve(k_weighted(x) ** 2, np.ones(w) / w, "valid").max() + 1e-12)


def write(name, voices, scale=None):
    """Mixes the voices into godot/sounds/<name>.wav at the loudness of its tier (or by scale); returns the scale."""
    rng = np.random.default_rng(7)
    parts = [voice(*v, rng) for v in voices]
    mix = np.zeros(max(map(len, parts)))
    for part in parts:
        mix[:len(part)] += part
    if scale is None:
        scale = 10 ** ((TIERS[LOUDNESS.get(name, "normal")] - loudness(mix)) / 20)
        scale = min(scale, PEAK / np.abs(mix).max())
    mix *= scale
    with wave.open(str(OUT / (name + ".wav")), "wb") as file:
        file.setnchannels(1)
        file.setsampwidth(2)
        file.setframerate(RATE)
        file.writeframes((mix * 32767).astype("<i2").tobytes())
    print(f"{name:14s} {loudness(mix):6.1f} dB  peak {np.abs(mix).max():.2f}")
    return scale


def main(names):
    OUT.mkdir(parents=True, exist_ok=True)
    for name, voices in SOUNDS.items():
        if names and name not in names:
            continue
        scale = write(name, voices)
        rest = [v for v in voices if not v[5].get("tune")]
        if len(rest) < len(voices) and rest:
            write(name + "_rest", rest, scale)  # as loud as in the whole sound


if __name__ == "__main__":
    main(sys.argv[1:])
