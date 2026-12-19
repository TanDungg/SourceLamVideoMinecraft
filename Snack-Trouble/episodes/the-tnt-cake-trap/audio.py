import asyncio
import hashlib
import json
import subprocess as sp
from math import gcd
from pathlib import Path

import edge_tts
import numpy as np
from scipy import signal
from scipy.io.wavfile import read as wav_read, write as wav_write

R = 48000
FPS = 24
DUR = 32.0
N = int(R * DUR)
N_FRAMES = int(round(DUR * FPS))  # 768

EP_DIR = Path(__file__).resolve().parent
OUT_DIR = EP_DIR / "output"
VOICE_DIR = EP_DIR / "voice_clips"
SFX_LIB = Path(__file__).resolve().parents[2] / "sfx"

OUT_DIR.mkdir(parents=True, exist_ok=True)
VOICE_DIR.mkdir(parents=True, exist_ok=True)

song = np.zeros((N, 2), dtype=np.float64)
fx = np.zeros((N, 2), dtype=np.float64)
jax_vox = np.zeros((N, 2), dtype=np.float64)
bruno_vox = np.zeros((N, 2), dtype=np.float64)
jax_mono = np.zeros(N, dtype=np.float64)
bruno_mono = np.zeros(N, dtype=np.float64)
rng = np.random.default_rng(3601)
pi = np.pi


def clock(d: float) -> np.ndarray:
    return np.arange(max(1, int(R * d))) / R


def add(st: float, v: np.ndarray, pan: float = 0.0, a: np.ndarray = fx):
    i = round(st * R)
    if i < 0:
        cut = -i
        if cut >= len(v):
            return
        v = v[cut:]
        i = 0
    n = min(len(v), N - i)
    if n < 2:
        return
    pan = max(-0.95, min(0.95, pan))
    a[i : i + n, 0] += v[:n] * ((1.0 - pan) ** 0.5)
    a[i : i + n, 1] += v[:n] * ((1.0 + pan) ** 0.5)


def env(t: np.ndarray, att: float, dec: float, fall: float = 0.02) -> np.ndarray:
    return (
        (1.0 - np.exp(-t / max(1e-4, att)))
        * np.exp(-t / max(1e-4, dec))
        * np.minimum(1.0, (t[-1] - t) / max(1e-4, fall))
    )


def tone(st: float, note: int, amp: float = 0.05, d: float = 0.45, kind: int = 0, pan: float = 0.0):
    t = clock(d * 3.5 + 0.12)
    hz = 440.0 * (2.0 ** ((note - 69) / 12.0))
    w = 2 * pi * hz * t
    if kind == 0:  # playful pizzicato pluck
        v = (0.78 * np.sin(w + 0.25 * np.exp(-t * 8) * np.sin(2 * w)) + 0.22 * np.sin(2 * w) * np.exp(-6 * t)) * env(t, 0.003, d)
    elif kind == 1:  # marimba mallet
        v = (0.85 * np.sin(w) + 0.15 * np.sin(4.0 * w) * np.exp(-22 * t)) * env(t, 0.002, d)
    elif kind == 2:  # warm bass bounce
        v = (0.85 * np.sin(w) + 0.18 * np.sin(2 * w)) * env(t, 0.006, d)
    else:  # bright chime accent
        v = (0.75 * np.sin(w) + 0.20 * np.sin(2.7 * w) * np.exp(-7 * t)) * env(t, 0.002, d)
    add(st, v * amp, pan, song)


def noise(d: float, lo: float, hi: float) -> np.ndarray:
    lo = max(40.0, min(lo, R * 0.45))
    hi = max(lo + 40.0, min(hi, R * 0.48))
    sos = signal.butter(2, [lo, hi], btype="bandpass", fs=R, output="sos")
    a = signal.sosfilt(sos, rng.normal(size=max(16, int(R * d))))
    return a / (a.std() + 1e-7)


