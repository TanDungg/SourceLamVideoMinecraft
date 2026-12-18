import json
import numpy as np
from pathlib import Path
from scipy import signal
from scipy.io.wavfile import read as wav_read, write as wav_write

EP_DIR = Path(__file__).resolve().parent
META = json.loads((EP_DIR / "timeline.json").read_text(encoding="utf-8"))
R = 48000
DUR = float(META["total_sec"])
N = int(round(R * DUR))
rng = np.random.default_rng(20261)
pi = np.pi

bgm = np.zeros((N, 2), dtype=np.float64)
sfx = np.zeros((N, 2), dtype=np.float64)


def clock(d):
    return np.arange(max(1, int(R * d))) / R


def add(buf, st, v, pan=0.0):
    i = int(round(st * R))
    n = min(len(v), N - i)
    if n < 2:
        return
    if i < 0:
        v = v[-i:]
        n += i
        i = 0
    buf[i : i + n, 0] += v[:n] * np.sqrt(max(0.0, 1.0 - pan))
    buf[i : i + n, 1] += v[:n] * np.sqrt(max(0.0, 1.0 + pan))


def env(t, att, dec, fall=0.04):
    return (1.0 - np.exp(-t / max(1e-4, att))) * np.exp(-t / max(1e-4, dec)) * np.clip((t[-1] - t) / max(1e-4, fall), 0.0, 1.0)


def noise(d, lo, hi):
    x = rng.normal(size=max(16, int(R * d)))
    sos = signal.butter(2, [lo, hi], btype="bandpass", fs=R, output="sos")
    y = signal.sosfilt(sos, x)
    return y / (y.std() + 1e-7)


def piano(st, note, amp=0.06, dec=0.9, pan=0.0):
    t = clock(min(4.2, dec * 3.8 + 0.2))
    hz = 440.0 * 2.0 ** ((note - 69) / 12.0)
    w = 2.0 * pi * hz * t
    v = (
        0.74 * np.sin(w + 0.18 * np.exp(-t * 7.0) * np.sin(2.002 * w))
        + 0.20 * np.sin(2.001 * w) * np.exp(-3.2 * t)
        + 0.08 * np.sin(3.006 * w) * np.exp(-7.5 * t)
        + 0.04 * np.sin(4.015 * w) * np.exp(-12.0 * t)
    ) * env(t, 0.005, dec, 0.06)
    add(bgm, st, v * amp, pan)


def strings(st, note, amp=0.032, dur=2.4, pan=0.0):
    t = clock(dur + 0.8)
    hz = 440.0 * 2.0 ** ((note - 69) / 12.0)
    w = 2.0 * pi * hz * t + 0.014 * np.sin(2.0 * pi * 4.8 * t)
    v = 0.25 * sum(np.sin(w * f + f * 2.1) + 0.18 * np.sin(2.0 * w * f) for f in (0.996, 0.999, 1.0015, 1.004))
    e = np.clip(t / 0.45, 0.0, 1.0) * np.clip((t[-1] - t) / 0.65, 0.0, 1.0)
    add(bgm, st, v * amp * e, pan)


def bell(st, note, amp=0.035, dec=1.3, pan=0.0, buf=bgm):
    t = clock(dec * 3.2 + 0.2)
    hz = 440.0 * 2.0 ** ((note - 69) / 12.0)
    w = 2.0 * pi * hz * t
    v = (0.72 * np.sin(w) + 0.20 * np.sin(2.756 * w) * np.exp(-4.5 * t) + 0.08 * np.sin(5.404 * w) * np.exp(-9.0 * t)) * env(t, 0.002, dec, 0.08)
    add(buf, st, v * amp, pan)


def color_drain_sfx(st, strength=1.0):
    """Signature mystical crystalline shimmer + soft whoosh when color drains into gray."""
    t = clock(1.25)
    # Soft descending shimmer
    for idx, n in enumerate((88, 84, 81, 76)):
        bell(st + idx * 0.055, n, amp=0.022 * strength * (1.0 - idx * 0.15), dec=0.65, pan=(-0.35 + idx * 0.23), buf=sfx)
    whoosh = noise(1.25, 420, 3200) * env(t, 0.08, 0.38, 0.12) * 0.028 * strength
    add(sfx, st, whoosh, 0.0)


