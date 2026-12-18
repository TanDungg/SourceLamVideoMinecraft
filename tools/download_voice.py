"""Tải model giọng Nam tiếng Việt offline Piper (minhquang.onnx ~60.6 MB).

Chạy từ thư mục gốc dự án:
    python tools/download_voice.py
"""
import sys
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
VOICES_DIR = ROOT / "Goc-Pho-Ky-La" / "voices"
MODEL_URL = "https://huggingface.co/ndkhanh/nghitts-copy/resolve/main/piper-tts/minhquang.onnx"
MODEL_PATH = VOICES_DIR / "minhquang.onnx"


def main():
    VOICES_DIR.mkdir(parents=True, exist_ok=True)
    if MODEL_PATH.exists() and MODEL_PATH.stat().st_size > 50_000_000:
        print(f"Đã có sẵn: {MODEL_PATH} ({MODEL_PATH.stat().st_size / 1024 / 1024:.2f} MB)")
        return

    print(f"Đang tải giọng đọc Piper offline từ:\n  {MODEL_URL}")
    tmp_path = MODEL_PATH.with_suffix(".onnx.part")

    def hook(block_num, block_size, total_size):
        done = block_num * block_size
        if total_size > 0:
            pct = min(100.0, done * 100.0 / total_size)
            sys.stdout.write(f"\r  Tiến độ: {pct:5.1f}% ({done / 1024 / 1024:.1f} / {total_size / 1024 / 1024:.1f} MB)")
            sys.stdout.flush()

    urllib.request.urlretrieve(MODEL_URL, tmp_path, reporthook=hook)
    print()
    tmp_path.replace(MODEL_PATH)
    print(f"Hoàn tất! Đã lưu tại: {MODEL_PATH} ({MODEL_PATH.stat().st_size / 1024 / 1024:.2f} MB)")


if __name__ == "__main__":
    main()
