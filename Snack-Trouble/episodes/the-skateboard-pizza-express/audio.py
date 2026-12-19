from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from ep_audio_lib import AudioSession, ALLOWED_VOICES, DUR, clock

EP_DIR = Path(__file__).resolve().parent
s = AudioSession(EP_DIR, seed=3715)

VOICES = [
    ("j01", "jax",   0.25, 2.35, -0.25, ALLOWED_VOICES["jax"],   "+12%", "+12Hz", "Thirty-second skatepark pizza delivery... watch a PRO!"),
    ("y01", "maya",  3.10, 2.10,  0.22, ALLOWED_VOICES["maya"],  "+12%", "+8Hz", "Wait Jax—there's a foam pit past that ramp!"),
    ("j02", "jax",   6.60, 1.80, -0.15, ALLOWED_VOICES["jax"],   "+14%", "+14Hz", "FEEL THE TURBO SPEED!"),
    ("j03", "jax",  11.80, 2.25,  0.00, ALLOWED_VOICES["jax"],   "+18%", "+16Hz", "Wait... WHERE IS THE LANDING?! NOOO!"),
    ("j04", "jax",  18.80, 2.10,  0.10, ALLOWED_VOICES["jax"],   "-4%", "+4Hz", "Oof... did the pizza survive?"),
    ("y02", "maya", 21.80, 2.75, -0.20, ALLOWED_VOICES["maya"],  "+10%", "+8Hz", "Zero-second delivery! Thanks for the free dinner, Jax!"),
    ("m01", "marco",25.40, 2.15, -0.22, ALLOWED_VOICES["marco"], "+10%", "-6Hz", "Mama mia! That's skatepark express!"),
    ("j05", "jax",  28.40, 2.20,  0.15, ALLOWED_VOICES["jax"],   "-6%", "+4Hz", "Comfy foam landing though..."),
]
s.synth_voices(VOICES, "EP015")

sfx_pop = s.load_sfx("stickman/pop.wav")
sfx_boom = s.load_sfx("stickman/boom.wav")
sfx_bonk = s.load_sfx("stickman/bonk.wav")
sfx_whoosh = s.load_sfx("stickman/whoosh.wav")
sfx_ding = s.load_sfx("stickman/ding.wav")

# Skate wheels rolling rumble on concrete (5.2..11.0s)
t_roll = clock(5.8)
roll_s = s.noise(5.8, 120, 480) * s.env(t_roll, 0.25, 4.5, 0.2) * 0.055
s.add(5.20, roll_s, -0.15, s.fx)

# 11.15s: RAMP LAUNCH!
if sfx_whoosh is not None:
    s.add(11.15, sfx_whoosh * 0.36, 0.0, s.fx)
s.boing(11.20, 0.45, 0.16, 0.0)

# 15.85s: SOFT FOAM PIT CRASH + MAYA PIZZA CATCH!
if sfx_boom is not None:
    s.add(15.85, sfx_boom * 0.32, 0.15, s.fx)
if sfx_bonk is not None:
    s.add(16.05, sfx_bonk * 0.22, 0.15, s.fx)
if sfx_ding is not None:
    s.add(17.40, sfx_ding * 0.26, -0.20, s.fx)
if sfx_pop is not None:
    s.add(21.45, sfx_pop * 0.24, -0.20, s.fx)  # opens hot pizza box lid!

# Energetic Golden Sunset Pop-Punk Skatepark Groove in E-major (144 BPM)
bpm = 144.0
beat = 60.0 / bpm
prog = [(40, 47, 52, 56), (47, 54, 59, 63), (49, 56, 61, 64), (45, 52, 57, 61)]
mel = [64, 68, 71, 76, 75, 73, 71, 68, 66, 68, 71, 73, 71, 68, 66, 64]

b = 0
while b * beat < DUR - 0.5:
    t_now = b * beat
    if 14.50 <= t_now <= 16.50:
        b += 1
        continue
    bar = (b // 4) % len(prog)
    ch = prog[bar]
    s.tone(t_now, ch[0] if b % 2 == 0 else ch[2], 0.056 if b % 2 == 0 else 0.038, 0.16, 4, -0.18)
    s.tone(t_now, mel[b % len(mel)], 0.044, 0.17, 1, 0.18)
    b += 1

s.finalize_mix("EP015")
