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
rng = np.random.default_rng(20267)
pi = np.pi

bgm = np.zeros((N, 2), dtype=np.float64)
sfx = np.zeros((N, 2), dtype=np.float64)

def clock(d): return np.arange(max(1, int(R * d))) / R

def add(buf, st, v, pan=0.0):
    i = int(round(st * R))
    n = min(len(v), N - i)
    if n < 2: return
    if i < 0: v = v[-i:]; n += i; i = 0
    buf[i:i+n, 0] += v[:n] * np.sqrt(max(0.0, 1.0 - pan))
    buf[i:i+n, 1] += v[:n] * np.sqrt(max(0.0, 1.0 + pan))

def env(t, att, dec, fall=0.04):
    return (1.0 - np.exp(-t / max(1e-4, att))) * np.exp(-t / max(1e-4, dec)) * np.clip((t[-1] - t) / max(1e-4, fall), 0.0, 1.0)

def noise(d, lo, hi):
    x = rng.normal(size=max(16, int(R * d)))
    y = signal.sosfilt(signal.butter(2, [lo, hi], btype="bandpass", fs=R, output="sos"), x)
    return y / (y.std() + 1e-7)

def piano(st, note, amp=0.050, dec=0.98, pan=0.0):
    t = clock(min(4.0, dec * 3.6 + 0.2))
    hz = 440.0 * 2.0 ** ((note - 69) / 12.0)
    w = 2.0 * pi * hz * t
    v = (0.74*np.sin(w + 0.16*np.exp(-t*7)*np.sin(2.002*w)) + 0.20*np.sin(2.001*w)*np.exp(-3.4*t) + 0.08*np.sin(3.005*w)*np.exp(-7.5*t)) * env(t, 0.005, dec, 0.06)
    add(bgm, st, v * amp, pan)

def strings(st, note, amp=0.025, dur=2.3, pan=0.0):
    t = clock(dur + 0.8)
    hz = 440.0 * 2.0 ** ((note - 69) / 12.0)
    w = 2.0 * pi * hz * t + 0.014 * np.sin(2.0 * pi * 4.4 * t)
    v = 0.25 * sum(np.sin(w * f + f * 2.0) + 0.16 * np.sin(2.0 * w * f) for f in (0.996, 0.999, 1.0015, 1.004))
    e = np.clip(t / 0.48, 0.0, 1.0) * np.clip((t[-1] - t) / 0.62, 0.0, 1.0)
    add(bgm, st, v * amp * e, pan)

def bell(st, note, amp=0.030, dec=1.55, pan=0.0, buf=bgm):
    t = clock(dec * 3.2 + 0.2)
    hz = 440.0 * 2.0 ** ((note - 69) / 12.0)
    w = 2.0 * pi * hz * t
    v = (0.72*np.sin(w) + 0.20*np.sin(2.756*w)*np.exp(-4.5*t) + 0.08*np.sin(5.404*w)*np.exp(-9.0*t)) * env(t, 0.002, dec, 0.08)
    add(buf, st, v * amp, pan)

def heartbeat(st, amp=0.045):
    for dt_h, a in ((0.0, 1.0), (0.20, 0.72)):
        t = clock(0.17)
        add(sfx, st + dt_h, np.sin(2*pi*(56*np.exp(-t*6.0))*t) * env(t, 0.004, 0.044, 0.02) * amp * a, 0.0)

def prism_hum(st, dur=3.0, amp=0.024):
    t = clock(dur)
    v = (0.55*np.sin(2*pi*220*t) + 0.30*np.sin(2*pi*330*t) + 0.15*np.sin(2*pi*440*t)) * np.clip(t/0.4, 0, 1) * np.clip((dur-t)/0.8, 0, 1)
    add(sfx, st, v * amp, 0.0)

# Score: D minor cyan mystery (bars 0-11) -> deeply healing F major glow (bars 12-27)
chords = [
    (38,45,50,53), (34,46,50,53), (43,50,55,58), (33,45,52,55),
    (38,45,50,53), (36,48,52,55), (34,46,50,57), (33,45,52,55),
    (38,45,50,53), (43,50,55,58), (34,46,50,53), (33,45,52,55),
    (34,46,53,57), (36,48,55,60), (45,52,57,60), (38,50,53,57),
    (34,46,53,62), (36,48,55,60), (41,48,57,64), (36,48,55,60),
    (34,46,53,57), (45,52,57,60), (43,50,55,58), (36,48,55,60),
    (34,46,53,57), (36,48,55,60), (41,48,57,64), (41,48,57,62),
]
melody = [
    [(0.0,74),(1.05,77)], [(0.0,76),(1.05,74)], [(0.0,70),(0.75,74),(1.45,79)], [(0.0,76),(1.05,73)],
    [(0.0,74),(1.05,69)], [(0.0,72),(1.05,76)], [(0.0,77),(1.05,74)], [(0.0,73),(1.05,69)],
    [(0.0,74)], [(0.0,70),(1.05,67)], [(0.0,69),(1.05,70)], [(0.0,73)],
    [(0.0,77),(0.7,81),(1.4,84)], [(0.0,82),(0.7,81),(1.4,79)], [(0.0,81),(0.7,79),(1.4,76)], [(0.0,77),(0.7,81),(1.4,86)],
    [(0.0,84),(0.7,81),(1.4,77)], [(0.0,79),(0.7,81),(1.4,84)], [(0.0,86),(0.7,84),(1.4,81)], [(0.0,79),(1.05,76)],
    [(0.0,77),(0.7,81),(1.4,84)], [(0.0,81),(1.05,79)], [(0.0,77),(1.05,79)], [(0.0,81),(1.05,79)],
    [(0.0,77),(0.7,81),(1.4,84)], [(0.0,81),(1.05,79)], [(0.0,77),(1.05,81)], [(0.0,77)],
]

