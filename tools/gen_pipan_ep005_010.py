import json, subprocess, sys
from pathlib import Path
import numpy as np
from scipy import signal
from scipy.io.wavfile import write

ROOT = Path(__file__).resolve().parents[1] / "Pip-An-Studio"
R = 48000
DUR = 42.0
N = int(R * DUR)
pi = np.pi

EPISODES = [
    {
        "ep": "EP005",
        "title": "Why Did the Baby Fox Steal His Red Scarf? 🧣🦊 | Pip & An",
        "sched": "2026-12-23T18:00:00Z (01:00 VN 24/12 — US/Global prime time)",
        "tags": "Pip & An,Pip and An,animated short,puppy animation,baby fox,heartwarming story,voxel animation,wordless story,cute puppy,winter forest,kindness short",
        "desc": (
            "A shivering little fox snatches An's warm red scarf and dashes deep into the misty pine forest! 🧣🦊\n"
            "Pip races right after him — until they reach a hollow mossy tree den and discover who the scarf was really for...\n\n"
            "A wordless 3D Micro-Voxel heartwarming short from Pip & An Studio. 🐾✨\n\n"
            "#PipAndAn #AnimatedShort #VoxelAnimation #PuppyLove #Heartwarming #Shorts"
        ),
        "key_shift": 0,  # F major
        "sfx_mode": "forest_fox",
        "seed": 5005,
    },
    {
        "ep": "EP006",
        "title": "The Tiny Squirrel and the Missing Christmas Star ⭐🎄 | Pip & An",
        "sched": "2026-12-24T18:00:00Z (01:00 VN 25/12 — Christmas Eve Special)",
        "tags": "Pip & An,Pip and An,Christmas short,Christmas animation,puppy animation,squirrel,Christmas tree star,voxel animation,wordless story,heartwarming Christmas",
        "desc": (
            "It's Christmas Eve in the snowy village square, and the little evergreen tree is missing its golden star! ⭐🎄\n"
            "Can Pip, An, and a tiny red squirrel work together to light up the whole square for the old caretaker?\n\n"
            "A wordless 3D Micro-Voxel Christmas short from Pip & An Studio. 🐾❄️\n\n"
            "#PipAndAn #ChristmasShort #VoxelAnimation #Heartwarming #CutePuppy #Shorts"
        ),
        "key_shift": 2,  # G major bright festive!
        "sfx_mode": "xmas_squirrel",
        "seed": 5006,
    },
    {
        "ep": "EP007",
        "title": "Pip Found a New Home for a Tiny Lost Crab 🐚🦀 | Pip & An",
        "sched": "2026-12-26T18:00:00Z (01:00 VN 27/12 — US/Global prime time)",
        "tags": "Pip & An,Pip and An,animated short,puppy animation,hermit crab,beach sunset,ocean short,voxel animation,wordless story,animal friendship,cute puppy",
        "desc": (
            "At sunset on a quiet wooden pier, a shy little hermit crab has lost his shell! 🐚🦀\n"
            "Pip follows his nose along the golden sand to find the most dazzling new home for his tiny ocean friend.\n\n"
            "A wordless 3D Micro-Voxel healing short from Pip & An Studio. 🐾🌅\n\n"
            "#PipAndAn #AnimatedShort #VoxelAnimation #HermitCrab #CutePuppy #Shorts"
        ),
        "key_shift": -2,  # Eb major warm sunset!
        "sfx_mode": "beach_crab",
        "seed": 5007,
    },
    {
        "ep": "EP008",
        "title": "How Fireflies Led a Lost Baby Owl Back Home 🦉✨ | Pip & An",
        "sched": "2026-12-27T18:00:00Z (01:00 VN 28/12 — US/Global prime time)",
        "tags": "Pip & An,Pip and An,animated short,puppy animation,baby owl,fireflies,moonlit garden,voxel animation,wordless story,heartwarming,cute puppy",
        "desc": (
            "A tiny baby owl tumbles from his nest in the dark moonlit garden, too afraid to fly back up! 🦉✨\n"
            "With one warm brass lantern and a dancing ribbon of golden fireflies, Pip & An light his way straight back to Mama Owl.\n\n"
            "A wordless 3D Micro-Voxel lullaby short from Pip & An Studio. 🐾🌙\n\n"
            "#PipAndAn #AnimatedShort #VoxelAnimation #BabyOwl #Fireflies #Shorts"
        ),
        "key_shift": -5,  # C major dreamy lullaby!
        "sfx_mode": "firefly_owl",
        "seed": 5008,
    },
    {
        "ep": "EP009",
        "title": "The Puppy Who Rescued a Little Red Paper Boat ⛵🌧️ | Pip & An",
        "sched": "2026-12-29T18:00:00Z (01:00 VN 30/12 — US/Global prime time)",
        "tags": "Pip & An,Pip and An,animated short,puppy animation,paper boat,after the rain,voxel animation,wordless story,kindness short,cute puppy,friendship",
        "desc": (
            "After a summer shower, a little neighbor girl's prized red paper boat sweeps away down the flooded cobblestone curb! ⛵🌧️\n"
            "Pip leaps across the sparkling puddles to save it — sparking a magical paper-boat parade down the sunny lane.\n\n"
            "A wordless 3D Micro-Voxel joyful short from Pip & An Studio. 🐾🌈\n\n"
            "#PipAndAn #AnimatedShort #VoxelAnimation #PaperBoat #CutePuppy #Shorts"
        ),
        "key_shift": 4,  # A major bubbly sunlit!
        "sfx_mode": "rain_boat",
        "seed": 5009,
    },
    {
        "ep": "EP010",
        "title": "How They Freed the Kite Stuck on the Old Windmill 🪁🌾 | Pip & An",
        "sched": "2026-12-30T18:00:00Z (01:00 VN 31/12 — US/Global prime time)",
        "tags": "Pip & An,Pip and An,animated short,puppy animation,windmill hill,flying kite,swallows,voxel animation,wordless story,heartwarming,cute puppy",
        "desc": (
            "A sudden autumn gust tangles An's bright rainbow kite high on the sails of an old hillside windmill! 🪁🌾\n"
            "With a kind old miller, playful Pip, and a flock of friendly swallows, the kite takes flight into the golden sunset.\n\n"
            "A wordless 3D Micro-Voxel uplifting short from Pip & An Studio. 🐾☀️\n\n"
            "#PipAndAn #AnimatedShort #VoxelAnimation #Windmill #Heartwarming #Shorts"
        ),
        "key_shift": -3,  # D major soaring breeze!
        "sfx_mode": "windmill_kite",
        "seed": 5010,
    },
]


