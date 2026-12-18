import argparse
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
    src = EP_DIR / "ep008.cpp"
    exe = EP_DIR / "ep008.exe"
    if not exe.exists() or src.stat().st_mtime > exe.stat().st_mtime:
        print("Compiling Pip & An EP008...")
        sp.run(["g++", "-std=gnu++17", "-w", "-O3", "-ffast-math", "-fopenmp", str(src), "-o", str(exe)], check=True)

    w = args.width
    h = w * 16 // 9
    frames = args.end - args.start
    dur = frames / 24.0
    out_mp4 = EP_DIR / f"PipAn-EP008-{w}p.mp4"

    vf = f"scale={w}:{h}:out_color_matrix=bt709:flags=lanczos+accurate_rnd,eq=contrast=1.06:saturation=1.10,fade=t=in:st=0:d=0.45,fade=t=out:st={dur - 1.0:.3f}:d=1.0,format=yuv420p"
    cmd = [
        "ffmpeg", "-y", "-v", "error", "-nostdin",
        "-f", "rawvideo", "-pixel_format", "rgb24", "-framerate", "24", "-video_size", f"{w}x{h}",
        "-i", "pipe:0",
        "-ss", f"{args.start / 24.0:.3f}", "-t", f"{dur:.3f}", "-i", "mix.wav",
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
