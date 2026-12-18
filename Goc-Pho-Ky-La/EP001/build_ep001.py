import argparse
import json
import os
import subprocess as sp
import sys
import time
from pathlib import Path

EP_DIR = Path(__file__).resolve().parent
META = json.loads((EP_DIR / "timeline.json").read_text(encoding="utf-8"))
TOTAL_FRAMES = int(META["total_frames"])


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--width", type=int, choices=[540, 720, 1080, 1440], default=720)
    p.add_argument("--threads", type=int, default=12)
    p.add_argument("--start", type=int, default=0)
    p.add_argument("--end", type=int, default=TOTAL_FRAMES)
    p.add_argument("--no-subs", action="store_true")
    p.add_argument("--tag", default="")
    args = p.parse_args()

    os.environ["OMP_NUM_THREADS"] = str(args.threads)
    src = EP_DIR / "ep001.cpp"
    exe = EP_DIR / "ep001.exe"
    if not exe.exists() or src.stat().st_mtime > exe.stat().st_mtime:
        print("Compiling ep001.cpp with -O3 -ffast-math -fopenmp...")
        sp.run(
            ["g++", "-std=gnu++17", "-w", "-O3", "-ffast-math", "-fopenmp", str(src), "-o", str(exe)],
            check=True,
        )

    w = args.width
    h = w * 16 // 9
    frames = args.end - args.start
    dur = frames / 24.0
    suffix = f"-{args.tag}" if args.tag else ""
    out_mp4 = EP_DIR / f"EP001-{w}p{suffix}.mp4"

    vf_parts = [
        f"scale={w}:{h}:out_color_matrix=bt709:flags=lanczos+accurate_rnd",
        "eq=contrast=1.05:saturation=1.08",
    ]
    if not args.no_subs:
        # Use local Anton font cleanly via fontsdir
        vf_parts.append("ass=subtitles.ass:fontsdir=../fonts")
    if args.start == 0 and args.end == TOTAL_FRAMES:
        vf_parts.append("fade=t=in:st=0:d=0.45")
        vf_parts.append(f"fade=t=out:st={dur - 1.1:.3f}:d=1.1")
    vf_parts.append("format=yuv420p")
    vf = ",".join(vf_parts)

    cmd = [
        "ffmpeg", "-y", "-v", "error", "-nostdin",
        "-f", "rawvideo", "-pixel_format", "rgb24", "-framerate", "24", "-video_size", f"{w}x{h}",
        "-i", "pipe:0",
        "-ss", f"{args.start / 24.0:.3f}", "-t", f"{dur:.3f}", "-i", "mix_full.wav",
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
        sys.exit(f"Frame mismatch: got {nb}, expected {frames}")
    print(f"DONE {out_mp4.name} | {frames} frames ({dur:.2f}s) | {dt:.1f}s ({frames/dt:.2f} fps) | {out_mp4.stat().st_size/1024/1024:.2f} MB")


if __name__ == "__main__":
    main()
