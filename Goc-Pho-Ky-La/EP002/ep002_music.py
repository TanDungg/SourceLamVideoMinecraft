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
rng = np.random.default_rng(20262)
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


def piano(st, note, amp=0.055, dec=0.95, pan=0.0):
    t = clock(min(4.0, dec * 3.6 + 0.2))
    hz = 440.0 * 2.0 ** ((note - 69) / 12.0)
    w = 2.0 * pi * hz * t
    v = (
        0.74 * np.sin(w + 0.16 * np.exp(-t * 7.0) * np.sin(2.002 * w))
        + 0.20 * np.sin(2.001 * w) * np.exp(-3.4 * t)
        + 0.08 * np.sin(3.005 * w) * np.exp(-7.5 * t)
        + 0.04 * np.sin(4.012 * w) * np.exp(-12.0 * t)
    ) * env(t, 0.005, dec, 0.06)
    add(bgm, st, v * amp, pan)


def strings(st, note, amp=0.028, dur=2.3, pan=0.0):
    t = clock(dur + 0.8)
    hz = 440.0 * 2.0 ** ((note - 69) / 12.0)
    w = 2.0 * pi * hz * t + 0.013 * np.sin(2.0 * pi * 4.6 * t)
    v = 0.25 * sum(np.sin(w * f + f * 2.0) + 0.16 * np.sin(2.0 * w * f) for f in (0.996, 0.999, 1.0015, 1.004))
    e = np.clip(t / 0.48, 0.0, 1.0) * np.clip((t[-1] - t) / 0.65, 0.0, 1.0)
    add(bgm, st, v * amp * e, pan)


def bell(st, note, amp=0.030, dec=1.25, pan=0.0, buf=bgm):
    t = clock(dec * 3.0 + 0.2)
    hz = 440.0 * 2.0 ** ((note - 69) / 12.0)
    w = 2.0 * pi * hz * t
    v = (0.72 * np.sin(w) + 0.20 * np.sin(2.756 * w) * np.exp(-4.6 * t) + 0.08 * np.sin(5.404 * w) * np.exp(-9.0 * t)) * env(t, 0.002, dec, 0.08)
    add(buf, st, v * amp, pan)


def counter_tick_sfx(st, pitch=84, pan=0.0, amp=0.026):
    """Crisp magical voxel word-counter decrement blip."""
    bell(st, pitch, amp=amp, dec=0.16, pan=pan, buf=sfx)


def zero_mute_sfx(st):
    """Hollow dull mute thud when a speaker hits 0 words."""
    t = clock(0.55)
    drop = np.sin(2 * pi * (210 * np.exp(-t * 5.2)) * t) * env(t, 0.004, 0.14, 0.05) * 0.065
    hush = noise(0.45, 300, 1800) * env(clock(0.45), 0.02, 0.16, 0.05) * 0.022
    add(sfx, st, drop, 0.0)
    add(sfx, st, hush, 0.0)


def step_sfx(st, pan=0.0, amp=0.020):
    t = clock(0.14)
    thud = np.sin(2 * pi * 112 * t) * env(t, 0.002, 0.025, 0.01)
    grit = noise(0.14, 700, 3600) * env(t, 0.002, 0.020, 0.01) * 0.30
    add(sfx, st, (thud + grit) * amp, pan)


def door_creak_sfx(st):
    t = clock(0.65)
    freq = 280 + 110 * np.sin(2 * pi * 3.1 * t) + 75 * t
    phase = 2 * pi * np.cumsum(freq) / R
    v = (0.5 * np.sin(phase) + 0.25 * np.sin(2 * phase)) * env(t, 0.08, 0.26, 0.08) * 0.018
    add(sfx, st, v, -0.25)


