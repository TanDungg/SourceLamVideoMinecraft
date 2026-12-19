import subprocess as sp
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

FONT_CANDIDATES = [
    r"C:\Windows\Fonts\impact.ttf",
    r"C:\Windows\Fonts\ariblk.ttf",
    r"C:\Windows\Fonts\arialbd.ttf",
]


def load_font(size: int):
    for fp in FONT_CANDIDATES:
        if Path(fp).exists():
            return ImageFont.truetype(fp, size)
    return ImageFont.load_default()


def make_thumbnail(mp4_path: Path, timestamp_sec: float, out_jpg: Path, line1: str, line2: str):
    out_jpg.parent.mkdir(parents=True, exist_ok=True)
    tmp_png = out_jpg.with_suffix(".raw.png")
    sp.run(
        [
            "ffmpeg",
            "-y",
            "-v",
            "error",
            "-ss",
            f"{timestamp_sec:.3f}",
            "-i",
            str(mp4_path),
            "-frames:v",
            "1",
            str(tmp_png),
        ],
        check=True,
    )

    bg = Image.open(tmp_png).convert("RGBA")
    if bg.size != (1080, 1920):
        bg = bg.resize((1080, 1920), Image.Resampling.LANCZOS)

    txt_layer = Image.new("RGBA", (1080, 1920), (0, 0, 0, 0))
    draw = ImageDraw.Draw(txt_layer)

    lines = [line1.strip().upper(), line2.strip().upper()]
    lines = [ln for ln in lines if ln]

    font_size = 185 if len(lines) == 2 else 210
    font = load_font(font_size)
    while font_size > 110:
        max_w = max(draw.textbbox((0, 0), ln, font=font, stroke_width=18)[2] for ln in lines)
        if max_w <= 920:
            break
        font_size -= 10
        font = load_font(font_size)

    y_cursor = 185 if len(lines) == 2 else 240
    line_gap = int(font_size * 0.96)
    colors = [(255, 255, 255, 255), (255, 210, 26, 255)]

    for idx, ln in enumerate(lines):
        bbox = draw.textbbox((0, 0), ln, font=font, stroke_width=18)
        tw = bbox[2] - bbox[0]
        x = (1080 - tw) // 2 - bbox[0]
        y = y_cursor + idx * line_gap
        # Deep 3D extrusion layers (#04112C)
        for d in range(14, 0, -2):
            draw.text((x + d // 2, y + d), ln, font=font, fill=(4, 17, 44, 255), stroke_width=18, stroke_fill=(4, 17, 44, 255))
        # Thick navy outline (#081B40) + crisp white/gold fill
        fill_col = colors[idx % len(colors)]
        draw.text((x, y), ln, font=font, fill=fill_col, stroke_width=18, stroke_fill=(8, 27, 64, 255))

    tilted = txt_layer.rotate(2.5, resample=Image.Resampling.BICUBIC, center=(540, 340))
    composed = Image.alpha_composite(bg, tilted).convert("RGB")
    composed.save(out_jpg, format="JPEG", quality=95)
    if tmp_png.exists():
        tmp_png.unlink()
    print(f"[thumb] Saved {out_jpg} ({out_jpg.stat().st_size // 1024} KB)")


if __name__ == "__main__":
    if len(sys.argv) < 5:
        sys.exit("Usage: python make_thumb.py <mp4> <timestamp_sec> <out_jpg> <line1> [line2]")
    mp4 = Path(sys.argv[1])
    ts = float(sys.argv[2])
    out_p = Path(sys.argv[3])
    l1 = sys.argv[4]
    l2 = sys.argv[5] if len(sys.argv) > 5 else ""
    make_thumbnail(mp4, ts, out_p, l1, l2)
