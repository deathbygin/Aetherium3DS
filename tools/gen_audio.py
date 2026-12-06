"""Generates Aetherium's placeholder sound effects and ambient music loop.

All sounds are synthesised from scratch (sine partials, envelopes, filtered
noise), so they are original and free to use. Replace any file in
romfs/audio/ with your own 16-bit PCM WAV (mono or stereo, any sample rate)
and the game will use it.

Usage: python tools/gen_audio.py      (needs numpy; Windows python)
Output: romfs/audio/*.wav
"""
import os
import wave

import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "romfs", "audio")
SR = 22050
RNG = np.random.default_rng(7)


def t_axis(dur):
    return np.arange(int(dur * SR)) / SR


def env(dur, attack, decay):
    """Linear attack, exponential decay (decay = time constant in seconds)."""
    t = t_axis(dur)
    a = np.clip(t / max(attack, 1e-4), 0, 1)
    d = np.exp(-np.maximum(t - attack, 0) / decay)
    return a * d


def sweep(f0, f1, dur):
    """Sine with an exponential pitch sweep from f0 to f1."""
    t = t_axis(dur)
    f = f0 * (f1 / f0) ** (t / dur)
    return np.sin(2 * np.pi * np.cumsum(f) / SR)


def bell(freq, dur, decay=0.35):
    """Bell-ish tone from inharmonic partials that decay at different rates."""
    t = t_axis(dur)
    out = np.zeros_like(t)
    for ratio, amp, dk in ((1.0, 1.0, 1.0), (2.0, 0.35, 0.6), (2.76, 0.25, 0.45), (5.4, 0.12, 0.25)):
        out += amp * np.sin(2 * np.pi * freq * ratio * t) * np.exp(-t / (decay * dk))
    return out * np.clip(t / 0.004, 0, 1)


def noise(dur):
    return RNG.uniform(-1, 1, int(dur * SR))


def lowpass(x, cutoff):
    """One-pole low-pass; cutoff may be a scalar or a per-sample array."""
    cutoff = np.broadcast_to(np.asarray(cutoff, dtype=float), x.shape)
    a = 1 - np.exp(-2 * np.pi * cutoff / SR)
    y = np.empty_like(x)
    acc = 0.0
    for i in range(len(x)):
        acc += a[i] * (x[i] - acc)
        y[i] = acc
    return y


def mix_at(buf, sig, start):
    i = int(start * SR)
    end = min(len(buf), i + len(sig))
    buf[i:end] += sig[: end - i]


def note(name):
    """'A4' -> Hz."""
    names = {"C": -9, "D": -7, "E": -5, "F": -4, "G": -2, "A": 0, "B": 2}
    semis = names[name[0]]
    rest = name[1:]
    if rest.startswith("#"):
        semis += 1
        rest = rest[1:]
    elif rest.startswith("b"):
        semis -= 1
        rest = rest[1:]
    octave = int(rest)
    return 440.0 * 2 ** ((semis + 12 * (octave - 4)) / 12)