def make_build_py(ep: str) -> str:
    low = ep.lower()
    return f'''import argparse
import os
import subprocess as sp
import sys
import time
from pathlib import Path

EP_DIR = Path(__file__).resolve().parent
TOTAL_FRAMES = 42 * 24  # 1008 frames (42.0s @ 24 fps)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--width", type=int, choices=[540, 720, 1080, 1440], default=1440)
    p.add_argument("--threads", type=int, default=12)
    p.add_argument("--start", type=int, default=0)
    p.add_argument("--end", type=int, default=TOTAL_FRAMES)
    args = p.parse_args()

    os.environ["OMP_NUM_THREADS"] = str(args.threads)
    src = EP_DIR / "{low}.cpp"
    exe = EP_DIR / "{low}.exe"
    if not exe.exists() or src.stat().st_mtime > exe.stat().st_mtime:
        print("Compiling Pip & An {ep}...")
        sp.run(["g++", "-std=gnu++17", "-w", "-O3", "-ffast-math", "-fopenmp", str(src), "-o", str(exe)], check=True)

    w = args.width
    h = w * 16 // 9
    frames = args.end - args.start
    dur = frames / 24.0
    out_mp4 = EP_DIR / f"PipAn-{ep}-{{w}}p.mp4"

    vf = f"scale={{w}}:{{h}}:out_color_matrix=bt709:flags=lanczos+accurate_rnd,eq=contrast=1.06:saturation=1.10,fade=t=in:st=0:d=0.45,fade=t=out:st={{dur - 1.0:.3f}}:d=1.0,format=yuv420p"
    cmd = [
        "ffmpeg", "-y", "-v", "error", "-nostdin",
        "-f", "rawvideo", "-pixel_format", "rgb24", "-framerate", "24", "-video_size", f"{{w}}x{{h}}",
        "-i", "pipe:0",
        "-ss", f"{{args.start / 24.0:.3f}}", "-t", f"{{dur:.3f}}", "-i", "mix.wav",
        "-vf", vf,
        "-c:v", "libx264", "-crf", "16", "-preset", "veryfast", "-threads", "4",
        "-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709",
        "-af", "loudnorm=I=-15:TP=-1.5:LRA=8,aresample=48000",
        "-c:a", "aac", "-b:a", "192k", "-movflags", "+faststart",
        str(out_mp4),
    ]

    t0 = time.monotonic()
    with sp.Popen(cmd, stdin=sp.PIPE, cwd=str(EP_DIR)) as enc:
        try:
            sp.run([str(exe), str(w), "a", str(args.start), str(args.end)], stdout=enc.stdin, check=True)
        finally:
            enc.stdin.close()
        if enc.wait() != 0:
            sys.exit("FFmpeg encoding failed!")
    dt = time.monotonic() - t0
    nb = int(sp.check_output(
        ["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries", "stream=nb_frames", "-of", "csv=p=0", str(out_mp4)],
        text=True,
    ).strip())
    if nb != frames:
        sys.exit(f"Frame mismatch: got {{nb}}, expected {{frames}}")
    print(f"DONE {{out_mp4.name}} | {{frames}} frames ({{dur:.2f}}s) | {{dt:.1f}}s ({{frames/dt:.2f}} fps) | {{out_mp4.stat().st_size/1024/1024:.2f}} MB")


if __name__ == "__main__":
    main()
'''


