"""Kiểm định QA tự động cho Kênh 2 — Góc Phố Kỳ Lạ (2K 1440x2560 + phụ đề Anton + audio + thumbnail).

Cách dùng:
    python tools/qa_gocpho.py EP016 EP017 EP018 EP019 EP020
"""
import json
import subprocess
import sys
from pathlib import Path
from PIL import Image, ImageDraw

repo_root = Path(__file__).resolve().parents[1]
root = repo_root / "Goc-Pho-Ky-La"
out_dir = repo_root / "tmp_previews"
out_dir.mkdir(parents=True, exist_ok=True)
eps = [a.upper() for a in sys.argv[1:]] if len(sys.argv) > 1 else [f"EP{i:03d}" for i in range(16, 21)]

summary = []
for ep in eps:
    d = root / ep
    mp4s = list(d.glob("*.mp4"))
    assert len(mp4s) == 1 and mp4s[0].name == f"{ep}-1440p.mp4", f"{ep} MP4 violation: {[p.name for p in mp4s]}"
    mp4 = mp4s[0]
    tl = json.loads((d / "timeline.json").read_text(encoding="utf-8"))
    for req in [
        "Thumbnail_YT.jpg", "voice.wav", "bgm.wav", "sfx.wav", "mix_full.wav",
        "subtitles.ass", "description_yt.txt", "caption_fb.txt", "upload_info.txt",
    ]:
        assert (d / req).exists() and (d / req).stat().st_size > 100, f"{ep} missing {req}"
    cov = Image.open(d / "Thumbnail_YT.jpg")
    assert cov.size == (1080, 1920), f"{ep} bad cover size {cov.size}"

    probe = json.loads(subprocess.check_output([
        "ffprobe", "-v", "error", "-show_streams", "-show_format", "-of", "json", str(mp4),
    ]).decode("utf-8"))
    vs = next(s for s in probe["streams"] if s["codec_type"] == "video")
    aus = next(s for s in probe["streams"] if s["codec_type"] == "audio")
    assert vs["width"] == 1440 and vs["height"] == 2560, f"{ep} bad res {vs['width']}x{vs['height']}"
    assert int(vs["nb_frames"]) == tl["total_frames"], f"{ep} frames {vs['nb_frames']} != {tl['total_frames']}"
    assert aus["codec_name"] == "aac" and int(aus["sample_rate"]) == 48000, f"{ep} bad audio {aus}"

    lines = tl["lines"]
    stamps = [
        round(lines[0]["t_start"] + 2.0, 2),
        round(lines[3]["t_start"] + 2.2, 2),
        round(lines[5]["t_start"] + 2.4, 2),
        round(lines[8]["t_start"] + 2.2, 2),
    ]
    sw, sh = 360, 640
    strip = Image.new("RGB", (sw * 4, sh), (10, 10, 14))
    draw = ImageDraw.Draw(strip)
    for idx, ts in enumerate(stamps):
        tmp = out_dir / f"_tmp_{ep}_{idx}.png"
        subprocess.run([
            "ffmpeg", "-y", "-v", "error", "-ss", f"{ts:.2f}", "-i", str(mp4),
            "-frames:v", "1", "-vf", f"scale={sw}:{sh}", str(tmp),
        ], check=True)
        im = Image.open(tmp).convert("RGB")
        strip.paste(im, (idx * sw, 0))
        draw.rectangle([idx * sw + 6, 6, idx * sw + 130, 30], fill=(0, 0, 0))
        draw.text((idx * sw + 12, 10), f"{ep} {ts:.1f}s", fill=(255, 224, 100))
        tmp.unlink(missing_ok=True)
    out_strip = out_dir / f"gocpho_{ep.lower()}_final_check.jpg"
    strip.save(out_strip, "JPEG", quality=88)

    mb = mp4.stat().st_size / (1024 * 1024)
    summary.append({
        "ep": ep, "res": f"{vs['width']}x{vs['height']}", "fps": vs["r_frame_rate"],
        "frames": int(vs["nb_frames"]), "dur": round(float(probe["format"]["duration"]), 2),
        "mb": round(mb, 2), "cover": "1080x1920", "strip": str(out_strip),
    })
    print(f"QA PASS {ep}: {vs['width']}x{vs['height']} | {vs['nb_frames']}f ({float(probe['format']['duration']):.2f}s) | {mb:.2f} MB | strip={out_strip.name}")

print(json.dumps(summary, indent=2, ensure_ascii=False))