def load_sfx(rel_path: str):
    p = SFX_LIB / rel_path
    if not p.exists():
        return None
    sr, data = wav_read(p)
    arr = data.astype(np.float64)
    if arr.ndim == 2:
        arr = arr.mean(axis=1)
    if np.issubdtype(data.dtype, np.integer):
        arr /= float(np.iinfo(data.dtype).max)
    else:
        mx = np.max(np.abs(arr))
        if mx > 1.0:
            arr /= mx
    if sr != R:
        g = gcd(sr, R)
        arr = signal.resample_poly(arr, R // g, sr // g)
    mx = np.max(np.abs(arr))
    if mx > 1e-6:
        arr = arr / mx
    return arr


def thud(st: float, hz: float = 120.0, amp: float = 0.14, dec: float = 0.07, pan: float = 0.0):
    t = clock(dec * 5.0)
    a = np.sin(2 * pi * hz * (t + 0.01 * (1 - np.exp(-t * 140)))) * env(t, 0.001, dec)
    b = noise(dec * 5.0, 350, 3600) * env(t, 0.001, dec * 0.25) * 0.22
    add(st, amp * (a + b), pan, fx)


def beep(st: float, hz: float = 980.0, amp: float = 0.11, d: float = 0.075, pan: float = 0.0):
    t = clock(d)
    v = (0.85 * np.sin(2 * pi * hz * t) + 0.15 * np.sin(4 * pi * hz * t)) * env(t, 0.002, d * 0.65, 0.01)
    add(st, v * amp, pan, fx)


def whoosh(st: float, d: float = 0.28, amp: float = 0.075, pan: float = 0.0):
    t = clock(d)
    v = noise(d, 260, 2600) * (np.sin(pi * t / d) ** 2.2) * amp
    add(st, v, pan, fx)


def boing(st: float, d: float = 0.38, amp: float = 0.13, pan: float = 0.0):
    t = clock(d)
    f = 220 + 280 * (t / d) + 35 * np.sin(2 * pi * 24 * t)
    w = 2 * pi * np.cumsum(f) / R
    v = np.sin(w) * env(t, 0.004, d * 0.55, 0.03) * amp
    add(st, v, pan, fx)


# ==============================================================================
# 1. VOICE SYNTHESIS (edge_tts) + CONDITIONING + EXACT LIP-SYNC TIMELINE
# ==============================================================================
VOICE_SPECS = [
    # (id, speaker, start_s, max_dur_s, pan, voice, rate, pitch, text)
    ("b01", "bruno", 0.20, 1.85, 0.15, "en-US-AndrewMultilingualNeural", "+8%", "-8Hz", "Heh! Let's see him steal THIS cake!"),
    ("j01", "jax", 2.95, 1.40, -0.18, "en-US-GuyNeural", "+10%", "+11Hz", "Ooh! Chocolate cake!"),
    ("j02", "jax", 4.55, 1.10, -0.12, "en-US-GuyNeural", "+14%", "+14Hz", "Whoa—a trap?!"),
    ("j03", "jax", 5.85, 1.20, -0.12, "en-US-GuyNeural", "+10%", "+11Hz", "Hah! Easy fix!"),
    ("j04", "jax", 7.70, 1.10, -0.15, "en-US-GuyNeural", "+10%", "+11Hz", "Grab the cake..."),
    ("j05", "jax", 9.05, 1.05, -0.12, "en-US-GuyNeural", "+10%", "+11Hz", "Brick swap!"),
    ("j06", "jax", 10.75, 1.65, -0.08, "en-US-GuyNeural", "+10%", "+11Hz", "Not a single beep!"),
    ("j07", "jax", 12.85, 1.95, -0.12, "en-US-GuyNeural", "+10%", "+11Hz", "Two hundred IQ! Cake is mine!"),
    ("b02", "bruno", 15.05, 1.05, 0.25, "en-US-AndrewMultilingualNeural", "+8%", "-8Hz", "Nice try, bro..."),
    ("b03", "bruno", 16.28, 1.15, 0.25, "en-US-AndrewMultilingualNeural", "+8%", "-8Hz", "Boom time!"),
    ("j08", "jax", 18.05, 1.45, -0.05, "en-US-GuyNeural", "+14%", "+14Hz", "Wait... why is it beeping?!"),
    ("j09", "jax", 19.65, 1.45, 0.00, "en-US-GuyNeural", "+18%", "+16Hz", "Uh-oh... NO NO NO!"),
    ("j10", "jax", 22.30, 1.15, -0.10, "en-US-GuyNeural", "+10%", "+10Hz", "Bleh! What the—?!"),
    ("j11", "jax", 23.85, 1.55, -0.05, "en-US-GuyNeural", "-6%", "+4Hz", "Ugh... seriously?!"),
    ("b04", "bruno", 25.85, 2.40, 0.20, "en-US-AndrewMultilingualNeural", "+8%", "-8Hz", "Haha! Oh man, look at your face!"),
    ("b05", "bruno", 28.85, 1.95, 0.18, "en-US-AndrewMultilingualNeural", "+8%", "-8Hz", "Better luck next time!"),
]

CACHE_META = VOICE_DIR / "cache.json"
cache = json.loads(CACHE_META.read_text(encoding="utf-8")) if CACHE_META.exists() else {}


def spec_hash(voice: str, rate: str, pitch: str, text: str) -> str:
    return hashlib.sha1(f"{voice}|{rate}|{pitch}|{text}".encode("utf-8")).hexdigest()[:16]


async def synth_missing_voices():
    tasks = []
    for cid, spk, st, md, pan, voice, rate, pitch, text in VOICE_SPECS:
        h = spec_hash(voice, rate, pitch, text)
        mp3 = VOICE_DIR / f"{cid}.mp3"
        if cache.get(cid) != h or not mp3.exists() or mp3.stat().st_size < 256:
            tasks.append((cid, h, mp3, voice, rate, pitch, text))
    for cid, h, mp3, voice, rate, pitch, text in tasks:
        print(f"[voice] Synthesizing {cid} ({voice}): {text}")
        comm = edge_tts.Communicate(text=text, voice=voice, rate=rate, pitch=pitch)
        await comm.save(str(mp3))
        if not mp3.exists() or mp3.stat().st_size < 256:
            raise RuntimeError(f"edge_tts returned empty audio for {cid}")
        cache[cid] = h
        wav_p = VOICE_DIR / f"{cid}_48k.wav"
        if wav_p.exists():
            wav_p.unlink()
    CACHE_META.write_text(json.dumps(cache, indent=2), encoding="utf-8")


asyncio.run(synth_missing_voices())


def trim_silence(arr: np.ndarray, pad_ms: float = 20.0) -> np.ndarray:
    mx = float(np.max(np.abs(arr)))
    if mx < 1e-6:
        return arr
    idx = np.where(np.abs(arr) > 0.015 * mx)[0]
    if len(idx) == 0:
        return arr
    pad = int(R * pad_ms / 1000.0)
    lo = max(0, int(idx[0]) - pad)
    hi = min(len(arr), int(idx[-1]) + pad + 1)
    return arr[lo:hi]


def condition_voice(arr: np.ndarray, target_dbfs: float = -14.0) -> np.ndarray:
    # 110 Hz 2nd-order highpass + gentle +2.5 dB presence lift around 2.8 kHz
    hp = signal.butter(2, 110.0, btype="highpass", fs=R, output="sos")
    x = signal.sosfilt(hp, arr)
    bp = signal.butter(2, [2000.0, 4000.0], btype="bandpass", fs=R, output="sos")
    x = x + 0.34 * signal.sosfilt(bp, x)
    # 5ms fade edges to avoid clicks
    fe = min(len(x) // 4, int(0.005 * R))
    if fe > 1:
        x[:fe] *= np.linspace(0.0, 1.0, fe)
        x[-fe:] *= np.linspace(1.0, 0.0, fe)
    rms = float(np.sqrt(np.mean(x * x)) + 1e-8)
    target_rms = 10.0 ** (target_dbfs / 20.0)
    x = x * (target_rms / rms)
    return np.tanh(x * 0.95)


print("\n--- VOICE TIMELINE ---")
placed_intervals = []
for cid, spk, st, max_dur, pan, voice, rate, pitch, text in VOICE_SPECS:
    mp3 = VOICE_DIR / f"{cid}.mp3"
    raw_wav = VOICE_DIR / f"{cid}_48k.wav"
    if not raw_wav.exists():
        sp.run(["ffmpeg", "-y", "-v", "error", "-i", str(mp3), "-ar", str(R), "-ac", "1", str(raw_wav)], check=True)
    sr, data = wav_read(raw_wav)
    arr = data.astype(np.float64) / 32768.0
    arr = trim_silence(arr, 20.0)
    dur_s = len(arr) / R
    if dur_s > max_dur:
        ratio = min(1.25, dur_s / max_dur + 0.02)
        fast_wav = VOICE_DIR / f"{cid}_fast.wav"
        trimmed_tmp = VOICE_DIR / f"{cid}_trim.wav"
        wav_write(trimmed_tmp, R, np.int16(np.clip(arr, -1.0, 1.0) * 32767))
        sp.run(
            ["ffmpeg", "-y", "-v", "error", "-i", str(trimmed_tmp), "-af", f"atempo={ratio:.4f}", "-ar", str(R), "-ac", "1", str(fast_wav)],
            check=True,
        )
        _, fast_data = wav_read(fast_wav)
        arr = trim_silence(fast_data.astype(np.float64) / 32768.0, 15.0)
        dur_s = len(arr) / R
        if dur_s > max_dur:
            arr = arr[: int(max_dur * R)]
            dur_s = len(arr) / R
    arr = condition_voice(arr, target_dbfs=-14.0)
    end_s = st + len(arr) / R
    if placed_intervals:
        prev_id, prev_st, prev_end = placed_intervals[-1]
        assert st >= prev_end - 0.01, f"Overlap between {prev_id} ({prev_end:.3f}s) and {cid} ({st:.3f}s)"
    placed_intervals.append((cid, st, end_s))
    print(f"[{cid}] {spk:5s} {st:5.2f}..{end_s:5.2f}s ({len(arr)/R:.2f}s <= {max_dur:.2f}s) | {text}")

    target_st = jax_vox if spk == "jax" else bruno_vox
    target_mono = jax_mono if spk == "jax" else bruno_mono
    add(st, arr, pan, target_st)
    i0 = round(st * R)
    n0 = min(len(arr), N - i0)
    if n0 > 0:
        target_mono[i0 : i0 + n0] += arr[:n0]

# Compute per-frame RMS mouth envelopes -> output/voice_envelope.h
spf = R // FPS  # 2000 samples per frame at 24fps, 48kHz
jax_rms = np.array([np.sqrt(np.mean(jax_mono[f * spf : (f + 1) * spf] ** 2)) for f in range(N_FRAMES)])
bruno_rms = np.array([np.sqrt(np.mean(bruno_mono[f * spf : (f + 1) * spf] ** 2)) for f in range(N_FRAMES)])

REF_RMS = 0.22
jax_mouth = np.clip((jax_rms / REF_RMS) ** 0.72, 0.0, 1.0)
bruno_mouth = np.clip((bruno_rms / REF_RMS) ** 0.72, 0.0, 1.0)
jax_mouth[jax_mouth < 0.06] = 0.0
bruno_mouth[bruno_mouth < 0.06] = 0.0

env_lines = [
    "#pragma once",
    f"const int VOICE_FRAMES = {N_FRAMES};",
    "const float JAX_MOUTH[VOICE_FRAMES] = {",
    "    " + ", ".join(f"{v:.3f}f" for v in jax_mouth),
    "};",
    "const float BRUNO_MOUTH[VOICE_FRAMES] = {",
    "    " + ", ".join(f"{v:.3f}f" for v in bruno_mouth),
    "};",
]
(OUT_DIR / "voice_envelope.h").write_text("\n".join(env_lines) + "\n", encoding="utf-8")
print(f"\n[lip-sync] Wrote voice_envelope.h (Jax active frames: {int((jax_mouth > 0).sum())}, Bruno active frames: {int((bruno_mouth > 0).sum())})")

# ==============================================================================
# 2. RICH COMEDY SFX & REAL FOLEY LAYERS
# ==============================================================================
sfx_pop = load_sfx("stickman/pop.wav")
sfx_bonk = load_sfx("stickman/bonk.wav")
sfx_boom = load_sfx("stickman/boom.wav")
sfx_ding = load_sfx("stickman/ding.wav")
sfx_whoosh = load_sfx("stickman/whoosh.wav")
sfx_vboom = load_sfx("history/boom.wav")
sfx_tick = load_sfx("history/tick.wav")

# Room tone subtle warm kitchen ambience (-38 dB)
add(0.0, noise(DUR, 180, 1400) * 0.0035, -0.3, fx)
add(0.0, noise(DUR, 200, 1600) * 0.0035, 0.3, fx)

# 0.85s: Prank box + cake set down + quartz/ceramic clink
thud(0.85, 185.0, 0.11, 0.055, 0.10)
beep(0.86, 2320.0, 0.045, 0.04, 0.10)

# 1.45s: Arming double-chirp
beep(1.42, 1180.0, 0.065, 0.055, 0.0)
beep(1.50, 1520.0, 0.075, 0.065, 0.0)

# 2.70-4.35s: Sneaky cartoon tiptoe steps + pizzicato step accents
for i, s in enumerate(np.arange(2.70, 4.35, 0.275)):
    thud(s, 145 + (i % 2) * 35, 0.055, 0.032, -0.45)
    tt = clock(0.065)
    f0 = 420.0 if (i % 2 == 0) else 520.0
    add(s, np.sin(2 * pi * f0 * (1.0 + 0.8 * tt) * tt) * env(tt, 0.001, 0.025) * 0.055, -0.45, fx)

# 4.52s: Record-scratch / comic gasp + pop when '!' pops above Jax
if sfx_pop is not None:
    add(4.52, sfx_pop * 0.28, -0.25, fx)
t_sc = clock(0.18)
add(4.52, noise(0.18, 900, 3800) * np.sin(2 * pi * 28 * t_sc) * env(t_sc, 0.002, 0.08) * 0.14, -0.25, fx)
thud(4.52, 85.0, 0.16, 0.09, -0.25)

# 5.80s: Sparkling IDEA DING! synced to glowing lightbulb
if sfx_ding is not None:
    add(5.80, sfx_ding * 0.26, -0.22, fx)
beep(5.80, 1568.0, 0.09, 0.18, -0.22)
beep(5.86, 2093.0, 0.07, 0.22, -0.18)

# 7.65s: Cake lift whoosh
if sfx_whoosh is not None:
    add(7.65, sfx_whoosh * 0.22, -0.20, fx)
else:
    whoosh(7.65, 0.26, 0.07, -0.20)

# 8.95s: Heavy brick slam + metallic plate clank
if sfx_bonk is not None:
    add(8.95, sfx_bonk * 0.34, 0.0, fx)
thud(8.95, 95.0, 0.24, 0.095, 0.0)
beep(8.97, 680.0, 0.08, 0.06, 0.0)

# 12.82s: Victory sparkle arpeggio + joyful hop boings (13.20s & 14.05s)
for idx, n in enumerate([72, 76, 79, 84]):
    hz = 440.0 * (2.0 ** ((n - 69) / 12.0))
    tt = clock(0.28)
    add(12.82 + idx * 0.045, np.sin(2 * pi * hz * tt) * env(tt, 0.002, 0.14) * 0.065, -0.15, fx)
boing(13.20, 0.24, 0.095, -0.15)
boing(14.05, 0.24, 0.095, -0.15)

# 15.00s: Twist VINE BOOM right on cut to Bruno in doorway
if sfx_vboom is not None:
    add(15.00, sfx_vboom * 0.32, 0.15, fx)
t_vb = clock(0.55)
add(15.00, np.sin(2 * pi * (88.0 * np.exp(-t_vb * 5.2) + 36.0) * t_vb) * env(t_vb, 0.002, 0.28) * 0.32, 0.10, fx)

# 16.15s: Crisp mechanical remote CLICK + RF chirp
if sfx_tick is not None:
    add(16.15, sfx_tick * 0.35, 0.45, fx)
thud(16.15, 480.0, 0.15, 0.025, 0.45)
beep(16.18, 1950.0, 0.10, 0.08, 0.45)

# 17.60-21.15s: Escalating alarm beeps + rising pressure-hiss swell
t_b = 17.60
step = 0.28
while t_b < 21.10:
    u = (t_b - 17.60) / 3.50
    beep(t_b, 860.0 + 960.0 * u, 0.095 + 0.055 * u, max(0.045, step * 0.55), 0.0)
    t_b += step
    step = max(0.072, step * 0.87)

# Swept pressure hiss (17.8 -> 21.18s)
d_hiss = 3.38
t_h = clock(d_hiss)
raw_hiss = rng.normal(size=len(t_h))
chunks = []
seg_n = len(t_h) // 16
for k in range(16):
    i0 = k * seg_n
    i1 = len(t_h) if k == 15 else (k + 1) * seg_n
    fc = 900.0 + (k / 15.0) * 2700.0
    sos = signal.butter(2, [fc * 0.65, min(R * 0.45, fc * 1.45)], btype="bandpass", fs=R, output="sos")
    chunks.append(signal.sosfilt(sos, raw_hiss[i0:i1]))
hiss_band = np.concatenate(chunks)
hiss_band /= np.std(hiss_band) + 1e-7
add(17.80, hiss_band * ((t_h / d_hiss) ** 1.8) * 0.055, 0.0, fx)

# 19.60s: Cartoon sweat-drop gulp/pop + rising tension sting
if sfx_pop is not None:
    add(19.60, sfx_pop * 0.24, -0.10, fx)
t_g = clock(0.22)
add(19.60, np.sin(2 * pi * (240.0 + 480.0 * (t_g / 0.22)) * t_g) * env(t_g, 0.005, 0.12) * 0.085, -0.10, fx)

# 21.20s: MEGA KA-POOF SPLAT!
if sfx_boom is not None:
    add(21.20, sfx_boom * 0.42, 0.0, fx)
t_ex = clock(1.05)
sub_ex = np.sin(2 * pi * (145.0 * np.exp(-t_ex * 7.0) + 40.0) * t_ex) * env(t_ex, 0.002, 0.30) * 0.42
puff_ex = noise(1.05, 180, 4800) * env(t_ex, 0.003, 0.24) * 0.32
add(21.20, sub_ex + puff_ex, 0.0, fx)
boing(21.28, 0.42, 0.12, -0.20)
for k in range(12):
    dt_k = 0.14 + k * 0.034
    tt = clock(0.06)
    f_k = 440.0 + 190.0 * (k % 4)
    add(21.20 + dt_k, np.sin(2 * pi * f_k * (tt + 0.22 * tt * tt / 0.06)) * env(tt, 0.001, 0.020) * 0.075, rng.uniform(-0.55, 0.55), fx)
# Terracotta brick clatter landing on counter at 22.02s
thud(22.02, 130.0, 0.14, 0.055, -0.35)
thud(22.10, 170.0, 0.08, 0.035, -0.35)

# 23.75s: Comic sad wah-wah trombone slide under frosted Jax glare
wah_notes = [(311.1, 0.24), (293.7, 0.24), (277.2, 0.24), (261.6, 0.52)]
wt = 23.75
for idx, (hz, d_w) in enumerate(wah_notes):
    tt = clock(d_w)
    f_inst = hz * (1.0 - 0.08 * (tt / d_w) if idx == 3 else 1.0) * (1.0 + 0.015 * np.sin(2 * pi * 6.5 * tt))
    w = 2 * pi * np.cumsum(f_inst) / R
    v = (0.65 * np.sin(w) + 0.25 * np.sin(2 * w) + 0.10 * np.sin(3 * w)) * env(tt, 0.015, d_w * 0.72, 0.04) * 0.085
    add(wt, v, -0.10, fx)
    wt += d_w * 0.92

# 24.60-26.40s: Bruno brisk triumphant walk-in + whoosh
if sfx_whoosh is not None:
    add(24.60, sfx_whoosh * 0.18, 0.35, fx)
else:
    whoosh(24.60, 0.30, 0.06, 0.35)
for s in np.arange(24.60, 26.40, 0.26):
    thud(s, 135.0, 0.065, 0.032, 0.35)

# 27.70s: Cake swoop from Jax to Bruno
if sfx_whoosh is not None:
    add(27.70, sfx_whoosh * 0.22, 0.10, fx)
else:
    whoosh(27.70, 0.28, 0.065, 0.10)
if sfx_pop is not None:
    add(27.72, sfx_pop * 0.20, 0.10, fx)

# 28.75s: Bright victory chime chord + cheeky wink pop (30.00s)
if sfx_ding is not None:
    add(28.75, sfx_ding * 0.24, 0.20, fx)
for idx, n in enumerate([74, 78, 81, 86]):
    tone(28.75 + idx * 0.055, n, 0.055, 0.55, 3, 0.20)
if sfx_pop is not None:
    add(30.00, sfx_pop * 0.25, 0.22, fx)

# 30.25s: Juicy nose cream PLOP! + snappy comedic ending chord
tt = clock(0.09)
add(30.25, np.sin(2 * pi * 540.0 * (tt + 0.42 * tt * tt / 0.09)) * env(tt, 0.002, 0.032) * 0.15, -0.25, fx)
for n in [72, 76, 79]:
    tone(30.85, n, 0.045, 0.35, 0, 0.0)

# ==============================================================================
# 3. VOICE-DUCKED UPBEAT COMEDY BGM
# ==============================================================================
bpm = 132.0
beat = 60.0 / bpm
prog = [(48, 55, 60, 64), (45, 52, 57, 60), (41, 48, 53, 57), (43, 50, 55, 59)]
sneak_mel = [72, 76, 75, 76, 79, 76, 72, 67, 69, 72, 71, 72, 76, 74, 72, 67]

b = 0
while b * beat < DUR - 0.6:
    t_now = b * beat
    # Silence BGM cleanly during Twist Boom & Explosion Climax so SFX + Voice dominate
    if (14.95 <= t_now <= 15.55) or (19.55 <= t_now <= 22.35):
        b += 1
        continue
    bar = (b // 4) % len(prog)
    chord = prog[bar]
    if b % 2 == 0:
        tone(t_now, chord[0], 0.070, 0.22, 2, -0.15)
    else:
        tone(t_now, chord[2], 0.042, 0.16, 0, 0.20)
    m_note = sneak_mel[b % len(sneak_mel)]
    if t_now >= 23.2:
        m_note += 12 if (b % 4 == 0) else 0
    tone(t_now, m_note, 0.046, 0.18, 1, -0.1 if b % 2 == 0 else 0.1)
    if t_now >= 23.2 and b % 2 == 0:
        tone(t_now + beat * 0.5, chord[3], 0.030, 0.12, 0, 0.28)
    # Light offbeat shaker percussion when groove is playing
    if t_now < 14.95 or t_now > 23.2:
        shk = noise(0.045, 4200, 9500) * env(clock(0.045), 0.002, 0.014) * 0.014
        add(t_now + beat * 0.5, shk, 0.25 if (b % 2) else -0.25, song)
    b += 1

# Sidechain voice ducking envelope (40ms attack / 160ms release)
vox_st = jax_vox + bruno_vox
vox_abs = np.max(np.abs(vox_st), axis=1)
alpha_att = 1.0 - np.exp(-1.0 / (0.040 * R))
alpha_rel = 1.0 - np.exp(-1.0 / (0.160 * R))
voice_env = np.zeros(N, dtype=np.float64)
cur = 0.0
for idx in range(N):
    v = vox_abs[idx]
    cur += (alpha_att if v > cur else alpha_rel) * (v - cur)
    voice_env[idx] = cur
# Normalize voice_env softly to 0..1 where active speech ~ 0.85..1.0
duck = np.clip(voice_env / 0.25, 0.0, 1.0)
ducked_song = song * (1.0 - 0.52 * duck)[:, None]

# Gentle master fade out last 0.45s
fade_n = int(0.45 * R)
fade = np.linspace(1.0, 0.0, fade_n)[:, None]
vox_st[-fade_n:] *= fade
fx[-fade_n:] *= fade
ducked_song[-fade_n:] *= fade

sfx_mix = np.tanh(vox_st * 1.15 + fx * 1.10)
full_mix = np.tanh(vox_st * 1.15 + fx * 1.05 + ducked_song * 0.62)

wav_write(OUT_DIR / "sfx_only.wav", R, np.int16(np.clip(sfx_mix, -1.0, 1.0) * 31500))
wav_write(OUT_DIR / "full_mix.wav", R, np.int16(np.clip(full_mix, -1.0, 1.0) * 31500))
print("[audio] Wrote voice_envelope.h, sfx_only.wav & full_mix.wav cleanly.")