def synth_audio(ep_dir: Path, cfg: dict):
    song = np.zeros((N, 2), dtype=np.float64)
    fx = np.zeros((N, 2), dtype=np.float64)
    rng = np.random.default_rng(cfg["seed"])
    sh = cfg["key_shift"]
    mode = cfg["sfx_mode"]

    def clock(d):
        return np.arange(max(1, int(R * d))) / R

    def add(st, v, pan=0.0, a=fx):
        i = round(st * R)
        n = min(len(v), N - i)
        if n < 2:
            return
        if i < 0:
            v = v[-i:]
            n += i
            i = 0
        a[i : i + n, 0] += v[:n] * (1 - pan) ** 0.5
        a[i : i + n, 1] += v[:n] * (1 + pan) ** 0.5

    def env(t, att, dec, fall=0.02):
        return (1 - np.exp(-t / max(1e-4, att))) * np.exp(-t / max(1e-4, dec)) * np.minimum(1, (t[-1] - t) / max(1e-4, fall))

    def tone(st, note, amp=0.05, d=0.45, kind=0, pan=0.0):
        t = clock(d * 4 + 0.15)
        hz = 440 * 2 ** ((note + sh - 69) / 12)
        w = 2 * pi * hz * t
        if kind == 0:
            v = (0.78 * np.sin(w + 0.28 * np.exp(-t * 6) * np.sin(w * 2.004)) + 0.19 * np.sin(2.002 * w) * np.exp(-4 * t) + 0.08 * np.sin(3.01 * w) * np.exp(-9 * t)) * env(t, 0.004, d)
        elif kind == 1:
            v = (np.sin(w) + 0.42 * np.sin(w * 2.002) * np.exp(-t * 8) + 0.26 * np.sin(w * 3.008) * np.exp(-t * 11)) * env(t, 0.002, d)
        elif kind == 2:
            w = w + 0.015 * np.sin(28 * t)
            v = 0.28 * sum(np.sin(w * f + f * 3) + 0.20 * np.sin(w * 2 * f) for f in (0.995, 0.999, 1.002, 1.004)) * env(t, 0.19, d, 0.34)
        elif kind == 3:
            v = (np.sin(w + 0.017 * np.sin(30 * t)) + 0.12 * np.sin(2 * w) + 0.08 * np.sin(3 * w)) * env(t, 0.038, d, 0.13)
        else:
            v = (np.sin(w) * 0.74 + np.sin(2.68 * w) * 0.19 * np.exp(-5 * t) + np.sin(4.98 * w) * 0.07 * np.exp(-9 * t)) * env(t, 0.0018, d)
        add(st, v * amp, pan, song)

    def noise(d, lo, hi):
        a = signal.sosfilt(signal.butter(2, [lo, hi], btype="bandpass", fs=R, output="sos"), rng.normal(size=max(16, int(R * d))))
        return a / (a.std() + 1e-7)

    def yip(st, hz=580, d=0.17, amp=0.16, pan=0.0):
        t = clock(d)
        q = t / d
        f = hz * (0.78 + 0.44 * np.sin(q * pi * 1.28) + 0.015 * np.sin(t * 155))
        w = 2 * pi * np.cumsum(f) / R
        a = sum(np.sin(w * h + 0.27 * h) * (0.19 / h + 0.25 * np.exp(-((h * hz - 1100) / 480) ** 2)) for h in range(1, 12))
        v = np.tanh(1.65 * a + noise(d, 220, 2600) * 0.13) * env(t, 0.012, d * 0.48, 0.06)
        add(st, v * amp, pan)

    def step(st, pan=0.0, amp=0.042, splash=False, crunch=True):
        t = clock(0.14)
        add(st, np.sin(2 * pi * 140 * t) * env(t, 0.002, 0.025, 0.01) * amp, pan)
        if splash:
            add(st, noise(0.18, 900, 4800) * env(clock(0.18), 0.004, 0.055, 0.02) * amp * 1.15, pan)
        elif crunch:
            add(st, noise(0.14, 1700, 6800) * env(t, 0.004, 0.034, 0.02) * amp * 0.50, pan)

    # 21-bar 42s expressive wordless Pixar score (F-based template transposed cleanly per episode!)
    ch = [
        (41, 48, 53, 57), (36, 48, 55, 60), (38, 50, 53, 57), (34, 46, 53, 58),
        (41, 48, 53, 57), (43, 50, 55, 58), (45, 52, 57, 60), (34, 46, 53, 57),
        (43, 50, 55, 58), (38, 50, 53, 57), (34, 46, 53, 57), (41, 48, 57, 60),
        (36, 48, 55, 60), (34, 46, 53, 57), (41, 48, 57, 64), (36, 48, 55, 60),
        (38, 50, 57, 60), (34, 46, 53, 57), (41, 48, 57, 64), (36, 48, 55, 62),
        (41, 48, 53, 60),
    ]
    mel_variants = [
        [(0.0, 77), (0.5, 81), (1.0, 84), (1.5, 81)],
        [(0.0, 79), (0.6, 76), (1.2, 79)],
        [(0.0, 77), (0.5, 74), (1.0, 77), (1.5, 81)],
        [(0.0, 79), (1.0, 74)],
        [(0.0, 77), (0.5, 81), (1.0, 84), (1.5, 86)],
        [(0.0, 82), (0.7, 79), (1.4, 74)],
        [(0.0, 76), (0.8, 79), (1.5, 76)],
        [(0.0, 74), (1.0, 77)],
        [(0.0, 79), (1.0, 74)],
        [(0.0, 77), (0.8, 74), (1.5, 72)],
        [(0.0, 74), (0.7, 77), (1.4, 81)],
        [(0.0, 84), (0.7, 81), (1.4, 77)],
        [(0.0, 79), (1.0, 76)],
        [(0.0, 74), (0.6, 77), (1.3, 81)],
        [(0.0, 84), (0.5, 86), (1.0, 89), (1.5, 84)],
        [(0.0, 81), (0.5, 79), (1.0, 84)],
        [(0.0, 86), (0.7, 84), (1.4, 81)],
        [(0.0, 82), (0.5, 84), (1.0, 86), (1.5, 81)],
        [(0.0, 84), (0.6, 81), (1.3, 89)],
        [(0.0, 86), (1.0, 84)],
        [(0.0, 81), (0.4, 84), (0.8, 89)],
    ]
    is_lullaby = mode == "firefly_owl"
    is_xmas = mode == "xmas_squirrel"
    for i, c in enumerate(ch):
        st = i * 2.0
        quiet = (6 <= i <= 10) or (is_lullaby and i < 12)
        for j, k in enumerate(c):
            tone(st + 0.03 * j, k, (0.022 if j else 0.038) * (0.76 if quiet else 1.0), 0.96, 2, (-1) ** j * 0.45)
        for j, k in enumerate([c[0], c[2], c[1], c[3]]):
            if quiet and j in (1, 3):
                continue
            tone(st + j * 0.5, k, 0.050 if j == 0 else 0.030, 0.34, 4 if (is_xmas or is_lullaby) else 1, (-1) ** j * 0.24)
        for dt_m, k in mel_variants[i]:
            tone(st + dt_m, k, 0.052 if not quiet else 0.042, 0.46, 4 if is_lullaby else 0, -0.08)
            tone(st + dt_m + 0.015, k - 12, 0.024, 0.40, 3, 0.18)
            if is_xmas or i in (0, 11, 14, 17, 18, 20):
                tone(st + dt_m + 0.03, k + 12, 0.019, 0.52, 4, 0.26)

    # Climax magic sparkle arpeggio at 28.0s & 35.0s
    for clx in (28.0, 35.2):
        for j, n in enumerate((77, 81, 84, 89, 93)):
            tone(clx + j * 0.065, n, 0.028, 0.85, 4, -0.25 + j * 0.12)

    # Bespoke nature & animal foley per episode
    t_all = clock(DUR)
    if mode == "forest_fox":
        for sgn in (-1, 1):
            add(0.0, noise(DUR, 220, 980) * 0.0045 * (0.75 + 0.25 * np.sin(t_all * 0.8)), sgn * 0.7)
        for ts in np.arange(5.0, 14.0, 0.30):
            step(ts, pan=(-0.18 if int(ts * 10) % 2 else 0.18), amp=0.042, crunch=True)
        yip(4.2, 600, 0.16, 0.16, -0.1)
        yip(9.5, 650, 0.14, 0.14, 0.05)
        for wts in (17.2, 19.6):
            t = clock(0.32)
            w = 2 * pi * np.cumsum(860 * (1.05 - 0.25 * t / 0.32)) / R
            add(wts, (0.65 * np.sin(w) + 0.25 * np.sin(2 * w)) * env(t, 0.03, 0.16, 0.06) * 0.085, 0.28)
        yip(28.5, 560, 0.16, 0.15, -0.1)
        yip(36.2, 630, 0.15, 0.15, 0.05)
    elif mode == "xmas_squirrel":
        for sgn in (-1, 1):
            add(0.0, noise(DUR, 260, 1200) * 0.0038 * (0.8 + 0.2 * np.sin(t_all * 0.7)), sgn * 0.7)
        # Sleigh bell shimmers + squirrel chatter + Pip barks + glowing tree chime!
        for bts in (2.5, 10.5, 22.0, 28.0, 35.5):
            for k in range(4):
                add(bts + k * 0.08, noise(0.14, 4200, 9600) * env(clock(0.14), 0.005, 0.06, 0.02) * 0.028, (k - 1.5) * 0.2)
        for sts in (12.2, 12.6, 20.4, 30.2, 30.6):
            t = clock(0.11)
            w = 2 * pi * np.cumsum(1550 * (0.85 + 0.45 * np.sin(pi * t / 0.11))) / R
            add(sts, np.sin(w) * env(t, 0.008, 0.045, 0.02) * 0.065, 0.25)
        yip(5.4, 590, 0.16, 0.15, -0.1)
        yip(29.0, 640, 0.17, 0.17, 0.0)
        yip(37.0, 610, 0.15, 0.15, -0.05)
    elif mode == "beach_crab":
        # Gentle ocean waves rolling onto sunset beach!
        wave = 0.0065 * (0.45 + 0.55 * (0.5 + 0.5 * np.sin(t_all * 0.95)) ** 2)
        for sgn in (-1, 1):
            add(0.0, noise(DUR, 140, 1400) * wave, sgn * 0.72)
        for ts in np.arange(8.0, 18.0, 0.36):
            step(ts, pan=(-0.15 if int(ts * 10) % 2 else 0.15), amp=0.030, crunch=True)
        # Little crab shell click-clack!
        for cts in (14.2, 14.5, 24.5, 24.8, 31.2, 31.5):
            t = clock(0.06)
            add(cts, np.sin(2 * pi * 1850 * t) * env(t, 0.001, 0.014, 0.005) * 0.055, 0.22)
        yip(4.5, 580, 0.16, 0.15, -0.1)
        yip(23.5, 630, 0.15, 0.15, 0.05)
        yip(34.5, 660, 0.15, 0.16, 0.0)
    elif mode == "firefly_owl":
        # Soft summer night crickets + baby owl hoots + firefly chimes!
        for cts in np.arange(0.5, 40.0, 1.45):
            t = clock(0.18)
            add(cts, np.sin(2 * pi * 4200 * t) * (0.5 + 0.5 * np.sin(2 * pi * 28 * t)) * env(t, 0.01, 0.07, 0.03) * 0.009, 0.55 if int(cts) % 2 else -0.55)
        for hts, hhz in ((9.2, 620), (14.5, 590), (29.4, 680), (34.8, 520), (35.4, 680)):
            t = clock(0.30)
            w = 2 * pi * np.cumsum(hhz * (1.06 - 0.16 * t / 0.30)) / R
            add(hts, (0.82 * np.sin(w) + 0.18 * np.sin(2 * w)) * env(t, 0.04, 0.14, 0.06) * 0.085, 0.25)
        yip(5.8, 540, 0.15, 0.13, -0.15)
        yip(31.2, 610, 0.15, 0.14, -0.1)
    elif mode == "rain_boat":
        # Sparkling brook/curb water trickle + playful puddle splashes!
        for sgn in (-1, 1):
            add(0.0, noise(DUR, 380, 2600) * 0.0042 * (0.8 + 0.2 * np.sin(t_all * 1.3)), sgn * 0.65)
        for ts in np.arange(9.5, 22.0, 0.34):
            step(ts, pan=(-0.2 if int(ts * 10) % 2 else 0.2), amp=0.046, splash=True)
        yip(6.2, 610, 0.16, 0.16, -0.1)
        yip(23.8, 660, 0.16, 0.17, 0.05)
        yip(34.2, 620, 0.15, 0.15, 0.0)
    else:  # windmill_kite
        # Soaring hillside breeze + gentle wood windmill creak + swallow chirps!
        for sgn in (-1, 1):
            add(0.0, noise(DUR, 180, 1100) * 0.0052 * (0.7 + 0.3 * np.sin(t_all * 0.75)), sgn * 0.72)
        for bts in (3.0, 18.5, 25.2, 26.0, 33.4, 36.8):
            for k in range(3):
                t = clock(0.12)
                w = 2 * pi * 2650 * (t + 0.35 * t * t / 0.12) * (0.95 ** k)
                add(bts + k * 0.15, 0.018 * np.sin(w) * np.sin(pi * t / 0.12) ** 2, 0.35 if k % 2 else -0.35)
        yip(5.5, 590, 0.16, 0.15, -0.1)
        yip(27.5, 650, 0.16, 0.16, 0.05)
        yip(36.0, 620, 0.15, 0.15, 0.0)

    # Warm stereo reverb
    for a in (fx, song):
        for d, g in ((0.052, 0.095), (0.138, 0.085), (0.232, 0.075), (0.34, 0.048)):
            j = int(R * d)
            a[j:] += a[:-j, ::-1] * g

    fade = np.minimum(1.0, np.arange(N)[::-1] / (1.1 * R))[:, None]
    song *= fade
    fx *= fade

    write(ep_dir / "bgm.wav", R, np.int16(np.tanh(song * 1.45) * 31000))
    write(ep_dir / "sfx.wav", R, np.int16(np.tanh(fx * 1.45) * 31000))
    write(ep_dir / "mix.wav", R, np.int16(np.tanh((song + fx) * 1.45) * 31500))


