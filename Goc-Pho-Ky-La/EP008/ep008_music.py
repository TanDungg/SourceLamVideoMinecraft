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
rng = np.random.default_rng(20268)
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

def piano(st, note, amp=0.050, dec=0.96, pan=0.0):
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

def bell(st, note, amp=0.030, dec=1.50, pan=0.0, buf=bgm):
    t = clock(dec * 3.2 + 0.2)
    hz = 440.0 * 2.0 ** ((note - 69) / 12.0)
    w = 2.0 * pi * hz * t
    v = (0.72*np.sin(w) + 0.20*np.sin(2.756*w)*np.exp(-4.5*t) + 0.08*np.sin(5.404*w)*np.exp(-9.0*t)) * env(t, 0.002, dec, 0.08)
    add(buf, st, v * amp, pan)

def paper_slide(st, pan=0.0, amp=0.036):
    t = clock(0.24)
    add(sfx, st, noise(0.24, 1400, 5800) * env(t, 0.02, 0.07, 0.03) * amp, pan)

def key_unlock(st, pan=0.05, amp=0.044):
    for dt_k, fr in ((0.0, 1850), (0.12, 2320), (0.28, 720)):
        t = clock(0.11)
        v = (0.55*np.sin(2*pi*fr*t) + 0.45*noise(0.11, 1200, 5200)) * env(t, 0.002, 0.020, 0.01)
        add(sfx, st + dt_k, v * amp, pan)

def step_stone(st, pan=0.0, amp=0.028):
    t = clock(0.16)
    v = (0.5*np.sin(2*pi*(86*np.exp(-t*6.0))*t) + 0.5*noise(0.16, 450, 2200)*0.3) * env(t, 0.003, 0.035, 0.015)
    add(sfx, st, v * amp, pan)

def bird_chirp(st, pan=0.2, amp=0.020):
    for dt_b, f1, f2 in ((0.0, 2400, 3400), (0.16, 2800, 3900)):
        t = clock(0.13)
        fr = f1 + (f2 - f1) * np.sin(pi * t / 0.13)
        add(sfx, st + dt_b, np.sin(2*pi*np.cumsum(fr)/R) * env(t, 0.01, 0.045, 0.02) * amp, pan)

# Score: G minor postbox mystery (bars 0-11) -> Warm Bb major nostalgic postman & bright sunrise (bars 12-27)
chords = [
    (43,50,55,58), (39,51,55,58), (36,48,51,55), (38,45,50,54),
    (43,50,55,58), (41,48,53,57), (39,51,55,62), (38,45,50,54),
    (43,50,55,58), (36,48,51,55), (39,51,55,58), (38,45,50,54),
    (39,51,58,62), (41,53,60,65), (50,57,62,65), (43,55,58,62),
    (39,51,58,62), (41,53,60,65), (46,53,62,69), (41,53,60,65),
    (39,51,58,62), (50,57,62,65), (48,55,60,63), (41,53,60,65),
    (39,51,58,62), (41,53,60,65), (46,53,62,69), (46,53,62,67),
]
melody = [
    [(0.0,79),(1.05,82)], [(0.0,81),(1.05,79)], [(0.0,75),(0.75,79),(1.45,84)], [(0.0,81),(1.05,78)],
    [(0.0,79),(1.05,74)], [(0.0,77),(1.05,81)], [(0.0,82),(1.05,79)], [(0.0,78),(1.05,74)],
    [(0.0,79)], [(0.0,75),(1.05,72)], [(0.0,74),(1.05,75)], [(0.0,78)],
    [(0.0,82),(0.7,86),(1.4,89)], [(0.0,87),(0.7,86),(1.4,84)], [(0.0,86),(0.7,84),(1.4,81)], [(0.0,82),(0.7,86),(1.4,91)],
    [(0.0,89),(0.7,86),(1.4,82)], [(0.0,84),(0.7,86),(1.4,89)], [(0.0,91),(0.7,89),(1.4,86)], [(0.0,84),(1.05,81)],
    [(0.0,82),(0.7,86),(1.4,89)], [(0.0,86),(1.05,84)], [(0.0,82),(1.05,84)], [(0.0,86),(1.05,84)],
    [(0.0,82),(0.7,86),(1.4,89)], [(0.0,86),(1.05,84)], [(0.0,82),(1.05,86)], [(0.0,82)],
]

BAR = DUR / len(chords)
for i, ch in enumerate(chords):
    st = i * BAR
    intensity = 0.72 if i < 8 else (0.82 if i < 12 else (1.06 if i < 25 else 1.12))
    for j, n in enumerate(ch):
        strings(st + j * 0.04, n + (12 if j == 0 else 0), amp=(0.017 if i < 12 else 0.025) * intensity, dur=BAR * 1.06, pan=(-0.45 if j % 2 == 0 else 0.45))
    for k, n in enumerate([ch[0], ch[2], ch[3], ch[2]]):
        if 8 <= i <= 11 and k in (1, 3): continue
        piano(st + k * (BAR / 4.0), n + (12 if k > 0 else 0), amp=(0.032 if k == 0 else 0.020) * intensity, dec=0.94, pan=(-0.22 if k % 2 == 0 else 0.22))
    for dt_m, mn in melody[i]:
        piano(st + dt_m, mn, amp=0.046 * intensity, dec=1.22, pan=-0.08)
        if i in (0, 2, 12, 15, 18, 20, 24, 26, 27):
            bell(st + dt_m + 0.015, mn + 12, amp=0.016 * intensity, dec=1.50, pan=0.25)

# SFX Layer: night breeze -> envelope drop -> postman footsteps & brass key unlock -> warm reveal chime -> morning birdsong!
t_w = clock(DUR)
w_env = np.clip(t_w / 1.0, 0, 1) * np.clip((DUR - t_w) / 2.0, 0, 1)
add(sfx, 0.0, noise(DUR, 160, 620) * 0.007 * w_env, -0.45)
add(sfx, 0.0, noise(DUR, 190, 680) * 0.007 * w_env, 0.45)

paper_slide(17.1, pan=0.08, amp=0.042)
for idx, ts in enumerate((21.6, 22.4, 23.2, 24.0, 24.8)): step_stone(ts, pan=(-0.15 if idx % 2 else 0.15), amp=0.028)
key_unlock(25.35, pan=0.05, amp=0.048)
for idx, n in enumerate((82, 86, 89, 94)): bell(27.5 + idx * 0.11, n, amp=0.021, dec=2.0, pan=(-0.25 + idx * 0.16), buf=sfx)
paper_slide(40.2, pan=-0.1, amp=0.034)
# Morning golden sunrise birdsong & card reveal!
bird_chirp(45.5, pan=-0.35, amp=0.022)
bird_chirp(47.2, pan=0.30, amp=0.020)
paper_slide(50.8, pan=0.0, amp=0.036)
for idx, n in enumerate((86, 89, 94, 98)): bell(51.2 + idx * 0.11, n, amp=0.020, dec=2.0, pan=(-0.2 + idx * 0.14), buf=sfx)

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
print(f"Saved EP008 bgm, sfx & mix_full ({N/R:.3f}s)")
