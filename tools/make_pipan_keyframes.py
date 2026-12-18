"""Biên dịch & xuất bảng 12 khung hình kiểm duyệt (keyframes) cho Kênh 1 — Pip & An.

Cách dùng:
    python tools/make_pipan_keyframes.py EP015
"""
import os
import subprocess
import sys
from pathlib import Path
from PIL import Image, ImageDraw

if len(sys.argv) < 2:
    sys.exit("Cách dùng: python tools/make_pipan_keyframes.py EP015")

ep = sys.argv[1].upper()
repo_root = Path(__file__).resolve().parents[1]
ep_dir = repo_root / "Pip-An-Studio" / ep
cpp = ep_dir / f"{ep.lower()}.cpp"
exe = ep_dir / (f"{ep.lower()}.exe" if os.name == "nt" else ep.lower())

env = os.environ.copy()
if os.name == "nt":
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

subprocess.run(
    ["g++", "-std=gnu++17", "-w", "-O3", "-ffast-math", "-fopenmp", str(cpp), "-o", str(exe)],
    check=True,
    env=env,
)
print(f"COMPILED {exe.name}")

times = [2.0, 5.2, 8.2, 11.5, 15.2, 18.8, 22.4, 26.2, 30.0, 33.8, 37.5, 41.0]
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
    ci, ri = idx % 6, idx // 6
    sheet.paste(im, (ci * w, ri * h))
    draw.rectangle([ci * w + 4, ri * h + 4, ci * w + 108, ri * h + 26], fill=(0, 0, 0))
    draw.text((ci * w + 10, ri * h + 8), f"#{idx+1:02d} {ts:.1f}s", fill=(255, 230, 120))

out_jpg = out_dir / f"pipan_{ep.lower()}_keyframes.jpg"
sheet.save(out_jpg, "JPEG", quality=88)
print(f"SAVED {out_jpg}")