for cfg in EPISODES:
    ep = cfg["ep"]
    d = ROOT / ep
    d.mkdir(parents=True, exist_ok=True)
    synth_audio(d, cfg)
    (d / f"build_{ep.lower()}.py").write_text(make_build_py(ep), encoding="utf-8")
    (d / "description_yt.txt").write_text(cfg["desc"], encoding="utf-8")
    upload_info = (
        f"=== UPLOAD INFO — PIP & AN {ep} (@pipandan) ===\n\n"
        f"TITLE:\n{cfg['title']}\n\n"
        f"TAGS:\n{cfg['tags']}\n\n"
        f"VIDEO MASTER 2K (1440x2560, 24fps):\nPip-An-Studio\\{ep}\\PipAn-{ep}-1440p.mp4\n\n"
        f"THUMBNAIL (1080x1920 JPEG, textless Micro-Voxel, no episode number):\nPip-An-Studio\\{ep}\\Thumbnail_YT.jpg\n\n"
        f"DESCRIPTION FILE:\nPip-An-Studio\\{ep}\\description_yt.txt\n\n"
        f"SUGGESTED SCHEDULE (2-on / 1-off after EP004 21/12):\n- {cfg['sched']}\n"
    )
    (d / "upload_info.txt").write_text(upload_info, encoding="utf-8")
    print(f"READY {ep}: bgm.wav + sfx.wav + mix.wav (42.0s) + build + metadata")

print("\n=== ALL 6 PIP & AN AUDIO/BUILD/METADATA PACKAGES COMPLETE ===")
