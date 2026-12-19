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
rng = np.random.default_rng(3605)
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
    if kind == 0:
        v = (0.78 * np.sin(w + 0.25 * np.exp(-t * 8) * np.sin(2 * w)) + 0.22 * np.sin(2 * w) * np.exp(-6 * t)) * env(t, 0.003, d)
    elif kind == 1:
        v = (0.85 * np.sin(w) + 0.15 * np.sin(4.0 * w) * np.exp(-22 * t)) * env(t, 0.002, d)
    elif kind == 2:
        v = (0.85 * np.sin(w) + 0.18 * np.sin(2 * w)) * env(t, 0.006, d)
    else:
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


def boing(st: float, d: float = 0.38, amp: float = 0.12, pan: float = 0.0):
    t = clock(d)
    f = 220 + 280 * (t / d) + 35 * np.sin(2 * pi * 24 * t)
    w = 2 * pi * np.cumsum(f) / R
    v = np.sin(w) * env(t, 0.004, d * 0.55, 0.03) * amp
    add(st, v, pan, fx)


# ==============================================================================
# 1. VOICE SYNTHESIS (edge_tts)
# ==============================================================================
VOICE_SPECS = [
    ("b01", "bruno", 0.20, 2.05, 0.15, "en-US-AndrewNeural", "+10%", "-8Hz", "My masterpiece triple burger! Nobody touches it!"),
    ("j01", "jax", 2.85, 1.65, -0.15, "en-US-GuyNeural", "+12%", "+11Hz", "Whoa... a triple burger?! Delivery time!"),
    ("j02", "jax", 4.70, 1.05, -0.12, "en-US-GuyNeural", "+10%", "+11Hz", "Too far to sneak..."),
    ("j03", "jax", 5.90, 1.35, -0.12, "en-US-GuyNeural", "+10%", "+11Hz", "Good thing I brought my DRONE!"),
    ("j04", "jax", 7.65, 1.80, -0.12, "en-US-GuyNeural", "+10%", "+11Hz", "Drop the claw... target locked!"),
    ("j05", "jax", 11.15, 1.85, -0.10, "en-US-GuyNeural", "+10%", "+12Hz", "Haha! Air-mail burger! Genius!"),
    ("b02", "bruno", 13.60, 2.05, 0.25, "en-US-AndrewNeural", "+8%", "-8Hz", "Air-mail, huh? Try a little turbulence!"),
    ("j06", "jax", 16.05, 1.90, -0.05, "en-US-GuyNeural", "+16%", "+15Hz", "HEY! My drone! It's going CRAZY!"),
    ("j07", "jax", 18.50, 1.85, 0.00, "en-US-GuyNeural", "+18%", "+16Hz", "Pull up! PULL UP! NO NO NO!"),
    ("j08", "jax", 22.25, 1.50, -0.10, "en-US-GuyNeural", "-4%", "+6Hz", "Ugh... ketchup in my eyebrows..."),
    ("j09", "jax", 24.00, 1.65, -0.05, "en-US-GuyNeural", "-8%", "+4Hz", "There goes my pilot's license..."),
    ("b03", "bruno", 26.05, 2.35, 0.20, "en-US-AndrewNeural", "+8%", "-8Hz", "Haha! Five-star drone delivery! Thanks, bro!"),
    ("b04", "bruno", 29.00, 1.35, 0.18, "en-US-AndrewNeural", "+8%", "-8Hz", "Best burger ever!"),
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
        for attempt in range(4):
            v_try = voice if attempt < 2 else ("en-US-BrianNeural" if voice.startswith("en-US-Andrew") else voice)
            try:
                comm = edge_tts.Communicate(text=text, voice=v_try, rate=rate, pitch=pitch)
                await comm.save(str(mp3))
                if mp3.exists() and mp3.stat().st_size >= 256:
                    break
            except Exception as exc:
                if attempt == 3:
                    raise
                print(f"  retry {attempt + 1} for {cid} ({v_try}): {exc}")
                await asyncio.sleep(1.5 * (attempt + 1))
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
    hp = signal.butter(2, 110.0, btype="highpass", fs=R, output="sos")
    x = signal.sosfilt(hp, arr)
    bp = signal.butter(2, [2000.0, 4000.0], btype="bandpass", fs=R, output="sos")
    x = x + 0.34 * signal.sosfilt(bp, x)
    fe = min(len(x) // 4, int(0.005 * R))
    if fe > 1:
        x[:fe] *= np.linspace(0.0, 1.0, fe)
        x[-fe:] *= np.linspace(1.0, 0.0, fe)
    rms = float(np.sqrt(np.mean(x * x)) + 1e-8)
    target_rms = 10.0 ** (target_dbfs / 20.0)
    x = x * (target_rms / rms)
    return np.tanh(x * 0.95)


print("\n--- EP5 VOICE TIMELINE ---")
placed_intervals = []
for cid, spk, st, max_dur, pan, voice, rate, pitch, text in VOICE_SPECS:
    mp3 = VOICE_DIR / f"{cid}.mp3"
    raw_wav = VOICE_DIR / f"{cid}_48k.wav"
    if not raw_wav.exists():
        sp.run(["ffmpeg", "-y", "-v", "error", "-i", str(mp3), "-ar", str(R), "-ac", "1", str(raw_wav)], check=True)
    sr, data = wav_read(raw_wav)
    arr = trim_silence(data.astype(np.float64) / 32768.0, 20.0)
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
        if len(arr) / R > max_dur:
            arr = arr[: int(max_dur * R)]
    arr = condition_voice(arr, target_dbfs=-14.0)
    end_s = st + len(arr) / R
    if placed_intervals:
        prev_id, prev_st, prev_end = placed_intervals[-1]
        assert st >= prev_end - 0.01, f"Overlap between {prev_id} ({prev_end:.3f}s) and {cid} ({st:.3f}s)"
    placed_intervals.append((cid, st, end_s))
    print(f"[{cid}] {spk:5s} {st:5.2f}..{end_s:5.2f}s ({len(arr)/R:.2f}s <= {max_dur:.2f}s) | {text}")

    add(st, arr, pan, jax_vox if spk == "jax" else bruno_vox)
    i0 = round(st * R)
    n0 = min(len(arr), N - i0)
    if n0 > 0:
        (jax_mono if spk == "jax" else bruno_mono)[i0 : i0 + n0] += arr[:n0]

spf = R // FPS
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
print(f"[lip-sync] Wrote voice_envelope.h (Jax active frames: {int((jax_mouth > 0).sum())}, Bruno active frames: {int((bruno_mouth > 0).sum())})")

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

# Subtle outdoor sunny breeze ambience (-38 dB)
add(0.0, noise(DUR, 220, 1800) * 0.0032, -0.35, fx)
add(0.0, noise(DUR, 250, 2000) * 0.0032, 0.35, fx)

thud(0.85, 175.0, 0.11, 0.05, 0.05)  # Burger plate set down
for s in np.arange(2.50, 3.80, 0.26):
    thud(s, 145, 0.05, 0.03, -0.35)
if sfx_pop is not None:
    add(4.65, sfx_pop * 0.25, -0.2, fx)
if sfx_ding is not None:
    add(5.85, sfx_ding * 0.28, -0.2, fx)
beep(5.85, 1568.0, 0.09, 0.18, -0.2)

# 7.20-20.80s: Quadcopter rotor buzz (steady hum then wild wobbling pitch after water blast!)
d_dr = 13.60
t_dr = clock(d_dr)
erratic = np.clip((t_dr - 8.6) / 4.8, 0.0, 1.0)
f_rot = 168.0 + 45.0 * erratic + 55.0 * erratic * np.sin(2 * pi * 11.0 * t_dr)
w_rot = 2 * pi * np.cumsum(f_rot) / R
rot_sig = (0.55 * np.sin(w_rot) + 0.30 * np.sin(2 * w_rot) + 0.15 * np.sin(3 * w_rot)) * 0.048 * env(t_dr, 0.20, 25.0, 0.10)
add(7.20, rot_sig, -0.05, fx)

# 9.60s: Grapple claw CLICK onto burger!
if sfx_tick is not None:
    add(9.60, sfx_tick * 0.34, 0.0, fx)
beep(9.62, 1680.0, 0.09, 0.07, 0.0)

# 13.55s: Twist VINE BOOM when Bruno steps out holding super water blaster
if sfx_vboom is not None:
    add(13.55, sfx_vboom * 0.32, 0.20, fx)

# 15.80-17.60s: High-pressure water stream PSSSHH + electric short-circuit ZAP-ZAP!
t_ws = clock(1.85)
add(15.80, noise(1.85, 900, 5600) * np.sin(pi * t_ws / 1.85) * 0.11, 0.25, fx)
for kz in [16.10, 16.55, 17.05]:
    beep(kz, 2400.0, 0.11, 0.07, 0.0)
    add(kz, noise(0.08, 1800, 6200) * 0.14, 0.0, fx)

# 17.85s: Burger lands back cleanly on Bruno's side of table
thud(17.95, 155.0, 0.12, 0.05, 0.35)

# 18.50s: Sweat-drop pop + diving drone whistle (19.9->20.8s)
if sfx_pop is not None:
    add(18.50, sfx_pop * 0.25, -0.10, fx)
t_dv = clock(0.90)
f_dv = 1100.0 - 520.0 * (t_dv / 0.90)
add(19.90, np.sin(2 * pi * np.cumsum(f_dv) / R) * env(t_dv, 0.01, 0.70, 0.02) * 0.09, -0.05, fx)

# 20.80s: CRASH + KETCHUP/MUSTARD SPLAT + BOING!
if sfx_boom is not None:
    add(20.80, sfx_boom * 0.40, 0.0, fx)
if sfx_bonk is not None:
    add(20.80, sfx_bonk * 0.38, -0.1, fx)
t_ex = clock(0.95)
add(20.80, (np.sin(2 * pi * (130 * np.exp(-t_ex * 7) + 42) * t_ex) * 0.36 + noise(0.95, 180, 4200) * 0.28) * env(t_ex, 0.002, 0.24), 0.0, fx)
boing(20.88, 0.40, 0.12, -0.20)
for k in range(10):
    dt_k = 0.12 + k * 0.036
    tt = clock(0.055)
    add(20.80 + dt_k, np.sin(2 * pi * (400 + 180 * (k % 3)) * (tt + 0.22 * tt * tt / 0.055)) * env(tt, 0.001, 0.02) * 0.075, rng.uniform(-0.5, 0.5), fx)

# 23.95s: Sad wah-wah trombone
wah_notes = [(311.1, 0.22), (293.7, 0.22), (277.2, 0.22), (261.6, 0.50)]
wt = 23.95
for idx, (hz, d_w) in enumerate(wah_notes):
    tt = clock(d_w)
    f_inst = hz * (1.0 - 0.08 * (tt / d_w) if idx == 3 else 1.0) * (1.0 + 0.015 * np.sin(2 * pi * 6.5 * tt))
    w = 2 * pi * np.cumsum(f_inst) / R
    v = (0.65 * np.sin(w) + 0.25 * np.sin(2 * w) + 0.10 * np.sin(3 * w)) * env(tt, 0.015, d_w * 0.72, 0.04) * 0.08
    add(wt, v, -0.10, fx)
    wt += d_w * 0.92

# 25.0-26.6s: Bruno walks in + chime + wink pop (30.1s) + battered drone sputter BONK (30.52s)
for s in np.arange(25.10, 26.50, 0.26):
    thud(s, 135, 0.06, 0.03, 0.35)
if sfx_ding is not None:
    add(28.90, sfx_ding * 0.22, 0.20, fx)
if sfx_pop is not None:
    add(30.10, sfx_pop * 0.24, 0.22, fx)
t_sp = clock(0.28)
add(30.22, np.sin(2 * pi * (180 + 70 * np.sin(2 * pi * 18 * t_sp)) * t_sp) * env(t_sp, 0.005, 0.14) * 0.08, -0.15, fx)
if sfx_bonk is not None:
    add(30.52, sfx_bonk * 0.34, -0.25, fx)
for n in [79, 83, 86]:
    tone(31.10, n, 0.045, 0.32, 0, 0.0)

# ==============================================================================
# 3. VOICE-DUCKED UPBEAT COMEDY BGM (G-major sunny backyard caper)
# ==============================================================================
bpm = 136.0
beat = 60.0 / bpm
prog = [(55, 62, 67, 71), (52, 59, 64, 67), (48, 55, 60, 64), (50, 57, 62, 66)]
mel = [79, 83, 82, 83, 86, 83, 79, 74, 76, 79, 78, 79, 83, 81, 79, 74]

b = 0
while b * beat < DUR - 0.6:
    t_now = b * beat
    if (13.50 <= t_now <= 14.15) or (18.45 <= t_now <= 21.95):
        b += 1
        continue
    bar = (b // 4) % len(prog)
    chord = prog[bar]
    if b % 2 == 0:
        tone(t_now, chord[0], 0.070, 0.22, 2, -0.15)
    else:
        tone(t_now, chord[2], 0.042, 0.16, 0, 0.20)
    m_note = mel[b % len(mel)] + (12 if (t_now >= 23.0 and b % 4 == 0) else 0)
    tone(t_now, m_note, 0.045, 0.18, 1, -0.1 if b % 2 == 0 else 0.1)
    shk = noise(0.045, 4200, 9500) * env(clock(0.045), 0.002, 0.014) * 0.014
    add(t_now + beat * 0.5, shk, 0.25 if (b % 2) else -0.25, song)
    b += 1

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
duck = np.clip(voice_env / 0.25, 0.0, 1.0)
ducked_song = song * (1.0 - 0.52 * duck)[:, None]

fade_n = int(0.45 * R)
fade = np.linspace(1.0, 0.0, fade_n)[:, None]
vox_st[-fade_n:] *= fade
fx[-fade_n:] *= fade
ducked_song[-fade_n:] *= fade

sfx_mix = np.tanh(vox_st * 1.15 + fx * 1.10)
full_mix = np.tanh(vox_st * 1.15 + fx * 1.05 + ducked_song * 0.62)

wav_write(OUT_DIR / "sfx_only.wav", R, np.int16(np.clip(sfx_mix, -1.0, 1.0) * 31500))
wav_write(OUT_DIR / "full_mix.wav", R, np.int16(np.clip(full_mix, -1.0, 1.0) * 31500))
print("[audio] EP5 wrote voice_envelope.h, sfx_only.wav & full_mix.wav cleanly.")