def write(name, x, peak=0.7):
    x = x / (np.max(np.abs(x)) + 1e-9) * peak
    fade = min(len(x), int(0.004 * SR))  # avoid clicks at the end
    x[-fade:] *= np.linspace(1, 0, fade)
    data = (np.clip(x, -1, 1) * 32767).astype("<i2").tobytes()
    with wave.open(os.path.join(OUT, name), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(data)
    return len(data)


# --- Sound effects ---------------------------------------------------------------
def sfx_pick():
    return sweep(520, 860, 0.07) * env(0.07, 0.004, 0.03)


def sfx_drop():
    body = sweep(320, 170, 0.1) * env(0.1, 0.002, 0.035)
    tap = lowpass(noise(0.1), 1800) * env(0.1, 0.001, 0.01)
    return body + 0.4 * tap


def sfx_click():
    return sweep(1400, 1100, 0.03) * env(0.03, 0.001, 0.008)


def sfx_combine():
    out = np.zeros(int(0.45 * SR))
    mix_at(out, bell(note("E5"), 0.4, 0.18), 0)
    mix_at(out, bell(note("B5"), 0.35, 0.16) * 0.8, 0.07)
    return out


def sfx_discover():
    out = np.zeros(int(1.4 * SR))
    for i, n in enumerate(("C5", "E5", "G5", "C6", "E6")):
        mix_at(out, bell(note(n), 1.0, 0.4) * (0.7 + 0.08 * i), i * 0.075)
    shimmer = lowpass(noise(1.0), 6000) * env(1.0, 0.15, 0.25) * 0.08
    shimmer *= 0.5 + 0.5 * np.sin(2 * np.pi * 14 * t_axis(1.0))
    mix_at(out, shimmer, 0.1)
    return out


def sfx_fizzle():
    d = 0.32
    n = lowpass(noise(d), np.linspace(2600, 300, int(d * SR)))
    tone = sweep(260, 120, d) * 0.5
    return (n + tone) * env(d, 0.01, 0.09)


def sfx_remove():
    d = 0.18
    return lowpass(noise(d), np.linspace(3000, 500, int(d * SR))) * env(d, 0.02, 0.05)


def sfx_hint():
    d = 0.6
    t = t_axis(d)
    vib = 1 + 0.006 * np.sin(2 * np.pi * 6 * t)
    a = np.sin(2 * np.pi * np.cumsum(note("A5") * vib) / SR)
    b = np.sin(2 * np.pi * np.cumsum(note("E6") * vib) / SR)
    half = len(t) // 3
    sig = np.concatenate([a[:half], b[half:]])
    return sig * env(d, 0.02, 0.22) + 0.3 * bell(note("E7"), d, 0.2)


def sfx_earn():
    out = np.zeros(int(0.9 * SR))
    for i, n in enumerate(("G5", "B5", "D6")):
        mix_at(out, bell(note(n), 0.7, 0.25), i * 0.1)
    return out


def sfx_rumble():
    """The ground shaking (the Battlefield's reveal): a low roll of filtered noise that trembles,
    a few deep thumps, and grit. Its own random numbers, so the other sounds stay as they were."""
    rng = np.random.default_rng(31)
    d = 3.2
    t = t_axis(d)
    n = len(t)
    roll = lowpass(lowpass(rng.uniform(-1, 1, n), 220), 220) * 6
    tremble = 0.65 + 0.35 * (np.sin(2 * np.pi * 7.3 * t) * np.sin(2 * np.pi * 2.1 * t + 1.3))
    low = 0.5 * np.sin(2 * np.pi * 72 * t) + 0.35 * np.sin(2 * np.pi * 108 * t + 0.7)
    out = (roll + low * 0.6) * tremble
    for start in (0.15, 0.9, 1.55, 2.3):  # thumps
        thump = sweep(120, 50, 0.45) * env(0.45, 0.01, 0.14)
        mix_at(out, thump * 1.4, start)
    grit = lowpass(rng.uniform(-1, 1, n), 1400) * (rng.uniform(0, 1, n) > 0.985) * 3
    out += grit * 0.5
    shape = np.clip(t / 0.35, 0, 1) * np.clip((d - t) / 1.1, 0, 1)
    return out * shape


def sfx_spell():
    """A spell cast on the Battlefield: a rising, swelling whoosh with a shimmer on top (as long as
    its flight, spell_fx.h's SPELL_FLY_TIME). Its own random numbers, like rumble."""
    rng = np.random.default_rng(41)
    d = 0.95
    t = t_axis(d)
    n = len(t)
    cut = 300 * (12 ** (t / d))  # the noise opens up as it flies
    air = lowpass(rng.uniform(-1, 1, n), cut)
    shimmer = sweep(520, 1560, d) * 0.25 + sweep(780, 2340, d) * 0.12
    shape = np.clip(t / 0.5, 0, 1) ** 1.5 * np.clip((d - t) / 0.08, 0, 1)
    return (air * 1.6 + shimmer) * shape


def sfx_hit():
    """A spell hitting a creature: a deep thump, a crack of noise and a short ring."""
    rng = np.random.default_rng(43)
    d = 0.6
    t = t_axis(d)
    thump = sweep(160, 45, d) * env(d, 0.003, 0.09) * 1.4
    crack = lowpass(rng.uniform(-1, 1, len(t)), 3200) * env(d, 0.001, 0.035) * 1.2
    ring = bell(note("E5"), d, 0.12) * 0.25
    return thump + crack + ring


SFX = {
    "pick.wav": sfx_pick,
    "drop.wav": sfx_drop,
    "click.wav": sfx_click,
    "combine.wav": sfx_combine,
    "discover.wav": sfx_discover,
    "fizzle.wav": sfx_fizzle,
    "remove.wav": sfx_remove,
    "hint.wav": sfx_hint,
    "earn.wav": sfx_earn,
    "rumble.wav": sfx_rumble,
    "spell.wav": sfx_spell,
    "hit.wav": sfx_hit,
}


# --- Music: calm ambient loop ---------------------------------------------------------
BPM = 72
BEAT = 60 / BPM
CHORDS = [  # (bass, pad notes, arpeggio notes) - two bars each
    ("A2", ("A3", "C4", "E4"), ("A4", "C5", "E5", "G5")),
    ("F2", ("F3", "A3", "C4"), ("F4", "A4", "C5", "E5")),
    ("C3", ("G3", "C4", "E4"), ("C5", "E5", "G5", "D5")),
    ("G2", ("G3", "B3", "D4"), ("G4", "B4", "D5", "A4")),
]


def pad(freqs, dur):
    t = t_axis(dur)
    out = np.zeros_like(t)
    for f in freqs:
        for detune in (0.9985, 1.0015):
            out += np.sin(2 * np.pi * f * detune * t)
            out += 0.15 * np.sin(2 * np.pi * 2 * f * detune * t)
    a = np.clip(t / 1.6, 0, 1)
    r = np.clip((dur - t) / 1.6, 0, 1)
    return out * a * r


def pluck(freq, dur=1.2):
    t = t_axis(dur)
    return (np.sin(2 * np.pi * freq * t) + 0.25 * np.sin(2 * np.pi * 2 * freq * t)) * env(dur, 0.005, 0.35)


def music():
    bars_per_chord = 2
    total_beats = len(CHORDS) * bars_per_chord * 4 * 2  # progression twice
    length = total_beats * BEAT
    tail = 4.0
    buf = np.zeros(int((length + tail) * SR))
    rng = np.random.default_rng(3)
    beat = 0
    for rep in range(2):
        for bass, pad_notes, arp in CHORDS:
            start = beat * BEAT
            chord_len = bars_per_chord * 4 * BEAT
            mix_at(buf, pad([note(n) for n in pad_notes], chord_len + 1.6) * 0.10, start)
            mix_at(buf, pluck(note(bass), 2.5) * 0.35, start)
            mix_at(buf, pluck(note(bass), 2.5) * 0.22, start + 4 * BEAT)
            for half in range(bars_per_chord * 8):  # eighth notes
                if rng.random() < (0.55 if rep == 0 else 0.7):
                    n = arp[rng.integers(len(arp))]
                    mix_at(buf, pluck(note(n)) * (0.16 + 0.06 * rng.random()), start + half * BEAT / 2)
            beat += bars_per_chord * 4
    # simple echo for space
    for delay, gain in ((BEAT * 0.75, 0.28), (BEAT * 1.5, 0.14)):
        d = int(delay * SR)
        buf[d:] += buf[:-d] * gain
    # fold the tail into the start so the loop is seamless
    n = int(length * SR)
    out = buf[:n].copy()
    t = len(buf) - n
    out[:t] += buf[n:]
    return lowpass(out, 5000)


def main():
    os.makedirs(OUT, exist_ok=True)
    total = 0
    for name, fn in SFX.items():
        total += write(name, fn())
    total += write("music.wav", music(), peak=0.55)
    print(f"gen_audio: wrote {len(SFX) + 1} files to {OUT} ({total / 1024:.0f} KiB of samples)")


if __name__ == "__main__":
    main()
