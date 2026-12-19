---
name: goc-pho-ky-la-shorts
description: >-
  Quy trình chuẩn sản xuất hoạt hình kể chuyện kỳ lạ 3D Voxel có Plot Twist chữa lành, giọng đọc Nam
  Piper offline (minhquang.onnx), phụ đề Anton và ảnh bìa chữ nổi bật cho kênh Góc Phố Kỳ Lạ
  (@gocphokylavn & Fanpage Facebook). Kích hoạt khi làm việc với Góc Phố Kỳ Lạ.
---

# Quy Trình Sản Xuất Kênh 2 — Góc Phố Kỳ Lạ (`@gocphokylavn` & Fanpage)

## 1. Kịch bản & Nhịp Kể chuyện (Phong cách Bí ẩn → Plot Twist Chữa lành)
- **Câu Hook mở đầu bắt buộc (0–4s):** Mở đầu trực diện bằng quy luật kỳ lạ khơi gợi tò mò kiểu *"Ở góc phố này..."*, *"Ở thị trấn này..."* hoặc *"Ở thế giới này..."* (lấy cảm hứng từ nhịp kể cuốn hút của dòng kênh kể chuyện 3D như *Rô tới chơi*).
- **Cấu trúc 10 nhịp (`timeline.json`, ~58–70 giây):** Luật lệ kỳ lạ → Chi tiết bất thường gây hiểu lầm/hồi hộp → Cao trào khám phá bí mật → **Plot Twist nhân văn, ấm áp, chữa lành** ở 10–15 giây cuối.
- **Đa dạng hóa bối cảnh & nhân vật:** Mỗi tập là một địa điểm và câu chuyện mới; **toàn bộ nhân vật chính lẫn nhân vật phụ trong tập đều phải dựng đồng bộ 100% chuẩn Micro-Voxel khớp với ảnh bìa** (không để nhân vật phụ sơ sài khác phong cách nhân vật chính). Nhân vật dẫn chuyện đặc trưng mặc áo hoodie xanh ngọc đậm, quàng khăn len vàng, cầm đèn lồng đồng phát sáng.

## 2. Giọng đọc, Âm thanh & Phụ đề
1. **Giọng đọc Nam tiếng Việt offline:** Tổng hợp bằng **Piper (`Voxel-Studio/Goc-Pho-Ky-La/voices/minhquang.onnx`)**, xuất `voice.wav` và tệp mốc thời gian chính xác `timeline.json` khớp từng nhịp cảnh C++.
2. **Âm thanh tách kênh:** Sinh riêng `bgm.wav`, `sfx.wav` và trộn `mix_full.wav` có ducking nhạc nền khi giọng đọc vang lên (chuẩn `-15 LUFS`).
3. **Phụ đề đốt trong video (`subtitles.ass`):** Bắt buộc dùng phông **`Anton`** (`Goc-Pho-Ky-La/fonts/Anton-Regular.ttf`), kích thước lớn dễ đọc trên điện thoại, viền tối rõ nét, nằm trong vùng an toàn của YouTube Shorts & Facebook Reels.

## 3. Quy tắc Ảnh bìa (`Thumbnail_YT.jpg` — `1080×1920`)
- **Khác biệt rõ giữa chữ Phụ đề và chữ Ảnh bìa:** Phông `Anton` dùng cho phụ đề trong video, còn **chữ tiêu đề trên Ảnh bìa** phải dùng phông dày đậm kiểu 3D Pixar / `PaytoneOne` uốn vòm hoặc đổ khối 3D sâu, viền đậm tương phản cao (vàng kim / trắng sáng trên nền tối), **câu chữ cực ngắn gọn gây tò mò (2–3 dòng ngắn), đúng chính tả dấu tiếng Việt 100%, không ghi số tập**.
- Khi đăng YouTube Shorts qua `youtube_manager.py`, bắt buộc kiểm tra `thumbnails.set` đã gắn thành công ảnh bìa lên video (không để YouTube hiển thị khung hình mặc định).

## 4. Render 2K, QA & Lên lịch Đa nền tảng
- Kiểm tra nhanh 12 khung hình bằng `python tools/make_keyframes.py EP0XX` trước khi render.
- Chỉ xuất **1 bản Master 2K duy nhất (`1440×2560`, 24fps)**: `EP0XX-1440p.mp4` (cờ `g++ -std=gnu++17 -w -O3 -ffast-math -fopenmp`, cấm `-march=native`).
- Chạy QA tự động: `python tools/qa_gocpho.py EP0XX`.
- Lên lịch đồng bộ theo chu kỳ **2 ngày đăng – nghỉ 1 ngày** lúc **`19:30 VN` (`12:30 UTC`)** cho cả YouTube (`youtube_manager.py --channel goc_pho`) và Fanpage Facebook (`facebook_manager.py` / `caption_fb.txt`), cập nhật đầy đủ Video ID vào `STUDIO_MANAGER.md`.
