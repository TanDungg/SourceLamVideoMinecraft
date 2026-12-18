"""Biên dịch & xuất bảng 12 khung hình kiểm duyệt (keyframes) cho Kênh 2 — Góc Phố Kỳ Lạ.

Cách dùng:
    python tools/make_keyframes.py EP020
"""
import json
import os
import subprocess
import sys
from pathlib import Path
from PIL import Image, ImageDraw

if len(sys.argv) < 2:
    sys.exit("Cách dùng: python tools/make_keyframes.py EP020")

ep = sys.argv[1].upper()
repo_root = Path(__file__).resolve().parents[1]
ep_dir = repo_root / "Goc-Pho-Ky-La" / ep
cpp = ep_dir / f"{ep.lower()}.cpp"
exe = ep_dir / (f"{ep.lower()}.exe" if os.name == "nt" else ep.lower())
tl = json.loads((ep_dir / "timeline.json").read_text(encoding="utf-8"))

env = os.environ.copy()
if os.name == "nt":
    for extra in [r"C:\msys64\mingw64\bin", r"C:\mingw64\bin", r"C:\Program Files\mingw64\bin"]:
        if os.path.isdir(extra) and extra not in env["PATH"]:
            env["PATH"] = extra + os.pathsep + env["PATH"]
    try:
        import winreg
        for hive, sub in [
            (winreg.HKEY_LOCAL_MACHINE, r"SYSTEM\CurrentControlSet\Control\Session Manager\Environment"),
            (winreg.HKEY_CURRENT_USER, r"Environment"),
        ]:
            with winreg.OpenKey(hive, sub) as k:
                val, _ = winreg.QueryValueEx(k, "Path")
                env["PATH"] = val + os.pathsep + env["PATH"]
    except Exception:
        pass

# Lưu ý: KHÔNG dùng -march=native trên MinGW Windows (tránh lỗi assembler AVX/SSE)
subprocess.run(
    ["g++", "-std=gnu++17", "-w", "-O3", "-ffast-math", "-fopenmp", str(cpp), "-o", str(exe)],
    check=True,
    env=env,
)
print(f"COMPILED {exe.name}")

lines = tl["lines"]
times = [
    round(lines[0]["t_start"] + 1.8, 2),
    round(lines[1]["t_start"] + 2.0, 2),
    round(lines[2]["t_start"] + 2.2, 2),
    round(lines[2]["t_end"] - 0.6, 2),
    round(lines[3]["t_start"] + 2.6, 2),
    round(lines[4]["t_start"] + 2.4, 2),
    round(lines[5]["t_start"] + 2.6, 2),
    round(lines[6]["t_start"] + 2.4, 2),
    round(lines[7]["t_start"] + 2.6, 2),
    round(lines[8]["t_start"] + 2.4, 2),
    round(lines[9]["t_start"] + 1.6, 2),
    round(tl["total_sec"] - 0.8, 2),
]

out_dir = repo_root / "tmp_previews"
out_dir.mkdir(parents=True, exist_ok=True)
w, h = 270, 480
sheet = Image.new("RGB", (w * 6, h * 2), (16, 16, 22))
draw = ImageDraw.Draw(sheet)

for idx, ts in enumerate(times):
    ppm = subprocess.check_output([str(exe), str(w), f"{ts:.2f}"], env=env)
    p1 = ppm.find(b"\n") + 1
    p2 = ppm.find(b"\n", p1) + 1
    p3 = ppm.find(b"\n", p2) + 1
    im = Image.frombytes("RGB", (w, h), ppm[p3:])
    col_i, row_i = idx % 6, idx // 6
    sheet.paste(im, (col_i * w, row_i * h))
    draw.rectangle([col_i * w + 4, row_i * h + 4, col_i * w + 108, row_i * h + 26], fill=(0, 0, 0))
    draw.text((col_i * w + 10, row_i * h + 8), f"#{idx+1:02d} {ts:.1f}s", fill=(255, 230, 120))

out_jpg = out_dir / f"gocpho_{ep.lower()}_keyframes.jpg"
sheet.save(out_jpg, "JPEG", quality=88)
print(f"SAVED {out_jpg}")
