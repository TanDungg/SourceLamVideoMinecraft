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
rng = np.random.default_rng(20264)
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


def strings(st, note, amp=0.026, dur=2.2, pan=0.0):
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


def vintage_phone_ring(st, dur=1.05, amp=0.046, pan=0.08):
    """Authentic vintage mechanical twin-bell rotary telephone ring (BRRRING!)."""
    t = clock(dur)
    # 18.5 Hz mechanical clapper modulation
    clapper = 0.55 + 0.45 * np.maximum(0.0, np.sin(2.0 * pi * 18.5 * t))
    bell_a = 0.48 * np.sin(2 * pi * 1245 * t) + 0.26 * np.sin(2 * pi * 2498 * t) + 0.14 * np.sin(2 * pi * 3790 * t)
    bell_b = 0.42 * np.sin(2 * pi * 1565 * t) + 0.22 * np.sin(2 * pi * 3140 * t)
    strike = (bell_a + bell_b) * clapper * np.clip(t / 0.015, 0, 1) * np.clip((dur - t) / 0.07, 0, 1)
    # Soft metallic tail decay
    add(sfx, st, strike * amp, pan)


def splash_step(st, pan=0.0, amp=0.028):
    t = clock(0.16)
    thud = np.sin(2 * pi * (95 * np.exp(-t * 8.0)) * t) * env(t, 0.002, 0.032, 0.015) * 0.45
    splash = noise(0.16, 1200, 5200) * env(t, 0.004, 0.045, 0.02) * 0.55
    add(sfx, st, (thud + splash) * amp, pan)


def metal_click(st, freq=780, pan=0.0, amp=0.038):
    t = clock(0.10)
    v = (0.45 * np.sin(2 * pi * freq * t) + 0.55 * noise(0.10, 1000, 4600)) * env(t, 0.001, 0.016, 0.01)
    add(sfx, st, v * amp, pan)


def heartbeat(st, amp=0.048):
    for dt_h, a in ((0.0, 1.0), (0.19, 0.72)):
        t = clock(0.17)
        v = np.sin(2 * pi * (56 * np.exp(-t * 6.0)) * t) * env(t, 0.004, 0.044, 0.02) * amp * a
        add(sfx, st + dt_h, v, 0.0)


def distant_thunder(st, amp=0.032):
    t = clock(2.4)
    rumble = noise(2.4, 42, 190) * env(t, 0.14, 0.90, 0.35)
    add(sfx, st, rumble * amp, -0.25)


def clock_chime(st, amp=0.036):
    t = clock(1.9)
    f0 = 196.0  # G3 distant midnight tower bell
    v = (0.60 * np.sin(2 * pi * f0 * t) + 0.28 * np.sin(2 * pi * f0 * 2.002 * t) * np.exp(-1.4 * t) + 0.12 * np.sin(2 * pi * f0 * 2.76 * t) * np.exp(-2.4 * t)) * env(t, 0.005, 0.75, 0.12)
    add(sfx, st, v * amp, -0.25)


