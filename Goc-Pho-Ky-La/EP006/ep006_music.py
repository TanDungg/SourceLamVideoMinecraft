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
rng = np.random.default_rng(20266)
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


def strings(st, note, amp=0.026, dur=2.3, pan=0.0):
    t = clock(dur + 0.8)
    hz = 440.0 * 2.0 ** ((note - 69) / 12.0)
    w = 2.0 * pi * hz * t + 0.014 * np.sin(2.0 * pi * 4.4 * t)
    v = 0.25 * sum(np.sin(w * f + f * 2.0) + 0.16 * np.sin(2.0 * w * f) for f in (0.996, 0.999, 1.0015, 1.004))
    e = np.clip(t / 0.48, 0.0, 1.0) * np.clip((t[-1] - t) / 0.62, 0.0, 1.0)
    add(bgm, st, v * amp * e, pan)


def bell(st, note, amp=0.032, dec=1.50, pan=0.0, buf=bgm):
    t = clock(dec * 3.2 + 0.2)
    hz = 440.0 * 2.0 ** ((note - 69) / 12.0)
    w = 2.0 * pi * hz * t
    v = (0.72 * np.sin(w) + 0.20 * np.sin(2.756 * w) * np.exp(-4.5 * t) + 0.08 * np.sin(5.404 * w) * np.exp(-9.0 * t)) * env(t, 0.002, dec, 0.08)
    add(buf, st, v * amp, pan)


def snow_step(st, pan=0.0, amp=0.032):
    """Crisp soft footstep crunching on fresh snow."""
    t = clock(0.18)
    v = noise(0.18, 950, 4800) * env(t, 0.008, 0.045, 0.02)
    add(sfx, st, v * amp, pan)


def door_bell_shop(st, amp=0.034):
    """Little brass bakery door shop-bell chime."""
    for idx, n in enumerate((84, 88, 91)):
        bell(st + idx * 0.07, n, amp=amp, dec=0.95, pan=0.15, buf=sfx)


def switch_click(st, amp=0.038):
    t = clock(0.08)
    v = (0.5 * np.sin(2 * pi * 920 * t) + 0.5 * noise(0.08, 1200, 4600)) * env(t, 0.001, 0.012, 0.01)
    add(sfx, st, v * amp, 0.0)


def door_creak(st):
    t = clock(0.70)
    freq = 260 + 85 * np.sin(2 * pi * 2.6 * t) + 55 * t
    ph = 2 * pi * np.cumsum(freq) / R
    v = (0.5 * np.sin(ph) + 0.25 * np.sin(2 * ph)) * env(t, 0.06, 0.28, 0.08) * 0.022
    add(sfx, st, v, 0.2)


# === 1. CHRISTMAS-EVE WONDER SCORE: A-MINOR SNOWY MYSTERY (0..29.6s) -> WARM C-MAJOR CHRISTMAS GLOW (29.6..61.3s), 28 bars ===
chords = [
    (45, 52, 57, 60),  # 0 Am (Hook: Snowy midnight bakery)
    (41, 48, 53, 57),  # 1 Fmaj7
    (38, 45, 50, 53),  # 2 Dm
    (40, 47, 52, 56),  # 3 E7
    (45, 52, 57, 60),  # 4 Am (Refuses customers)
    (43, 50, 55, 59),  # 5 G
    (41, 48, 53, 57),  # 6 Fmaj7 (Peeking on Christmas Eve)
    (40, 47, 52, 56),  # 7 E7
    (45, 52, 57, 60),  # 8 Am (Midnight lights out!)
    (38, 45, 50, 53),  # 9 Dm
    (41, 48, 53, 57),  # 10 F (Slips into dark alley!)
    (40, 47, 52, 56),  # 11 E7
    (45, 52, 57, 60),  # 12 Am (Follows footsteps in snow)
    (40, 47, 52, 56),  # 13 E7
    (41, 48, 57, 60),  # 14 Fmaj7 (TWIST! Places warm bread beside homeless!)
    (43, 50, 55, 59),  # 15 G
    (40, 47, 52, 55),  # 16 Em7
    (45, 52, 57, 60),  # 17 Am7
    (41, 48, 57, 60),  # 18 Fmaj7 (Tucks wool scarf around little boy!)
    (43, 50, 55, 59),  # 19 G
    (48, 55, 60, 64),  # 20 Cmaj7 (True meaning of the bakery!)
    (43, 50, 55, 59),  # 21 G
    (41, 48, 57, 60),  # 22 Fmaj7 (Boy's eyes tear up warmly)
    (40, 47, 52, 55),  # 23 Em7
    (38, 45, 53, 57),  # 24 Dm7
    (43, 50, 55, 59),  # 25 G
    (48, 55, 60, 64),  # 26 Cmaj7 (Christmas Eve CTA!)
    (48, 55, 60, 62),  # 27 Cadd9 warm holiday bell resolve
]

