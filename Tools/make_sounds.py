"""
Makes the game's original sound effects from math (no samples, no copyright).
Run:  python Tools/make_sounds.py
Output: SourceAssets/Audio/*.wav  (16-bit mono, 44.1 kHz)
Change the numbers below to tweak a sound, then run again and reimport.
Only needs standard Python 3.
"""
import math
import os
import random
import struct
import wave

RATE = 44100
OUT = os.path.join(os.path.dirname(__file__), "..", "SourceAssets", "Audio")
random.seed(7)  # same output every run


# ============================================================
# Building blocks
# ============================================================

def silence(sec):
    return [0.0] * int(sec * RATE)

def tone(freq, sec, wave_type="sine"):
    n = int(sec * RATE)
    out = []
    phase = 0.0
    for i in range(n):
        f = freq(i / RATE) if callable(freq) else freq
        phase += 2 * math.pi * f / RATE
        if wave_type == "sine":
            out.append(math.sin(phase))
        elif wave_type == "square":
            out.append(1.0 if math.sin(phase) >= 0 else -1.0)
        elif wave_type == "saw":
            out.append(2 * ((phase / (2 * math.pi)) % 1.0) - 1)
        elif wave_type == "tri":
            p = (phase / (2 * math.pi)) % 1.0
            out.append(4 * abs(p - 0.5) - 1)
    return out

def noise(sec):
    return [random.uniform(-1, 1) for _ in range(int(sec * RATE))]

def lowpass(sig, cutoff):
    # one-pole filter; cutoff can be a number or a function of time
    out, y = [], 0.0
    for i, x in enumerate(sig):
        c = cutoff(i / RATE) if callable(cutoff) else cutoff
        a = 1 - math.exp(-2 * math.pi * c / RATE)
        y += a * (x - y)
        out.append(y)
    return out

def highpass(sig, cutoff):
    low = lowpass(sig, cutoff)
    return [x - l for x, l in zip(sig, low)]

def env(sig, attack, decay_rate):
    # quick attack, exponential decay
    out = []
    for i, x in enumerate(sig):
        t = i / RATE
        a = min(1.0, t / attack) if attack > 0 else 1.0
        out.append(x * a * math.exp(-decay_rate * t))
    return out

def fade(sig, fin=0.005, fout=0.02):
    n = len(sig)
    a, b = int(fin * RATE), int(fout * RATE)
    out = list(sig)
    for i in range(min(a, n)):
        out[i] *= i / a
    for i in range(min(b, n)):
        out[n - 1 - i] *= i / b
    return out

def mix(*parts):
    n = max(len(p) for p, _ in parts)
    out = [0.0] * n
    for sig, gain in parts:
        for i, x in enumerate(sig):
            out[i] += x * gain
    return out

def concat(*parts):
    out = []
    for p in parts:
        out += p
    return out

def loop_crossfade(sig, sec=0.25):
    # blend the end into the start so the sound loops with no click
    n = int(sec * RATE)
    body = sig[:-n]
    tail = sig[-n:]
    for i in range(n):
        k = i / n
        body[i] = body[i] * k + tail[i] * (1 - k)
    return body

def save(name, sig, volume=0.9):
    peak = max(1e-9, max(abs(x) for x in sig))
    data = b"".join(struct.pack("<h", int(max(-1, min(1, x / peak * volume)) * 32767)) for x in sig)
    path = os.path.join(OUT, name + ".wav")
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(data)
    print("wrote", path, f"{len(sig) / RATE:.2f}s")


# ============================================================
# Sounds
# ============================================================

def gunshot():
    crack = env(highpass(noise(0.4), 800), 0.001, 30)
    body = env(lowpass(noise(0.4), 1200), 0.002, 14)
    thump = env(tone(lambda t: 120 * math.exp(-t * 8) + 45, 0.4), 0.001, 12)
    return fade(mix((crack, 0.6), (body, 0.8), (thump, 1.0)))

