from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from ep_audio_lib import AudioSession, ALLOWED_VOICES, DUR

EP_DIR = Path(__file__).resolve().parent
s = AudioSession(EP_DIR, seed=3719)

VOICES = [
    ("y01", "maya",  0.25, 2.30,  0.22, ALLOWED_VOICES["maya"],  "+10%", "+8Hz", "Warning, Jax—ONLY chew ONE piece of Turbo Bubblegum!"),
    ("j01", "jax",   2.90, 2.15, -0.15, ALLOWED_VOICES["jax"],   "+12%", "+12Hz", "One piece?! Watch a pro chew the WHOLE pack!"),
    ("j02", "jax",   8.10, 2.15,  0.00, ALLOWED_VOICES["jax"],   "+16%", "+15Hz", "WHOA! MY FEET LEFT THE GROUND!"),
    ("b01", "bruno",11.40, 2.05,  0.22, ALLOWED_VOICES["bruno"], "+16%", "+8Hz", "GRAB HIS SHOELACES! HE'S FLOATING AWAY!"),
    ("j03", "jax",  14.80, 2.25,  0.00, ALLOWED_VOICES["jax"],   "+18%", "+16Hz", "SHOO, PIGEON! WATCH THE SHARP BEAK!"),
    ("y02", "maya", 20.60, 2.25, -0.20, ALLOWED_VOICES["maya"],  "+12%", "+8Hz", "BOING! Right off the bakery awning!"),
    ("j04", "jax",  23.80, 2.30,  0.05, ALLOWED_VOICES["jax"],   "-4%", "+4Hz", "Ugh... I am literally wearing a pink gum poncho."),
    ("b02", "bruno",27.20, 2.40,  0.22, ALLOWED_VOICES["bruno"], "+10%", "+4Hz", "Haha! Even the pigeon got a pink crown!"),
]
s.synth_voices(VOICES, "EP019")

sfx_pop = s.load_sfx("stickman/pop.wav")
sfx_boom = s.load_sfx("stickman/boom.wav")
sfx_bonk = s.load_sfx("stickman/bonk.wav")
sfx_whoosh = s.load_sfx("stickman/whoosh.wav")
sfx_ding = s.load_sfx("stickman/ding.wav")

# Gum dump + Balloon inflation rubber stretch boings (5.2..13.0s)
if sfx_pop is not None:
    s.add(4.95, sfx_pop * 0.25, -0.10, s.fx)
for st_t in [5.8, 6.8, 7.8, 9.2, 10.8]:
    s.boing(st_t, 0.42, 0.11, 0.0)

# Pigeon flutter + 17.80s GIANT BUBBLE POP!! + 19.35s AWNING BOUNCE + BENCH THUD (20.8s)!
for fl_t in [13.8, 14.2, 14.6, 15.0]:
    s.thud(fl_t, 280.0, 0.06, 0.03, 0.25)
if sfx_pop is not None:
    s.add(17.80, sfx_pop * 0.38, 0.0, s.fx)
if sfx_boom is not None:
    s.add(17.84, sfx_boom * 0.34, 0.0, s.fx)
if sfx_whoosh is not None:
    s.add(18.10, sfx_whoosh * 0.32, -0.15, s.fx)
s.boing(19.35, 0.55, 0.20, -0.25)  # bouncy awning trampoline!
if sfx_bonk is not None:
    s.add(20.80, sfx_bonk * 0.28, 0.10, s.fx)
if sfx_ding is not None:
    s.add(27.00, sfx_ding * 0.22, 0.25, s.fx)

# Bouncy Bubblegum Pop-Synth & Xylophone BGM in B-flat major (138 BPM)
bpm = 138.0
beat = 60.0 / bpm
prog = [(46, 53, 58, 62), (51, 58, 63, 67), (53, 60, 65, 69), (46, 53, 58, 62)]
mel = [70, 74, 77, 82, 81, 79, 77, 74, 72, 75, 77, 79, 77, 74, 72, 70]

b = 0
while b * beat < DUR - 0.5:
    t_now = b * beat
    if 17.30 <= t_now <= 19.20:
        b += 1
        continue
    bar = (b // 4) % len(prog)
    ch = prog[bar]
    s.tone(t_now, ch[0] if b % 2 == 0 else ch[2], 0.054 if b % 2 == 0 else 0.036, 0.17, 2 if b % 2 == 0 else 0, 0.0)
    s.tone(t_now, mel[b % len(mel)], 0.046, 0.18, 1, -0.15 if b % 2 else 0.15)
    b += 1

s.finalize_mix("EP019")
