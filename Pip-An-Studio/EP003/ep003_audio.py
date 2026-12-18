import numpy as np
from pathlib import Path
from scipy import signal
from scipy.io.wavfile import write

EP_DIR = Path(__file__).resolve().parent
R = 48000
DUR = 42.0
N = int(R * DUR)
song = np.zeros((N, 2), dtype=np.float64)
fx = np.zeros((N, 2), dtype=np.float64)
rng = np.random.default_rng(3031)
pi = np.pi


def clock(d):
    return np.arange(max(1, int(R * d))) / R


def add(st, v, pan=0.0, a=fx):
    i = round(st * R)
    n = min(len(v), N - i)
    if n < 2:
        return
    if i < 0:
        v = v[-i:]
        n += i
        i = 0
    a[i : i + n, 0] += v[:n] * (1 - pan) ** 0.5
    a[i : i + n, 1] += v[:n] * (1 + pan) ** 0.5


def env(t, att, dec, fall=0.02):
    return (1 - np.exp(-t / max(1e-4, att))) * np.exp(-t / max(1e-4, dec)) * np.minimum(1, (t[-1] - t) / max(1e-4, fall))


def tone(st, note, amp=0.05, d=0.45, kind=0, pan=0.0):
    t = clock(d * 4 + 0.15)
    hz = 440 * 2 ** ((note - 69) / 12)
    w = 2 * pi * hz * t
    if kind == 0:
        v = (0.78 * np.sin(w + 0.30 * np.exp(-t * 6) * np.sin(w * 2.004)) + 0.19 * np.sin(2.002 * w) * np.exp(-4 * t) + 0.09 * np.sin(3.018 * w) * np.exp(-9 * t)) * env(t, 0.004, d)
    elif kind == 1:
        v = (np.sin(w) + 0.42 * np.sin(w * 2.002) * np.exp(-t * 8) + 0.28 * np.sin(w * 3.008) * np.exp(-t * 11)) * env(t, 0.002, d)
    elif kind == 2:
        w = w + 0.015 * np.sin(28 * t)
        v = 0.28 * sum(np.sin(w * f + f * 3) + 0.22 * np.sin(w * 2 * f) for f in (0.995, 0.999, 1.002, 1.004)) * env(t, 0.19, d, 0.34)
    elif kind == 3:
        v = (np.sin(w + 0.017 * np.sin(30 * t)) + 0.12 * np.sin(2 * w) + 0.08 * np.sin(3 * w)) * env(t, 0.038, d, 0.13)
    else:
        v = (np.sin(w) * 0.74 + np.sin(2.68 * w) * 0.19 * np.exp(-5 * t) + np.sin(4.988 * w) * 0.07 * np.exp(-9 * t)) * env(t, 0.0018, d)
    add(st, v * amp, pan, song)


def noise(d, lo, hi):
    a = signal.sosfilt(signal.butter(2, [lo, hi], btype="bandpass", fs=R, output="sos"), rng.normal(size=max(16, int(R * d))))
    return a / (a.std() + 1e-7)


def yip(st, hz=560, d=0.18, amp=0.16, pan=0.08):
    """Canonical Pip happy puppy bark."""
    t = clock(d)
    q = t / d
    f = hz * (0.78 + 0.44 * np.sin(q * pi * 1.28) + 0.015 * np.sin(t * 155) + 0.012 * rng.normal(size=len(t)))
    w = 2 * pi * np.cumsum(f) / R
    a = sum(np.sin(w * h + 0.27 * h) * (0.19 / h + 0.26 * np.exp(-((h * hz - 1100) / 480) ** 2)) for h in range(1, 13))
    v = np.tanh(1.65 * a + noise(d, 220, 2600) * 0.14) * env(t, 0.012, d * 0.48, 0.06)
    add(st, v * amp, pan)


def fox_whimper(st, hz=840, d=0.34, amp=0.09, pan=0.35):
    """Shy little baby fox kit whimper/chirp."""
    t = clock(d)
    q = t / d
    f = hz * (1.05 - 0.26 * q + 0.05 * np.sin(q * pi * 3.0))
    w = 2 * pi * np.cumsum(f) / R
    v = (0.65 * np.sin(w) + 0.25 * np.sin(2 * w) + 0.10 * np.sin(3 * w)) * env(t, 0.04, d * 0.55, 0.08)
    add(st, v * amp, pan)


def fox_happy_chirp(st, pan=0.25):
    for j, h in enumerate((920, 1140)):
        t = clock(0.14)
        f = h * (0.85 + 0.35 * (t / 0.14))
        w = 2 * pi * np.cumsum(f) / R
        add(st + j * 0.16, (0.7 * np.sin(w) + 0.25 * np.sin(2 * w)) * env(t, 0.01, 0.06, 0.03) * 0.08, pan)


