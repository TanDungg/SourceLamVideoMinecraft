import argparse
import os
import shutil
import subprocess as sp
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent
WINLIBS_BIN = Path(
    r"C:\Users\admin\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin"
)


def ensure_tools():
    if not shutil.which("g++") and WINLIBS_BIN.exists():
        os.environ["PATH"] = str(WINLIBS_BIN) + os.pathsep + os.environ.get("PATH", "")
    for app in ["g++", "ffmpeg", "ffprobe"]:
        if not shutil.which(app):
            sys.exit(f"[ERROR] Missing required tool in PATH: {app}")


def compile_scene(ep_dir: Path) -> Path:
    src = ep_dir / "scene.cpp"
    if not src.exists():
        sys.exit(f"[ERROR] Missing scene source: {src}")
    out_dir = ep_dir / "output"
    out_dir.mkdir(parents=True, exist_ok=True)
    exe = out_dir / "scene.exe"
    deps = [
        src,
        ROOT / "engine" / "voxel_core.hpp",
        ROOT / "assets" / "characters.hpp",
        ROOT / "assets" / "props_extra.hpp",
        ROOT / "assets" / "sets_extra.hpp",
        out_dir / "voice_envelope.h",
    ]
    newest = max(p.stat().st_mtime for p in deps if p.exists())
    if not exe.exists() or newest > exe.stat().st_mtime:
        print(f"[build] Compiling {src.name} -> {exe.name} ...")
        sp.run(
            [
                "g++",
                "-std=gnu++17",
                "-w",
                "-O3",
                "-ffast-math",
                "-fopenmp",
                f"-I{ROOT / 'engine'}",
                f"-I{ROOT / 'assets'}",
                f"-I{ep_dir}",
                f"-I{out_dir}",
                str(src),
                "-o",
                str(exe),
            ],
            check=True,
        )
    return exe


def build_audio(ep_dir: Path):
    audio_py = ep_dir / "audio.py"
    if not audio_py.exists():
        sys.exit(f"[ERROR] Missing audio script: {audio_py}")
    out_dir = ep_dir / "output"
    out_dir.mkdir(parents=True, exist_ok=True)
    full_wav = out_dir / "full_mix.wav"
    sfx_wav = out_dir / "sfx_only.wav"
    env_h = out_dir / "voice_envelope.h"
    if (
        not full_wav.exists()
        or not sfx_wav.exists()
        or not env_h.exists()
        or audio_py.stat().st_mtime > full_wav.stat().st_mtime
        or audio_py.stat().st_mtime > sfx_wav.stat().st_mtime
        or audio_py.stat().st_mtime > env_h.stat().st_mtime
    ):
        print(f"[audio] Running {audio_py} ...")
        sp.run([sys.executable, str(audio_py)], cwd=str(ep_dir), check=True)
    return full_wav, sfx_wav