# === 1. EMOTIONAL SCORE IN G MAJOR / E MINOR (~60s, 27 bars x 2.22s) ===
# Bars 0-4 (0..11.1s): Lively whimsical sunlit town G - D - Em - C - G
# Bars 5-9 (11.1..22.2s): Warm gentle Dad bakery & quiet dinner C - G - Am7 - D7 - Em
# Bars 10-12 (22.2..28.9s): Lonely hurt feelings C - Bm - Am7
# Bars 13-15 (28.9..35.5s): Quiet night hallway mystery & discovery Em - C - G
# Bars 16-22 (35.5..51.0s): Tear-jerker Alzheimer reveal & countdown D - Em - C - G - D - C - D7
# Bars 23-26 (51.0..59.9s): Warm golden peace ("Con yêu mẹ" -> 0) Gmaj7 - Cmaj7 - Gmaj9 - Gmaj9
chords = [
    (43, 50, 55, 59),  # 0 G
    (38, 50, 54, 57),  # 1 D
    (40, 47, 55, 59),  # 2 Em
    (36, 48, 55, 60),  # 3 C
    (43, 50, 55, 59),  # 4 G
    (36, 48, 55, 64),  # 5 Cmaj7 (Dad bakery)
    (43, 50, 59, 62),  # 6 G
    (45, 52, 55, 60),  # 7 Am7
    (38, 50, 54, 60),  # 8 D7 (Dinner 100->97)
    (40, 47, 55, 59),  # 9 Em
    (36, 48, 55, 60),  # 10 C (Boy hurt)
    (47, 54, 59, 62),  # 11 Bm
    (45, 52, 55, 60),  # 12 Am7
    (40, 47, 55, 62),  # 13 Em7 (Night hallway peek)
    (36, 48, 55, 64),  # 14 Cmaj7
    (43, 50, 59, 62),  # 15 G (Grandma room)
    (38, 50, 57, 62),  # 16 D
    (40, 47, 55, 64),  # 17 Em9
    (36, 48, 55, 64),  # 18 Cmaj7 (Alzheimer twist)
    (43, 50, 59, 62),  # 19 G
    (38, 50, 54, 62),  # 20 D
    (36, 48, 55, 64),  # 21 Cmaj7 (3..2..1..0)
    (38, 50, 57, 60),  # 22 D7
    (43, 50, 59, 66),  # 23 Gmaj7 (Golden peace)
    (36, 48, 55, 64),  # 24 Cmaj7
    (43, 50, 59, 62),  # 25 G (CTA)
    (43, 50, 55, 62),  # 26 G resolve
]

melody = [
    [(0.0, 79), (0.55, 83), (1.1, 86), (1.65, 83)],
    [(0.0, 81), (0.75, 78), (1.5, 74)],
    [(0.0, 76), (0.75, 79), (1.5, 83)],
    [(0.0, 79), (1.1, 76)],
    [(0.0, 74), (0.75, 79), (1.5, 83)],
    [(0.0, 76), (0.75, 79), (1.5, 84)],
    [(0.0, 83), (1.1, 79)],
    [(0.0, 76), (0.75, 79), (1.5, 81)],
    [(0.0, 78), (1.1, 74)],
    [(0.0, 76), (0.8, 74), (1.5, 71)],
    [(0.0, 72), (1.1, 76)],
    [(0.0, 74), (1.1, 71)],
    [(0.0, 72), (1.1, 69)],
    [(0.0, 71), (0.8, 74), (1.5, 76)],
    [(0.0, 79), (1.1, 76)],
    [(0.0, 74), (0.75, 79), (1.5, 83)],
    [(0.0, 81), (1.1, 78)],
    [(0.0, 79), (0.75, 83), (1.5, 86)],
    [(0.0, 84), (0.75, 83), (1.5, 79)],
    [(0.0, 83), (0.75, 79), (1.5, 74)],
    [(0.0, 78), (0.75, 81), (1.5, 86)],
    [(0.0, 84), (0.75, 83), (1.5, 79)],
    [(0.0, 81), (1.1, 78)],
    [(0.0, 83), (0.75, 86), (1.5, 91)],
    [(0.0, 88), (0.75, 86), (1.5, 83)],
    [(0.0, 79), (1.1, 83)],
    [(0.0, 79)],
]

BAR = DUR / len(chords)
for i, ch in enumerate(chords):
    st = i * BAR
    intensity = 0.78 if i < 5 else (0.85 if i < 10 else (0.72 if i < 15 else (1.08 if i < 23 else 1.15)))
    for j, n in enumerate(ch):
        strings(st + j * 0.04, n + (12 if j == 0 else 0), amp=(0.015 if i < 15 else 0.025) * intensity, dur=BAR * 1.06, pan=(-0.45 if j % 2 == 0 else 0.45))
    arp = [ch[0], ch[2], ch[3], ch[2]]
    for k, n in enumerate(arp):
        piano(st + k * (BAR / 4.0), n + (12 if k > 0 else 0), amp=(0.034 if k == 0 else 0.021) * intensity, dec=0.92, pan=(-0.22 if k % 2 == 0 else 0.22))
    for dt_m, mn in melody[i]:
        piano(st + dt_m, mn, amp=0.048 * intensity, dec=1.18, pan=-0.08)
        if i in (0, 5, 15, 18, 21, 23, 24, 26):
            bell(st + dt_m + 0.015, mn + 12, amp=0.014 * intensity, dec=1.35, pan=0.25)