def mew(st, pan=-0.25):
    t = clock(0.26)
    f = 980 * (0.9 + 0.22 * np.sin(pi * t / 0.26) - 0.15 * (t / 0.26))
    w = 2 * pi * np.cumsum(f) / R
    add(st, (0.62 * np.sin(w) + 0.28 * np.sin(2 * w)) * env(t, 0.025, 0.11, 0.05) * 0.065, pan)


def step(st, pan=0.0, amp=0.045, leaves=True):
    t = clock(0.14)
    th = np.sin(2 * pi * 145 * t) * env(t, 0.002, 0.026, 0.01) * amp
    add(st, th, pan)
    if leaves:
        cr = noise(0.14, 1800, 7200) * env(t, 0.004, 0.035, 0.02) * amp * 0.55
        add(st, cr, pan)


def munch(st, pan=0.15):
    for j in range(3):
        t = clock(0.08)
        cr = noise(0.08, 1400, 6200) * env(t, 0.002, 0.018, 0.01) * 0.042
        add(st + j * 0.14, cr, pan)


def bird(st, hz, pan):
    for j in range(3):
        t = clock(0.13)
        w = 2 * pi * hz * (t + 0.36 * t * t / 0.13) * (0.96 ** j)
        add(st + j * 0.17, 0.012 * np.sin(w) * np.sin(pi * t / 0.13) ** 2, pan)


# === 1. WARM AUTUMN HEALING SCORE (42.0s = 21 bars x 2.0s in F Major) ===
# Bars 0-3 (0..8s): Cheerful autumn park & bakery cart F - C - Dm - Bb
# Bars 4-8 (8..18s): Curious discovery & shy hungry fox kit F - Gm - Am - Bb - Gm
# Bars 9-13 (18..28s): Tender choice — Pip shares his last biscuit! Dm - Bb - F - C - Bb
# Bars 14-20 (28..42s): Joyful friendship & Baker's surprise feast! F - C - Dm - Bb - F - C - Fmaj9
ch = [
    (41, 48, 53, 57),  # 0 F
    (36, 48, 55, 60),  # 1 C
    (38, 50, 53, 57),  # 2 Dm
    (34, 46, 53, 58),  # 3 Bb
    (41, 48, 53, 57),  # 4 F
    (43, 50, 55, 58),  # 5 Gm (Rustle in leaves)
    (45, 52, 57, 60),  # 6 Am (Shy fox kit)
    (34, 46, 53, 57),  # 7 Bbmaj7
    (43, 50, 55, 58),  # 8 Gm
    (38, 50, 53, 57),  # 9 Dm (Pip hesitates)
    (34, 46, 53, 57),  # 10 Bbmaj7
    (41, 48, 57, 60),  # 11 F (Nudges biscuit gently!)
    (36, 48, 55, 60),  # 12 C
    (34, 46, 53, 57),  # 13 Bbmaj7
    (41, 48, 57, 64),  # 14 Fmaj7 (Fox happily munches!)
    (36, 48, 55, 60),  # 15 C
    (38, 50, 57, 60),  # 16 Dm7
    (34, 46, 53, 57),  # 17 Bbmaj7 (Baker brings full tray!)
    (41, 48, 57, 64),  # 18 Fmaj7
    (36, 48, 55, 62),  # 19 C9
    (41, 48, 53, 60),  # 20 F resolve
]

mel = [
    [(0.0, 77), (0.5, 81), (1.0, 84), (1.5, 81)],
    [(0.0, 79), (0.5, 76), (1.0, 79)],
    [(0.0, 77), (0.5, 74), (1.0, 77), (1.5, 81)],
    [(0.0, 79), (1.0, 74)],
    [(0.0, 77), (0.6, 81), (1.2, 84)],
    [(0.0, 82), (0.7, 79), (1.4, 74)],
    [(0.0, 76), (0.8, 79), (1.5, 76)],
    [(0.0, 74), (1.0, 77)],
    [(0.0, 79), (1.0, 74)],
    [(0.0, 77), (0.8, 74), (1.5, 72)],
    [(0.0, 74), (0.8, 77), (1.5, 81)],
    [(0.0, 84), (0.7, 81), (1.4, 77)],
    [(0.0, 79), (1.0, 76)],
    [(0.0, 74), (0.7, 77), (1.4, 81)],
    [(0.0, 84), (0.5, 86), (1.0, 89), (1.5, 84)],
    [(0.0, 81), (0.5, 79), (1.0, 84)],
    [(0.0, 86), (0.7, 84), (1.4, 81)],
    [(0.0, 82), (0.5, 84), (1.0, 86), (1.5, 81)],
    [(0.0, 84), (0.6, 81), (1.3, 89)],
    [(0.0, 86), (1.0, 84)],
    [(0.0, 81), (0.4, 84), (0.8, 89)],
]

