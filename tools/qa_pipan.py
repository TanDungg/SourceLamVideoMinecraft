"""Kiểm định QA tự động cho Kênh 1 — Pip & An (2K 1440x2560, 42.0s / 1008f + audio + thumbnail).

Cách dùng:
    python tools/qa_pipan.py EP011 EP012 EP013 EP014 EP015
"""
import json
import subprocess
import sys
from pathlib import Path
from PIL import Image, ImageDraw

repo_root = Path(__file__).resolve().parents[1]
ROOT = repo_root / "Pip-An-Studio"
OUT_DIR = repo_root / "tmp_previews"
OUT_DIR.mkdir(parents=True, exist_ok=True)
EPS = [a.upper() for a in sys.argv[1:]] if len(sys.argv) > 1 else ["EP011", "EP012", "EP013", "EP014", "EP015"]
TIMES = [4.0, 15.0, 29.0, 39.5]

summary = []
all_ok = True

for ep in EPS:
    ep_dir = ROOT / ep
    mp4s = list(ep_dir.glob("*.mp4"))
    expected_mp4 = ep_dir / f"PipAn-{ep}-1440p.mp4"
    thumb = ep_dir / "Thumbnail_YT.jpg"
    req_files = ["bgm.wav", "sfx.wav", "mix.wav", "description_yt.txt", "upload_info.txt", f"{ep.lower()}.cpp", f"build_{ep.lower()}.py"]

    errors = []
    if len(mp4s) != 1 or mp4s[0] != expected_mp4:
        errors.append(f"MP4 count/name mismatch: {[m.name for m in mp4s]}")
    for rf in req_files:
        if not (ep_dir / rf).exists():
            errors.append(f"Missing {rf}")
    if not thumb.exists():
        errors.append("Missing Thumbnail_YT.jpg")
    else:
        with Image.open(thumb) as im:
            if im.size != (1080, 1920):
                errors.append(f"Thumb size {im.size} != (1080, 1920)")

    meta = {}
    if expected_mp4.exists():
        info = json.loads(subprocess.check_output([
            "ffprobe", "-v", "error", "-print_format", "json",
            "-show_format", "-show_streams", str(expected_mp4),
        ]).decode("utf-8"))
        v_stream = next((s for s in info["streams"] if s["codec_type"] == "video"), None)
        a_stream = next((s for s in info["streams"] if s["codec_type"] == "audio"), None)
        if not v_stream or not a_stream:
            errors.append("Missing video or audio stream")
        else:
            w, h = v_stream["width"], v_stream["height"]
            fps = v_stream["r_frame_rate"]
            nb_frames = int(v_stream.get("nb_frames", 0))
            dur = float(info["format"]["duration"])
            sr = int(a_stream["sample_rate"])
            ch = int(a_stream["channels"])
            size_mb = expected_mp4.stat().st_size / (1024 * 1024)
            meta = {
                "width": w, "height": h, "fps": fps, "frames": nb_frames,
                "duration": round(dur, 2), "sample_rate": sr, "channels": ch,
                "size_mb": round(size_mb, 2),
            }
            if (w, h) != (1440, 2560):
                errors.append(f"Resolution {w}x{h} != 1440x2560")
            if fps != "24/1":
                errors.append(f"FPS {fps} != 24/1")
            if nb_frames != 1008:
                errors.append(f"Frames {nb_frames} != 1008")
            if sr != 48000 or ch != 2:
                errors.append(f"Audio {sr}Hz {ch}ch != 48000Hz 2ch")

        tiles = []
        tw, th = 270, 480
        for t in TIMES:
            tmp_png = OUT_DIR / f"_tmp_{ep}_{int(t*10)}.png"
            subprocess.run([
                "ffmpeg", "-y", "-ss", str(t), "-i", str(expected_mp4),
                "-vframes", "1", "-vf", f"scale={tw}:{th}", str(tmp_png),
            ], capture_output=True, check=True)
            im = Image.open(tmp_png).convert("RGB")
            d = ImageDraw.Draw(im)
            d.rectangle([0, 0, 90, 22], fill=(0, 0, 0))
            d.text((6, 4), f"{ep} {t:.1f}s", fill=(255, 255, 255))
            tiles.append(im)
            tmp_png.unlink(missing_ok=True)
        if thumb.exists():
            tim = Image.open(thumb).convert("RGB").resize((tw, th), Image.Resampling.LANCZOS)
            d = ImageDraw.Draw(tim)
            d.rectangle([0, 0, 115, 22], fill=(20, 120, 40))
            d.text((6, 4), f"{ep} COVER", fill=(255, 255, 255))
            tiles.append(tim)

        strip = Image.new("RGB", (tw * len(tiles), th))
        for idx, tile in enumerate(tiles):
            strip.paste(tile, (idx * tw, 0))
        strip.save(OUT_DIR / f"pipan_{ep.lower()}_final_check.jpg", quality=90)

    if errors:
        all_ok = False
    summary.append({"ep": ep, "ok": len(errors) == 0, "meta": meta, "errors": errors})

print(json.dumps({"all_ok": all_ok, "episodes": summary}, indent=2, ensure_ascii=False))
