from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from ep_audio_lib import AudioSession, ALLOWED_VOICES, DUR

EP_DIR = Path(__file__).resolve().parent
s = AudioSession(EP_DIR, seed=3718)

VOICES = [
    ("b01", "bruno", 0.25, 2.15,  0.22, ALLOWED_VOICES["bruno"], "+8%", "+0Hz", "Revolving sushi night! Here comes a gold plate!"),
    ("j01", "jax",   2.75, 2.10, -0.22, ALLOWED_VOICES["jax"],   "+12%", "+12Hz", "Gold plate—MINE! Double shrimp—ALSO MINE!"),
    ("b02", "bruno", 5.50, 2.15,  0.22, ALLOWED_VOICES["bruno"], "+12%", "+4Hz", "Hey! Save ONE plate for me, Jax!"),
    ("b03", "bruno", 9.20, 2.50,  0.22, ALLOWED_VOICES["bruno"], "+8%", "+2Hz", "Oh no... whatever you do, DON'T take that Royal Gold Dome!"),
    ("j02", "jax",  12.30, 2.05, -0.20, ALLOWED_VOICES["jax"],   "+14%", "+12Hz", "Royal Gold Dome?! Don't mind if I DO!"),
    ("j03", "jax",  16.20, 2.00, -0.20, ALLOWED_VOICES["jax"],   "+18%", "+16Hz", "WAIT—IT'S ALL WASABI?! MY NOSE!!"),
    ("b04", "bruno",21.20, 2.45,  0.22, ALLOWED_VOICES["bruno"], "+8%", "+2Hz", "Haha! Reverse psychology works EVERY time!"),
    ("y01", "maya", 24.50, 2.25,  0.00, ALLOWED_VOICES["maya"],  "+10%", "+8Hz", "And the REAL golden sushi is right behind it!"),
    ("j04", "jax",  27.60, 2.25, -0.20, ALLOWED_VOICES["jax"],   "-6%", "+4Hz", "More green tea... I can smell colors..."),
]
s.synth_voices(VOICES, "EP018")

sfx_pop = s.load_sfx("stickman/pop.wav")
sfx_boom = s.load_sfx("stickman/boom.wav")
sfx_ding = s.load_sfx("stickman/ding.wav")
sfx_whoosh = s.load_sfx("stickman/whoosh.wav")

# Subtle sushi conveyor motor whir
s.add(0.0, s.noise(DUR, 140, 420) * 0.0036, 0.0, s.fx)

# Greedy plate snatches (3.0s, 4.2s, 13.5s) + Cloche dome reveal DING (14.6s) + Gulp & WASABI BLAST (16.0s)!
for pt in [2.95, 4.15, 13.45]:
    if sfx_pop is not None:
        s.add(pt, sfx_pop * 0.25, -0.20, s.fx)
if sfx_ding is not None:
    s.add(14.55, sfx_ding * 0.26, -0.15, s.fx)
s.thud(15.40, 210.0, 0.14, 0.04, -0.18)
if sfx_boom is not None:
    s.add(16.15, sfx_boom * 0.34, -0.18, s.fx)
s.steam_whistle(16.25, 2.5, 1180.0, 0.12, -0.18)

# 24.2s: Second dome reveals REAL Golden Shrimp platter!
if sfx_ding is not None:
    s.add(24.30, sfx_ding * 0.28, 0.20, s.fx)
s.wah_wah(27.00, -0.20)

# Snappy Japanese pentatonic electronic-marimba groove in D-minor/F-major (136 BPM)
bpm = 136.0
beat = 60.0 / bpm
prog = [(38, 45, 50, 53), (41, 48, 53, 57), (43, 50, 55, 58), (45, 52, 57, 60)]
mel = [62, 65, 67, 69, 72, 69, 67, 65, 62, 65, 69, 74, 72, 69, 67, 62]

b = 0
while b * beat < DUR - 0.5:
    t_now = b * beat
    if 15.30 <= t_now <= 18.20:
        b += 1
        continue
    bar = (b // 4) % len(prog)
    ch = prog[bar]
    s.tone(t_now, ch[0] if b % 2 == 0 else ch[2], 0.054 if b % 2 == 0 else 0.036, 0.17, 3 if b % 2 == 0 else 0, 0.0)
    s.tone(t_now, mel[b % len(mel)], 0.046, 0.18, 1, -0.16 if b % 2 else 0.16)
    b += 1

s.finalize_mix("EP018")