def step_sfx(st, pan=0.0, amp=0.022):
    t = clock(0.14)
    thud = np.sin(2 * pi * 115 * t) * env(t, 0.002, 0.026, 0.01)
    grit = noise(0.14, 700, 3600) * env(t, 0.002, 0.022, 0.01) * 0.35
    add(sfx, st, (thud + grit) * amp, pan)


def tick_sfx(st, pan=0.25, amp=0.018):
    t = clock(0.06)
    v = (np.sin(2 * pi * 1850 * t) * 0.5 + noise(0.06, 2200, 7500) * 0.5) * env(t, 0.001, 0.008, 0.005)
    add(sfx, st, v * amp, pan)


# === 1. EMOTIONAL SCORE (55.33s, 2.2s harmonic bars -> 25 bars) ===
# Chord progression following exact emotional arc:
# Bars 0-4 (0..11s): Mysterious Am - Em - F - Em (gray town)
# Bars 4-6 (9.6..14.8s): Warm Fmaj7 - Cmaj7 - G (colorful mom)
# Bars 7-11 (15.4..26.4s): Melancholic Am - F - Dm - E7 - Am (turning gray + disappointment)
# Bars 12-13 (26.4..30.8s): Reflective F - G (twist transition)
# Bars 14-20 (30.8..46.2s): Emotional Flashbacks F - G - Em - Am - F - G - Am (rising strings!)
# Bars 21-24 (46.2..55.3s): Resolution & Hug F - G - Cmaj9 - Cmaj9 (warm & hopeful!)
chords = [
    (45, 52, 57, 60),  # 0 Am
    (40, 47, 55, 59),  # 1 Em
    (41, 48, 53, 57),  # 2 F
    (40, 47, 52, 59),  # 3 Em
    (41, 48, 57, 64),  # 4 Fmaj7 (Mom appears)
    (48, 55, 60, 64),  # 5 C
    (43, 50, 55, 59),  # 6 G
    (45, 52, 60, 64),  # 7 Am (Mom turns gray)
    (41, 48, 57, 60),  # 8 F
    (38, 50, 53, 57),  # 9 Dm
    (40, 52, 56, 59),  # 10 E
    (45, 52, 57, 60),  # 11 Am (Boy walks away)
    (41, 48, 57, 60),  # 12 F (Twist intro)
    (43, 50, 59, 62),  # 13 G
    (41, 48, 57, 64),  # 14 Fmaj7 (Flashback 1: dinner)
    (43, 50, 59, 62),  # 15 G
    (40, 47, 55, 64),  # 16 Em7 (Flashback 2: night)
    (45, 52, 60, 64),  # 17 Am
    (41, 48, 57, 64),  # 18 Fmaj7 (Flashback 3: cold wind)
    (43, 50, 59, 62),  # 19 G
    (45, 52, 60, 64),  # 20 Am
    (41, 48, 57, 64),  # 21 Fmaj7 (Ending hug begins)
    (43, 50, 59, 62),  # 22 G
    (36, 48, 55, 64),  # 23 Cmaj7
    (36, 48, 55, 62),  # 24 Cmaj9 resolve
]

