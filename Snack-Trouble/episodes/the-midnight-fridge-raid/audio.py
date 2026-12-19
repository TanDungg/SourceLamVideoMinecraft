from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from ep_audio_lib import AudioSession, ALLOWED_VOICES, DUR

EP_DIR = Path(__file__).resolve().parent
s = AudioSession(EP_DIR, seed=3717)

VOICES = [
    ("j01", "jax",   0.25, 2.35, -0.20, ALLOWED_VOICES["jax"],   "-4%", "+6Hz", "Two A.M. kitchen stealth... midnight sandwich is MINE."),
    ("j02", "jax",   4.60, 2.25, -0.10, ALLOWED_VOICES["jax"],   "-2%", "+8Hz", "Whoa—squeaky rubber ducks?! Nice try, Marco!"),
    ("j03", "jax",  10.20, 2.15,  0.05, ALLOWED_VOICES["jax"],   "-4%", "+6Hz", "Easy on the fridge handle... zero sound..."),
    ("b01", "bruno",14.60, 2.40,  0.20, ALLOWED_VOICES["bruno"], "+4%", "+0Hz", "Took you long enough. Want the other half?"),
    ("j04", "jax",  17.60, 1.95, -0.05, ALLOWED_VOICES["jax"],   "+18%", "+16Hz", "BRUNO?! YOU'RE INSIDE THE FRIDGE?!"),
    ("m01", "marco",22.50, 2.35, -0.25, ALLOWED_VOICES["marco"], "+14%", "-4Hz", "WHO IS STEPPING ON MY SECURITY DUCKS?!"),
    ("j05", "jax",  25.60, 2.30,  0.00, ALLOWED_VOICES["jax"],   "+10%", "+10Hz", "Uh... sleepwalking! Definitely sleepwalking!"),
    ("b02", "bruno",28.60, 2.15,  0.22, ALLOWED_VOICES["bruno"], "+4%", "+0Hz", "Goodnight, Jax. Closing the door now."),
]
s.synth_voices(VOICES, "EP017")

sfx_pop = s.load_sfx("stickman/pop.wav")
sfx_bonk = s.load_sfx("stickman/bonk.wav")
sfx_ding = s.load_sfx("stickman/ding.wav")
sfx_whoosh = s.load_sfx("stickman/whoosh.wav")

# Quiet night cricket / fridge hum
s.add(0.0, s.noise(DUR, 75, 240) * 0.0035, 0.20, s.fx)

# Sneaky tiptoe plucks (2.8..9.5s) + Fridge door suction open & heavenly ding (12.8s)!
for ts in [2.9, 3.6, 6.9, 7.6, 8.3, 9.0]:
    s.thud(ts, 145.0, 0.06, 0.03, -0.10)
if sfx_pop is not None:
    s.add(12.75, sfx_pop * 0.22, 0.15, s.fx)
if sfx_ding is not None:
    s.add(13.15, sfx_ding * 0.25, 0.20, s.fx)

# 19.65s: Startled Jax stumbles backward onto ALL THREE SQUEAKY DUCKS!
for sq_t, hz in [(19.70, 1380.0), (19.95, 1620.0), (20.22, 1490.0), (20.50, 1740.0)]:
    s.beep(sq_t, hz, 0.16, 0.14, 0.0)
    s.boing(sq_t + 0.03, 0.18, 0.10, 0.0)

# 21.8s: Kitchen light switch CLICK ON! + 30.6s Fridge door gentle thud shut!
s.thud(21.80, 320.0, 0.15, 0.03, -0.20)
if sfx_bonk is not None:
    s.add(30.65, sfx_bonk * 0.22, 0.22, s.fx)

# Tiptoe Midnight Mystery Pizzicato in C-minor (116 BPM)
bpm = 116.0
beat = 60.0 / bpm
prog = [(36, 43, 48, 51), (36, 43, 48, 51), (41, 48, 53, 56), (43, 50, 55, 59)]
mel = [60, 63, 67, 66, 63, 60, 58, 60, 63, 67, 72, 70, 67, 63, 62, 60]

b = 0
while b * beat < DUR - 0.5:
    t_now = b * beat
    if 12.60 <= t_now <= 14.50 or 19.55 <= t_now <= 21.75:
        b += 1
        continue
    bar = (b // 4) % len(prog)
    ch = prog[bar]
    s.tone(t_now, ch[0], 0.052, 0.20, 0, -0.12)
    if b % 2 == 1:
        s.tone(t_now, mel[b % len(mel)], 0.040, 0.16, 1, 0.14)
    b += 1

s.finalize_mix("EP017")
