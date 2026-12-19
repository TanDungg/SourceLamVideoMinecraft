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
rng = np.random.default_rng(3604)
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


def pop_kernel(st: float, pitch_hz: float = 520.0, amp: float = 0.09, pan: float = 0.0):
    t = clock(0.055)
    v = (np.sin(2 * pi * pitch_hz * (1.0 + 2.5 * t) * t) + 0.4 * noise(0.055, 900, 3800)) * env(t, 0.001, 0.016) * amp
    add(st, v, pan, fx)


# ==============================================================================
# 1. VOICE SYNTHESIS (edge_tts)
# ==============================================================================
VOICE_SPECS = [
    ("b01", "bruno", 0.20, 2.05, 0.15, "en-US-AndrewNeural", "+10%", "-8Hz", "One scoop only! Do NOT touch the turbo dial!"),
    ("j01", "jax", 2.85, 1.65, -0.15, "en-US-GuyNeural", "+12%", "+11Hz", "One scoop? I need a MOUNTAIN of popcorn!"),
    ("j02", "jax", 4.70, 1.10, -0.12, "en-US-GuyNeural", "+14%", "+14Hz", "Ooh... a TURBO dial?!"),
    ("j03", "jax", 5.90, 1.35, -0.12, "en-US-GuyNeural", "+10%", "+11Hz", "Maximum popcorn in three seconds!"),
    ("j04", "jax", 7.65, 1.70, -0.12, "en-US-GuyNeural", "+10%", "+11Hz", "Crank it ALL the way up!"),
    ("j05", "jax", 11.15, 1.80, -0.10, "en-US-GuyNeural", "+10%", "+12Hz", "Haha! Best movie night EVER!"),
    ("j06", "jax", 13.60, 1.85, -0.05, "en-US-GuyNeural", "+14%", "+14Hz", "Uh... okay, that's enough! STOP!"),
    ("j07", "jax", 16.10, 1.80, 0.00, "en-US-GuyNeural", "+16%", "+15Hz", "Wait—the dial BROKE OFF?!"),
    ("j08", "jax", 18.50, 1.85, 0.00, "en-US-GuyNeural", "+18%", "+16Hz", "Oh no... TAKE COVER! NO NO NO!"),
    ("j09", "jax", 22.25, 1.45, -0.10, "en-US-GuyNeural", "-4%", "+6Hz", "Ugh... I'm buried in butter..."),
    ("j10", "jax", 24.00, 1.65, -0.05, "en-US-GuyNeural", "-8%", "+4Hz", "Okay... maybe one scoop was enough."),
    ("b02", "bruno", 26.05, 2.35, 0.20, "en-US-AndrewNeural", "+8%", "-8Hz", "Haha! Well, at least we won't run out!"),
    ("b03", "bruno", 29.00, 1.40, 0.18, "en-US-AndrewNeural", "+8%", "-8Hz", "Pass the butter, bro!"),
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


print("\n--- EP4 VOICE TIMELINE ---")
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

add(0.0, noise(DUR, 180, 1400) * 0.0035, -0.3, fx)
add(0.0, noise(DUR, 200, 1600) * 0.0035, 0.3, fx)

thud(0.85, 165.0, 0.11, 0.05, 0.10)  # Bucket set down
for s in np.arange(2.50, 3.80, 0.26):
    thud(s, 145, 0.05, 0.03, -0.35)
if sfx_pop is not None:
    add(4.65, sfx_pop * 0.25, -0.2, fx)
if sfx_ding is not None:
    add(5.85, sfx_ding * 0.28, -0.2, fx)
beep(5.85, 1568.0, 0.09, 0.18, -0.2)

# 8.4-9.2s: Ratchet dial clicks to MAX!
for k in range(5):
    if sfx_tick is not None:
        add(8.45 + k * 0.14, sfx_tick * 0.30, 0.05, fx)
    beep(8.45 + k * 0.14, 1050.0 + k * 210.0, 0.08, 0.04, 0.05)

# 9.4-20.75s: Rhythmic escalating popcorn pops!
tp = 9.40
dt_p = 0.24
while tp < 20.72:
    u = (tp - 9.40) / 11.32
    pop_kernel(tp, 460.0 + rng.uniform(-60, 180) + u * 220, 0.07 + 0.05 * u, rng.uniform(-0.25, 0.25))
    tp += dt_p
    dt_p = max(0.042, dt_p * 0.965)

# 13.50s: Twist VINE BOOM + metal lid clatter as machine boils over
if sfx_vboom is not None:
    add(13.50, sfx_vboom * 0.32, 0.10, fx)
beep(13.65, 920.0, 0.09, 0.09, 0.10)

# 16.20s: Dial SNAPS OFF!
if sfx_bonk is not None:
    add(16.20, sfx_bonk * 0.26, -0.1, fx)
beep(16.20, 2240.0, 0.11, 0.06, -0.1)

# 18.50s: Sweat-drop panic pop + rumble buildup
if sfx_pop is not None:
    add(18.50, sfx_pop * 0.25, -0.10, fx)
t_rm = clock(2.25)
add(18.50, noise(2.25, 90, 650) * ((t_rm / 2.25) ** 1.6) * 0.12, 0.0, fx)

# 20.80s: MEGA POPCORN VOLCANO ERUPTION + HAILSTORM!
if sfx_boom is not None:
    add(20.80, sfx_boom * 0.42, 0.0, fx)
t_ex = clock(1.10)
add(20.80, (np.sin(2 * pi * (135 * np.exp(-t_ex * 6.5) + 38) * t_ex) * 0.38 + noise(1.10, 200, 4400) * 0.26) * env(t_ex, 0.002, 0.30), 0.0, fx)
boing(20.88, 0.42, 0.12, -0.15)
for k in range(28):
    pop_kernel(20.85 + k * 0.048, rng.uniform(440, 820), 0.085, rng.uniform(-0.55, 0.55))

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

# 25.0-26.6s: Bruno walks in + crisp popcorn crunch (28.2s)
for s in np.arange(25.10, 26.50, 0.26):
    thud(s, 135, 0.06, 0.03, 0.35)
for k in range(4):
    add(28.20 + k * 0.045, noise(0.04, 1600, 5600) * env(clock(0.04), 0.001, 0.014) * 0.11, 0.20, fx)
if sfx_ding is not None:
    add(28.90, sfx_ding * 0.22, 0.20, fx)

# 30.10s: Wink pop + 30.35s: Delayed stray kernel POP -> BONK on Jax's head!
if sfx_pop is not None:
    add(30.10, sfx_pop * 0.24, 0.22, fx)
pop_kernel(30.25, 640.0, 0.14, 0.05)
if sfx_bonk is not None:
    add(30.52, sfx_bonk * 0.32, -0.25, fx)
for n in [75, 79, 82]:
    tone(31.10, n, 0.045, 0.32, 0, 0.0)

# ==============================================================================
# 3. VOICE-DUCKED UPBEAT COMEDY BGM (Eb-major movie-night caper)
# ==============================================================================
bpm = 134.0
beat = 60.0 / bpm
prog = [(51, 58, 63, 67), (48, 55, 60, 63), (44, 51, 56, 60), (46, 53, 58, 62)]
mel = [75, 79, 78, 79, 82, 79, 75, 70, 72, 75, 74, 75, 79, 77, 75, 70]

b = 0
while b * beat < DUR - 0.6:
    t_now = b * beat
    if (13.45 <= t_now <= 14.05) or (18.45 <= t_now <= 21.95):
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
print("[audio] EP4 wrote voice_envelope.h, sfx_only.wav & full_mix.wav cleanly.")