melody = [
    [(0.0, 81), (1.05, 84)],
    [(0.0, 83), (1.05, 81)],
    [(0.0, 77), (0.75, 81), (1.45, 86)],
    [(0.0, 83), (1.05, 80)],
    [(0.0, 81), (1.05, 76)],
    [(0.0, 79), (1.05, 83)],
    [(0.0, 84), (1.05, 81)],
    [(0.0, 80), (1.05, 76)],
    [(0.0, 81)],
    [(0.0, 77), (1.05, 74)],
    [(0.0, 76), (1.05, 77)],
    [(0.0, 80)],
    [(0.0, 81), (1.05, 79)],
    [(0.0, 80)],
    [(0.0, 84), (0.70, 88), (1.40, 91)],  # Magical Christmas warmth!
    [(0.0, 89), (0.70, 88), (1.40, 86)],
    [(0.0, 88), (0.70, 86), (1.40, 83)],
    [(0.0, 84), (0.70, 88), (1.40, 93)],
    [(0.0, 91), (0.70, 88), (1.40, 84)],
    [(0.0, 86), (0.70, 88), (1.40, 91)],
    [(0.0, 93), (0.70, 91), (1.40, 88)],
    [(0.0, 86), (1.05, 83)],
    [(0.0, 84), (0.70, 88), (1.40, 91)],
    [(0.0, 88), (1.05, 86)],
    [(0.0, 84), (1.05, 86)],
    [(0.0, 88), (1.05, 86)],
    [(0.0, 84), (1.05, 88)],
    [(0.0, 84)],
]

BAR = DUR / len(chords)
for i, ch in enumerate(chords):
    st = i * BAR
    is_tense = 8 <= i <= 13
    intensity = 0.72 if i < 8 else (0.82 if is_tense else (1.06 if i < 25 else 1.14))
    for j, n in enumerate(ch):
        strings(st + j * 0.04, n + (12 if j == 0 else 0), amp=(0.017 if i < 14 else 0.025) * intensity, dur=BAR * 1.06, pan=(-0.45 if j % 2 == 0 else 0.45))
    arp = [ch[0], ch[2], ch[3], ch[2]]
    for k, n in enumerate(arp):
        if is_tense and k in (1, 3):
            continue
        piano(st + k * (BAR / 4.0), n + (12 if k > 0 else 0), amp=(0.032 if k == 0 else 0.020) * intensity, dec=0.92, pan=(-0.22 if k % 2 == 0 else 0.22))
    for dt_m, mn in melody[i]:
        piano(st + dt_m, mn, amp=0.046 * intensity, dec=1.20, pan=-0.08)
        # Christmas celesta shimmer throughout twist & ending!
        if i in (0, 2, 6, 14, 16, 18, 20, 22, 26, 27):
            bell(st + dt_m + 0.015, mn + 12, amp=0.017 * intensity, dec=1.55, pan=0.25)

# === 2. SFX LAYER: SOFT SNOWY WIND, BAKERY SHOP BELL, LIGHT SWITCH CLICK, BACK DOOR CREAK, SNOW FOOTSTEPS, CHRISTMAS CHIMES ===
t_w = clock(DUR)
w_env = np.clip(t_w / 1.0, 0, 1) * np.clip((DUR - t_w) / 2.0, 0, 1)
add(sfx, 0.0, noise(DUR, 180, 720) * 0.008 * w_env, -0.45)
add(sfx, 0.0, noise(DUR, 210, 760) * 0.008 * w_env, 0.45)

# Customer tries bakery door bell (9.0s)
door_bell_shop(9.05, amp=0.028)

# Midnight lights snap off + back alley door creaks (19.0s & 21.8s)
switch_click(19.05, amp=0.040)
door_creak(21.80)

# Soft crunching footsteps following in deep snow (25.5..29.2s)
for idx, ts in enumerate(np.arange(25.6, 29.2, 0.58)):
    snow_step(ts, pan=(-0.2 if idx % 2 else 0.2), amp=0.030)

# Magical warm Christmas-Eve sparkle chime when grandma places steaming loaves! (30.2s & 37.5s)
for idx, n in enumerate((84, 88, 91, 96, 100)):
    bell(30.20 + idx * 0.10, n, amp=0.021, dec=2.0, pan=(-0.3 + idx * 0.15), buf=sfx)
for idx, n in enumerate((88, 91, 96)):
    bell(37.50 + idx * 0.12, n, amp=0.018, dec=1.9, pan=(0.1 * idx), buf=sfx)

# Gentle departing snow footsteps under warm holiday lights (49.0..52.0s)
for idx, ts in enumerate(np.arange(49.0, 52.0, 0.72)):
    snow_step(ts, pan=0.18, amp=max(0.012, 0.026 - idx * 0.004))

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
print(f"Saved EP006 bgm.wav, sfx.wav & mix_full.wav ({N/R:.3f}s)")
