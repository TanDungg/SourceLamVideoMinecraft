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
maya_vox = np.zeros((N, 2), dtype=np.float64)
jax_mono = np.zeros(N, dtype=np.float64)
bruno_mono = np.zeros(N, dtype=np.float64)
maya_mono = np.zeros(N, dtype=np.float64)
rng = np.random.default_rng(3607)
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


def meow(st: float, pan: float = 0.0):
    t = clock(0.32)
    f = 580.0 + 240.0 * np.sin(pi * t / 0.32) - 110.0 * (t / 0.32)
    w = 2 * pi * np.cumsum(f) / R
    v = (0.72 * np.sin(w) + 0.28 * np.sin(2 * w)) * env(t, 0.018, 0.16, 0.03) * 0.13
    add(st, v, pan, fx)


# ==============================================================================
# 1. MULTI-CHARACTER VOICE SYNTHESIS (Bruno, Maya, Jax)
# ==============================================================================
VOICE_SPECS = [
    ("b01", "bruno", 0.20, 2.05, 0.20, "en-US-AndrewNeural", "+10%", "-8Hz", "Movie's starting! Hands off the VIP nachos!"),
    ("j01", "jax", 2.80, 1.70, 0.00, "en-US-GuyNeural", "+12%", "+11Hz", "VIP nachos... Mission Impossible mode!"),
    ("j02", "jax", 4.80, 1.15, 0.00, "en-US-GuyNeural", "+10%", "+11Hz", "Can't reach over the seat..."),
    ("j03", "jax", 6.05, 1.45, 0.00, "en-US-GuyNeural", "+10%", "+11Hz", "Good thing I brought the extendo-claw!"),
    ("j04", "jax", 7.85, 1.80, 0.00, "en-US-GuyNeural", "+10%", "+11Hz", "Steady... steady... got the big cheese tub!"),
    ("j05", "jax", 11.20, 1.65, 0.00, "en-US-GuyNeural", "+10%", "+12Hz", "Haha! Silent snack ninja!"),
    ("y01", "maya", 13.55, 2.15, -0.25, "en-US-EmmaNeural", "+10%", "+6Hz", "Psst, Bruno... look behind you! Watch this!"),
    ("j06", "jax", 16.10, 1.95, 0.00, "en-US-GuyNeural", "+16%", "+15Hz", "Wait—why is the cheese pulling BACK?!"),
    ("j07", "jax", 18.50, 1.90, 0.00, "en-US-GuyNeural", "+18%", "+16Hz", "Let go! LET GO! OH NOOO!"),
    ("j08", "jax", 22.25, 1.35, 0.00, "en-US-GuyNeural", "-4%", "+6Hz", "Ugh... extra cheesy..."),
    ("j09", "jax", 24.00, 1.70, 0.00, "en-US-GuyNeural", "-8%", "+4Hz", "I didn't even get to see the movie..."),
    ("b02", "bruno", 26.05, 2.25, 0.25, "en-US-AndrewNeural", "+8%", "-8Hz", "Haha! Front-row seat to the cheese show!"),
    ("y02", "maya", 28.90, 1.65, -0.25, "en-US-EmmaNeural", "+10%", "+6Hz", "Best plot twist all night!"),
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
            v_try = voice if attempt < 2 else (
                "en-US-JennyNeural" if spk == "maya" else "en-US-BrianNeural" if spk == "bruno" else voice
            )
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


print("\n--- EP7 VOICE TIMELINE ---")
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

    target_st = jax_vox if spk == "jax" else (bruno_vox if spk == "bruno" else maya_vox)
    target_mo = jax_mono if spk == "jax" else (bruno_mono if spk == "bruno" else maya_mono)
    add(st, arr, pan, target_st)
    i0 = round(st * R)
    n0 = min(len(arr), N - i0)
    if n0 > 0:
        target_mo[i0 : i0 + n0] += arr[:n0]

spf = R // FPS
REF_RMS = 0.22
def make_mouth(mono):
    rms = np.array([np.sqrt(np.mean(mono[f * spf : (f + 1) * spf] ** 2)) for f in range(N_FRAMES)])
    m = np.clip((rms / REF_RMS) ** 0.72, 0.0, 1.0)
    m[m < 0.06] = 0.0
    return m

jax_m = make_mouth(jax_mono)
bruno_m = make_mouth(bruno_mono)
maya_m = make_mouth(maya_mono)

env_lines = [
    "#pragma once",
    f"const int VOICE_FRAMES = {N_FRAMES};",
    "const float JAX_MOUTH[VOICE_FRAMES] = {",
    "    " + ", ".join(f"{v:.3f}f" for v in jax_m),
    "};",
    "const float BRUNO_MOUTH[VOICE_FRAMES] = {",
    "    " + ", ".join(f"{v:.3f}f" for v in bruno_m),
    "};",
    "const float MAYA_MOUTH[VOICE_FRAMES] = {",
    "    " + ", ".join(f"{v:.3f}f" for v in maya_m),
    "};",
]
(OUT_DIR / "voice_envelope.h").write_text("\n".join(env_lines) + "\n", encoding="utf-8")
print(f"[lip-sync] Wrote voice_envelope.h (Jax:{int((jax_m>0).sum())}, Bruno:{int((bruno_m>0).sum())}, Maya:{int((maya_m>0).sum())})")

# ==============================================================================
# 2. CINEMA SPY COMEDY SFX
# ==============================================================================
sfx_pop = load_sfx("stickman/pop.wav")
sfx_bonk = load_sfx("stickman/bonk.wav")
sfx_boom = load_sfx("stickman/boom.wav")
sfx_ding = load_sfx("stickman/ding.wav")
sfx_whoosh = load_sfx("stickman/whoosh.wav")
sfx_vboom = load_sfx("history/boom.wav")
sfx_tick = load_sfx("history/tick.wav")

# Subtle distant movie theater room rumble (-38 dB)
add(0.0, noise(DUR, 75, 420) * 0.004, 0.0, fx)

# 0.45s: Classic cinema chime
beep(0.45, 880.0, 0.055, 0.14, 0.0)
beep(0.60, 1108.7, 0.055, 0.18, 0.0)

# 4.75s: Pop, 6.00s: Lightbulb Ding!
if sfx_pop is not None:
    add(4.75, sfx_pop * 0.24, 0.0, fx)
if sfx_ding is not None:
    add(6.00, sfx_ding * 0.26, 0.0, fx)

# 7.35s: NVG goggles flip down + electronic power-up whine!
t_nv = clock(0.35)
add(7.35, np.sin(2 * pi * np.cumsum(900 + 2100 * (t_nv / 0.35)) / R) * env(t_nv, 0.01, 0.22) * 0.075, 0.0, fx)

# 8.4-10.2s: Metal extender claw creak-click grabbing cheese tub!
if sfx_tick is not None:
    add(9.45, sfx_tick * 0.35, 0.0, fx)
beep(9.46, 1740.0, 0.09, 0.07, 0.0)

# 13.50s: Twist VINE BOOM when Maya peeks back!
if sfx_vboom is not None:
    add(13.50, sfx_vboom * 0.32, -0.20, fx)

# 16.0-20.7s: Slingshot elastic tension + sweat drop pop (18.45s)
t_sl = clock(4.2)
add(16.30, np.sin(2 * pi * (130 + 280 * (t_sl / 4.2)) * t_sl) * (t_sl / 4.2) * 0.075, 0.0, fx)
if sfx_pop is not None:
    add(18.45, sfx_pop * 0.24, 0.0, fx)

# 20.80s: TWANG + GOOEY CHEESE SPLAT ON JAX'S FACE!
boing(20.76, 0.35, 0.14, 0.0)
if sfx_boom is not None:
    add(20.80, sfx_boom * 0.38, 0.0, fx)
if sfx_bonk is not None:
    add(20.80, sfx_bonk * 0.34, 0.0, fx)
for k in range(10):
    dt_k = 0.12 + k * 0.036
    tt = clock(0.055)
    add(20.80 + dt_k, np.sin(2 * pi * (360 + 170 * (k % 3)) * (tt + 0.22 * tt * tt / 0.055)) * env(tt, 0.001, 0.02) * 0.075, rng.uniform(-0.5, 0.5), fx)

# 23.95s: Sad wah-wah trombone
wah_notes = [(311.1, 0.22), (293.7, 0.22), (277.2, 0.22), (261.6, 0.50)]
wt = 23.95
for idx, (hz, d_w) in enumerate(wah_notes):
    tt = clock(d_w)
    f_inst = hz * (1.0 - 0.08 * (tt / d_w) if idx == 3 else 1.0) * (1.0 + 0.015 * np.sin(2 * pi * 6.5 * tt))
    w = 2 * pi * np.cumsum(f_inst) / R
    v = (0.65 * np.sin(w) + 0.25 * np.sin(2 * w) + 0.10 * np.sin(3 * w)) * env(tt, 0.015, d_w * 0.72, 0.04) * 0.08
    add(wt, v, 0.0, fx)
    wt += d_w * 0.92

# 28.80s: Chime + Maya wink pop (30.10s) + Mochi MEOW & chip swipe CRUNCH (30.35s)!
if sfx_ding is not None:
    add(28.80, sfx_ding * 0.22, -0.20, fx)
if sfx_pop is not None:
    add(30.10, sfx_pop * 0.24, -0.22, fx)
meow(30.15, -0.15)
for k in range(3):
    add(30.42 + k * 0.045, noise(0.04, 1500, 5600) * env(clock(0.04), 0.001, 0.014) * 0.13, 0.0, fx)
for n in [76, 80, 83]:
    tone(31.10, n, 0.045, 0.32, 0, 0.0)

# ==============================================================================
# 3. VOICE-DUCKED SPY PIZZICATO BGM (A-minor sneaky caper -> bright C-major finale)
# ==============================================================================
bpm = 134.0
beat = 60.0 / bpm
prog_spy = [(45, 52, 57, 60), (43, 50, 55, 59), (41, 48, 53, 57), (40, 47, 52, 56)]
mel_spy = [69, 72, 76, 75, 72, 69, 71, 68, 69, 72, 74, 72, 69, 64, 67, 64]

b = 0
while b * beat < DUR - 0.6:
    t_now = b * beat
    if (13.45 <= t_now <= 14.05) or (18.45 <= t_now <= 21.95):
        b += 1
        continue
    bar = (b // 4) % len(prog_spy)
    chord = prog_spy[bar]
    if b % 2 == 0:
        tone(t_now, chord[0], 0.070, 0.22, 2, -0.15)
    else:
        tone(t_now, chord[2], 0.042, 0.16, 0, 0.20)
    m_note = mel_spy[b % len(mel_spy)] + (12 if (t_now >= 23.0 and b % 4 == 0) else 0)
    tone(t_now, m_note, 0.045, 0.18, 0 if t_now < 23.0 else 1, -0.1 if b % 2 == 0 else 0.1)
    shk = noise(0.045, 4200, 9500) * env(clock(0.045), 0.002, 0.014) * 0.014
    add(t_now + beat * 0.5, shk, 0.25 if (b % 2) else -0.25, song)
    b += 1

vox_st = jax_vox + bruno_vox + maya_vox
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
print("[audio] EP7 wrote voice_envelope.h, sfx_only.wav & full_mix.wav cleanly.")
