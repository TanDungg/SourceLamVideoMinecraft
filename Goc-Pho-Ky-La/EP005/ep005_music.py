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
rng = np.random.default_rng(20265)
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


def piano(st, note, amp=0.050, dec=0.95, pan=0.0):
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


def strings(st, note, amp=0.025, dur=2.3, pan=0.0):
    t = clock(dur + 0.8)
    hz = 440.0 * 2.0 ** ((note - 69) / 12.0)
    w = 2.0 * pi * hz * t + 0.014 * np.sin(2.0 * pi * 4.4 * t)
    v = 0.25 * sum(np.sin(w * f + f * 2.0) + 0.16 * np.sin(2.0 * w * f) for f in (0.996, 0.999, 1.0015, 1.004))
    e = np.clip(t / 0.48, 0.0, 1.0) * np.clip((t[-1] - t) / 0.62, 0.0, 1.0)
    add(bgm, st, v * amp * e, pan)


def bell(st, note, amp=0.030, dec=1.35, pan=0.0, buf=bgm):
    t = clock(dec * 3.2 + 0.2)
    hz = 440.0 * 2.0 ** ((note - 69) / 12.0)
    w = 2.0 * pi * hz * t
    v = (0.72 * np.sin(w) + 0.20 * np.sin(2.756 * w) * np.exp(-4.5 * t) + 0.08 * np.sin(5.404 * w) * np.exp(-9.0 * t)) * env(t, 0.002, dec, 0.08)
    add(buf, st, v * amp, pan)


def air_brake_hiss(st, dur=1.05, amp=0.044, pan=0.12):
    """Authentic retro bus pneumatic air-brake hiss (PSSSSSHH!)."""
    t = clock(dur)
    v = noise(dur, 1400, 6200) * env(t, 0.02, 0.28, 0.12)
    add(sfx, st, v * amp, pan)


def bus_engine_hum(st, dur, amp=0.024, pitch=56.0):
    """Warm retro diesel bus engine rumble."""
    t = clock(dur)
    w = 2 * pi * pitch * t
    v = (0.55 * np.sin(w) + 0.30 * np.sin(2 * w) + 0.15 * np.sin(3 * w)) * (0.85 + 0.15 * np.sin(2 * pi * 6.5 * t))
    e = np.clip(t / 0.4, 0, 1) * np.clip((dur - t) / 0.6, 0, 1)
    add(sfx, st, v * amp * e, 0.0)


def door_fold_clack(st, amp=0.038, pan=0.0):
    for dt_c, fr in ((0.0, 420), (0.14, 580), (0.30, 310)):
        t = clock(0.11)
        v = (0.45 * np.sin(2 * pi * fr * t) + 0.55 * noise(0.11, 700, 3400)) * env(t, 0.002, 0.022, 0.01)
        add(sfx, st + dt_c, v * amp, pan)


def wheel_creak(st, amp=0.028):
    t = clock(0.85)
    freq = 290 + 110 * np.sin(2 * pi * 3.1 * t)
    ph = 2 * pi * np.cumsum(freq) / R
    v = (0.55 * np.sin(ph) + 0.25 * np.sin(2 * ph)) * env(t, 0.06, 0.34, 0.08)
    add(sfx, st, v * amp, 0.15)


def heartbeat(st, amp=0.046):
    for dt_h, a in ((0.0, 1.0), (0.19, 0.72)):
        t = clock(0.17)
        v = np.sin(2 * pi * (56 * np.exp(-t * 6.0)) * t) * env(t, 0.004, 0.044, 0.02) * amp * a
        add(sfx, st + dt_h, v, 0.0)


