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
SFX_LIB = Path(__file__).resolve().parent.parent / "sfx"
PI = np.pi

ALLOWED_VOICES = {
    "jax": "en-US-GuyNeural",
    "bruno": "en-US-AndrewNeural",
    "maya": "en-US-EmmaNeural",
    "marco": "en-US-RogerNeural",
}


def clock(d: float) -> np.ndarray:
    return np.arange(max(1, int(R * d))) / R


class AudioSession:
    def __init__(self, ep_dir: Path, seed: int = 42):
        self.ep_dir = ep_dir
        self.out_dir = ep_dir / "output"
        self.voice_dir = ep_dir / "voice_clips"
        self.out_dir.mkdir(parents=True, exist_ok=True)
        self.voice_dir.mkdir(parents=True, exist_ok=True)
        self.rng = np.random.default_rng(seed)
        self.song = np.zeros((N, 2), dtype=np.float64)
        self.fx = np.zeros((N, 2), dtype=np.float64)
        self.vox = {k: np.zeros((N, 2), dtype=np.float64) for k in ALLOWED_VOICES}
        self.mono = {k: np.zeros(N, dtype=np.float64) for k in ALLOWED_VOICES}

    def clock(self, d: float) -> np.ndarray:
        return np.arange(max(1, int(R * d))) / R

    def add(self, st: float, v: np.ndarray, pan: float = 0.0, a: np.ndarray = None):
        if a is None:
            a = self.fx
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

    def env(self, t: np.ndarray, att: float, dec: float, fall: float = 0.02) -> np.ndarray:
        return (
            (1.0 - np.exp(-t / max(1e-4, att)))
            * np.exp(-t / max(1e-4, dec))
            * np.minimum(1.0, (t[-1] - t) / max(1e-4, fall))
        )

    def tone(self, st: float, note: int, amp: float = 0.05, d: float = 0.45, kind: int = 0, pan: float = 0.0):
        t = self.clock(d * 3.5 + 0.12)
        hz = 440.0 * (2.0 ** ((note - 69) / 12.0))
        w = 2 * PI * hz * t
        if kind == 0:  # plucky mallet / pizzicato
            v = (0.78 * np.sin(w + 0.25 * np.exp(-t * 8) * np.sin(2 * w)) + 0.22 * np.sin(2 * w) * np.exp(-6 * t)) * self.env(t, 0.003, d)
        elif kind == 1:  # bright marimba / steel sparkle
            v = (0.80 * np.sin(w) + 0.20 * np.sin(2.0 * w) * np.exp(-10 * t) + 0.08 * np.sin(3.0 * w) * np.exp(-18 * t)) * self.env(t, 0.002, d)
        elif kind == 2:  # warm bass / brass
            v = (0.85 * np.sin(w) + 0.18 * np.sin(2 * w)) * self.env(t, 0.006, d)
        elif kind == 3:  # spy synth bass / pulse
            v = (0.70 * np.sin(w) + 0.30 * np.tanh(1.8 * np.sin(w))) * self.env(t, 0.004, d)
        else:  # electric guitar / playful reed
            v = (0.65 * np.sin(w) + 0.25 * np.sin(2 * w) * np.exp(-5 * t) + 0.12 * np.sin(3 * w) * np.exp(-9 * t)) * self.env(t, 0.002, d)
        self.add(st, v * amp, pan, self.song)

    def noise(self, d: float, lo: float, hi: float) -> np.ndarray:
        lo = max(40.0, min(lo, R * 0.45))
        hi = max(lo + 40.0, min(hi, R * 0.48))
        sos = signal.butter(2, [lo, hi], btype="bandpass", fs=R, output="sos")
        a = signal.sosfilt(sos, self.rng.normal(size=max(16, int(R * d))))
        return a / (a.std() + 1e-7)

    def load_sfx(self, rel_path: str):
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

    def thud(self, st: float, hz: float = 120.0, amp: float = 0.14, dec: float = 0.07, pan: float = 0.0):
        t = self.clock(dec * 5.0)
        a = np.sin(2 * PI * hz * (t + 0.01 * (1 - np.exp(-t * 140)))) * self.env(t, 0.001, dec)
        b = self.noise(dec * 5.0, 350, 3600) * self.env(t, 0.001, dec * 0.25) * 0.22
        self.add(st, amp * (a + b), pan, self.fx)

    def beep(self, st: float, hz: float = 980.0, amp: float = 0.11, d: float = 0.075, pan: float = 0.0):
        t = self.clock(d)
        v = (0.85 * np.sin(2 * PI * hz * t) + 0.15 * np.sin(4 * PI * hz * t)) * self.env(t, 0.002, d * 0.65, 0.01)
        self.add(st, v * amp, pan, self.fx)

    def boing(self, st: float, d: float = 0.38, amp: float = 0.12, pan: float = 0.0):
        t = self.clock(d)
        f = 220 + 280 * (t / d) + 35 * np.sin(2 * PI * 24 * t)
        w = 2 * PI * np.cumsum(f) / R
        v = np.sin(w) * self.env(t, 0.004, d * 0.55, 0.03) * amp
        self.add(st, v, pan, self.fx)

    def bark(self, st: float, pan: float = 0.0, pitch: float = 1.0):
        t = self.clock(0.18)
        f = (460.0 * pitch) * (1.0 + 0.35 * np.exp(-t * 28.0) - 0.3 * (t / 0.18))
        w = 2 * PI * np.cumsum(f) / R
        v = (0.7 * np.sin(w) + 0.3 * np.sin(2 * w)) * self.env(t, 0.005, 0.07, 0.02) * 0.14
        self.add(st, v, pan, self.fx)

    def meow(self, st: float, pan: float = 0.0):
        t = self.clock(0.32)
        f = 580.0 + 240.0 * np.sin(PI * t / 0.32) - 110.0 * (t / 0.32)
        w = 2 * PI * np.cumsum(f) / R
        v = (0.72 * np.sin(w) + 0.28 * np.sin(2 * w)) * self.env(t, 0.018, 0.16, 0.03) * 0.13
        self.add(st, v, pan, self.fx)

    def splash(self, st: float, d: float = 0.85, amp: float = 0.26, pan: float = 0.0):
        t = self.clock(d)
        v = self.noise(d, 260, 5200) * self.env(t, 0.005, d * 0.32, 0.05) * amp
        self.add(st, v, pan, self.fx)
        self.thud(st, 110.0, amp * 0.55, 0.08, pan)

    def steam_whistle(self, st: float, d: float = 1.6, hz: float = 1120.0, amp: float = 0.12, pan: float = 0.0):
        t = self.clock(d)
        w = 2 * PI * np.cumsum(hz * (1.0 + 0.18 * (t / d)) + 18.0 * np.sin(2 * PI * 14 * t)) / R
        tonal = np.sin(w) * self.env(t, 0.06, d * 0.55, 0.08) * amp
        hiss = self.noise(d, 1800, 7500) * self.env(t, 0.05, d * 0.60, 0.08) * (amp * 1.1)
        self.add(st, tonal + hiss, pan, self.fx)

    def wah_wah(self, st: float, pan: float = -0.1):
        notes = [(311.1, 0.22), (293.7, 0.22), (277.2, 0.22), (261.6, 0.50)]
        wt = st
        for idx, (hz, dw) in enumerate(notes):
            tt = self.clock(dw)
            fi = hz * (1.0 - 0.08 * (tt / dw) if idx == 3 else 1.0) * (1.0 + 0.015 * np.sin(2 * PI * 6.5 * tt))
            w = 2 * PI * np.cumsum(fi) / R
            v = (0.65 * np.sin(w) + 0.25 * np.sin(2 * w) + 0.10 * np.sin(3 * w)) * self.env(tt, 0.015, dw * 0.72, 0.04) * 0.085
            self.add(wt, v, pan, self.fx)
            wt += dw * 0.92

    def synth_voices(self, specs: list, label: str):
        cache_meta = self.voice_dir / "cache.json"
        cache = json.loads(cache_meta.read_text(encoding="utf-8")) if cache_meta.exists() else {}

        async def _run():
            for cid, spk, st, md, pan, voice, rate, pitch, text in specs:
                assert "Multilingual" not in voice, f"Forbidden Multilingual voice: {voice}"
                h = hashlib.sha1(f"{voice}|{rate}|{pitch}|{text}".encode("utf-8")).hexdigest()[:16]
                mp3 = self.voice_dir / f"{cid}.mp3"
                if cache.get(cid) != h or not mp3.exists() or mp3.stat().st_size < 256:
                    print(f"[voice:{label}] {cid} ({voice}): {text}")
                    for attempt in range(4):
                        try:
                            comm = edge_tts.Communicate(text=text, voice=voice, rate=rate, pitch=pitch)
                            await comm.save(str(mp3))
                            if mp3.exists() and mp3.stat().st_size >= 256:
                                break
                        except Exception as exc:
                            if attempt == 3:
                                raise
                            await asyncio.sleep(1.5 * (attempt + 1))
                    cache[cid] = h
                    wav_p = self.voice_dir / f"{cid}_48k.wav"
                    if wav_p.exists():
                        wav_p.unlink()
            cache_meta.write_text(json.dumps(cache, indent=2), encoding="utf-8")

        asyncio.run(_run())

        def trim_silence(arr: np.ndarray, pad_ms: float = 18.0) -> np.ndarray:
            mx = float(np.max(np.abs(arr)))
            if mx < 1e-6:
                return arr
            idx = np.where(np.abs(arr) > 0.015 * mx)[0]
            if len(idx) == 0:
                return arr
            pad = int(R * pad_ms / 1000.0)
            return arr[max(0, int(idx[0]) - pad) : min(len(arr), int(idx[-1]) + pad + 1)]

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
            x = x * ((10.0 ** (target_dbfs / 20.0)) / rms)
            return np.tanh(x * 0.95)

        placed = []
        for cid, spk, st, max_dur, pan, voice, rate, pitch, text in specs:
            mp3 = self.voice_dir / f"{cid}.mp3"
            raw_wav = self.voice_dir / f"{cid}_48k.wav"
            if not raw_wav.exists():
                sp.run(["ffmpeg", "-y", "-v", "error", "-i", str(mp3), "-ar", str(R), "-ac", "1", str(raw_wav)], check=True)
            _, data = wav_read(raw_wav)
            arr = trim_silence(data.astype(np.float64) / 32768.0, 18.0)
            dur_s = len(arr) / R
            if dur_s > max_dur:
                ratio = min(1.30, dur_s / max_dur + 0.02)
                tmp = self.voice_dir / f"{cid}_trim.wav"
                fst = self.voice_dir / f"{cid}_fast.wav"
                wav_write(tmp, R, np.int16(np.clip(arr, -1.0, 1.0) * 32767))
                sp.run(["ffmpeg", "-y", "-v", "error", "-i", str(tmp), "-af", f"atempo={ratio:.4f}", "-ar", str(R), "-ac", "1", str(fst)], check=True)
                _, fd = wav_read(fst)
                arr = trim_silence(fd.astype(np.float64) / 32768.0, 15.0)
                if len(arr) / R > max_dur:
                    arr = arr[: int(max_dur * R)]
            arr = condition_voice(arr, -14.0)
            end_s = st + len(arr) / R
            if placed:
                pid, pst, pend = placed[-1]
                assert st >= pend - 0.01, f"Overlap {pid} ({pend:.3f}s) vs {cid} ({st:.3f}s)"
            placed.append((cid, st, end_s))
            self.add(st, arr, pan, self.vox[spk])
            i0 = round(st * R)
            n0 = min(len(arr), N - i0)
            if n0 > 0:
                self.mono[spk][i0 : i0 + n0] += arr[:n0]

        spf = R // FPS
        def make_mouth(mono):
            rms = np.array([np.sqrt(np.mean(mono[f * spf : (f + 1) * spf] ** 2)) for f in range(N_FRAMES)])
            m = np.clip((rms / 0.22) ** 0.72, 0.0, 1.0)
            m[m < 0.06] = 0.0
            return m

        lines = ["#pragma once", f"const int VOICE_FRAMES = {N_FRAMES};"]
        for key, arr_name in [("jax", "JAX_MOUTH"), ("bruno", "BRUNO_MOUTH"), ("maya", "MAYA_MOUTH"), ("marco", "MARCO_MOUTH")]:
            m = make_mouth(self.mono[key])
            lines.append(f"const float {arr_name}[VOICE_FRAMES] = {{")
            lines.append("    " + ", ".join(f"{v:.3f}f" for v in m))
            lines.append("};")
        (self.out_dir / "voice_envelope.h").write_text("\n".join(lines) + "\n", encoding="utf-8")
        print(f"[audio:{label}] voice_envelope.h ready.")

    def finalize_mix(self, label: str):
        vox_st = sum(self.vox.values())
        vox_abs = np.max(np.abs(vox_st), axis=1)
        alpha_att = 1.0 - np.exp(-1.0 / (0.040 * R))
        alpha_rel = 1.0 - np.exp(-1.0 / (0.160 * R))
        venv = np.zeros(N, dtype=np.float64)
        cur = 0.0
        for idx in range(N):
            v = vox_abs[idx]
            cur += (alpha_att if v > cur else alpha_rel) * (v - cur)
            venv[idx] = cur
        duck = np.clip(venv / 0.25, 0.0, 1.0)
        ducked_song = self.song * (1.0 - 0.52 * duck)[:, None]
        fade_n = int(0.45 * R)
        fade = np.linspace(1.0, 0.0, fade_n)[:, None]
        vox_st[-fade_n:] *= fade
        self.fx[-fade_n:] *= fade
        ducked_song[-fade_n:] *= fade
        sfx_mix = np.tanh(vox_st * 1.15 + self.fx * 1.10)
        full_mix = np.tanh(vox_st * 1.15 + self.fx * 1.05 + ducked_song * 0.62)
        wav_write(self.out_dir / "sfx_only.wav", R, np.int16(np.clip(sfx_mix, -1.0, 1.0) * 31500))
        wav_write(self.out_dir / "full_mix.wav", R, np.int16(np.clip(full_mix, -1.0, 1.0) * 31500))
        print(f"[audio:{label}] Wrote sfx_only.wav & full_mix.wav")
