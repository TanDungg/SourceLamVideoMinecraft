from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from ep_audio_lib import AudioSession, ALLOWED_VOICES, DUR, clock

EP_DIR = Path(__file__).resolve().parent
s = AudioSession(EP_DIR, seed=3710)

VOICES = [
    ("y01", "maya",  0.25, 2.25,  0.00, ALLOWED_VOICES["maya"],  "+12%", "+6Hz", "Three, two, one... STACK THAT BURGER!"),
    ("m01", "marco", 3.10, 2.05,  0.25, ALLOWED_VOICES["marco"], "+10%", "-6Hz", "Pure culinary precision, my friend!"),
    ("j01", "jax",   6.30, 1.95, -0.25, ALLOWED_VOICES["jax"],   "+12%", "+11Hz", "Cardboard and springs... nobody looks inside!"),
    ("y02", "maya", 10.60, 2.20,  0.00, ALLOWED_VOICES["maya"],  "+14%", "+10Hz", "Whoa! It's taller than the carnival tent!"),
    ("m02", "marco",13.40, 1.85,  0.25, ALLOWED_VOICES["marco"], "+14%", "-4Hz", "How is yours so tall, Jax?!"),
    ("y03", "maya", 16.40, 2.35,  0.00, ALLOWED_VOICES["maya"],   "-4%", "+4Hz", "Final garnish olive... nobody even BREATHE!"),
    ("j02", "jax",  19.55, 1.65, -0.25, ALLOWED_VOICES["jax"],   "+18%", "+16Hz", "TIMBERRR! MY SPRINGS!"),
    ("m03", "marco",21.45, 1.85,  0.25, ALLOWED_VOICES["marco"], "+14%", "-4Hz", "Mamma mia! Both towers down!"),
    ("y04", "maya", 24.40, 2.50,  0.00, ALLOWED_VOICES["maya"],  "+10%", "+8Hz", "Haha! Surviving burger... tiebreaker goes to ME!"),
    ("j03", "jax",  27.80, 2.30, -0.15, ALLOWED_VOICES["jax"],   "-8%", "+4Hz", "Ugh... next time I use glue."),
]
s.synth_voices(VOICES, "EP010")

sfx_bonk = s.load_sfx("stickman/bonk.wav")
sfx_boom = s.load_sfx("stickman/boom.wav")
sfx_ding = s.load_sfx("stickman/ding.wav")
sfx_whoosh = s.load_sfx("stickman/whoosh.wav")
sfx_pop = s.load_sfx("stickman/pop.wav")

# Rapid stacking pops (2.8..15.8s)
for t_s in [2.9, 3.5, 4.1, 4.7, 5.3, 6.0, 6.7, 7.4, 8.1, 8.8, 9.5, 10.2, 11.0, 11.8, 12.6, 13.4, 14.2, 15.0, 15.7]:
    if sfx_pop is not None:
        s.add(t_s, sfx_pop * 0.20, -0.22 if int(t_s * 10) % 2 else 0.22, s.fx)
s.boing(7.55, 0.35, 0.14, -0.28)
s.boing(11.35, 0.35, 0.14, -0.28)

# Dramatic silence hold before olive drop (17.5..19.25s) + giant spring rebound + domino collapse!
s.beep(16.25, 1180.0, 0.10, 0.09, 0.0)
s.boing(19.25, 0.45, 0.18, -0.25)
if sfx_whoosh is not None:
    s.add(19.60, sfx_whoosh * 0.34, 0.0, s.fx)
if sfx_boom is not None:
    s.add(20.15, sfx_boom * 0.36, -0.10, s.fx)
if sfx_bonk is not None:
    s.add(20.55, sfx_bonk * 0.34, 0.20, s.fx)
if sfx_ding is not None:
    s.add(24.30, sfx_ding * 0.28, 0.0, s.fx)
s.wah_wah(27.00, 0.0)

# Fast brass/marimba festival competition BGM in G-major (146 BPM)
bpm = 146.0
beat = 60.0 / bpm
prog = [(43, 50, 55, 59), (48, 55, 60, 64), (50, 57, 62, 66), (43, 50, 55, 59)]
mel = [67, 71, 74, 79, 78, 76, 74, 71, 69, 72, 74, 76, 74, 71, 69, 67]

b = 0
while b * beat < DUR - 0.5:
    t_now = b * beat
    # Suspense silence before the olive drops!
    if 17.50 <= t_now <= 19.35:
        b += 1
        continue
    bar = (b // 4) % len(prog)
    ch = prog[bar]
    s.tone(t_now, ch[0] if b % 2 == 0 else ch[2], 0.058 if b % 2 == 0 else 0.038, 0.16, 2 if b % 2 == 0 else 0, 0.0)
    s.tone(t_now, mel[b % len(mel)], 0.048, 0.18, 1, -0.18 if b % 2 == 0 else 0.18)
    b += 1

s.finalize_mix("EP010")