def main():
    ensure_tools()
    p = argparse.ArgumentParser(description="Snack Trouble 3D Voxel Comedy Studio")
    p.add_argument("slug", help="Episode folder under episodes/<slug>")
    p.add_argument("--width", type=int, choices=[360, 540, 720, 1080, 1440], default=720)
    p.add_argument("--threads", type=int, choices=range(1, 17), default=8)
    p.add_argument("--duration", type=float, default=32.0, help="Total duration in seconds (24fps)")
    p.add_argument("--start-sec", type=float, default=0.0, help="Preview start second")
    p.add_argument("--end-sec", type=float, default=0.0, help="Preview end second")
    p.add_argument("--full", action="store_true", help="Render entire video 0..duration")
    p.add_argument("--sfx-only", action="store_true", help="Use sfx_only.wav instead of full_mix.wav")
    p.add_argument("--out", default="", help="Custom output MP4 filename inside output/")
    p.add_argument("--contact-sheet", default="", help="Optional path for 1fps contact sheet JPG")
    args = p.parse_args()

    ep_dir = ROOT / "episodes" / args.slug
    if not ep_dir.exists():
        sys.exit(f"[ERROR] Episode directory not found: {ep_dir}")

    os.environ["OMP_NUM_THREADS"] = str(args.threads)
    full_wav, sfx_wav = build_audio(ep_dir)
    exe = compile_scene(ep_dir)
    track = sfx_wav if args.sfx_only else full_wav

    total_frames = int(round(args.duration * 24))
    if args.full:
        f0, f1 = 0, total_frames
    elif args.end_sec > args.start_sec:
        f0, f1 = int(round(args.start_sec * 24)), int(round(args.end_sec * 24))
    else:
        f0, f1 = 0, min(total_frames, 72)

    frames = f1 - f0
    w, h = args.width, args.width * 16 // 9
    out_dir = ep_dir / "output"
    if args.out:
        target = Path(args.out) if Path(args.out).is_absolute() else out_dir / args.out
    else:
        mode = "full" if args.full else "preview"
        kind = "sfx" if args.sfx_only else "mix"
        target = out_dir / f"{args.slug}-{mode}-{w}p-{kind}.mp4"

    vf = (
        f"scale={w}:{h}:out_color_matrix=bt709:flags=lanczos+accurate_rnd,"
        f"format=yuv420p,eq=contrast=1.04:saturation=1.07"
    )
    if args.full:
        dur_s = frames / 24.0
        vf += f",fade=t=out:st={dur_s - 0.5:.3f}:d=0.5"

    cmd = [
        "ffmpeg",
        "-y",
        "-v",
        "error",
        "-nostdin",
        "-f",
        "rawvideo",
        "-pixel_format",
        "rgb24",
        "-framerate",
        "24",
        "-video_size",
        f"{w}x{h}",
        "-i",
        "pipe:0",
        "-ss",
        f"{f0 / 24.0:.4f}",
        "-t",
        f"{frames / 24.0:.4f}",
        "-i",
        str(track),
        "-vf",
        vf,
        "-c:v",
        "libx264",
        "-crf",
        "15",
        "-preset",
        "veryfast",
        "-threads",
        "4",
        "-colorspace",
        "bt709",
        "-color_primaries",
        "bt709",
        "-color_trc",
        "bt709",
        "-af",
        "loudnorm=I=-15:TP=-1.8:LRA=9,aresample=48000",
        "-c:a",
        "aac",
        "-b:a",
        "192k",
        "-movflags",
        "+faststart",
        str(target),
    ]

    print(f"[render] {args.slug} {w}x{h} frames {f0}..{f1} ({frames}f) -> {target.name}")
    t0 = time.monotonic()
    with sp.Popen(cmd, stdin=sp.PIPE) as enc:
        try:
            sp.run([str(exe), str(w), "a", str(f0), str(f1)], stdout=enc.stdin, check=True)
        finally:
            enc.stdin.close()
        if enc.wait() != 0:
            sys.exit("[ERROR] FFmpeg encoding failed")
    dt = time.monotonic() - t0

    nb = int(
        sp.check_output(
            [
                "ffprobe",
                "-v",
                "error",
                "-select_streams",
                "v:0",
                "-show_entries",
                "stream=nb_frames",
                "-of",
                "csv=p=0",
                str(target),
            ]
        )
        .decode()
        .strip()
    )
    if nb != frames:
        sys.exit(f"[ERROR] Frame mismatch: got {nb}, expected {frames}")

    report = f"{target} | {frames} frames | {dt:.1f}s | {frames / dt:.2f} fps | threads {args.threads}"
    print("[DONE]", report)
    (ROOT / "output").mkdir(exist_ok=True)
    with open(ROOT / "output" / "results.txt", "a", encoding="utf-8") as log:
        log.write(report + "\n")

    if args.contact_sheet:
        cs = Path(args.contact_sheet)
        cs.parent.mkdir(parents=True, exist_ok=True)
        cols = 8
        rows = max(1, (int(round(args.duration)) + cols - 1) // cols)
        sp.run(
            [
                "ffmpeg",
                "-y",
                "-v",
                "error",
                "-i",
                str(target),
                "-vf",
                f"fps=1,scale=180:320,tile={cols}x{rows}",
                "-frames:v",
                "1",
                "-q:v",
                "2",
                str(cs),
            ],
            check=True,
        )
        print("[contact-sheet]", cs)


if __name__ == "__main__":
    main()
