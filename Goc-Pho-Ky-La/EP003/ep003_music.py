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
rng = np.random.default_rng(20263)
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


def piano(st, note, amp=0.052, dec=0.95, pan=0.0):
    t = clock(min(4.0, dec * 3.6 + 0.2))
    hz = 440.0 * 2.0 ** ((note - 69) / 12.0)
    w = 2.0 * pi * hz * t
    v = (
        0.74 * np.sin(w + 0.17 * np.exp(-t * 7.0) * np.sin(2.002 * w))
        + 0.20 * np.sin(2.001 * w) * np.exp(-3.4 * t)
        + 0.08 * np.sin(3.005 * w) * np.exp(-7.5 * t)
        + 0.04 * np.sin(4.012 * w) * np.exp(-12.0 * t)
    ) * env(t, 0.005, dec, 0.06)
    add(bgm, st, v * amp, pan)


def strings(st, note, amp=0.028, dur=2.3, pan=0.0):
    t = clock(dur + 0.8)
    hz = 440.0 * 2.0 ** ((note - 69) / 12.0)
    w = 2.0 * pi * hz * t + 0.015 * np.sin(2.0 * pi * 4.5 * t)
    v = 0.25 * sum(np.sin(w * f + f * 2.0) + 0.16 * np.sin(2.0 * w * f) for f in (0.996, 0.999, 1.0015, 1.004))
    e = np.clip(t / 0.50, 0.0, 1.0) * np.clip((t[-1] - t) / 0.65, 0.0, 1.0)
    add(bgm, st, v * amp * e, pan)


def bell(st, note, amp=0.032, dec=1.35, pan=0.0, buf=bgm):
    t = clock(dec * 3.2 + 0.2)
    hz = 440.0 * 2.0 ** ((note - 69) / 12.0)
    w = 2.0 * pi * hz * t
    v = (0.72 * np.sin(w) + 0.20 * np.sin(2.756 * w) * np.exp(-4.5 * t) + 0.08 * np.sin(5.404 * w) * np.exp(-9.0 * t)) * env(t, 0.002, dec, 0.08)
    add(buf, st, v * amp, pan)


def tower_bell_toll(st, amp=0.055):
    """Deep resonant gothic clock tower 9:00 bronze bell."""
    t = clock(2.6)
    f0 = 146.83  # D3
    v = (
        0.55 * np.sin(2 * pi * f0 * t)
        + 0.30 * np.sin(2 * pi * f0 * 2.003 * t) * np.exp(-1.1 * t)
        + 0.18 * np.sin(2 * pi * f0 * 2.40 * t) * np.exp(-1.8 * t)
        + 0.10 * np.sin(2 * pi * f0 * 3.01 * t) * np.exp(-2.8 * t)
    ) * env(t, 0.006, 0.95, 0.15)
    add(sfx, st, v * amp, 0.0)


def heavy_step_sfx(st, pan=0.0, amp=0.042):
    """Heavy slow mysterious boot step on wet stone."""
    t = clock(0.24)
    thud = np.sin(2 * pi * (78 * np.exp(-t * 5.0)) * t) * env(t, 0.003, 0.055, 0.02)
    grit = noise(0.24, 350, 1900) * env(t, 0.003, 0.040, 0.02) * 0.28
    add(sfx, st, (thud + grit) * amp, pan)


def latch_click_sfx(st, pan=0.0, amp=0.032):
    """Wooden door bolt / shutter lock click."""
    t = clock(0.11)
    v = (np.sin(2 * pi * 620 * t) * 0.4 + noise(0.11, 900, 4200) * 0.6) * env(t, 0.001, 0.018, 0.01)
    add(sfx, st, v * amp, pan)


def heartbeat_sfx(st, amp=0.048):
    """Subtle tense double-thump heartbeat."""
    for dt_h, a in ((0.0, 1.0), (0.20, 0.72)):
        t = clock(0.18)
        v = np.sin(2 * pi * (58 * np.exp(-t * 6.0)) * t) * env(t, 0.004, 0.045, 0.02) * amp * a
        add(sfx, st + dt_h, v, 0.0)