# === 2. SEPARATED SFX LAYER ===
# Warm daytime sunlit town breeze (0..16.5s)
t_day = clock(16.5)
day_env = np.clip(t_day / 0.8, 0, 1) * np.clip((16.5 - t_day) / 1.0, 0, 1)
add(sfx, 0.0, noise(16.5, 220, 950) * 0.007 * day_env, -0.45)
add(sfx, 0.0, noise(16.5, 260, 1050) * 0.007 * day_env, 0.45)

# Market counter ticks (L01-L02) + mute thud when reaching 0 (around 8.1s)
for idx, ts in enumerate((1.6, 2.2, 2.9, 5.0, 5.6, 6.2, 6.8)):
    counter_tick_sfx(ts, pitch=86 - (idx % 4) * 2, pan=(-0.25 if idx % 2 else 0.25), amp=0.024)
zero_mute_sfx(8.15)

# Bakery warm welcome shop chime (12.2s)
bell(12.2, 86, amp=0.022, dec=0.8, pan=0.2, buf=sfx)
bell(12.42, 91, amp=0.020, dec=0.9, pan=0.25, buf=sfx)

# Dinner ceramic bowl clink (19.6s) + Dad's 3 words "Ăn đi con" (100 -> 99 -> 98 -> 97!)
bell(19.6, 95, amp=0.012, dec=0.14, pan=-0.1, buf=sfx)
for idx, ts in enumerate((21.45, 21.82, 22.18)):
    counter_tick_sfx(ts, pitch=88 - idx * 2, pan=0.15, amp=0.028)

# Boy footsteps walking to hallway (29.2..31.8s) + soft wooden door creak (32.4s)
for s in np.arange(29.2, 31.8, 0.50):
    step_sfx(s, pan=(-0.15 if int(s * 2) % 2 else 0.15), amp=0.019)
door_creak_sfx(32.4)

# Dad gently speaking to Grandma — soft rhythmic golden counter ticks (36.5..46.8s)
for idx, ts in enumerate(np.arange(36.6, 46.8, 1.35)):
    counter_tick_sfx(ts, pitch=84 + (idx % 3), pan=0.12, amp=0.018)

# Final 3 words ("Con yêu mẹ": 3 -> 2 -> 1 -> 0!) + warm radiant golden chord!
counter_tick_sfx(49.55, pitch=83, pan=0.0, amp=0.028)
counter_tick_sfx(50.00, pitch=86, pan=0.0, amp=0.028)
counter_tick_sfx(50.45, pitch=91, pan=0.0, amp=0.032)
for idx, n in enumerate((79, 83, 86, 91, 95)):
    bell(50.85 + idx * 0.12, n, amp=0.022, dec=2.2, pan=(-0.3 + idx * 0.15), buf=sfx)

# Stereo reverb & tail fade
for buf in (bgm, sfx):
    for d, g in ((0.055, 0.11), (0.142, 0.09), (0.245, 0.07), (0.37, 0.045)):
        j = int(R * d)
        buf[j:] += buf[:-j, ::-1] * g

fade_len = int(2.2 * R)
fade_curve = np.linspace(1.0, 0.0, fade_len)[:, None]
bgm[-fade_len:] *= fade_curve
sfx[-fade_len:] *= fade_curve

bgm_out = np.tanh(bgm * 1.45)
sfx_out = np.tanh(sfx * 1.50)
wav_write(EP_DIR / "bgm.wav", R, np.int16(bgm_out * 30000))
wav_write(EP_DIR / "sfx.wav", R, np.int16(sfx_out * 30000))
print("Saved separated bgm.wav & sfx.wav")

vr, vdata = wav_read(EP_DIR / "voice.wav")
assert vr == R
vfloat = vdata.astype(np.float64) / 32768.0
if len(vfloat) < N:
    vfloat = np.pad(vfloat, ((0, N - len(vfloat)), (0, 0)))
else:
    vfloat = vfloat[:N]

v_mono = np.abs(vfloat).mean(axis=1)
win = int(R * 0.25)
kernel = np.ones(win) / win
v_env = signal.fftconvolve(v_mono, kernel, mode="same")
duck = np.clip(1.0 - 0.56 * np.clip(v_env / 0.045, 0.0, 1.0), 0.42, 1.0)[:, None]

mix = vfloat * 0.92 + bgm_out * 0.34 * duck + sfx_out * 0.52
mix = np.tanh(mix * 1.18)
wav_write(EP_DIR / "mix_full.wav", R, np.int16(mix * 31000))
print(f"Saved mix_full.wav ({N/R:.3f}s)")