BAR = DUR / len(chords)
for i, ch in enumerate(chords):
    st = i * BAR
    intensity = 0.72 if i < 8 else (0.82 if i < 12 else (1.06 if i < 25 else 1.12))
    for j, n in enumerate(ch):
        strings(st + j * 0.04, n + (12 if j == 0 else 0), amp=(0.017 if i < 12 else 0.026) * intensity, dur=BAR * 1.06, pan=(-0.45 if j % 2 == 0 else 0.45))
    for k, n in enumerate([ch[0], ch[2], ch[3], ch[2]]):
        if 8 <= i <= 11 and k in (1, 3): continue
        piano(st + k * (BAR / 4.0), n + (12 if k > 0 else 0), amp=(0.032 if k == 0 else 0.020) * intensity, dec=0.95, pan=(-0.22 if k % 2 == 0 else 0.22))
    for dt_m, mn in melody[i]:
        piano(st + dt_m, mn, amp=0.046 * intensity, dec=1.25, pan=-0.08)
        if i in (0, 2, 12, 15, 18, 20, 24, 26, 27):
            bell(st + dt_m + 0.015, mn + 12, amp=0.016 * intensity, dec=1.55, pan=0.25)

# SFX Layer: soft night breeze, countdown heartbeat, magical prism projection beam, healing chimes
t_w = clock(DUR)
w_env = np.clip(t_w / 1.0, 0, 1) * np.clip((DUR - t_w) / 2.0, 0, 1) * (1.0 - 0.65 * np.clip((t_w - 19.2)/0.5, 0, 1) * (1.0 - np.clip((t_w - 25.2)/1.0, 0, 1)))
add(sfx, 0.0, noise(DUR, 150, 620) * 0.008 * w_env, -0.45)
add(sfx, 0.0, noise(DUR, 180, 680) * 0.008 * w_env, 0.45)

for ts in (15.8, 16.8, 17.8, 18.8): heartbeat(ts, 0.044)
prism_hum(21.2, dur=4.5, amp=0.022)
for idx, n in enumerate((77, 81, 84, 89, 93)): bell(25.9 + idx * 0.10, n, amp=0.022, dec=2.1, pan=(-0.3 + idx * 0.15), buf=sfx)
for idx, n in enumerate((81, 84, 89, 93)): bell(32.2 + idx * 0.12, n, amp=0.020, dec=2.1, pan=(-0.2 + idx * 0.13), buf=sfx)

for buf in (bgm, sfx):
    for d, g in ((0.055, 0.10), (0.140, 0.08), (0.240, 0.06), (0.36, 0.04)):
        j = int(R * d); buf[j:] += buf[:-j, ::-1] * g
fade = np.linspace(1.0, 0.0, int(2.2 * R))[:, None]
bgm[-len(fade):] *= fade; sfx[-len(fade):] *= fade
bgm_out, sfx_out = np.tanh(bgm * 1.45), np.tanh(sfx * 1.45)
wav_write(EP_DIR / "bgm.wav", R, np.int16(bgm_out * 30000))
wav_write(EP_DIR / "sfx.wav", R, np.int16(sfx_out * 30000))

vr, vdata = wav_read(EP_DIR / "voice.wav")
vfloat = np.pad(vdata.astype(np.float64) / 32768.0, ((0, max(0, N - len(vdata))), (0, 0)))[:N]
v_env = signal.fftconvolve(np.abs(vfloat).mean(axis=1), np.ones(int(R * 0.25)) / int(R * 0.25), mode="same")
duck = np.clip(1.0 - 0.56 * np.clip(v_env / 0.045, 0.0, 1.0), 0.42, 1.0)[:, None]
mix = np.tanh((vfloat * 0.92 + bgm_out * 0.34 * duck + sfx_out * 0.50) * 1.18)
wav_write(EP_DIR / "mix_full.wav", R, np.int16(mix * 31000))
print(f"Saved EP007 bgm, sfx & mix_full ({N/R:.3f}s)")