# === 1. SCORE: E-MINOR MIDNIGHT BUS MYSTERY (0..36.5s) -> HEARTWARMING G-MAJOR REVEAL (36.5..62.5s), 28 bars ===
chords = [
    (40, 47, 52, 55),  # 0 Em (Hook: Midnight bus 00)
    (36, 48, 52, 55),  # 1 C
    (45, 52, 57, 60),  # 2 Am
    (35, 47, 54, 57),  # 3 B7
    (40, 47, 52, 55),  # 4 Em (Ghost rumor)
    (38, 50, 54, 57),  # 5 D
    (36, 48, 52, 59),  # 6 Cmaj7 (Cold night, door opens)
    (35, 47, 54, 57),  # 7 B7
    (40, 47, 52, 55),  # 8 Em (Steps aboard, empty seat!)
    (45, 52, 57, 60),  # 9 Am
    (36, 48, 52, 55),  # 10 C (Wheel turns by itself!)
    (35, 47, 54, 57),  # 11 B7
    (40, 47, 52, 55),  # 12 Em (Door slams, bus rolls!)
    (45, 52, 57, 60),  # 13 Am
    (36, 48, 52, 55),  # 14 C (Creeps up to peek!)
    (35, 47, 54, 57),  # 15 B7 (Peak suspense)
    (36, 48, 55, 59),  # 16 Cmaj7 (TWIST! Tiny retired bus driver on cushions!)
    (38, 50, 57, 62),  # 17 D
    (47, 54, 59, 62),  # 18 Bm7
    (40, 52, 55, 59),  # 19 Em7
    (36, 48, 55, 59),  # 20 Cmaj7 (Too short & hunched behind wheel)
    (38, 50, 57, 62),  # 21 D
    (43, 50, 59, 66),  # 22 Gmaj7 (Warm kind words!)
    (38, 50, 57, 62),  # 23 D
    (36, 48, 55, 59),  # 24 Cmaj7 (Stops softly at home!)
    (38, 50, 57, 62),  # 25 D
    (43, 50, 59, 66),  # 26 Gmaj7 (CTA)
    (43, 50, 59, 64),  # 27 Gadd9 resolve
]

melody = [
    [(0.0, 76), (1.1, 79)],
    [(0.0, 78), (1.1, 76)],
    [(0.0, 72), (0.8, 76), (1.5, 81)],
    [(0.0, 78), (1.1, 75)],
    [(0.0, 76), (1.1, 71)],
    [(0.0, 74), (1.1, 78)],
    [(0.0, 79), (1.1, 76)],
    [(0.0, 75), (1.1, 71)],
    [(0.0, 76), (1.1, 79)],
    [(0.0, 72), (1.1, 69)],
    [(0.0, 71), (1.1, 72)],
    [(0.0, 75)],
    [(0.0, 76)],
    [(0.0, 72), (1.1, 69)],
    [(0.0, 71), (1.1, 72)],
    [(0.0, 75)],
    [(0.0, 79), (0.72, 83), (1.42, 86)],  # Heartwarming laugh & twist!
    [(0.0, 84), (0.72, 83), (1.42, 81)],
    [(0.0, 83), (0.72, 81), (1.42, 78)],
    [(0.0, 79), (0.72, 83), (1.42, 88)],
    [(0.0, 86), (0.72, 83), (1.42, 79)],
    [(0.0, 81), (0.72, 83), (1.42, 86)],
    [(0.0, 88), (0.72, 86), (1.42, 83)],
    [(0.0, 81), (1.1, 78)],
    [(0.0, 79), (0.72, 83), (1.42, 86)],
    [(0.0, 83), (1.1, 81)],
    [(0.0, 79), (1.1, 83)],
    [(0.0, 79)],
]

BAR = DUR / len(chords)
for i, ch in enumerate(chords):
    st = i * BAR
    is_tense = 12 <= i <= 15
    intensity = 0.72 if i < 12 else (0.84 if is_tense else (1.06 if i < 25 else 1.12))
    for j, n in enumerate(ch):
        strings(st + j * 0.04, n + (12 if j == 0 else 0), amp=(0.017 if i < 16 else 0.025) * intensity, dur=BAR * 1.06, pan=(-0.45 if j % 2 == 0 else 0.45))
    arp = [ch[0], ch[2], ch[3], ch[2]]
    for k, n in enumerate(arp):
        if is_tense and k in (1, 3):
            continue
        piano(st + k * (BAR / 4.0), n + (12 if k > 0 else 0), amp=(0.032 if k == 0 else 0.020) * intensity, dec=0.92, pan=(-0.22 if k % 2 == 0 else 0.22))
    for dt_m, mn in melody[i]:
        piano(st + dt_m, mn, amp=0.046 * intensity, dec=1.20, pan=-0.08)
        if i in (0, 2, 16, 19, 22, 24, 26, 27):
            bell(st + dt_m + 0.015, mn + 12, amp=0.015 * intensity, dec=1.45, pan=0.25)