melody = [
    [(0.0, 76), (1.1, 72)],                           # 0
    [(0.0, 71), (1.1, 74)],                           # 1
    [(0.0, 72), (0.8, 69), (1.5, 72)],                # 2
    [(0.0, 71)],                                      # 3
    [(0.0, 76), (0.55, 79), (1.1, 81), (1.65, 79)],   # 4 Mom warm
    [(0.0, 76), (0.75, 79), (1.45, 84)],              # 5
    [(0.0, 83), (1.1, 79)],                           # 6
    [(0.0, 76), (0.8, 72), (1.6, 69)],                # 7 Turning gray
    [(0.0, 72), (1.1, 69)],                           # 8
    [(0.0, 69), (0.8, 72), (1.5, 74)],                # 9
    [(0.0, 76), (1.1, 71)],                           # 10
    [(0.0, 69)],                                      # 11
    [(0.0, 72), (0.75, 74), (1.5, 76)],               # 12 Twist intro
    [(0.0, 79), (1.1, 74)],                           # 13
    [(0.0, 76), (0.55, 79), (1.1, 81), (1.65, 76)],   # 14 Flashback 1
    [(0.0, 74), (0.75, 79), (1.5, 83)],               # 15
    [(0.0, 81), (0.75, 79), (1.5, 76)],               # 16 Flashback 2
    [(0.0, 72), (0.75, 76), (1.5, 79)],               # 17
    [(0.0, 81), (0.55, 84), (1.1, 83), (1.65, 79)],   # 18 Flashback 3 peak
    [(0.0, 79), (0.75, 83), (1.5, 86)],               # 19
    [(0.0, 84), (1.1, 79)],                           # 20
    [(0.0, 81), (0.7, 79), (1.4, 76)],                # 21 Hug
    [(0.0, 74), (0.75, 76), (1.5, 79)],               # 22
    [(0.0, 84), (0.75, 79), (1.45, 76)],              # 23
    [(0.0, 72)],                                      # 24 Final resolve
]

BAR = 2.2
for i, ch in enumerate(chords):
    st = i * BAR
    # Intensity curve: quiet under mystery, swelling emotionally on flashbacks & ending
    intensity = 0.72 if i < 4 else (0.92 if i < 7 else (0.80 if i < 12 else (1.05 if i < 21 else 1.15)))
    # Strings pad
    for j, n in enumerate(ch):
        strings(st + j * 0.04, n + (12 if j == 0 else 0), amp=(0.017 if i < 14 else 0.025) * intensity, dur=BAR * 1.05, pan=(-0.45 if j % 2 == 0 else 0.45))
    # Gentle piano arpeggio
    arp = [ch[0], ch[2], ch[3], ch[2]]
    for k, n in enumerate(arp):
        piano(st + k * (BAR / 4.0), n + (12 if k > 0 else 0), amp=(0.036 if k == 0 else 0.022) * intensity, dec=0.95, pan=(-0.22 if k % 2 == 0 else 0.22))
    # Expressive melody
    for dt_m, mn in melody[i]:
        piano(st + dt_m, mn, amp=0.050 * intensity, dec=1.15, pan=-0.08)
        if i in (0, 1, 4, 5, 14, 18, 21, 23, 24):
            bell(st + dt_m + 0.015, mn + 12, amp=0.014 * intensity, dec=1.35, pan=0.25)

# Warm final sparkle chord when Mom's color returns
for idx, n in enumerate((72, 76, 79, 84, 88)):
    bell(48.8 + idx * 0.14, n, amp=0.020, dec=2.2, pan=(-0.3 + idx * 0.15))

# === 2. ATMOSPHERIC SFX (SEPARATED LAYER) ===
# Gentle town breeze (0..26.5s)
t_wind = clock(26.5)
wind_env = np.clip(t_wind / 1.0, 0, 1) * np.clip((26.5 - t_wind) / 1.2, 0, 1)
add(sfx, 0.0, noise(26.5, 160, 720) * 0.008 * wind_env, -0.5)
add(sfx, 0.0, noise(26.5, 180, 680) * 0.008 * wind_env, 0.5)

# Footsteps in gray town (1.0..9.2s) & boy walking away (22.0..25.5s) & running to hug (47.4..48.8s)
for s in np.arange(1.2, 9.0, 0.58):
    step_sfx(s, pan=(-0.3 if int(s * 2) % 2 else 0.3), amp=0.016)
for s in np.arange(22.0, 25.4, 0.52):
    step_sfx(s, pan=(-0.15 if int(s * 2) % 2 else 0.15), amp=0.022)
for s in np.arange(47.4, 48.7, 0.26):
    step_sfx(s, pan=(-0.1 if int(s * 4) % 2 else 0.1), amp=0.026)

