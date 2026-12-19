---
name: snack-trouble-voxel
description: >-
  Quy trình chuẩn sản xuất hoạt hình hài 3D Voxel tiếng Anh 32 giây (4 giọng edge-tts cố định,
  đồng bộ khẩu hình voice_envelope.h, SFX dày dặn, ảnh bìa chữ 3D Impact) và lên lịch đăng cho kênh
  Snack Trouble (@snacktrouble2026). Kích hoạt khi làm việc với Snack Trouble.
---

# Quy Trình Sản Xuất Kênh 3 — Snack Trouble (`@snacktrouble2026`)

## 1. Kịch bản Hài Tình Huống & Đa Dạng Bối Cảnh (`32.0s` / `768` frames)
- **Không dùng Google Flow cũ:** Toàn bộ tập mới sản xuất trực tiếp bằng **Engine C++ 3D Voxel Comedy** tại `Voxel-Studio/Snack-Trouble/`.
- **Chống lặp mô-típ:** Mỗi tập phải đổi mới bối cảnh và cơ chế gây cười (bãi biển, rạp phim, cắm trại, sân thượng, bến câu cá, hồ bơi, băng chuyền sushi, tủ lạnh 2 giờ sáng, ván trượt, khinh khí cầu kẹo cao su...) kết hợp tương tác sinh động giữa bộ tứ (*Jax, Bruno, Maya, Chef Marco*) và các nhân vật gây rối (mèo cam, cua biển, chim bồ câu, chó giữ cửa...).
- **Biểu cảm & Nhịp hài:** Nhân vật phải có biểu cảm rõ nét, góc máy cận phản ứng (reaction shots), âm thanh vật lý dày dặn và cú lật kèo (karma payoff) đúng giây cuối.

## 2. Quy tắc Giọng thoại & Khẩu hình (`Snack-Trouble/tools/ep_audio_lib.py`)
- **Khóa cứng 4 giọng nhân vật tiếng Anh (`ALLOWED_VOICES`):**
  - `jax`: `en-US-GuyNeural`
  - `bruno`: `en-US-AndrewNeural`
  - `maya`: `en-US-EmmaNeural`
  - `marco`: `en-US-RogerNeural`
- **Cấm tuyệt đối mọi giọng `Multilingual`** và không để các câu thoại chồng lấn (`st >= prev_end`).
- Luôn chạy `audio.py` (kết hợp thư viện nội bộ `Snack-Trouble/sfx/` và synthesizer) để tự động xuất `full_mix.wav`, `sfx_only.wav` (có auto-ducking nhạc nền theo thoại) và tệp **`output/voice_envelope.h`** điều khiển cử động miệng nhân vật khớp từng khung hình trong `scene.cpp`.

## 3. Biên dịch, Render & Kiểm định QA
- Chạy qua `Snack-Trouble/studio.py`:
  ```powershell
  python Snack-Trouble/studio.py <slug> --width 1440 --threads 12 --full --out <Ten-Tap>-Final.mp4 --contact-sheet episodes/<slug>/output/preview-sheet.jpg
  ```
- Kiểm tra `preview-sheet.jpg` đảm bảo không có vật cản che nhân vật chính, kiểm tra decode `ffmpeg -v error -xerror -i <mp4> -f null -` `0` lỗi và độ lớn âm thanh đạt xấp xỉ **`-15 LUFS`**.

## 4. Ảnh bìa 3D Impact & Chiến lược Đăng kênh
- Tạo ảnh bìa `1080×1920` bằng `Snack-Trouble/tools/make_thumb.py` từ giây cao trào: 2 dòng chữ IN HOA cực ngắn (1–2 từ/dòng, dòng 1 trắng, dòng 2 vàng `#FFD21A`, viền xanh đen dày & khối nổi 3D nghiêng `2.5°`), **tuyệt đối không ghi số tập** trong video, ảnh bìa hay tiêu đề.
- Lưu `publish.json` với đường dẫn tên file tương đối trong `episodes/<slug>/output/`.
- Đăng & hẹn lịch theo chu kỳ dày **2 ngày đăng – nghỉ 1 ngày** lúc **`23:00 UTC` (`06:00 VN`)** bằng:
  ```powershell
  python youtube_manager.py upload-snack --slug <slug> --publish-at <ISO_UTC>
  ```
- **Lưu ý quản lý video cũ trên kênh:** Không ẩn ồ ạt các video cũ đang có lượt xem tốt; giữ lại các video hiệu quả và chỉ ẩn từ từ khi người dùng yêu cầu.
