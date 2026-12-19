from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from ep_audio_lib import AudioSession, ALLOWED_VOICES, DUR, clock

EP_DIR = Path(__file__).resolve().parent
s = AudioSession(EP_DIR, seed=3716)

VOICES = [
    ("m01", "marco", 0.25, 2.30, -0.25, ALLOWED_VOICES["marco"], "+8%", "-6Hz", "Parking on a steep hill—never touch the yellow stopper!"),
    ("j01", "jax",   3.00, 1.95, -0.15, ALLOWED_VOICES["jax"],   "+12%", "+11Hz", "Ooh, free strawberry popsicles! Oops—my foot!"),
    ("j02", "jax",   6.40, 2.05,  0.00, ALLOWED_VOICES["jax"],   "+18%", "+15Hz", "WAIT! WHERE ARE THE BRAKES?!"),
    ("m02", "marco", 9.40, 1.75, -0.20, ALLOWED_VOICES["marco"], "+16%", "-4Hz", "MY ICE CREAM CART! STOP IT!"),
    ("b01", "bruno",12.50, 1.85,  0.22, ALLOWED_VOICES["bruno"], "+14%", "+6Hz", "Nope! Good luck, Jax!"),
    ("j03", "jax",  15.60, 1.85,  0.00, ALLOWED_VOICES["jax"],   "+18%", "+16Hz", "SPEED BUMP AHEAD! HOLD ON!"),
    ("y01", "maya", 20.60, 2.40,  0.20, ALLOWED_VOICES["maya"],  "+10%", "+8Hz", "Whoa! Flying popsicles! Best café service ever!"),
    ("j04", "jax",  24.20, 2.20, -0.10, ALLOWED_VOICES["jax"],   "-6%", "+4Hz", "Brrr... brain freeze inside the cart..."),
    ("m03", "marco",27.60, 2.30, -0.20, ALLOWED_VOICES["marco"], "+8%", "-6Hz", "Haha! Nice snow-cone hairdo, Jax!"),
]
s.synth_voices(VOICES, "EP016")

sfx_pop = s.load_sfx("stickman/pop.wav")
sfx_boom = s.load_sfx("stickman/boom.wav")
sfx_bonk = s.load_sfx("stickman/bonk.wav")
sfx_whoosh = s.load_sfx("stickman/whoosh.wav")
sfx_ding = s.load_sfx("stickman/ding.wav")

# 4.8s: Jax kicks yellow wheel chock -> POP + rolling cart rumble down cobblestones!
if sfx_pop is not None:
    s.add(4.85, sfx_pop * 0.28, -0.15, s.fx)
s.boing(5.05, 0.35, 0.14, -0.15)

t_roll = clock(12.2)
rumble = s.noise(12.2, 110, 560) * s.env(t_roll, 0.4, 9.5, 0.2) * 0.065
s.add(5.30, rumble, 0.0, s.fx)
for bell_t in [6.2, 8.0, 9.8, 11.6, 13.4, 15.2]:
    s.beep(bell_t, 1760.0, 0.075, 0.09, 0.0)

# 17.5s: Cart hits yellow curb bump -> BOING + TRIPLE POPSICLE LAUNCH + JAX ICE-BIN CRASH!
if sfx_whoosh is not None:
    s.add(17.45, sfx_whoosh * 0.35, 0.05, s.fx)
if sfx_boom is not None:
    s.add(17.65, sfx_boom * 0.36, 0.10, s.fx)
if sfx_bonk is not None:
    s.add(18.80, sfx_bonk * 0.30, 0.05, s.fx)
for catch_t in [19.40, 19.65, 19.90]:
    if sfx_ding is not None:
        s.add(catch_t, sfx_ding * 0.22, 0.25, s.fx)
s.meow(20.15, 0.28)
s.wah_wah(23.60, -0.10)

# Fast Tarantella / Italian mandolin downhill chase BGM in A-minor -> A-major (148 BPM)
bpm = 148.0
beat = 60.0 / bpm
prog = [(45, 52, 57, 60), (45, 52, 57, 60), (41, 48, 53, 57), (40, 47, 52, 56)]
mel = [69, 72, 76, 81, 79, 77, 76, 72, 71, 74, 76, 77, 76, 72, 71, 69]

b = 0
while b * beat < DUR - 0.5:
    t_now = b * beat
    if 17.20 <= t_now <= 19.30:
        b += 1
        continue
    bar = (b // 4) % len(prog)
    ch = prog[bar]
    s.tone(t_now, ch[0] if b % 2 == 0 else ch[2], 0.056 if b % 2 == 0 else 0.038, 0.15, 2 if b % 2 == 0 else 0, -0.15)
    note = mel[b % len(mel)] + (1 if (t_now >= 20.0 and mel[b % len(mel)] in (60, 72)) else 0)
    s.tone(t_now, note, 0.046, 0.16, 4, 0.15)
    b += 1

s.finalize_mix("EP016")