# === 1. CINEMATIC SCORE: RAINY C-MINOR MYSTERY -> WARM EB-MAJOR REVEAL (26 bars, ~55.8s) ===
# Bars 0-11 (0..25.7s): Rainy mystery & rising phone-booth suspense (Cm - Ab - Fm - G7 ...)
# Bars 12-25 (25.7..55.8s): Heartwarming voice twist, cassette box & old repairman flashback (Abmaj7 - Bb - Gm7 - Cm - Abmaj7 - Bb - Ebmaj7!)
chords = [
    (36, 43, 48, 51),  # 0 Cm (Hook: Red booth cut wire)
    (32, 44, 48, 51),  # 1 Ab
    (41, 48, 53, 56),  # 2 Fm
    (31, 43, 50, 53),  # 3 G7 (11 PM eerie ring)
    (36, 43, 48, 51),  # 4 Cm
    (34, 46, 50, 53),  # 5 Bb (Rain pours!)
    (32, 44, 48, 55),  # 6 Abmaj7 (Runs into booth)
    (31, 43, 50, 53),  # 7 G7 (Sees cut wire...)
    (36, 43, 48, 51),  # 8 Cm (SUDDEN RING!)
    (41, 48, 53, 56),  # 9 Fm
    (32, 44, 48, 51),  # 10 Ab (Heartbeat / trembles)
    (31, 43, 50, 53),  # 11 G7 (Lifts receiver to ear!)
    (32, 44, 51, 55),  # 12 Abmaj7 (WARM VOICE TWIST!)
    (34, 46, 53, 58),  # 13 Bb
    (43, 50, 55, 58),  # 14 Gm7
    (36, 48, 51, 55),  # 15 Cm7 (Checks secret metal box)
    (32, 44, 51, 55),  # 16 Abmaj7 (Hidden cassette + solar panel)
    (34, 46, 53, 58),  # 17 Bb
    (39, 46, 55, 62),  # 18 Ebmaj7 (20 years ago: Old Repairman!)
    (34, 46, 53, 58),  # 19 Bb
    (32, 44, 51, 55),  # 20 Abmaj7 (Warm purpose for lonely travelers)
    (43, 50, 55, 58),  # 21 Gm7
    (41, 48, 53, 56),  # 22 Fm7
    (34, 46, 53, 58),  # 23 Bb (Rain feels warm)
    (39, 46, 55, 62),  # 24 Ebmaj7 (Ending CTA)
    (39, 46, 55, 60),  # 25 Ebadd9 resolve
]

melody = [
    [(0.0, 72), (1.05, 75)],
    [(0.0, 74), (1.05, 72)],
    [(0.0, 68), (0.75, 72), (1.45, 77)],
    [(0.0, 74), (1.05, 71)],
    [(0.0, 72), (1.05, 67)],
    [(0.0, 70), (1.05, 74)],
    [(0.0, 75), (1.05, 72)],
    [(0.0, 71), (1.05, 67)],
    [(0.0, 72)],
    [(0.0, 68), (1.05, 65)],
    [(0.0, 67), (1.05, 68)],
    [(0.0, 71)],
    [(0.0, 75), (0.68, 79), (1.35, 82)],  # Warm twist!
    [(0.0, 80), (0.72, 79), (1.42, 77)],
    [(0.0, 79), (0.72, 77), (1.42, 74)],
    [(0.0, 75), (0.72, 79), (1.42, 84)],
    [(0.0, 82), (0.72, 79), (1.42, 75)],
    [(0.0, 77), (0.72, 79), (1.42, 82)],
    [(0.0, 84), (0.72, 82), (1.42, 79)],  # Old repairman!
    [(0.0, 77), (1.05, 74)],
    [(0.0, 75), (0.72, 79), (1.42, 82)],
    [(0.0, 79), (1.05, 77)],
    [(0.0, 75), (1.05, 77)],
    [(0.0, 79), (1.05, 77)],
    [(0.0, 75), (1.05, 79)],
    [(0.0, 75)],
]

BAR = DUR / len(chords)
for i, ch in enumerate(chords):
    st = i * BAR
    is_tense = 8 <= i <= 11
    intensity = 0.72 if i < 8 else (0.82 if is_tense else (1.05 if i < 23 else 1.12))
    for j, n in enumerate(ch):
        strings(st + j * 0.04, n + (12 if j == 0 else 0), amp=(0.017 if i < 12 else 0.025) * intensity, dur=BAR * 1.06, pan=(-0.45 if j % 2 == 0 else 0.45))
    arp = [ch[0], ch[2], ch[3], ch[2]]
    for k, n in enumerate(arp):
        if is_tense and k in (1, 3):
            continue
        piano(st + k * (BAR / 4.0), n + (12 if k > 0 else 0), amp=(0.032 if k == 0 else 0.020) * intensity, dec=0.90, pan=(-0.22 if k % 2 == 0 else 0.22))
    for dt_m, mn in melody[i]:
        piano(st + dt_m, mn, amp=0.046 * intensity, dec=1.18, pan=-0.08)
        if i in (0, 2, 12, 16, 18, 20, 24, 25):
            bell(st + dt_m + 0.015, mn + 12, amp=0.015 * intensity, dec=1.45, pan=0.25)

