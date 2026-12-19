from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from ep_audio_lib import AudioSession, ALLOWED_VOICES, DUR, clock

EP_DIR = Path(__file__).resolve().parent
s = AudioSession(EP_DIR, seed=3711)

VOICES = [
    ("b01", "bruno", 0.25, 2.45,  0.20, ALLOWED_VOICES["bruno"], "+8%", "+0Hz", "Zero thieves getting past MY laser vault, Jax!"),
    ("j01", "jax",   3.40, 2.35, -0.25, ALLOWED_VOICES["jax"],   "+6%", "+8Hz", "Yeah... way too much work. Keep the cookie."),
    ("b02", "bruno", 7.80, 2.15,  0.15, ALLOWED_VOICES["bruno"], "+10%", "+4Hz", "Haha! Security level: UNBEATABLE!"),
    ("b03", "bruno",12.90, 2.00,  0.00, ALLOWED_VOICES["bruno"], "+16%", "+8Hz", "Wait—why are MY lasers—WHOA!"),
    ("b04", "bruno",15.80, 2.15,  0.25, ALLOWED_VOICES["bruno"], "+16%", "+10Hz", "Uh... was the code zero-zero-one or—?!"),
    ("b05", "bruno",19.70, 1.85,  0.00, ALLOWED_VOICES["bruno"], "+16%", "+8Hz", "HEY! LET ME OUT OF HERE!"),
    ("j02", "jax",  22.70, 2.15, -0.25, ALLOWED_VOICES["jax"],   "+6%", "+8Hz", "One-two-three-four, security genius."),
    ("j03", "jax",  25.60, 2.20, -0.20, ALLOWED_VOICES["jax"],   "+8%", "+10Hz", "Nice vault, Bruno. Very cozy!"),
    ("b06", "bruno",28.60, 2.20,  0.10, ALLOWED_VOICES["bruno"], "-8%", "+0Hz", "Worst Tuesday of my entire life."),
]
s.synth_voices(VOICES, "EP011")

sfx_boom = s.load_sfx("stickman/boom.wav")
sfx_bonk = s.load_sfx("stickman/bonk.wav")
sfx_ding = s.load_sfx("stickman/ding.wav")
sfx_whoosh = s.load_sfx("stickman/whoosh.wav")
sfx_pop = s.load_sfx("stickman/pop.wav")

# Subtle cool vault server hum ambient
s.add(0.0, s.noise(DUR, 80, 320) * 0.0038, 0.0, s.fx)

# Laser activation hum + Jax shrug footsteps leaving (2.9..7.4s)
s.beep(2.85, 620.0, 0.11, 0.12, 0.0)
for ts in [6.1, 6.45, 6.8, 7.15, 7.5]:
    s.thud(ts, 115.0, 0.09, 0.04, -0.25)

# 12.60s: Bruno accidentally trips his OWN laser! -> KLAXON ALARM BEEP-BEEP-BEEP!
s.beep(12.60, 1480.0, 0.14, 0.12, 0.0)
for k in range(12):
    t_al = 13.05 + k * 0.45
    if t_al < 19.3:
        s.beep(t_al, 1520.0 if (k % 2 == 0) else 1180.0, 0.095, 0.11, 0.0)

# Frantic keypad wrong-code beeps (15.7..18.2s)
for kb in [15.75, 16.05, 16.40, 16.75, 17.20]:
    s.beep(kb, 740.0, 0.10, 0.06, 0.25)
s.beep(17.55, 290.0, 0.14, 0.24, 0.25)  # error buzzer!

# 19.15s: Heavy steel cage SLAM!!
if sfx_whoosh is not None:
    s.add(19.05, sfx_whoosh * 0.30, 0.0, s.fx)
if sfx_boom is not None:
    s.add(19.22, sfx_boom * 0.38, 0.0, s.fx)
if sfx_bonk is not None:
    s.add(19.32, sfx_bonk * 0.32, 0.0, s.fx)

# 22.3s: Jax calmly enters code 1-2-3-4 -> DING lasers off!
for i, tp in enumerate([22.30, 22.45, 22.60, 22.75]):
    s.beep(tp, 880.0 + i * 110.0, 0.09, 0.055, -0.20)
if sfx_ding is not None:
    s.add(23.10, sfx_ding * 0.25, -0.15, s.fx)
if sfx_pop is not None:
    s.add(25.10, sfx_pop * 0.22, -0.25, s.fx)
s.wah_wah(28.00, 0.10)

# Sneaky minor spy pizzicato & synth bass BGM in D-minor (128 BPM)
bpm = 128.0
beat = 60.0 / bpm
prog = [(38, 45, 50, 53), (38, 45, 50, 53), (41, 48, 53, 56), (40, 47, 52, 55)]
mel = [62, 65, 69, 68, 65, 64, 62, 57, 62, 65, 69, 72, 70, 69, 65, 62]

b = 0
while b * beat < DUR - 0.5:
    t_now = b * beat
    if 18.80 <= t_now <= 20.15:
        b += 1
        continue
    bar = (b // 4) % len(prog)
    ch = prog[bar]
    s.tone(t_now, ch[0], 0.062, 0.22, 3, -0.12)
    if b % 2 == 1:
        s.tone(t_now, mel[b % len(mel)], 0.044, 0.18, 0, 0.15)
    b += 1

s.finalize_mix("EP011")
