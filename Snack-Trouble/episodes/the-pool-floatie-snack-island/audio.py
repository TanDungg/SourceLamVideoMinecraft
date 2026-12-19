from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from ep_audio_lib import AudioSession, ALLOWED_VOICES, DUR

EP_DIR = Path(__file__).resolve().parent
s = AudioSession(EP_DIR, seed=3720)

VOICES = [
    ("b01", "bruno", 0.25, 2.40,  0.15, ALLOWED_VOICES["bruno"], "+6%", "+0Hz", "Zero snack thieves allowed on Bruno's pool island!"),
    ("j01", "jax",   3.10, 2.25, -0.25, ALLOWED_VOICES["jax"],   "+12%", "+11Hz", "Think again! Extendo-claw—ugh, two inches short!"),
    ("j02", "jax",   8.40, 2.15, -0.20, ALLOWED_VOICES["jax"],   "+12%", "+12Hz", "Plan B! Diving board air-snatch!"),
    ("j03", "jax",  13.60, 1.95, -0.15, ALLOWED_VOICES["jax"],   "+18%", "+16Hz", "MOCHI?! DON'T JUMP ON THE BOARD—WHOAAA!"),
    ("b02", "bruno",20.40, 2.40,  0.25, ALLOWED_VOICES["bruno"], "+10%", "+4Hz", "Whoa! Free tidal wave straight to my lounge chair!"),
    ("y01", "maya", 23.60, 2.25,  0.22, ALLOWED_VOICES["maya"],  "+10%", "+8Hz", "And not a single nacho chip got wet!"),
    ("j04", "jax",  26.80, 2.35, -0.10, ALLOWED_VOICES["jax"],   "-6%", "+4Hz", "At least the rubber ducky came back for me..."),
]
s.synth_voices(VOICES, "EP020")

sfx_pop = s.load_sfx("stickman/pop.wav")
sfx_boom = s.load_sfx("stickman/boom.wav")
sfx_whoosh = s.load_sfx("stickman/whoosh.wav")
sfx_ding = s.load_sfx("stickman/ding.wav")

# Gentle sunny pool water lap
s.add(0.0, s.noise(DUR, 200, 1750) * 0.0040, 0.15, s.fx)

# 4.2s: Extender claw click + 10.5..13.5s Diving board spring bounces + Mochi meow!
if sfx_pop is not None:
    s.add(4.30, sfx_pop * 0.24, -0.25, s.fx)
for db_t in [10.8, 11.8, 12.8]:
    s.boing(db_t, 0.35, 0.11, -0.20)
s.meow(13.35, -0.25)

# 15.65s: SPROING CATAPULT -> 17.85s MEGA BELLY-FLOP CANNONBALL SPLASH!!
s.boing(15.65, 0.55, 0.22, -0.20)
if sfx_whoosh is not None:
    s.add(15.80, sfx_whoosh * 0.36, 0.0, s.fx)
if sfx_boom is not None:
    s.add(17.85, sfx_boom * 0.36, 0.05, s.fx)
s.splash(17.85, 1.35, 0.38, 0.05)

if sfx_ding is not None:
    s.add(21.20, sfx_ding * 0.26, 0.25, s.fx)
s.beep(28.90, 1480.0, 0.12, 0.12, -0.10)  # cute rubber ducky squeak!

# Sunny California Surf-Guitar & Marimba Pool-Party BGM in A-major (140 BPM)
bpm = 140.0
beat = 60.0 / bpm
prog = [(45, 52, 57, 61), (50, 57, 62, 66), (52, 59, 64, 68), (45, 52, 57, 61)]
mel = [69, 73, 76, 81, 78, 76, 73, 69, 71, 74, 76, 78, 76, 73, 71, 69]

b = 0
while b * beat < DUR - 0.5:
    t_now = b * beat
    if 15.55 <= t_now <= 18.60:
        b += 1
        continue
    bar = (b // 4) % len(prog)
    ch = prog[bar]
    s.tone(t_now, ch[0] if b % 2 == 0 else ch[2], 0.055 if b % 2 == 0 else 0.036, 0.17, 4, -0.15)
    s.tone(t_now, mel[b % len(mel)], 0.046, 0.18, 1, 0.15)
    b += 1

s.finalize_mix("EP020")
