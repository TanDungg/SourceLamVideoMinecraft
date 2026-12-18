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
rng = np.random.default_rng(4041)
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
        v = (0.78 * np.sin(w + 0.28 * np.exp(-t * 6) * np.sin(w * 2.004)) + 0.19 * np.sin(2.002 * w) * np.exp(-4 * t) + 0.08 * np.sin(3.015 * w) * np.exp(-9 * t)) * env(t, 0.004, d)
    elif kind == 1:
        v = (np.sin(w) + 0.40 * np.sin(w * 2.002) * np.exp(-t * 8) + 0.25 * np.sin(w * 3.008) * np.exp(-t * 11)) * env(t, 0.002, d)
    elif kind == 2:
        w = w + 0.015 * np.sin(27 * t)
        v = 0.28 * sum(np.sin(w * f + f * 3) + 0.22 * np.sin(w * 2 * f) for f in (0.995, 0.999, 1.002, 1.004)) * env(t, 0.19, d, 0.34)
    elif kind == 3:
        v = (np.sin(w + 0.017 * np.sin(30 * t)) + 0.12 * np.sin(2 * w) + 0.08 * np.sin(3 * w)) * env(t, 0.038, d, 0.13)
    else:
        v = (np.sin(w) * 0.74 + np.sin(2.68 * w) * 0.19 * np.exp(-5 * t) + np.sin(4.988 * w) * 0.07 * np.exp(-9 * t)) * env(t, 0.0018, d)
    add(st, v * amp, pan, song)


def noise(d, lo, hi):
    a = signal.sosfilt(signal.butter(2, [lo, hi], btype="bandpass", fs=R, output="sos"), rng.normal(size=max(16, int(R * d))))
    return a / (a.std() + 1e-7)


def yip(st, hz=565, d=0.18, amp=0.16, pan=0.0):
    t = clock(d)
    q = t / d
    f = hz * (0.78 + 0.44 * np.sin(q * pi * 1.28) + 0.015 * np.sin(t * 155) + 0.012 * rng.normal(size=len(t)))
    w = 2 * pi * np.cumsum(f) / R
    a = sum(np.sin(w * h + 0.27 * h) * (0.19 / h + 0.26 * np.exp(-((h * hz - 1100) / 480) ** 2)) for h in range(1, 13))
    v = np.tanh(1.65 * a + noise(d, 220, 2600) * 0.14) * env(t, 0.012, d * 0.48, 0.06)
    add(st, v * amp, pan)


def bunny_squeak(st, hz=1320, pan=0.30, amp=0.065):
    t = clock(0.16)
    f = hz * (0.92 + 0.26 * np.sin(pi * t / 0.16))
    w = 2 * pi * np.cumsum(f) / R
    add(st, (0.75 * np.sin(w) + 0.2 * np.sin(2 * w)) * env(t, 0.015, 0.07, 0.04) * amp, pan)


def snow_step(st, pan=0.0, amp=0.042):
    t = clock(0.16)
    crunch = noise(0.16, 1100, 5800) * env(t, 0.008, 0.042, 0.02) * amp
    thud = np.sin(2 * pi * 125 * t) * env(t, 0.003, 0.025, 0.01) * amp * 0.6
    add(st, crunch + thud, pan)


def wood_plank_set(st):
    t = clock(0.32)
    thud = np.sin(2 * pi * (135 * np.exp(-t * 6.5)) * t) * env(t, 0.003, 0.075, 0.03) * 0.14
    knock = noise(0.20, 400, 2400) * env(clock(0.20), 0.002, 0.035, 0.02) * 0.06
    add(st, thud, 0.0)
    add(st, knock, 0.0)


def wood_hop(st, pan=0.0):
    t = clock(0.09)
    v = (np.sin(2 * pi * 260 * t) * 0.55 + noise(0.09, 600, 2800) * 0.45) * env(t, 0.002, 0.018, 0.01) * 0.038
    add(st, v, pan)


# === 1. MAGICAL WINTER WONDERLAND SCORE (42.0s = 21 bars x 2.0s in Eb Major / C Minor) ===
# Bars 0-3 (0..8s): Sparkling snowfall & snowman building Eb - Bb - Cm - Ab
# Bars 4-8 (8..18s): Stranded baby bunny on icy creek boulder Cm - Ab - Fm - Bb - Cm
# Bars 9-13 (18..28s): Teamwork! An & Mia lay the wooden plank bridge! Ab - Eb - Fm - Bb - Eb
# Bars 14-20 (28..42s): Tiny hops across bridge -> Mother Bunny reunion & sunset snow glow! Ab - Bb - Cm - Ab - Eb - Bb - Ebmaj9
ch = [
    (39, 46, 51, 55),  # 0 Eb
    (34, 46, 53, 58),  # 1 Bb
    (36, 48, 51, 55),  # 2 Cm
    (44, 51, 56, 60),  # 3 Ab
    (36, 48, 51, 55),  # 4 Cm (Baby bunny squeak)
    (44, 51, 56, 60),  # 5 Ab
    (41, 48, 53, 56),  # 6 Fm (Cold icy stream)
    (34, 46, 53, 56),  # 7 Bb7
    (36, 48, 51, 55),  # 8 Cm
    (44, 51, 56, 60),  # 9 Ab (Pip spots plank & tugs An!)
    (39, 46, 55, 58),  # 10 Eb
    (41, 48, 56, 60),  # 11 Fm7 (An & Mia carry plank)
    (34, 46, 53, 58),  # 12 Bb (Bridge laid down!)
    (39, 46, 55, 58),  # 13 Eb
    (44, 51, 56, 63),  # 14 Abmaj7 (Baby bunny hops across!)
    (34, 46, 53, 58),  # 15 Bb
    (36, 48, 55, 60),  # 16 Cm7 (Reunion nuzzle!)
    (44, 51, 56, 63),  # 17 Abmaj7
    (39, 46, 55, 62),  # 18 Ebmaj7
    (34, 46, 53, 58),  # 19 Bb
    (39, 46, 51, 58),  # 20 Eb resolve
]

