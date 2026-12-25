---
name: pip-an-voxel-shorts
description: >-
  Quy trình chuẩn để lên kịch bản, lập trình cảnh C++ 3D Micro-Voxel, tổng hợp âm thanh tách kênh,
  tạo ảnh bìa không chữ và kiểm định QA 2K cho kênh YouTube Pip & An (@pipandan). Kích hoạt khi làm việc
  với kênh Pip & An hoặc thư mục Pip-An-Studio.
---

# Quy Trình Sản Xuất Kênh 1 — Pip & An (`@pipandan`)

## 1. Bản sắc & Mở rộng Nội dung
- **Thời lượng chuẩn:** Đúng `42.0s` (`1008` frames @ `24fps`), **100% không lời thoại**, kể chuyện chữa lành qua hành động, ánh mắt và chuyển động vật lý.
- **Cấu trúc câu chuyện:** Phải có **Mục tiêu rõ ràng → Trở ngại bất ngờ → Lựa chọn tử tế → Đoạn kết ấm áp ngân đủ lâu** (không cắt cụt đột ngột).
- **Nhân vật cốt lõi & Đa dạng hóa:**
  - **An:** Áo khoác vàng, tóc sẫm, ủng đỏ.
  - **Pip:** Cún con lông vàng mật ong, tai nâu, đeo vòng cổ màu ngọc lam.
  - **Mở rộng bối cảnh & bạn đồng hành:** Không bó hẹp ở một góc sân; liên tục mở rộng sang rừng tuyết, bãi biển, đồi cối xay gió, hồ hoa anh đào, sân ga nhỏ, đêm đom đóm... cùng nhiều bạn thú nhỏ mới (cáo con, sóc, cua nhỏ, cú non, vịt con, rùa con, mèo con) nhưng **tất cả nhân vật chính lẫn phụ đều phải đồng bộ 100% phong cách Micro-Voxel**.
- **Bảo toàn nguồn gốc:** Tuyệt đối giữ nguyên các tệp tham chiếu gốc `boot.cpp`, `opening.cpp`, `rain.cpp` trong `Voxel-Studio/Pip-An-Studio/`. Mỗi tập mới tạo thư mục riêng `EP0XX/`.

## 2. Quy trình Thực thi Kỹ thuật
1. **Lập trình cảnh C++ (`ep0XX.cpp`):**
   - Dùng `Props::scene()` bố trí đạo cụ/nhân vật theo biến thời gian `t` (giây) và `view()` điều khiển máy quay dọc `9:16`.
   - Kiểm tra kỹ điểm tiếp xúc chân/đạo cụ với mặt đất, bóng đổ, hướng nhìn giữa các nhân vật và tính liên tục vị trí đạo cụ trước – sau mỗi cú cắt cảnh.
   - Biên dịch bằng: `g++ -std=gnu++17 -w -O3 -ffast-math -fopenmp` (**không dùng `-march=native`**).
2. **Âm thanh tách kênh bắt buộc:**
   - Luôn sinh đủ 3 tệp `bgm.wav` (nhạc nền chữa lành), `sfx.wav` (tiếng bước chân, gió, nước, tiếng thú nhỏ...) và `mix.wav` để có thể thay nhạc nền về sau khi cần.
3. **Kiểm duyệt Khung hình & Render 2K:**
   - Chạy `python tools/make_pipan_keyframes.py EP0XX` để kiểm tra bảng 12 khung hình trước.
   - Chỉ xuất duy nhất **1 bản Master 2K (`1440×2560`, 24fps, `-15 LUFS`)**: `PipAn-EP0XX-1440p.mp4`.
   - Chạy kiểm định tự động: `python tools/qa_pipan.py EP0XX`.
4. **Ảnh bìa & Metadata:**
   - Xuất `Thumbnail_YT.jpg` (`1080×1920`) từ khung hình đắt giá nhất, **100% Micro-Voxel đồng bộ với video, tuyệt đối KHÔNG chèn chữ và KHÔNG gắn mã số tập**.
   - Soạn `description_yt.txt` và `upload_info.txt` bằng tiếng Anh chuẩn quốc tế. Khung giờ hẹn lịch chuẩn: `22:00 UTC` (`05:00 VN`), chu kỳ **2 ngày đăng – nghỉ 1 ngày** qua `Voxel-Studio/youtube_manager.py --channel pip_an`.
