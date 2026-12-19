from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from ep_audio_lib import AudioSession, ALLOWED_VOICES, DUR, clock

EP_DIR = Path(__file__).resolve().parent
s = AudioSession(EP_DIR, seed=3713)

VOICES = [
    ("m01", "marco", 0.25, 2.55,  0.22, ALLOWED_VOICES["marco"], "+8%", "-6Hz", "Careful! Five-hundred-dollar wedding cake—do NOT drop it!"),
    ("b01", "bruno", 4.90, 1.55, -0.15, ALLOWED_VOICES["bruno"], "+14%", "+6Hz", "WHOA! Beach ball! Step over!"),
    ("j01", "jax",   7.10, 1.55, -0.15, ALLOWED_VOICES["jax"],   "+10%", "+10Hz", "Easy... nobody blinked."),
    ("j02", "jax",  10.30, 2.00,  0.00, ALLOWED_VOICES["jax"],   "+14%", "+12Hz", "Whoa, grumpy crab in the puddle!"),
    ("b02", "bruno",14.90, 1.65,  0.10, ALLOWED_VOICES["bruno"], "+14%", "+6Hz", "NICE SAVE! Hold the tray!"),
    ("m02", "marco",18.80, 2.25,  0.25, ALLOWED_VOICES["marco"], "+10%", "-4Hz", "Magnifico! Not a single scratch!"),
    ("j03", "jax",  21.50, 1.45, -0.15, ALLOWED_VOICES["jax"],   "+14%", "+14Hz", "TEAMWORK HIGH FIVE!"),
    ("m03", "marco",25.40, 2.50,  0.20, ALLOWED_VOICES["marco"], "-4%", "-6Hz", "Uh... does this count as table service?"),
    ("b03", "bruno",28.60, 2.15, -0.15, ALLOWED_VOICES["bruno"], "+8%", "+2Hz", "Delivered upright! Technically!"),
]
s.synth_voices(VOICES, "EP013")

sfx_pop = s.load_sfx("stickman/pop.wav")
sfx_boom = s.load_sfx("stickman/boom.wav")
sfx_bonk = s.load_sfx("stickman/bonk.wav")
sfx_whoosh = s.load_sfx("stickman/whoosh.wav")
sfx_ding = s.load_sfx("stickman/ding.wav")

# Walking & hazard Foley
for ts in [3.2, 3.6, 4.0, 4.4, 8.6, 9.0, 9.4, 9.8, 16.6, 17.0, 17.4]:
    s.thud(ts, 125.0, 0.09, 0.04, 0.0)
if sfx_pop is not None:
    s.add(5.75, sfx_pop * 0.24, -0.10, s.fx)
s.beep(11.30, 2350.0, 0.11, 0.045, 0.0)  # crab snip
s.beep(11.42, 2600.0, 0.12, 0.055, 0.0)
s.splash(13.80, 0.65, 0.24, 0.0)        # puddle slip splash!
if sfx_ding is not None:
    s.add(18.55, sfx_ding * 0.24, 0.20, s.fx)

# 23.15s: GIANT HIGH-FIVE LAUNCH + PERFECT UPRIGHT BONK ON MARCO'S HAT!
if sfx_boom is not None:
    s.add(23.15, sfx_boom * 0.36, -0.10, s.fx)
if sfx_whoosh is not None:
    s.add(23.35, sfx_whoosh * 0.30, 0.10, s.fx)
if sfx_bonk is not None:
    s.add(24.45, sfx_bonk * 0.28, 0.25, s.fx)
if sfx_ding is not None:
    s.add(24.55, sfx_ding * 0.26, 0.25, s.fx)

# Light whimsical Italian waltz-hop comedy BGM in C-major (132 BPM)
bpm = 132.0
beat = 60.0 / bpm
prog = [(48, 55, 60, 64), (53, 60, 65, 69), (55, 62, 67, 71), (48, 55, 60, 64)]
mel = [72, 76, 79, 76, 74, 77, 76, 72, 74, 79, 77, 74, 72, 76, 79, 84]

b = 0
while b * beat < DUR - 0.5:
    t_now = b * beat
    if 24.10 <= t_now <= 25.35:
        b += 1
        continue
    bar = (b // 4) % len(prog)
    ch = prog[bar]
    s.tone(t_now, ch[0] if b % 3 == 0 else ch[2], 0.052 if b % 3 == 0 else 0.035, 0.19, 0, -0.15)
    s.tone(t_now, mel[b % len(mel)], 0.045, 0.20, 1, 0.15)
    b += 1

s.finalize_mix("EP013")
