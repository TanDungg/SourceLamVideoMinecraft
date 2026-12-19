from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from ep_audio_lib import AudioSession, ALLOWED_VOICES, DUR, clock

EP_DIR = Path(__file__).resolve().parent
s = AudioSession(EP_DIR, seed=3714)

VOICES = [
    ("b01", "bruno", 0.25, 2.55, -0.22, ALLOWED_VOICES["bruno"], "+6%", "+0Hz", "Ah... quiet harbor lunch. Nobody bother my burger."),
    ("j01", "jax",   3.40, 1.80,  0.18, ALLOWED_VOICES["jax"],   "+12%", "+12Hz", "Hey Bruno! Look—a giant whale!"),
    ("j02", "jax",   5.55, 1.50,  0.22, ALLOWED_VOICES["jax"],   "+14%", "+12Hz", "Mega burger bait... DEPLOYED!"),
    ("b02", "bruno", 7.35, 1.85, -0.20, ALLOWED_VOICES["bruno"], "+16%", "+8Hz", "HEY! WAS THAT MY CHEESEBURGER?!"),
    ("j03", "jax",  10.10, 2.00,  0.18, ALLOWED_VOICES["jax"],   "+16%", "+14Hz", "WHOA! I HOOKED A SUBMARINE!"),
    ("b03", "bruno",13.10, 2.15,  0.00, ALLOWED_VOICES["bruno"], "+16%", "+8Hz", "PULL HARDER! DON'T LOSE MY LUNCH!"),
    ("j04", "jax",  18.50, 1.75,  0.00, ALLOWED_VOICES["jax"],   "+18%", "+15Hz", "IT'S A MONSTER SALMON! DUCK!!"),
    ("b04", "bruno",23.80, 2.50, -0.15, ALLOWED_VOICES["bruno"], "-6%", "+2Hz", "A soggy boot?! And a penguin took my burger?!"),
    ("j05", "jax",  27.40, 2.10,  0.15, ALLOWED_VOICES["jax"],   "+6%", "+8Hz", "Hey... jumbo salmon dinner tonight?"),
]
s.synth_voices(VOICES, "EP014")

sfx_pop = s.load_sfx("stickman/pop.wav")
sfx_boom = s.load_sfx("stickman/boom.wav")
sfx_bonk = s.load_sfx("stickman/bonk.wav")
sfx_whoosh = s.load_sfx("stickman/whoosh.wav")
sfx_ding = s.load_sfx("stickman/ding.wav")

# Harbor ocean surf & wooden pier creak
s.add(0.0, s.noise(DUR, 160, 1750) * 0.005, 0.25, s.fx)

# 5.8s: Burger snatched + cast out + OCEAN SPLASH (7.1s)
if sfx_pop is not None:
    s.add(5.85, sfx_pop * 0.26, 0.15, s.fx)
if sfx_whoosh is not None:
    s.add(6.60, sfx_whoosh * 0.30, 0.25, s.fx)
s.splash(7.10, 0.85, 0.28, 0.30)

# 9.7s: BIG BITE! Reel zing + frantic wooden pier tug skids
s.beep(9.70, 1150.0, 0.12, 0.16, 0.25)
for ts in [10.4, 11.2, 12.1, 13.0, 14.0, 15.0, 16.0, 17.0]:
    s.thud(ts, 148.0, 0.11, 0.05, 0.10)

# 17.9s: MONSTER FISH ERUPTS -> SLAMS ON PIER + PENGUIN SNATCHES BURGER!
if sfx_whoosh is not None:
    s.add(17.95, sfx_whoosh * 0.36, 0.20, s.fx)
s.splash(18.05, 0.95, 0.32, 0.25)
if sfx_boom is not None:
    s.add(19.40, sfx_boom * 0.35, 0.0, s.fx)
if sfx_bonk is not None:
    s.add(19.55, sfx_bonk * 0.30, 0.10, s.fx)
if sfx_pop is not None:
    s.add(21.40, sfx_pop * 0.28, -0.20, s.fx)
s.boing(21.65, 0.35, 0.14, -0.25)
s.wah_wah(23.15, -0.10)
if sfx_ding is not None:
    s.add(29.85, sfx_ding * 0.22, 0.15, s.fx)

# Breezy nautical accordion / acoustic jig in C-major (134 BPM)
bpm = 134.0
beat = 60.0 / bpm
prog = [(48, 55, 60, 64), (45, 52, 57, 60), (41, 48, 53, 57), (43, 50, 55, 59)]
mel = [72, 74, 76, 79, 76, 74, 72, 67, 69, 72, 74, 76, 74, 71, 67, 72]

b = 0
while b * beat < DUR - 0.5:
    t_now = b * beat
    if 17.60 <= t_now <= 19.60:
        b += 1
        continue
    bar = (b // 4) % len(prog)
    ch = prog[bar]
    s.tone(t_now, ch[0] if b % 2 == 0 else ch[2], 0.054 if b % 2 == 0 else 0.036, 0.20, 2 if b % 2 == 0 else 0, -0.15)
    s.tone(t_now, mel[b % len(mel)], 0.044, 0.20, 4, 0.15)
    b += 1

s.finalize_mix("EP014")