mel = [
    [(0.0, 75), (0.5, 79), (1.0, 82), (1.5, 79)],
    [(0.0, 77), (0.5, 74), (1.0, 77)],
    [(0.0, 75), (0.5, 72), (1.0, 75), (1.5, 79)],
    [(0.0, 80), (1.0, 75)],
    [(0.0, 79), (0.7, 75), (1.4, 72)],
    [(0.0, 75), (0.8, 72), (1.5, 75)],
    [(0.0, 77), (0.8, 75), (1.5, 72)],
    [(0.0, 74), (1.0, 70)],
    [(0.0, 72), (1.0, 75)],
    [(0.0, 75), (0.5, 79), (1.0, 80), (1.5, 79)],
    [(0.0, 79), (0.5, 82), (1.0, 87)],
    [(0.0, 84), (0.5, 82), (1.0, 80), (1.5, 77)],
    [(0.0, 79), (0.6, 82), (1.3, 86)],
    [(0.0, 87), (1.0, 82)],
    [(0.0, 84), (0.5, 87), (1.0, 89), (1.5, 87)],
    [(0.0, 86), (0.7, 82), (1.4, 86)],
    [(0.0, 87), (0.6, 84), (1.3, 79)],
    [(0.0, 84), (0.5, 86), (1.0, 87), (1.5, 82)],
    [(0.0, 87), (0.7, 84), (1.4, 82)],
    [(0.0, 82), (1.0, 77)],
    [(0.0, 79), (0.45, 82), (0.9, 87)],
]

for i, c in enumerate(ch):
    st = i * 2.0
    tense = 4 <= i <= 8
    for j, k in enumerate(c):
        tone(st + 0.03 * j, k, (0.022 if j else 0.038) * (0.8 if tense else 1.0), 0.92, 2, (-1) ** j * 0.45)
    for j, k in enumerate([c[0], c[2], c[1], c[3]]):
        if tense and j in (1, 3):
            continue
        tone(st + j * 0.5, k, 0.052 if j == 0 else 0.030, 0.30, 1, (-1) ** j * 0.22)
    for dt_m, k in mel[i]:
        tone(st + dt_m, k, 0.052 if not tense else 0.042, 0.42, 0, -0.08)
        tone(st + dt_m + 0.015, k - 12, 0.024, 0.38, 3, 0.18)
        # Sparkling winter celesta/glockenspiel!
        if i in (0, 2, 10, 13, 14, 16, 18, 20):
            tone(st + dt_m + 0.025, k + 12, 0.020, 0.55, 4, 0.30)

# Warm reunion bell cascade (32.8s)
for j, n in enumerate((75, 79, 82, 87, 91)):
    tone(32.8 + j * 0.075, n, 0.028, 0.90, 4, -0.25 + j * 0.12)

# === 2. SEPARATED WINTER SNOW & CREEK FOLEY ===
# Sparkling cold rushing winter stream & crisp soft snow wind
t_all = clock(DUR)
for sgn in (-1, 1):
    add(0.0, noise(DUR, 350, 1800) * 0.0055 * (0.82 + 0.18 * np.sin(t_all * 2.4)), sgn * 0.65)
    add(0.0, noise(DUR, 2400, 7500) * 0.0022, sgn * 0.80)

# Playful snowman building & happy Pip barks (0..8s)
for idx, ts in enumerate((1.5, 2.3, 3.6, 4.4)):
    snow_step(ts, pan=(-0.25 if idx % 2 else 0.25), amp=0.036)
yip(5.4, 590, 0.17, 0.15, -0.15)
yip(5.78, 650, 0.14, 0.12, -0.10)

# Stranded Baby Bunny squeaks from snowy rock in creek (9.4..17.5s)
bunny_squeak(9.5, 1340, 0.28, 0.072)
bunny_squeak(11.8, 1280, 0.28, 0.068)
bunny_squeak(15.2, 1380, 0.32, 0.070)
yip(13.2, 520, 0.16, 0.13, -0.22)

# Pip alerts An & Mia, footsteps carrying plank (18.5..25.8s)
yip(18.8, 620, 0.16, 0.15, -0.15)
yip(19.15, 670, 0.14, 0.14, -0.10)
for idx, ts in enumerate(np.arange(20.6, 25.4, 0.42)):
    snow_step(ts, pan=(-0.2 if idx % 2 else 0.2), amp=0.044)
wood_plank_set(26.2) # Sturdy thud as bridge settles across icy creek!

# Pip encourages bunny + tiny rhythmic wooden bridge hops! (27.8..32.6s)
yip(27.9, 575, 0.15, 0.13, -0.18)
for idx, ts in enumerate((29.0, 29.55, 30.10, 30.65, 31.20, 31.75)):
    wood_hop(ts, pan=(-0.25 + idx * 0.10))

# Happy Mother + Baby bunny reunion squeaks & Pip celebratory bark! (33.0..38.5s)
bunny_squeak(33.1, 1460, 0.30, 0.075)
bunny_squeak(33.5, 1180, 0.34, 0.065)
yip(35.2, 600, 0.18, 0.16, -0.10)
yip(35.6, 665, 0.15, 0.13, -0.05)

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
print(f"Saved EP004 separated bgm.wav, sfx.wav & mix.wav ({DUR:.1f}s)")