# Signature color-drain shimmers synced with script!
color_drain_sfx(3.35, 1.0)   # L01: pedestrian loses color on lie
color_drain_sfx(16.90, 0.85) # L04: mom's hands turn gray
color_drain_sfx(18.10, 0.85) # L04: mom's dress turns gray
color_drain_sfx(19.35, 1.0)  # L04: mom's face turns gray
color_drain_sfx(34.60, 0.95) # L07: dinner flashback "Mẹ ăn no rồi"
color_drain_sfx(39.70, 0.95) # L08: night flashback "Mẹ không mệt đâu"
color_drain_sfx(45.30, 1.05) # L09: cold rain flashback "Mẹ không lạnh đâu"

# Flashback 1: soft ceramic bowl clink (32.4s)
bell(32.4, 96, amp=0.012, dec=0.14, pan=-0.1, buf=sfx)

# Flashback 2: quiet midnight wall-clock ticking (36.4..41.2s)
for s in np.arange(36.5, 41.2, 0.50):
    tick_sfx(s, pan=0.35, amp=0.016)

# Flashback 3: cold wind & rain patter (41.4..47.2s)
t_rain = clock(5.8)
rain_env = np.clip(t_rain / 0.4, 0, 1) * np.clip((5.8 - t_rain) / 0.5, 0, 1)
add(sfx, 41.4, noise(5.8, 1200, 7500) * 0.016 * rain_env, -0.6)
add(sfx, 41.4, noise(5.8, 1300, 7800) * 0.016 * rain_env, 0.6)
add(sfx, 41.4, noise(5.8, 180, 750) * 0.014 * rain_env, 0.0)

# Warm healing glow chime at hug (48.9s)
for idx, n in enumerate((76, 79, 84, 88)):
    bell(48.9 + idx * 0.08, n, amp=0.025, dec=1.5, pan=(-0.25 + idx * 0.16), buf=sfx)

# Subtle stereo reverb on both BGM & SFX
for buf in (bgm, sfx):
    for d, g in ((0.055, 0.11), (0.142, 0.09), (0.245, 0.07), (0.37, 0.045)):
        j = int(R * d)
        buf[j:] += buf[:-j, ::-1] * g

# Fade out tail smoothly (last 2.2s)
fade_len = int(2.2 * R)
fade_curve = np.linspace(1.0, 0.0, fade_len)[:, None]
bgm[-fade_len:] *= fade_curve
sfx[-fade_len:] *= fade_curve

# Save separated tracks (BGM only & SFX only)
bgm_out = np.tanh(bgm * 1.45)
sfx_out = np.tanh(sfx * 1.50)
wav_write(EP_DIR / "bgm.wav", R, np.int16(bgm_out * 30000))
wav_write(EP_DIR / "sfx.wav", R, np.int16(sfx_out * 30000))
print("Saved separated bgm.wav & sfx.wav")

# Mix Voice + Ducked BGM + SFX into mix_full.wav
vr, vdata = wav_read(EP_DIR / "voice.wav")
assert vr == R
vfloat = vdata.astype(np.float64) / 32768.0
if len(vfloat) < N:
    vfloat = np.pad(vfloat, ((0, N - len(vfloat)), (0, 0)))
else:
    vfloat = vfloat[:N]

# Smooth sidechain ducking envelope: lower BGM gently when narrator speaks, let it bloom in pauses & ending!
v_mono = np.abs(vfloat).mean(axis=1)
win = int(R * 0.25)
kernel = np.ones(win) / win
v_env = signal.fftconvolve(v_mono, kernel, mode="same")
duck = np.clip(1.0 - 0.56 * np.clip(v_env / 0.045, 0.0, 1.0), 0.42, 1.0)[:, None]

mix = vfloat * 0.92 + bgm_out * 0.34 * duck + sfx_out * 0.52
mix = np.tanh(mix * 1.18)
wav_write(EP_DIR / "mix_full.wav", R, np.int16(mix * 31000))
print(f"Saved mix_full.wav ({N/R:.3f}s)")
