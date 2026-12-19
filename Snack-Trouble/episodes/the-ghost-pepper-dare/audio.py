from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from ep_audio_lib import AudioSession, ALLOWED_VOICES, DUR, clock

EP_DIR = Path(__file__).resolve().parent
s = AudioSession(EP_DIR, seed=3712)

VOICES = [
    ("b01", "bruno", 0.25, 2.45,  0.22, ALLOWED_VOICES["bruno"], "+8%", "+0Hz", "One million Scoville! Bet you can't handle this pepper!"),
    ("j01", "jax",   3.20, 2.15, -0.20, ALLOWED_VOICES["jax"],   "+10%", "+10Hz", "Pfft! I eat spicy wings for breakfast!"),
    ("j02", "jax",   7.30, 1.85, -0.15, ALLOWED_VOICES["jax"],   "+6%", "+10Hz", "Mm... honestly, not even hot!"),
    ("j03", "jax",   9.95, 2.15, -0.10, ALLOWED_VOICES["jax"],   "+12%", "+12Hz", "Wait... Bruno... is the air getting spicy?!"),
    ("j04", "jax",  13.80, 2.10,  0.00, ALLOWED_VOICES["jax"],   "+18%", "+16Hz", "MY EARS ARE BOILING! WATER!"),
    ("y01", "maya", 20.20, 2.25, -0.25, ALLOWED_VOICES["maya"],  "+12%", "+8Hz", "Did he just boil the ENTIRE lake?!"),
    ("j05", "jax",  24.60, 2.45,  0.05, ALLOWED_VOICES["jax"],   "-4%", "+4Hz", "Zero stars... my tongue is still tingling."),
    ("b02", "bruno",27.70, 1.55,  0.22, ALLOWED_VOICES["bruno"], "+12%", "+4Hz", "Ready for round two?"),
    ("j06", "jax",  29.65, 1.55, -0.20, ALLOWED_VOICES["jax"],   "+18%", "+16Hz", "NOPE! BYE!"),
]
s.synth_voices(VOICES, "EP012")

sfx_pop = s.load_sfx("stickman/pop.wav")
sfx_boom = s.load_sfx("stickman/boom.wav")
sfx_whoosh = s.load_sfx("stickman/whoosh.wav")
sfx_ding = s.load_sfx("stickman/ding.wav")

# Gentle sunny lake breeze & ripples
s.add(0.0, s.noise(DUR, 180, 1600) * 0.0038, 0.25, s.fx)

# 6.0s: Snatch pepper & crunch (7.0s)
if sfx_pop is not None:
    s.add(6.05, sfx_pop * 0.26, -0.15, s.fx)
s.thud(6.95, 220.0, 0.12, 0.04, -0.10)

# 12.2..17.8s: Ear steam kettle whistle crescendo!
s.steam_whistle(12.20, 2.2, 980.0, 0.11, -0.15)
s.steam_whistle(14.50, 2.6, 1240.0, 0.13, 0.10)

# 17.5..19.3s: Sprint along wooden jetty + BIG LAKE DIVE + BOILING GEYSER!
for ts in [17.4, 17.65, 17.9, 18.15]:
    s.thud(ts, 160.0, 0.12, 0.04, 0.0)
if sfx_whoosh is not None:
    s.add(18.20, sfx_whoosh * 0.34, 0.0, s.fx)
s.splash(18.65, 1.10, 0.34, 0.0)
if sfx_boom is not None:
    s.add(19.30, sfx_boom * 0.34, 0.0, s.fx)
s.add(19.35, s.noise(3.8, 350, 3200) * 0.14, 0.0, s.fx)  # roaring geyser boil!

# 29.5s: Jax bolts away!
if sfx_whoosh is not None:
    s.add(29.55, sfx_whoosh * 0.32, -0.25, s.fx)

# Upbeat lakeside banjo/acoustic comedy BGM in D-major (136 BPM)
bpm = 136.0
beat = 60.0 / bpm
prog = [(38, 45, 50, 54), (43, 50, 55, 59), (45, 52, 57, 61), (38, 45, 50, 54)]
mel = [62, 66, 69, 74, 73, 71, 69, 66, 64, 67, 69, 71, 69, 66, 64, 62]

b = 0
while b * beat < DUR - 0.5:
    t_now = b * beat
    if 12.10 <= t_now <= 19.80:
        b += 1
        continue
    bar = (b // 4) % len(prog)
    ch = prog[bar]
    s.tone(t_now, ch[0] if b % 2 == 0 else ch[2], 0.056 if b % 2 == 0 else 0.036, 0.18, 2 if b % 2 == 0 else 4, 0.0)
    s.tone(t_now, mel[b % len(mel)], 0.045, 0.18, 0, -0.15 if b % 2 else 0.15)
    b += 1

s.finalize_mix("EP012")
