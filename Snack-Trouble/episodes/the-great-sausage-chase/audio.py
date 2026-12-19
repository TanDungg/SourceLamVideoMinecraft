from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from ep_audio_lib import AudioSession, ALLOWED_VOICES, DUR, R, clock

EP_DIR = Path(__file__).resolve().parent
s = AudioSession(EP_DIR, seed=3709)

# Voices (no overlap, no MultilingualNeural)
VOICES = [
    ("m01", "marco", 0.25, 2.05, -0.25, ALLOWED_VOICES["marco"], "+8%", "-6Hz", "Behold! My prized village sausage links!"),
    ("j01", "jax",   2.60, 1.55,  0.10, ALLOWED_VOICES["jax"],   "+10%", "+10Hz", "Whoa, save me a link, Marco!"),
    ("m02", "marco", 4.45, 1.55, -0.20, ALLOWED_VOICES["marco"], "+14%", "-4Hz", "HEY! Stop that thief cat!"),
    ("j02", "jax",   7.20, 1.70,  0.00, ALLOWED_VOICES["jax"],   "+14%", "+12Hz", "Move! Mochi has turbo paws!"),
    ("j03", "jax",  11.15, 1.65,  0.00, ALLOWED_VOICES["jax"],   "+16%", "+14Hz", "Watch the bridge—WHOA SPLASH!"),
    ("m03", "marco",13.25, 1.60, -0.10, ALLOWED_VOICES["marco"], "+15%", "-4Hz", "Give back my sausages!"),
    ("j04", "jax",  19.15, 2.25,  0.05, ALLOWED_VOICES["jax"],   "-4%", "+4Hz", "Wait... Mochi stole them for a puppy?!"),
    ("m04", "marco",22.25, 2.85, -0.10, ALLOWED_VOICES["marco"], "+2%", "-8Hz", "Aww... alright, one more bite for the little guy!"),
    ("j05", "jax",  25.80, 1.85,  0.15, ALLOWED_VOICES["jax"],   "+8%", "+10Hz", "See? Totally planned it."),
    ("m05", "marco",28.35, 2.15, -0.15, ALLOWED_VOICES["marco"], "+12%", "-4Hz", "WAIT—Mochi! Not the last link!"),
]
s.synth_voices(VOICES, "EP009")

sfx_pop = s.load_sfx("stickman/pop.wav")
sfx_bonk = s.load_sfx("stickman/bonk.wav")
sfx_ding = s.load_sfx("stickman/ding.wav")
sfx_whoosh = s.load_sfx("stickman/whoosh.wav")

# Gentle village river babble ambient underneath
t_all = clock(DUR)
babble = 0.004 + 0.003 * np.sin(2 * 3.14159 * 0.35 * t_all) if False else 0.0045
s.add(0.0, s.noise(DUR, 240, 2200) * 0.0042, 0.25, s.fx)

# Mochi snatch meow & whoosh (3.8-4.5s)
s.meow(3.95, 0.15)
if sfx_whoosh is not None:
    s.add(4.20, sfx_whoosh * 0.30, 0.0, s.fx)

# Running footsteps chase across cobbles and wooden bridge (5.5-15.5s)
for t_step in [5.6, 5.9, 6.2, 6.5, 6.8, 7.1, 7.4, 7.7, 8.0, 8.3, 8.6, 8.9, 9.2, 9.5, 9.8, 10.1, 10.4, 10.7]:
    hz = 165.0 if (8.0 <= t_step <= 11.2) else 118.0
    s.thud(t_step, hz, 0.11, 0.05, 0.0)
if sfx_whoosh is not None:
    s.add(11.15, sfx_whoosh * 0.28, 0.0, s.fx)
if sfx_bonk is not None:
    s.add(11.65, sfx_bonk * 0.32, 0.05, s.fx)
s.splash(11.75, 0.90, 0.28, 0.10)

# Bridge footsteps & cat set-down (13.0-17.8s)
for t_step in [13.0, 13.35, 13.7, 14.05, 14.4, 14.75, 15.1]:
    s.thud(t_step, 155.0, 0.10, 0.05, 0.0)
s.meow(16.65, 0.10)
s.bark(17.15, -0.15, 1.35)
s.bark(17.50, -0.15, 1.45)

# Emotional sparkle & second puppy yip (21.6-25.5s)
if sfx_ding is not None:
    s.add(21.85, sfx_ding * 0.22, 0.0, s.fx)
s.bark(24.65, -0.10, 1.35)
s.bark(25.00, -0.10, 1.50)

# Mochi cheeky second snatch + whoosh at 27.95s
if sfx_pop is not None:
    s.add(27.95, sfx_pop * 0.26, 0.20, s.fx)
s.meow(28.05, 0.20)
if sfx_whoosh is not None:
    s.add(28.30, sfx_whoosh * 0.25, 0.25, s.fx)
s.bark(30.65, 0.0, 1.45)

# Jaunty F-major village pizzicato + acoustic chase BGM (138 BPM)
bpm = 138.0
beat = 60.0 / bpm
prog = [(41, 48, 53, 57), (46, 53, 58, 62), (48, 55, 60, 64), (41, 48, 53, 57)]
mel = [65, 69, 72, 77, 76, 74, 72, 69, 67, 70, 72, 74, 72, 69, 67, 65]

b = 0
while b * beat < DUR - 0.5:
    t_now = b * beat
    # Soften & drop beat during heart-melting puppy reveal (16.2..22.0s)
    if 16.20 <= t_now <= 21.80:
        if b % 4 == 0:
            s.tone(t_now, mel[b % len(mel)] - 12, 0.028, 0.55, 1, 0.0)
        b += 1
        continue
    bar = (b // 4) % len(prog)
    ch = prog[bar]
    s.tone(t_now, ch[0] if b % 2 == 0 else ch[2], 0.055 if b % 2 == 0 else 0.036, 0.18, 2 if b % 2 == 0 else 0, -0.15)
    s.tone(t_now, mel[b % len(mel)], 0.046, 0.19, 4, 0.12 if b % 2 else -0.12)
    b += 1

s.finalize_mix("EP009")