# === 2. SEPARATED SFX LAYER (Rain, Distant 11PM Chime, Iconic Phone Ring, Heartbeat, Cassette Click) ===
t_r = clock(DUR)
# Rain envelope: light night drizzle -> heavy downpour (10.3..38s) -> gentle warm sunny flashback dip (38.2..47.8s) -> light cozy drizzle (48..55.8s)
rain_lvl = np.full_like(t_r, 0.011)
rain_lvl += 0.014 * np.clip((t_r - 10.2) / 1.5, 0, 1) * (1.0 - np.clip((t_r - 37.8) / 1.2, 0, 1))
# Inside booth slightly muffled at 14.8..37.8s, clear warm dip during flashback
rain_lvl *= 1.0 - 0.55 * np.clip((t_r - 38.0) / 0.8, 0, 1) * (1.0 - np.clip((t_r - 47.6) / 1.0, 0, 1))
rain_fade = np.clip(t_r / 0.8, 0, 1) * np.clip((DUR - t_r) / 2.0, 0, 1)
add(sfx, 0.0, noise(DUR, 700, 4800) * rain_lvl * rain_fade, -0.45)
add(sfx, 0.0, noise(DUR, 850, 5200) * rain_lvl * rain_fade, 0.45)

# 11:00 PM distant clock chime + eerie first distant phone ring (L02)
clock_chime(5.05, 0.034)
vintage_phone_ring(6.35, dur=0.95, amp=0.032, pan=0.15)

# Sudden storm thunder + hurried splashy footsteps into red booth (L03)
distant_thunder(10.55, 0.032)
for idx, ts in enumerate((12.3, 12.75, 13.2, 13.65, 14.1)):
    splash_step(ts, pan=(-0.2 if idx % 2 else 0.2), amp=0.026)
metal_click(14.65, freq=520, pan=-0.2, amp=0.030)  # booth door shuts

# ICONIC DRAMATIC CLOSE-UP TELEPHONE RING inside booth despite cut cord! (L04)
vintage_phone_ring(17.70, dur=1.05, amp=0.052, pan=0.06)
vintage_phone_ring(19.25, dur=0.95, amp=0.050, pan=0.06)

# Heartbeat suspense + handset picked up (L05)
for ts in (21.15, 22.10, 23.05, 24.00):
    heartbeat(ts, amp=0.046)
metal_click(24.75, freq=640, pan=0.05, amp=0.040)  # receiver lifted!

# Warm magical reveal chime as warm voice speaks (L06)
for idx, n in enumerate((75, 79, 82, 87, 91)):
    bell(26.25 + idx * 0.10, n, amp=0.021, dec=1.9, pan=(-0.3 + idx * 0.15), buf=sfx)

# Metal box opens + vintage cassette play click (L07)
metal_click(33.40, freq=880, pan=0.0, amp=0.038)
metal_click(34.35, freq=1120, pan=0.1, amp=0.026)

# Warm flashback shimmer for the kindly old electrician (L08)
for idx, n in enumerate((79, 82, 87, 91)):
    bell(38.45 + idx * 0.12, n, amp=0.018, dec=2.0, pan=(-0.2 + idx * 0.14), buf=sfx)

# Gentle receiver set back on cradle (L10)
metal_click(49.20, freq=540, pan=0.05, amp=0.032)

# Subtle lush stereo reverb tail
for buf in (bgm, sfx):
    for d, g in ((0.055, 0.10), (0.140, 0.08), (0.240, 0.06), (0.36, 0.04)):
        j = int(R * d)
        buf[j:] += buf[:-j, ::-1] * g

fade_len = int(2.0 * R)
fade_curve = np.linspace(1.0, 0.0, fade_len)[:, None]
bgm[-fade_len:] *= fade_curve
sfx[-fade_len:] *= fade_curve

bgm_out = np.tanh(bgm * 1.45)
sfx_out = np.tanh(sfx * 1.45)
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

mix = vfloat * 0.92 + bgm_out * 0.34 * duck + sfx_out * 0.50
mix = np.tanh(mix * 1.18)
wav_write(EP_DIR / "mix_full.wav", R, np.int16(mix * 31000))
print(f"Saved mix_full.wav ({N/R:.3f}s)")