def door_creak_sfx(st):
    t = clock(0.75)
    freq = 250 + 95 * np.sin(2 * pi * 2.8 * t) + 60 * t
    phase = 2 * pi * np.cumsum(freq) / R
    v = (0.5 * np.sin(phase) + 0.25 * np.sin(2 * phase)) * env(t, 0.08, 0.30, 0.08) * 0.020
    add(sfx, st, v, -0.3)


# === 1. MYSTERY -> HEARTWARMING SCORE IN D MINOR -> F MAJOR (~59.7s, 27 bars) ===
# Bars 0-5 (0..13.2s): Eerie twilight mystery Dm - Bb - Gm - A7 - Dm - Gm
# Bars 6-14 (13.2..33.2s): Rising suspense at 9:00 + dark silhouette Dm - C - Bb - A7 - Dm - Gm - Bb - A7 - Dm
# Bars 15-22 (33.2..50.8s): Heartwarming guardian reveal (modulates to warm F major!) Bbmaj7 - C - Am7 - Dm - Bbmaj7 - C - Fmaj7 - C
# Bars 23-26 (50.8..59.7s): Wise gentle reflection & CTA Bbmaj7 - C - Fmaj9 - Fmaj9
chords = [
    (38, 45, 50, 53),  # 0 Dm (Hook 9:00)
    (34, 46, 50, 53),  # 1 Bb
    (43, 50, 55, 58),  # 2 Gm
    (33, 45, 52, 55),  # 3 A7
    (38, 45, 50, 53),  # 4 Dm (Town lockdown)
    (43, 50, 55, 58),  # 5 Gm
    (38, 45, 50, 53),  # 6 Dm (Forgotten backpack)
    (36, 48, 52, 55),  # 7 C
    (34, 46, 50, 57),  # 8 Bbmaj7 (9:00 tolls!)
    (33, 45, 52, 55),  # 9 A7
    (38, 45, 50, 53),  # 10 Dm (Shadow approaches)
    (43, 50, 55, 58),  # 11 Gm
    (34, 46, 50, 53),  # 12 Bb (Tense reach)
    (33, 45, 52, 55),  # 13 A7
    (38, 45, 50, 53),  # 14 Dm (Peak tension)
    (34, 46, 53, 57),  # 15 Bbmaj7 (Twist! Picks up backpack)
    (36, 48, 55, 60),  # 16 C
    (45, 52, 57, 60),  # 17 Am7
    (38, 50, 53, 57),  # 18 Dm (Lantern lights kindly face!)
    (34, 46, 53, 62),  # 19 Bbmaj9
    (36, 48, 55, 60),  # 20 C
    (41, 48, 57, 64),  # 21 Fmaj7 (Old watchman latches door)
    (36, 48, 55, 60),  # 22 C
    (34, 46, 53, 57),  # 23 Bbmaj7 (Walks away warmly)
    (36, 48, 55, 60),  # 24 C
    (41, 48, 57, 64),  # 25 Fmaj7 (CTA)
    (41, 48, 57, 62),  # 26 Fmaj9 resolve
]

melody = [
    [(0.0, 74), (1.1, 77)],
    [(0.0, 76), (1.1, 74)],
    [(0.0, 70), (0.8, 74), (1.5, 79)],
    [(0.0, 76), (1.1, 73)],
    [(0.0, 74), (1.1, 69)],
    [(0.0, 70), (1.1, 74)],
    [(0.0, 74), (0.8, 77), (1.5, 76)],
    [(0.0, 72), (1.1, 76)],
    [(0.0, 77), (1.1, 74)],
    [(0.0, 73), (1.1, 69)],
    [(0.0, 74)],
    [(0.0, 70), (1.1, 67)],
    [(0.0, 69), (1.1, 70)],
    [(0.0, 73)],
    [(0.0, 74)],
    [(0.0, 77), (0.7, 81), (1.4, 84)],   # Warm reveal!
    [(0.0, 82), (0.75, 81), (1.5, 79)],
    [(0.0, 81), (0.75, 79), (1.5, 76)],
    [(0.0, 77), (0.75, 81), (1.5, 86)],
    [(0.0, 84), (0.75, 81), (1.5, 77)],
    [(0.0, 79), (0.75, 81), (1.5, 84)],
    [(0.0, 86), (0.75, 84), (1.5, 81)],
    [(0.0, 79), (1.1, 76)],
    [(0.0, 77), (0.75, 81), (1.5, 84)],
    [(0.0, 81), (1.1, 79)],
    [(0.0, 77), (1.1, 81)],
    [(0.0, 77)],
]

