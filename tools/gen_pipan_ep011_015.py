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
        "ep": "EP011",
        "title": "Why Did the Puppy Chase a Fallen Sky Lantern? 🏮✨ | Pip & An",
        "sched": "2027-01-01T18:00:00Z (01:00 VN 02/01/2027 — New Year's Day Special)",
        "tags": "Pip & An,Pip and An,animated short,puppy animation,sky lantern,New Year animation,lantern festival,voxel animation,wordless story,heartwarming,cute puppy",
        "desc": (
            "At the New Year sky lantern festival, a little girl's glowing lantern snags on a wooden beam and tumbles toward the dark river! 🏮✨\n"
            "Pip leaps across the stone terrace to catch it — so An and the kindly grandfather can relight her wish together.\n\n"
            "A wordless 3D Micro-Voxel New Year short from Pip & An Studio. 🐾🌟\n\n"
            "#PipAndAn #NewYearShort #SkyLantern #VoxelAnimation #Heartwarming #Shorts"
        ),
        "key_shift": 0,  # F major warm festive twilight
        "sfx_mode": "sky_lantern",
        "seed": 5011,
    },
    {
        "ep": "EP012",
        "title": "The Puppy Who Stopped a Little Train for Ducklings 🚂🦆 | Pip & An",
        "sched": "2027-01-02T18:00:00Z (01:00 VN 03/01/2027 — US/Global prime time)",
        "tags": "Pip & An,Pip and An,animated short,puppy animation,steam train,baby ducklings,hero puppy,voxel animation,wordless story,heartwarming,animal rescue",
        "desc": (
            "Four tiny golden ducklings waddle across a sunlit alpine railway — when the smallest one gets stuck right as the green steam train approaches! 🚂🦆\n"
            "Heroic Pip barks with all his heart while An waves the kindly train conductor to a gentle stop.\n\n"
            "A wordless 3D Micro-Voxel rescue short from Pip & An Studio. 🐾🌿\n\n"
            "#PipAndAn #AnimatedShort #VoxelAnimation #BabyDucklings #HeroPuppy #Shorts"
        ),
        "key_shift": 2,  # G major bright cheerful alpine morning
        "sfx_mode": "steam_ducklings",
        "seed": 5012,
    },
    {
        "ep": "EP013",
        "title": "He Helped a Baby Turtle Climb Back to the Cherry Blossom Pond 🌸🐢 | Pip & An",
        "sched": "2027-01-04T18:00:00Z (01:00 VN 05/01/2027 — US/Global prime time)",
        "tags": "Pip & An,Pip and An,animated short,puppy animation,baby turtle,cherry blossom,sakura park,voxel animation,wordless story,healing short,kindness",
        "desc": (
            "Beneath drifting pink cherry blossom petals, a tiny emerald baby turtle cannot climb the tall mossy stone curb back to Mama Turtle! 🌸🐢\n"
            "Pip, An, and the park gardener build a smooth little wooden ramp so the tiny friend can splash right back home.\n\n"
            "A wordless 3D Micro-Voxel spring healing short from Pip & An Studio. 🐾🌸\n\n"
            "#PipAndAn #CherryBlossom #BabyTurtle #VoxelAnimation #Heartwarming #Shorts"
        ),
        "key_shift": 4,  # A major rosy spring warmth
        "sfx_mode": "sakura_turtle",
        "seed": 5013,
    },
    {
        "ep": "EP014",
        "title": "Why Did the Puppy Guard a Basket of Warm Milk? 🌻🐱 | Pip & An",
        "sched": "2027-01-05T18:00:00Z (01:00 VN 06/01/2027 — US/Global prime time)",
        "tags": "Pip & An,Pip and An,animated short,puppy animation,calico kitten,sunflower farm,puppy and kitten,voxel animation,wordless story,heartwarming,cute animals",
        "desc": (
            "Deep in a sunlit sunflower farmyard, Pip discovers a shivering tiny calico kitten hiding inside an overturned wicker basket! 🌻🐱\n"
            "Pip gently stands guard until An and Farm Auntie bring a cozy blanket and a saucer of warm milk.\n\n"
            "A wordless 3D Micro-Voxel summer friendship short from Pip & An Studio. 🐾☀️\n\n"
            "#PipAndAn #PuppyAndKitten #SunflowerFarm #VoxelAnimation #Heartwarming #Shorts"
        ),
        "key_shift": -2,  # Eb major golden summer warmth
        "sfx_mode": "sunflower_kitten",
        "seed": 5014,
    },
    {
        "ep": "EP015",
        "title": "The Night Pip and An Caught a Falling Star 🔭🌠 | Pip & An",
        "sched": "2027-01-07T18:00:00Z (01:00 VN 08/01/2027 — US/Global prime time)",
        "tags": "Pip & An,Pip and An,animated short,puppy animation,shooting star,observatory,baby hedgehog,voxel animation,wordless story,lullaby short,starry night",
        "desc": (
            "At the hilltop brass observatory, the old stargazer's glowing star-finder lens rolls down the dark mountain meadow! 🔭🌠\n"
            "Pip follows the trail and returns with both the gleaming crystal lens and an adorable spiky baby hedgehog just in time for the shooting star shower.\n\n"
            "A wordless 3D Micro-Voxel starlight short from Pip & An Studio. 🐾✨\n\n"
            "#PipAndAn #ShootingStar #Hedgehog #VoxelAnimation #Heartwarming #Shorts"
        ),
        "key_shift": -5,  # C major magical starlight lullaby
        "sfx_mode": "starlight_hedgehog",
        "seed": 5015,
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

    # 21-bar 42s warm expressive Pixar-style score (fresh chord progression & melodies!)
    ch = [
        (41, 48, 53, 57), (38, 50, 53, 57), (34, 46, 53, 58), (36, 48, 55, 60),
        (41, 48, 57, 60), (45, 52, 57, 60), (34, 46, 53, 57), (36, 48, 55, 58),
        (38, 50, 53, 57), (43, 50, 55, 58), (34, 46, 53, 57), (36, 48, 55, 60),
        (41, 48, 57, 64), (38, 50, 57, 60), (34, 46, 53, 58), (36, 48, 55, 62),
        (41, 48, 57, 64), (45, 52, 57, 60), (34, 46, 53, 58), (36, 48, 55, 60),
        (41, 48, 53, 60),
    ]
    mel_variants = [
        [(0.0, 77), (0.6, 81), (1.2, 84)],
        [(0.0, 81), (0.5, 79), (1.0, 77), (1.5, 74)],
        [(0.0, 77), (0.7, 79), (1.4, 81)],
        [(0.0, 79), (1.0, 76)],
        [(0.0, 84), (0.5, 81), (1.0, 77), (1.5, 81)],
        [(0.0, 84), (0.7, 81), (1.4, 79)],
        [(0.0, 77), (0.8, 74), (1.5, 77)],
        [(0.0, 79), (1.0, 72)],
        [(0.0, 74), (0.7, 77), (1.4, 81)],
        [(0.0, 79), (0.8, 77), (1.5, 74)],
        [(0.0, 77), (0.6, 79), (1.3, 81)],
        [(0.0, 84), (1.0, 79)],
        [(0.0, 84), (0.5, 86), (1.0, 89), (1.5, 84)],
        [(0.0, 81), (0.7, 84), (1.4, 86)],
        [(0.0, 82), (0.6, 81), (1.2, 79), (1.6, 77)],
        [(0.0, 79), (0.7, 81), (1.4, 84)],
        [(0.0, 89), (0.5, 86), (1.0, 84), (1.5, 81)],
        [(0.0, 84), (0.7, 81), (1.4, 79)],
        [(0.0, 82), (0.5, 84), (1.0, 86), (1.5, 81)],
        [(0.0, 84), (1.0, 79)],
        [(0.0, 81), (0.4, 84), (0.9, 89)],
    ]
    is_lullaby = mode in ("starlight_hedgehog", "sky_lantern")
    is_bright = mode in ("steam_ducklings", "sakura_turtle")
    for i, c in enumerate(ch):
        st = i * 2.0
        quiet = (6 <= i <= 10) or (is_lullaby and i < 11)
        for j, k in enumerate(c):
            tone(st + 0.03 * j, k, (0.022 if j else 0.038) * (0.76 if quiet else 1.0), 0.96, 2, (-1) ** j * 0.45)
        for j, k in enumerate([c[0], c[2], c[1], c[3]]):
            if quiet and j in (1, 3):
                continue
            tone(st + j * 0.5, k, 0.050 if j == 0 else 0.030, 0.34, 4 if is_lullaby else 1, (-1) ** j * 0.24)
        for dt_m, k in mel_variants[i]:
            tone(st + dt_m, k, 0.052 if not quiet else 0.042, 0.46, 4 if (is_lullaby and i % 2 == 0) else 0, -0.08)
            tone(st + dt_m + 0.015, k - 12, 0.024, 0.40, 3, 0.18)
            if is_bright or is_lullaby or i in (0, 12, 16, 20):
                tone(st + dt_m + 0.03, k + 12, 0.019, 0.52, 4, 0.26)

    # Magic climax chime arpeggio at 28.0s & 35.5s
    for clx in (28.0, 35.5):
        for j, n in enumerate((77, 81, 84, 89, 93)):
            tone(clx + j * 0.065, n, 0.028, 0.85, 4, -0.25 + j * 0.12)

    # Bespoke nature & character foley per episode
    t_all = clock(DUR)
    if mode == "sky_lantern":
        # Serene evening mountain breeze + lantern flame ignition whoosh + festival temple chime!
        for sgn in (-1, 1):
            add(0.0, noise(DUR, 180, 950) * 0.0042 * (0.75 + 0.25 * np.sin(t_all * 0.65)), sgn * 0.72)
        for ts in np.arange(11.0, 19.5, 0.32):
            step(ts, pan=(-0.18 if int(ts * 10) % 2 else 0.18), amp=0.040, crunch=True)
        # Soft warm lantern flame relight whoosh at 25.0s!
        t = clock(0.55)
        add(25.0, noise(0.55, 220, 1800) * env(t, 0.08, 0.22, 0.10) * 0.065, 0.0)
        # Gentle festive chimes!
        for cts in (3.0, 28.2, 34.0):
            t = clock(0.85)
            add(cts, (np.sin(2 * pi * 1046.5 * t) * 0.5 + np.sin(2 * pi * 1568.0 * t) * 0.3) * env(t, 0.005, 0.35, 0.10) * 0.035, 0.25)
        yip(6.5, 600, 0.16, 0.15, -0.1)
        yip(21.2, 650, 0.16, 0.16, 0.05)
        yip(35.0, 620, 0.15, 0.15, 0.0)
    elif mode == "steam_ducklings":
        # Cheerful alpine meadow breeze + gentle rhythmic steam train chug (7..21s) + friendly brass whistle + steam brake hiss + duckling peeps!
        for sgn in (-1, 1):
            add(0.0, noise(DUR, 240, 1400) * 0.0035 * (0.8 + 0.2 * np.sin(t_all * 0.9)), sgn * 0.65)
        # Rhythmic chug-chug approaching 8..20s
        for ts in np.arange(8.0, 20.2, 0.42):
            t = clock(0.18)
            amp = 0.025 + 0.030 * min(1.0, (ts - 8.0) / 10.0)
            add(ts, noise(0.18, 350, 2400) * env(t, 0.012, 0.07, 0.03) * amp, -0.45)
        # Gentle steam brake hiss at 20.5s!
        t = clock(1.2)
        add(20.5, noise(1.2, 1600, 7200) * env(t, 0.04, 0.45, 0.18) * 0.055, -0.35)
        # Friendly two-tone brass steam whistle at 11.5s & joyful farewell toot-toot at 37.2s!
        for wts, dur_w in ((11.5, 0.55), (37.2, 0.32), (37.7, 0.42)):
            t = clock(dur_w)
            w_sig = (0.55 * np.sin(2 * pi * 587 * t) + 0.45 * np.sin(2 * pi * 740 * t)) * env(t, 0.02, dur_w * 0.65, 0.06)
            add(wts, w_sig * 0.068, -0.30)
        # Cute golden baby duckling peeps!
        for pts in (3.2, 3.5, 9.8, 10.1, 28.4, 28.7, 33.2, 33.5):
            t = clock(0.09)
            w = 2 * pi * np.cumsum(1950 * (0.90 + 0.30 * np.sin(pi * t / 0.09))) / R
            add(pts, np.sin(w) * env(t, 0.006, 0.035, 0.015) * 0.052, 0.25)
        yip(14.5, 610, 0.16, 0.17, 0.0)
        yip(15.2, 650, 0.16, 0.17, 0.05)
        yip(31.0, 620, 0.15, 0.15, -0.1)
    elif mode == "sakura_turtle":
        # Tranquil spring park breeze + gentle koi pond water + tiny stone taps + joyful splash at 29.0s!
        for sgn in (-1, 1):
            add(0.0, noise(DUR, 280, 1800) * 0.0038 * (0.75 + 0.25 * np.sin(t_all * 0.85)), sgn * 0.70)
        # Spring songbirds chirping among cherry blossoms!
        for bts in (2.4, 11.2, 22.8, 34.5):
            for k in range(2):
                t = clock(0.11)
                w = 2 * pi * 2450 * (t + 0.42 * t * t / 0.11) * (1.06 ** k)
                add(bts + k * 0.16, 0.020 * np.sin(w) * np.sin(pi * t / 0.11) ** 2, 0.4 if k % 2 else -0.4)
        # Wood ramp placement tap (22.0s) & happy pond splash when baby turtle swims to Mama (29.2s)!
        step(21.8, pan=0.1, amp=0.05, crunch=False)
        step(29.2, pan=0.0, amp=0.075, splash=True)
        step(29.6, pan=0.12, amp=0.055, splash=True)
        yip(5.2, 590, 0.16, 0.15, -0.15)
        yip(29.8, 650, 0.16, 0.16, -0.05)
        yip(36.5, 620, 0.15, 0.14, 0.0)
    elif mode == "sunflower_kitten":
        # Warm golden summer farm breeze + adorable tiny kitten mews + gentle purring & happy Pip barks!
        for sgn in (-1, 1):
            add(0.0, noise(DUR, 200, 1150) * 0.0042 * (0.78 + 0.22 * np.sin(t_all * 0.75)), sgn * 0.68)
        for mts, mhz in ((4.8, 920), (10.5, 860), (26.2, 980), (31.5, 1020)):
            t = clock(0.28)
            f = mhz * (0.85 + 0.35 * np.sin(pi * t / 0.28) - 0.15 * (t / 0.28))
            w = 2 * pi * np.cumsum(f) / R
            v = (0.65 * np.sin(w) + 0.25 * np.sin(2 * w) + 0.10 * np.sin(3 * w)) * env(t, 0.03, 0.12, 0.05)
            add(mts, v * 0.072, 0.18)
        for ts in np.arange(15.5, 22.0, 0.34):
            step(ts, pan=0.2, amp=0.038, crunch=True)
        yip(6.8, 580, 0.16, 0.15, -0.12)
        yip(28.5, 630, 0.16, 0.15, -0.08)
        yip(35.8, 610, 0.15, 0.15, 0.0)
    else:  # starlight_hedgehog
        # Crisp alpine night breeze + gentle crickets + sparkling shooting star chimes!
        for sgn in (-1, 1):
            add(0.0, noise(DUR, 180, 900) * 0.0038 * (0.8 + 0.2 * np.sin(t_all * 0.6)), sgn * 0.72)
        for cts in np.arange(1.0, 39.0, 1.85):
            t = clock(0.16)
            add(cts, np.sin(2 * pi * 4100 * t) * (0.5 + 0.5 * np.sin(2 * pi * 26 * t)) * env(t, 0.01, 0.06, 0.03) * 0.007, 0.5 if int(cts) % 2 else -0.5)
        # Shooting star sparkle glissandos (29.5s, 33.0s, 37.0s)!
        for sts in (29.5, 33.0, 37.0):
            for k in range(6):
                t = clock(0.28)
                hz = 1760 * (2 ** (k * 2 / 12))
                add(sts + k * 0.055, np.sin(2 * pi * hz * t) * env(t, 0.004, 0.12, 0.04) * 0.024, -0.4 + k * 0.16)
        yip(7.5, 570, 0.16, 0.14, -0.15)
        yip(22.0, 620, 0.16, 0.15, 0.0)
        yip(34.5, 640, 0.15, 0.14, -0.05)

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
        f"SUGGESTED SCHEDULE (2-on / 1-off after EP010 30/12):\n- {cfg['sched']}\n"
    )
    (d / "upload_info.txt").write_text(upload_info, encoding="utf-8")
    print(f"READY {ep}: bgm.wav + sfx.wav + mix.wav (42.0s) + build + metadata")

print("\n=== ALL 5 PIP & AN EP011-EP015 AUDIO/BUILD/METADATA PACKAGES COMPLETE ===")
