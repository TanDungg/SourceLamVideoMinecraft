---
description: Quy chuẩn sản xuất, kiểm định QA và vận hành tự động cho 3 kênh 3D Voxel (Pip & An, Góc Phố Kỳ Lạ, Snack Trouble).
---

# Quy chuẩn Sản xuất & Vận hành 3 Kênh Voxel (`Voxel-Studio`)

Trước khi sản xuất tập mới hoặc lên lịch đăng bài, luôn đọc [STUDIO_MANAGER.md](STUDIO_MANAGER.md) để nắm danh sách tập, Video ID và lịch đăng mới nhất.

## 1. Quy chuẩn Kỹ thuật Chung
- **Biên dịch C++ trên Windows MinGW:** Luôn dùng `g++ -std=gnu++17 -w -O3 -ffast-math -fopenmp`. **Tuyệt đối KHÔNG dùng `-march=native`** (tránh lỗi AVX assembler trên MinGW Windows).
- **Tiết kiệm ổ cứng — Chỉ xuất 1 bản Master duy nhất:** Chuẩn dọc **2K `1440×2560` (9:16), `24fps`**, H.264 (`bt709`, `yuv420p`), AAC `48000 Hz` Stereo, chuẩn hóa **`-15 LUFS`**; không render dư các bản hoàn chỉnh `720p`/`1080p`.
- **Kiểm định QA bắt buộc:** Luôn xuất bảng xem trước khung hình (`tools/make_keyframes.py`, `tools/make_pipan_keyframes.py` hoặc `--contact-sheet`) để duyệt ánh sáng, điểm tiếp xúc mặt đất, không có đạo cụ che nhân vật và **đồng bộ 100% tạo hình cả nhân vật phụ lẫn chính với ảnh bìa** trước khi render 2K; kiểm tra full-decode `0` lỗi sau khi xuất MP4.
- **Metadata & Ảnh bìa:** Không ghi số tập (`EP01`, `Part 2`...) vào tiêu đề, video hay ảnh bìa Shorts. Sau khi tải video lên YouTube, luôn xác nhận `thumbnails.set` gắn thành công ảnh bìa tùy chỉnh.
- **Lịch đăng & Quản lý:** Khi sản xuất trước theo lô, chỉ lưu sẵn thành phẩm + metadata và **không tự ý đăng/hẹn lịch khi chưa có yêu cầu**. Khi lên lịch, áp dụng chu kỳ mặc định **2 ngày đăng – nghỉ 1 ngày** qua `youtube_manager.py` (`pip_an`, `goc_pho`, `snack_trouble`) và `facebook_manager.py`. Luôn cập nhật `STUDIO_MANAGER.md` và không bao giờ đẩy `secrets/`, `.mp4`, `.exe` lên Git.

## 2. Quy chuẩn Riêng Từng Kênh
- **Pip & An (`@pipandan`, `Pip-An-Studio/`):** `42.0s` (`1008` frames), **không lời thoại**, chữa lành, đồng bộ 100% Micro-Voxel, tách kênh `bgm.wav` / `sfx.wav` / `mix.wav`, ảnh bìa `1080×1920` không chữ, đăng `22:00 UTC` (`05:00 VN` sáng hôm sau).
- **Góc Phố Kỳ Lạ (`@gocphokylavn` + Fanpage FB, `Goc-Pho-Ky-La/`):** Kể chuyện kỳ lạ (~60–70s, 10 nhịp `timeline.json`) mở đầu bằng *"Ở góc phố này..." / "Ở thị trấn này..."* + **Plot Twist chữa lành**; giọng Nam offline Piper `minhquang.onnx`; đốt phụ đề phông **Anton**; người dẫn chuyện hoodie xanh ngọc + khăn vàng + đèn lồng; ảnh bìa 3D Pixar có tiêu đề tiếng Việt chuẩn dấu; đăng `10:00 VN` (`03:00 UTC`).
- **Snack Trouble (`@snacktrouble2026`, `Snack-Trouble/`):** `32.0s` (`768` frames), hài ẩm thực tiếng Anh; chỉ dùng 4 giọng `edge-tts` cố định (`jax`: `en-US-GuyNeural`, `bruno`: `en-US-AndrewNeural`, `maya`: `en-US-EmmaNeural`, `marco`: `en-US-RogerNeural` — **cấm giọng `Multilingual`**, cấm chồng thoại), tự động sinh `voice_envelope.h` đồng bộ khẩu hình; ảnh bìa chữ 3D Impact qua `Snack-Trouble/tools/make_thumb.py`; đăng qua `python youtube_manager.py upload-snack` lúc `23:00 UTC`.