for i, c in enumerate(ch):
    st = i * 2.0
    quiet = 6 <= i <= 10
    for j, k in enumerate(c):
        tone(st + 0.03 * j, k, (0.022 if j else 0.040) * (0.75 if quiet else 1.0), 0.92, 2, (-1) ** j * 0.45)
    for j, k in enumerate([c[0], c[2], c[1], c[3]]):
        if quiet and j in (1, 3):
            continue
        tone(st + j * 0.5, k, 0.055 if j == 0 else 0.032, 0.30, 1, (-1) ** j * 0.22)
    for dt_m, k in mel[i]:
        tone(st + dt_m, k, 0.054 if not quiet else 0.044, 0.42, 0, -0.08)
        tone(st + dt_m + 0.015, k - 12, 0.025, 0.38, 3, 0.18)
        if i in (0, 3, 11, 14, 17, 18, 20):
            tone(st + dt_m + 0.03, k + 12, 0.018, 0.50, 4, 0.28)

# Sparkle chord when Baker shares the big tray (35.2s)
for j, n in enumerate((77, 81, 84, 89, 93)):
    tone(35.2 + j * 0.07, n, 0.028, 0.85, 4, -0.25 + j * 0.12)

# === 2. SEPARATED AUTUMN PARK FOLEY & ANIMAL SFX ===
# Gentle autumn breeze through maple leaves
t_all = clock(DUR)
for sgn in (-1, 1):
    add(0.0, noise(DUR, 240, 1100) * 0.0045 * (0.8 + 0.2 * np.sin(t_all * 0.9)), sgn * 0.75)
bird(1.2, 2450, 0.55)
bird(36.8, 2650, -0.45)

# Bakery bell & happy Pip receiving golden biscuit (0..8s)
tone(2.2, 91, 0.025, 0.45, 4, 0.3)
tone(2.42, 96, 0.022, 0.55, 4, 0.35)
yip(4.5, 580, 0.17, 0.16, -0.1)
yip(4.85, 640, 0.14, 0.13, -0.05)
mew(6.1, -0.3)

# Walking down leafy park path (7.0..12.8s)
for idx, ts in enumerate(np.arange(7.0, 12.6, 0.36)):
    step(ts, pan=(-0.18 if idx % 2 else 0.18), amp=0.038, leaves=True)

# Rustling leaves + shy baby fox kit whimper (13.2..17.5s)
add(13.2, noise(0.55, 1600, 6800) * env(clock(0.55), 0.04, 0.18, 0.08) * 0.035, 0.35)
fox_whimper(14.0, 860, 0.36, 0.095, 0.35)
fox_whimper(16.6, 820, 0.32, 0.085, 0.35)

# Pip steps gently and nudges golden biscuit across leaves (22.0..26.5s)
for idx, ts in enumerate((22.2, 22.7, 23.2)):
    step(ts, pan=-0.1, amp=0.030, leaves=True)
add(24.2, noise(0.35, 900, 4200) * env(clock(0.35), 0.02, 0.12, 0.06) * 0.032, 0.12) # biscuit sliding softly
yip(26.2, 540, 0.15, 0.11, -0.15) # gentle encouraging bark!

# Fox kit cautiously sniffs, munches biscuit & chirps happily! (28.5..34.5s)
munch(29.2, 0.25)
fox_happy_chirp(31.2, 0.22)
yip(32.8, 610, 0.16, 0.15, -0.12)
mew(33.6, -0.25)

# Baker walks over & sets tray down, everyone munches happily! (35.0..40.5s)
for idx, ts in enumerate((34.6, 35.1, 35.6)):
    step(ts, pan=0.3, amp=0.040, leaves=True)
munch(37.4, 0.0)
munch(38.8, 0.2)
fox_happy_chirp(39.4, 0.18)

# Warm stereo reverb on both layers
for a in (fx, song):
    for d, g in ((0.052, 0.095), (0.138, 0.085), (0.232, 0.075), (0.34, 0.048)):
        j = int(R * d)
        a[j:] += a[:-j, ::-1] * g

fade = np.minimum(1.0, np.arange(N)[::-1] / (1.1 * R))[:, None]
song *= fade
fx *= fade

bgm_out = np.tanh(song * 1.45)
sfx_out = np.tanh(fx * 1.45)
write(EP_DIR / "bgm.wav", R, np.int16(bgm_out * 31000))
write(EP_DIR / "sfx.wav", R, np.int16(sfx_out * 31000))

mix = np.tanh((song + fx) * 1.45)
write(EP_DIR / "mix.wav", R, np.int16(mix * 31500))
print(f"Saved EP003 separated bgm.wav, sfx.wav & mix.wav ({DUR:.1f}s)")