BAR = DUR / len(chords)
for i, ch in enumerate(chords):
    st = i * BAR
    is_tense = 9 <= i <= 14
    intensity = 0.72 if i < 9 else (0.82 if is_tense else (1.06 if i < 23 else 1.12))
    for j, n in enumerate(ch):
        strings(st + j * 0.04, n + (12 if j == 0 else 0), amp=(0.018 if i < 15 else 0.025) * intensity, dur=BAR * 1.06, pan=(-0.45 if j % 2 == 0 else 0.45))
    arp = [ch[0], ch[2], ch[3], ch[2]]
    for k, n in enumerate(arp):
        if is_tense and k in (1, 3):
            continue  # Sparse eerie pulse during suspense!
        piano(st + k * (BAR / 4.0), n + (12 if k > 0 else 0), amp=(0.032 if k == 0 else 0.020) * intensity, dec=0.92, pan=(-0.22 if k % 2 == 0 else 0.22))
    for dt_m, mn in melody[i]:
        piano(st + dt_m, mn, amp=0.046 * intensity, dec=1.20, pan=-0.08)
        if i in (0, 2, 15, 18, 21, 23, 25, 26):
            bell(st + dt_m + 0.015, mn + 12, amp=0.015 * intensity, dec=1.45, pan=0.25)

# === 2. SEPARATED SFX LAYER ===
# Misty night wind throughout town scenes
t_w = clock(DUR)
w_env = np.clip(t_w / 1.0, 0, 1) * np.clip((DUR - t_w) / 2.0, 0, 1)
add(sfx, 0.0, noise(DUR, 140, 620) * 0.008 * w_env, -0.5)
add(sfx, 0.0, noise(DUR, 170, 680) * 0.008 * w_env, 0.5)

# Shutters slamming & locks snapping during town lockdown (4.8..10.2s)
for idx, ts in enumerate((5.2, 6.4, 7.6, 8.9)):
    latch_click_sfx(ts, pan=(-0.35 if idx % 2 else 0.35), amp=0.032)

# Deep Gothic Clock Tower 9:00 bells (17.2s, 19.0s, 20.8s)
tower_bell_toll(17.25, 0.052)
tower_bell_toll(19.05, 0.044)
tower_bell_toll(20.85, 0.038)

# Boy creaks door ajar to peek (19.6s)
door_creak_sfx(19.6)

# Heavy mysterious boot footsteps approaching in fog (22.4..27.6s)
for idx, ts in enumerate(np.arange(22.4, 27.6, 0.92)):
    heavy_step_sfx(ts, pan=(-0.18 if idx % 2 else 0.18), amp=0.032 + idx * 0.004)

# Tense muffled heartbeat as shadow reaches toward door (28.6..32.8s)
for ts in (28.8, 29.8, 30.8, 31.8, 32.7):
    heartbeat_sfx(ts, amp=0.046)

# Warm magical reveal chime when golden lantern reveals kindly old watchman (39.8s)
for idx, n in enumerate((77, 81, 84, 89, 93)):
    bell(39.8 + idx * 0.11, n, amp=0.022, dec=2.0, pan=(-0.3 + idx * 0.15), buf=sfx)

# Soft gentle wooden door latch + sparkle charm left on step (47.8s & 49.4s)
latch_click_sfx(47.8, pan=-0.1, amp=0.026)
for idx, n in enumerate((84, 88, 93)):
    bell(49.2 + idx * 0.12, n, amp=0.020, dec=1.8, pan=(0.1 * idx), buf=sfx)

# Gentle departing footsteps fading into night (51.0..54.5s)
for idx, ts in enumerate(np.arange(51.0, 54.4, 0.85)):
    heavy_step_sfx(ts, pan=0.2, amp=max(0.012, 0.028 - idx * 0.005))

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