def footstep():
    s = env(lowpass(noise(0.14), 900), 0.003, 45)
    tap = env(tone(90, 0.14), 0.002, 60)
    return fade(mix((s, 1.0), (tap, 0.6)))

def pickup():
    a = env(tone(660, 0.09, "tri"), 0.004, 10)
    b = env(tone(990, 0.16, "tri"), 0.004, 12)
    return fade(concat(a, b))

def zone_warning():
    # two-tone alarm, three times
    beep_hi = env(tone(880, 0.18, "square"), 0.005, 4)
    beep_lo = env(tone(587, 0.18, "square"), 0.005, 4)
    one = concat(lowpass(beep_hi, 3000), lowpass(beep_lo, 3000), silence(0.06))
    return fade(concat(one, one, one))

def zone_damage():
    buzz = env(tone(70, 0.22, "saw"), 0.005, 9)
    fizz = env(highpass(noise(0.22), 2500), 0.005, 18)
    return fade(mix((lowpass(buzz, 900), 1.0), (fizz, 0.25)))

def match_start():
    # rising horn chord
    notes = [220, 277.2, 329.6, 440]
    parts = [(env(lowpass(tone(lambda t, f=f: f * (1 + 0.02 * t), 1.6, "saw"), 1800), 0.08, 1.5), 0.3) for f in notes]
    return fade(mix(*parts), 0.01, 0.3)

def victory():
    seq = [523.3, 659.3, 784.0, 1046.5]
    out = []
    for f in seq:
        out += env(tone(f, 0.16, "tri"), 0.005, 6)
    final = mix((env(tone(1046.5, 1.2, "tri"), 0.01, 2.2), 0.7),
                (env(tone(784.0, 1.2, "tri"), 0.01, 2.2), 0.5),
                (env(tone(523.3, 1.2, "tri"), 0.01, 2.2), 0.5))
    return fade(concat(out, final), 0.005, 0.2)

def defeat():
    seq = [392.0, 349.2, 311.1, 261.6]
    out = []
    for i, f in enumerate(seq):
        length = 0.6 if i == len(seq) - 1 else 0.28
        out += env(lowpass(tone(f, length, "saw"), 1500), 0.01, 3)
    return fade(out, 0.005, 0.2)

def hit_marker():
    return fade(env(tone(1800, 0.07, "sine"), 0.001, 55))

def reload():
    click1 = env(highpass(noise(0.05), 1500), 0.001, 70)
    click2 = env(highpass(noise(0.08), 900), 0.001, 50)
    slide = env(lowpass(noise(0.15), 2500), 0.02, 18)
    return fade(concat(click1, silence(0.12), slide, silence(0.08), click2))

def plane_loop():
    # low engine hum; frequencies chosen so 2 s holds whole cycles
    sec = 2.25
    hum = mix((tone(60, sec, "saw"), 0.6), (tone(120, sec, "sine"), 0.4), (tone(30, sec, "sine"), 0.5))
    wobble = [x * (0.85 + 0.15 * math.sin(2 * math.pi * 4 * i / RATE)) for i, x in enumerate(hum)]
    air = lowpass(noise(sec), 600)
    return loop_crossfade(mix((lowpass(wobble, 700), 1.0), (air, 0.5)))

def wind_loop():
    sec = 3.25
    gust = lambda t: 500 + 350 * math.sin(2 * math.pi * 0.4 * t)
    w = lowpass(highpass(noise(sec), 150), gust)
    return loop_crossfade(w)


SOUNDS = {
    "SFX_Gunshot": gunshot,
    "SFX_Footstep": footstep,
    "SFX_Pickup": pickup,
    "SFX_ZoneWarning": zone_warning,
    "SFX_ZoneDamage": zone_damage,
    "SFX_MatchStart": match_start,
    "SFX_Victory": victory,
    "SFX_Defeat": defeat,
    "SFX_HitMarker": hit_marker,
    "SFX_Reload": reload,
    "SFX_PlaneLoop": plane_loop,
    "SFX_WindLoop": wind_loop,
}

if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    for name, make in SOUNDS.items():
        save(name, make())