# === 2. SFX LAYER: MIDNIGHT WIND, BUS ENGINE, AIR BRAKES, FOLDING DOORS, WHEEL CREAK, WARM CHIME ===
t_w = clock(DUR)
w_env = np.clip(t_w / 1.0, 0, 1) * np.clip((DUR - t_w) / 2.0, 0, 1)
add(sfx, 0.0, noise(DUR, 140, 580) * 0.008 * w_env, -0.45)
add(sfx, 0.0, noise(DUR, 170, 640) * 0.008 * w_env, 0.45)

# Bus arrives & brakes hiss at stop (1.2s), idling softly
bus_engine_hum(0.5, 25.5, amp=0.016, pitch=52.0)
air_brake_hiss(1.85, dur=1.05, amp=0.042, pan=0.12)

# Folding bus door opens warmly (16.4s)
air_brake_hiss(16.25, dur=0.75, amp=0.035, pan=0.10)
door_fold_clack(16.45, amp=0.034, pan=0.10)

# Steering wheel creaks on its own (24.0s)
wheel_creak(24.0, amp=0.030)

# Door slams shut + bus accelerates into misty night (26.35s)
door_fold_clack(26.35, amp=0.044, pan=-0.12)
bus_engine_hum(26.5, 28.0, amp=0.024, pitch=66.0)

# Heartbeat as boy creeps up behind wheel (31.2..35.0s)
for ts in (31.2, 32.15, 33.1, 34.05, 35.0):
    heartbeat(ts, amp=0.045)

# Joyful warm chime reveal when tiny smiling retired driver appears! (36.8s)
for idx, n in enumerate((79, 83, 86, 91, 95)):
    bell(36.80 + idx * 0.10, n, amp=0.022, dec=1.9, pan=(-0.3 + idx * 0.15), buf=sfx)

# Bus brakes softly at boy's house & opens door (54.4s)
air_brake_hiss(54.45, dur=0.95, amp=0.034, pan=0.10)
door_fold_clack(55.20, amp=0.030, pan=0.10)

for buf in (bgm, sfx):
    for d, g in ((0.055, 0.10), (0.140, 0.08), (0.240, 0.06), (0.36, 0.04)):
        j = int(R * d)
        buf[j:] += buf[:-j, ::-1] * g

fade_len = int(2.2 * R)
fade_curve = np.linspace(1.0, 0.0, fade_len)[:, None]
bgm[-fade_len:] *= fade_curve
sfx[-fade_len:] *= fade_curve

bgm_out = np.tanh(bgm * 1.45)
sfx_out = np.tanh(sfx * 1.45)
wav_write(EP_DIR / "bgm.wav", R, np.int16(bgm_out * 30000))
wav_write(EP_DIR / "sfx.wav", R, np.int16(sfx_out * 30000))

vr, vdata = wav_read(EP_DIR / "voice.wav")
assert vr == R
vfloat = vdata.astype(np.float64) / 32768.0
vfloat = np.pad(vfloat, ((0, max(0, N - len(vfloat))), (0, 0)))[:N]
v_mono = np.abs(vfloat).mean(axis=1)
win = int(R * 0.25)
v_env = signal.fftconvolve(v_mono, np.ones(win) / win, mode="same")
duck = np.clip(1.0 - 0.56 * np.clip(v_env / 0.045, 0.0, 1.0), 0.42, 1.0)[:, None]

mix = np.tanh((vfloat * 0.92 + bgm_out * 0.34 * duck + sfx_out * 0.50) * 1.18)
wav_write(EP_DIR / "mix_full.wav", R, np.int16(mix * 31000))
print(f"Saved EP005 bgm.wav, sfx.wav & mix_full.wav ({N/R:.3f}s)")
