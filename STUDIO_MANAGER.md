# Studio Manager — Hệ thống quản lý đa nền tảng (3 kênh Voxel YouTube + Kênh nhạc Nấmm + Fanpage Facebook)

## 1. Danh sách kênh đã kết nối (YouTube Data API v3 + Analytics API)

| Mã kênh (`--channel`) | Tên kênh | Handle | Channel ID | Định dạng & phong cách |
| :--- | :--- | :--- | :--- | :--- |
| `pip_an` | **Pip & An** | `@pipandan` | `UCp04yDxXTP59fls8IYVz2Yw` | Hoạt hình 3D voxel **không lời thoại**, chữa lành, 9:16 2K 24fps, mở rộng đa bối cảnh & đa nhân vật. Nguồn gốc trong `Pip-An-Studio/`. |
| `goc_pho` | **Góc Phố Kỳ Lạ** | `@gocphokylavn` | `UCn0by-tGbyaDPT0NEDVyBxQ` | Hoạt hình 3D voxel kể chuyện kỳ lạ + **giọng Nam offline Piper (`minhquang.onnx`)** + phụ đề phông **Anton** + Plot Twist, 9:16 2K 24fps. Tài sản trong `Goc-Pho-Ky-La/`. |
| `snack_trouble` | **Snack Trouble** | `@snacktrouble2026` | `UC5DmU4BGLiZGHnCe9GTeGKQ` | Hoạt hình hài 3D voxel tiếng Anh (`32s`, `24fps`, `9:16`), 4 giọng nhân vật `edge-tts` (*Jax, Bruno, Maya, Marco*) đồng bộ khẩu hình `voice_envelope.h` + ảnh bìa chữ 3D Impact. Tài sản trong `Snack-Trouble/`. |
| `namm` | **Nấmm Music** | *(tùy chọn kết nối OAuth)* | — | Kênh nhạc Suno AI & MV Lyric nằm tại `../SangTacNhac/` (chạy `python youtube_manager.py auth --channel namm` khi muốn đẩy video trực tiếp qua CLI). |

## 2. Bộ nhận diện & đa nền tảng Kênh 2 — Góc Phố Kỳ Lạ
- **YouTube:** `@gocphokylavn` (`UCn0by-tGbyaDPT0NEDVyBxQ`)
- **Facebook Page:** **Góc Phố Kỳ Lạ** *(tên cũ `Trạm Phim`, Graph Page ID `1430240700166986`, link: https://www.facebook.com/profile.php?id=61595854238095 • 226 followers)* — đã kết nối **Permanent Page Access Token** (đầy đủ `pages_manage_posts` + `pages_manage_metadata`), đã cập nhật đồng bộ `Avatar.png`, `Banner_FB.png`, Tiểu sử và Website `@gocphokylavn` qua [facebook_manager.py](facebook_manager.py).
- **Avatar:** `Goc-Pho-Ky-La/Avatar.png` (1024×1024 — Nhân vật dẫn chuyện áo hoodie xanh ngọc đậm, khăn vàng, cầm đèn lồng phát sáng trên nền xanh đêm).
- **Banner:** `Goc-Pho-Ky-La/Banner.png` (2560×1440 — Phố cổ đêm đèn vàng, có chữ `GÓC PHỐ KỲ LẠ` trong vùng an toàn điện thoại).
- **Câu Hook đặc trưng:** *"Ở thị trấn này..."* / *"Ở góc phố này..."* / *"Ở thế giới này..."*

## 3. Lệnh quản lý kênh cục bộ (`youtube_manager.py`)
```powershell
# Kiểm tra trạng thái & 5 video mới nhất của cả 2 kênh
python youtube_manager.py status --channel all

# Xem thống kê Analytics 28 ngày gần nhất
python youtube_manager.py analytics --channel pip_an --days 28
python youtube_manager.py analytics --channel goc_pho --days 28

# Đọc & trả lời bình luận
python youtube_manager.py comments --channel goc_pho --limit 20
python youtube_manager.py reply --channel goc_pho --comment-id <ID> --text "..."

# Đăng video 2K + thumbnail (mặc định private hoặc hẹn lịch publish-at)
python youtube_manager.py upload --channel goc_pho --video "..." --title "..." --description-file "..." --tags "..." --thumbnail "..." --privacy private

# Đăng & hẹn lịch nhanh 1 tập Snack Trouble từ publish.json
python youtube_manager.py upload-snack --slug the-campground-marshmallow-catapult --publish-at 2026-12-27T23:00:00Z
```

### Lệnh quản lý Fanpage Facebook — Trạm Phim (`facebook_manager.py`)
```powershell
# Kiểm tra trạng thái Fanpage & các Reel gần nhất
python facebook_manager.py status

# Đăng hoặc hẹn lịch Facebook Reel (kèm ảnh bìa tùy chọn)
python facebook_manager.py post-reel --video "..." --caption-file "..." --thumbnail "..." --schedule-unix <UNIX_TIMESTAMP>

# Kiểm tra trạng thái chi tiết một Reel cụ thể
python facebook_manager.py reel-status --video-id <VIDEO_ID>

# Đọc & trả lời bình luận trên bài đăng gần nhất
python facebook_manager.py comments --limit 10
python facebook_manager.py reply --comment-id <ID> --text "..."
```

## 4. Lưu ý vận hành & bảo mật
- Thư mục `secrets/` chứa `client_secret.json`, `token_pip_an.json`, `token_goc_pho.json`, `facebook_config.json` — tuyệt đối không chia sẻ ra ngoài.
- Với OAuth app Google ở chế độ `Testing`, refresh token hết hạn sau 7 ngày (cần chạy lại `auth` hoặc chuyển app sang `Publish app` trong Google Auth Platform → Audience).
- Meta App `Goc Pho Studio` (ID `1720520776431832`) đã chuyển sang chế độ **Chính thức (Live)** và lưu **Permanent Page Access Token** cho trang **Trạm Phim** (`1430240700166986`).
- Mỗi tập chỉ xuất **1 bản duy nhất chuẩn 2K (`1440×2560`)**, giữ đồng bộ tạo hình Micro-Voxel cho toàn bộ nhân vật và chất lượng đồ họa.

## 5. Theo dõi danh sách tập

### Kênh 1 — Pip & An (`@pipandan`)
- **EP001:** *Can Pip Catch the Red Boot? 🐾 | Pip & An* — ID `4Z9iR7iteVw` (Lên lịch `2026-12-17T18:00:00Z`)
- **EP002:** *Why Did the Puppy Run Back Into the Rain? ☔ | Pip & An* — ID `iVNk86ihqkE` (Lên lịch `2026-12-18T18:00:00Z`)
- **EP003:** *Why Did the Puppy Share His Last Biscuit? 🥐🐾 | Pip & An* — ID `llMIH89ZYg4` (https://youtu.be/llMIH89ZYg4) • Bản 2K đồng bộ 100% Micro-Voxel (`Pip-An-Studio/EP003/PipAn-EP003-1440p.mp4`, 42,00s, 56,14 MB) + đã gắn ảnh bìa `1080×1920` (`Pip-An-Studio/EP003/Thumbnail_YT.jpg`, `shortsAspectRatio`) + tách kênh `bgm.wav` / `sfx.wav` • **Đã lên lịch `2026-12-20T18:00:00Z` (01:00 VN 21/12)** *(nghỉ ngày 19/12 theo chu kỳ 2 đăng – nghỉ 1)*.
- **EP004:** *He Built a Bridge Across the Snow for a Tiny Friend ❄️🐾 | Pip & An* — ID `8q16IH_YU4c` (https://youtu.be/8q16IH_YU4c) • Bản 2K đồng bộ 100% Micro-Voxel (`Pip-An-Studio/EP004/PipAn-EP004-1440p.mp4`, 42,00s, 53,35 MB) + đã gắn ảnh bìa `1080×1920` (`Pip-An-Studio/EP004/Thumbnail_YT.jpg`, `shortsAspectRatio`) + tách kênh `bgm.wav` / `sfx.wav` • **Đã lên lịch `2026-12-21T18:00:00Z` (01:00 VN 22/12)**.
- *(Ngày 22/12/2026: **Nghỉ 1 ngày** theo chu kỳ giãn cách 2 ngày đăng – nghỉ 1 ngày)*
- **EP005 (Dự kiến: `2026-12-23T18:00:00Z` / 01:00 VN 24/12 — Đã sản xuất xong, chờ duyệt lên lịch):** *Why Did the Baby Fox Steal His Red Scarf? 🧣🦊 | Pip & An*
  - **Thành phẩm sẵn sàng:** `Pip-An-Studio/EP005/PipAn-EP005-1440p.mp4` (`42,00s`, `1008f`, `1440×2560`, `52,07 MB`) + ảnh bìa Micro-Voxel không chữ `Pip-An-Studio/EP005/Thumbnail_YT.jpg` (`1080×1920`) + tách kênh `bgm.wav` / `sfx.wav` / `mix.wav` + `description_yt.txt` / `upload_info.txt`.
- **EP006 (Dự kiến: `2026-12-24T18:00:00Z` / 01:00 VN 25/12 — Đặc biệt Đêm Giáng Sinh • Đã sản xuất xong, chờ duyệt lên lịch):** *The Tiny Squirrel and the Missing Christmas Star ⭐🎄 | Pip & An*
  - **Thành phẩm sẵn sàng:** `Pip-An-Studio/EP006/PipAn-EP006-1440p.mp4` (`42,00s`, `1008f`, `1440×2560`, `51,48 MB`) + ảnh bìa Micro-Voxel không chữ `Pip-An-Studio/EP006/Thumbnail_YT.jpg` (`1080×1920`) + tách kênh `bgm.wav` / `sfx.wav` / `mix.wav` + `description_yt.txt` / `upload_info.txt`.
- *(Ngày 25/12/2026: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP007 (Dự kiến: `2026-12-26T18:00:00Z` / 01:00 VN 27/12 — Đã sản xuất xong, chờ duyệt lên lịch):** *Pip Found a New Home for a Tiny Lost Crab 🐚🦀 | Pip & An*
  - **Thành phẩm sẵn sàng:** `Pip-An-Studio/EP007/PipAn-EP007-1440p.mp4` (`42,00s`, `1008f`, `1440×2560`, `40,08 MB`) + ảnh bìa Micro-Voxel không chữ `Pip-An-Studio/EP007/Thumbnail_YT.jpg` (`1080×1920`) + tách kênh `bgm.wav` / `sfx.wav` / `mix.wav` + `description_yt.txt` / `upload_info.txt`.
- **EP008 (Dự kiến: `2026-12-27T18:00:00Z` / 01:00 VN 28/12 — Đã sản xuất xong, chờ duyệt lên lịch):** *How Fireflies Led a Lost Baby Owl Back Home 🦉✨ | Pip & An*
  - **Thành phẩm sẵn sàng:** `Pip-An-Studio/EP008/PipAn-EP008-1440p.mp4` (`42,00s`, `1008f`, `1440×2560`, `45,29 MB`) + ảnh bìa Micro-Voxel không chữ `Pip-An-Studio/EP008/Thumbnail_YT.jpg` (`1080×1920`) + tách kênh `bgm.wav` / `sfx.wav` / `mix.wav` + `description_yt.txt` / `upload_info.txt`.
- *(Ngày 28/12/2026: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP009 (Dự kiến: `2026-12-29T18:00:00Z` / 01:00 VN 30/12 — Đã sản xuất xong, chờ duyệt lên lịch):** *The Puppy Who Rescued a Little Red Paper Boat ⛵🌧️ | Pip & An*
  - **Thành phẩm sẵn sàng:** `Pip-An-Studio/EP009/PipAn-EP009-1440p.mp4` (`42,00s`, `1008f`, `1440×2560`, `73,78 MB`) + ảnh bìa Micro-Voxel không chữ `Pip-An-Studio/EP009/Thumbnail_YT.jpg` (`1080×1920`) + tách kênh `bgm.wav` / `sfx.wav` / `mix.wav` + `description_yt.txt` / `upload_info.txt`.
- **EP010 (Dự kiến: `2026-12-30T18:00:00Z` / 01:00 VN 31/12 — Đã sản xuất xong, chờ duyệt lên lịch):** *How They Freed the Kite Stuck on the Old Windmill 🪁🌾 | Pip & An*
  - **Thành phẩm sẵn sàng:** `Pip-An-Studio/EP010/PipAn-EP010-1440p.mp4` (`42,00s`, `1008f`, `1440×2560`, `63,20 MB`) + ảnh bìa Micro-Voxel không chữ `Pip-An-Studio/EP010/Thumbnail_YT.jpg` (`1080×1920`) + tách kênh `bgm.wav` / `sfx.wav` / `mix.wav` + `description_yt.txt` / `upload_info.txt`.
- *(Ngày 31/12/2026: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP011 (Dự kiến: `2027-01-01T18:00:00Z` / 01:00 VN 02/01/2027 — Đặc biệt Năm Mới • Đã sản xuất xong, chờ duyệt lên lịch):** *Why Did the Puppy Chase a Fallen Sky Lantern? 🏮✨ | Pip & An*
  - **Thành phẩm sẵn sàng:** `Pip-An-Studio/EP011/PipAn-EP011-1440p.mp4` (`42,00s`, `1008f`, `1440×2560`, `42,59 MB`) + ảnh bìa Micro-Voxel không chữ `Pip-An-Studio/EP011/Thumbnail_YT.jpg` (`1080×1920`) + tách kênh `bgm.wav` / `sfx.wav` / `mix.wav` + `description_yt.txt` / `upload_info.txt`.
- **EP012 (Dự kiến: `2027-01-02T18:00:00Z` / 01:00 VN 03/01/2027 — Đã sản xuất xong, chờ duyệt lên lịch):** *The Puppy Who Stopped a Little Train for Ducklings 🚂🦆 | Pip & An*
  - **Thành phẩm sẵn sàng:** `Pip-An-Studio/EP012/PipAn-EP012-1440p.mp4` (`42,00s`, `1008f`, `1440×2560`, `52,90 MB`) + ảnh bìa Micro-Voxel không chữ `Pip-An-Studio/EP012/Thumbnail_YT.jpg` (`1080×1920`) + tách kênh `bgm.wav` / `sfx.wav` / `mix.wav` + `description_yt.txt` / `upload_info.txt`.
- *(Ngày 03/01/2027: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP013 (Dự kiến: `2027-01-04T18:00:00Z` / 01:00 VN 05/01/2027 — Đã sản xuất xong, chờ duyệt lên lịch):** *He Helped a Baby Turtle Climb Back to the Cherry Blossom Pond 🌸🐢 | Pip & An*
  - **Thành phẩm sẵn sàng:** `Pip-An-Studio/EP013/PipAn-EP013-1440p.mp4` (`42,00s`, `1008f`, `1440×2560`, `58,74 MB`) + ảnh bìa Micro-Voxel không chữ `Pip-An-Studio/EP013/Thumbnail_YT.jpg` (`1080×1920`) + tách kênh `bgm.wav` / `sfx.wav` / `mix.wav` + `description_yt.txt` / `upload_info.txt`.
- **EP014 (Dự kiến: `2027-01-05T18:00:00Z` / 01:00 VN 06/01/2027 — Đã sản xuất xong, chờ duyệt lên lịch):** *Why Did the Puppy Guard a Basket of Warm Milk? 🌻🐱 | Pip & An*
  - **Thành phẩm sẵn sàng:** `Pip-An-Studio/EP014/PipAn-EP014-1440p.mp4` (`42,00s`, `1008f`, `1440×2560`, `57,84 MB`) + ảnh bìa Micro-Voxel không chữ `Pip-An-Studio/EP014/Thumbnail_YT.jpg` (`1080×1920`) + tách kênh `bgm.wav` / `sfx.wav` / `mix.wav` + `description_yt.txt` / `upload_info.txt`.
- *(Ngày 06/01/2027: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP015 (Dự kiến: `2027-01-07T18:00:00Z` / 01:00 VN 08/01/2027 — Đã sản xuất xong, chờ duyệt lên lịch):** *The Night Pip and An Caught a Falling Star 🔭🌠 | Pip & An*
  - **Thành phẩm sẵn sàng:** `Pip-An-Studio/EP015/PipAn-EP015-1440p.mp4` (`42,00s`, `1008f`, `1440×2560`, `37,77 MB`) + ảnh bìa Micro-Voxel không chữ `Pip-An-Studio/EP015/Thumbnail_YT.jpg` (`1080×1920`) + tách kênh `bgm.wav` / `sfx.wav` / `mix.wav` + `description_yt.txt` / `upload_info.txt`.

### Kênh 2 — Góc Phố Kỳ Lạ (`@gocphokylavn`) & Facebook **Góc Phố Kỳ Lạ** *(chu kỳ: **2 ngày đăng – nghỉ 1 ngày**, khung giờ **19:30 VN**)*
- **EP001 (Ngày 1 — 17/12/2026 19:30 VN):** *Ở thị trấn này, ai nói dối sẽ mất đi một màu sắc... 🎨*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `yyaE0nnjVEg` (https://youtu.be/yyaE0nnjVEg) • `EP001-1440p.mp4` + `Thumbnail_YT.jpg` (`1080×1920`, `shortsAspectRatio`) • Lịch `2026-12-17T12:30:00Z`.
  - **Facebook Reels:** Reel ID `1216161927405742` (Post `122118518769528474`) • `ready` / `scheduled` • Sạch bản quyền • Đã gắn `Thumbnail_YT.jpg` (`is_preferred: true`) • Lịch `2026-12-17T12:30:00+0000`.
- **EP002 (Ngày 2 — 18/12/2026 19:30 VN):** *Ở thế giới này, trên đầu mỗi người chỉ có 100 từ mỗi ngày... ⏳*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `Zcm8Tf73ulI` (https://youtu.be/Zcm8Tf73ulI) • `EP002-1440p.mp4` (96,50 MB) + `Thumbnail_YT.jpg` (`1080×1920`) • Lịch `2026-12-18T12:30:00Z`.
  - **Facebook Reels:** Reel ID `1177821964635923` (Post `122118523041528474`) • Đã gắn `Thumbnail_YT.jpg` (`is_preferred: true`) • Lịch `2026-12-18T12:30:00+0000`.
- *(Ngày 3 — 19/12/2026: **Nghỉ 1 ngày** theo chu kỳ giãn cách 2 đăng / 1 nghỉ)*
- **EP003 (Ngày 4 — 20/12/2026 19:30 VN):** *Ở thị trấn này, mọi nhà phải khóa cửa trước 9 giờ tối... 🕘🚪*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `5eu-LOniaQM` (https://youtu.be/5eu-LOniaQM) • `EP003-1440p.mp4` (50,46 MB) + `Thumbnail_YT.jpg` (`1080×1920`) • Lịch `2026-12-20T12:30:00Z`.
  - **Facebook Reels:** Reel ID `993203133586146` (Post `122118522939528474`) • Đã gắn `Thumbnail_YT.jpg` (`is_preferred: true`) • Lịch `2026-12-20T12:30:00+0000`.
- **EP004 (Ngày 5 — 21/12/2026 19:30 VN):** *Ở góc phố này, bốt điện thoại đứt dây 20 năm vẫn tự đổ chuông lúc 11 giờ đêm... ☎️🌧️*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `ZCyjKLLAHlE` (https://youtu.be/ZCyjKLLAHlE) • `EP004-1440p.mp4` (`55,83s`, `91,60 MB`) + `Thumbnail_YT.jpg` (`1080×1920`, `shortsAspectRatio`) • `processed` • Lịch `2026-12-21T12:30:00Z`.
  - **Facebook Reels:** Reel ID `2333624897196195` (Post `122118532635528474`) • `ready` / `scheduled` • Sạch bản quyền (`matches_found: false`) • Đã gắn `Thumbnail_YT.jpg` (`is_preferred: true`) • Lịch `2026-12-21T12:30:00+0000`.
- *(Ngày 6 — 22/12/2026: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP005 (Ngày 7 — 23/12/2026 19:30 VN):** *Ở góc phố này, đúng 12 giờ đêm luôn có chuyến xe buýt không người lái... 🚌🌙*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `fsida6nInZE` (https://youtu.be/fsida6nInZE) • `EP005-1440p.mp4` (`62,46s`, `76,81 MB`) + `Thumbnail_YT.jpg` (`1080×1920`, `shortsAspectRatio`) • `processed` • Lịch `2026-12-23T12:30:00Z`.
  - **Facebook Reels:** Reel ID `1177762977998727` (Post `122118535353528474`) • Đã hẹn lịch `2026-12-23T12:30:00+0000` • Đã gắn `Thumbnail_YT.jpg` (`{"success": true}`).
- **EP006 (Ngày 8 — 24/12/2026 19:30 VN — Đêm Giáng Sinh):** *Ở góc phố này, tiệm bánh sáng đèn suốt đêm tuyết rơi nhưng 10 năm không bán cho ai... 🥐❄️*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `TDzB-nKDg58` (https://youtu.be/TDzB-nKDg58) • `EP006-1440p.mp4` (`61,29s`, `81,50 MB`) + `Thumbnail_YT.jpg` (`1080×1920`, `shortsAspectRatio`) • `processed` • Lịch `2026-12-24T12:30:00Z`.
  - **Facebook Reels:** Đã chuẩn bị sẵn trọn bộ `Goc-Pho-Ky-La/EP006/EP006-1440p.mp4` + `Thumbnail_YT.jpg` + `caption_fb.txt` (do Meta App `1720520776431832` đang vướng lỗi xác minh `subcode 5258005`, hẹn lịch trực tiếp trong Meta Business Suite cho `24/12 19:30`).
- *(Ngày 9 — 25/12/2026: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP007 (Ngày 10 — 26/12/2026 19:30 VN):** *Ở góc phố này, có một cây đèn đường màu xanh ai đứng dưới cũng bật khóc... 💙🌃*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `vjSWxBRqE1I` (https://youtu.be/vjSWxBRqE1I) • `EP007-1440p.mp4` (`62,04s`, `66,32 MB`) + `Thumbnail_YT.jpg` (`1080×1920`, `shortsAspectRatio`) • Lịch `2026-12-26T12:30:00Z`.
  - **Facebook Reels:** Sẵn sàng tải lên Meta Business Suite (`Goc-Pho-Ky-La/EP007/EP007-1440p.mp4` + `Thumbnail_YT.jpg` + `caption_fb.txt`) cho `26/12 19:30 VN`.
- **EP008 (Ngày 11 — 27/12/2026 19:30 VN):** *Ở góc phố này, thùng thư bỏ hoang 30 năm thả thư vào là sáng hôm sau biến mất... ✉️🌙*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `WaG9rvi8uak` (https://youtu.be/WaG9rvi8uak) • `EP008-1440p.mp4` (`64,17s`, `65,91 MB`) + `Thumbnail_YT.jpg` (`1080×1920`, `shortsAspectRatio`) • Lịch `2026-12-27T12:30:00Z`.
  - **Facebook Reels:** Sẵn sàng tải lên Meta Business Suite (`Goc-Pho-Ky-La/EP008/EP008-1440p.mp4` + `Thumbnail_YT.jpg` + `caption_fb.txt`) cho `27/12 19:30 VN`.
- *(Ngày 12 — 28/12/2026: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP009 (Dự kiến: 29/12/2026 19:30 VN — Chưa đăng, chờ duyệt lên lịch):** *Ở góc phố này, chiếc ô màu đỏ luôn tự bật mở mỗi khi trời đổ mưa... ☂️🐶*
  - **Thành phẩm sẵn sàng:** `Goc-Pho-Ky-La/EP009/EP009-1440p.mp4` (`61,17s`, `1468f`, `1440×2560`, `75,26 MB`) + `Thumbnail_YT.jpg` (`1080×1920`) + `bgm.wav` / `sfx.wav` / `mix_full.wav` + `description_yt.txt` / `caption_fb.txt` / `upload_info.txt`.
- **EP010 (Dự kiến: 30/12/2026 19:30 VN — Chưa đăng, chờ duyệt lên lịch):** *Ở thị trấn này, có một chiếc ghế đá giữa trời tuyết âm 10 độ nhưng lúc nào cũng ấm nóng... ❄️🪑*
  - **Thành phẩm sẵn sàng:** `Goc-Pho-Ky-La/EP010/EP010-1440p.mp4` (`60,83s`, `1460f`, `1440×2560`, `80,38 MB`) + `Thumbnail_YT.jpg` (`1080×1920`) + `bgm.wav` / `sfx.wav` / `mix_full.wav` + `description_yt.txt` / `caption_fb.txt` / `upload_info.txt`.
- *(Ngày 15 — 31/12/2026: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP011 (Dự kiến: 01/01/2027 19:30 VN — Đặc biệt Năm Mới • Chưa đăng, chờ duyệt lên lịch):** *Ở góc phố này, cứ đúng đêm Giao thừa lại có trăm chiếc đèn lồng bay lên từ gác mái bỏ trống... 🏮✨*
  - **Thành phẩm sẵn sàng:** `Goc-Pho-Ky-La/EP011/EP011-1440p.mp4` (`62,04s`, `1489f`, `1440×2560`, `64,46 MB`) + `Thumbnail_YT.jpg` (`1080×1920`) + `bgm.wav` / `sfx.wav` / `mix_full.wav` + `description_yt.txt` / `caption_fb.txt` / `upload_info.txt`.
- **EP012 (Dự kiến: 02/01/2027 19:30 VN — Chưa đăng, chờ duyệt lên lịch):** *Ở thị trấn này, ga tàu bỏ hoang 15 năm rồi nhưng đúng 8 giờ tối còi tàu vẫn hú vang... 🚂💚*
  - **Thành phẩm sẵn sàng:** `Goc-Pho-Ky-La/EP012/EP012-1440p.mp4` (`64,38s`, `1545f`, `1440×2560`, `69,36 MB`) + `Thumbnail_YT.jpg` (`1080×1920`) + `bgm.wav` / `sfx.wav` / `mix_full.wav` + `description_yt.txt` / `caption_fb.txt` / `upload_info.txt`.
- *(Ngày 18 — 03/01/2027: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP013 (Dự kiến: 04/01/2027 19:30 VN — Chưa đăng, chờ duyệt lên lịch):** *Ở góc phố này, có một tiệm đồng hồ mà mọi chiếc đồng hồ đều chạy chậm đúng 5 phút... 🕰️✨*
  - **Thành phẩm sẵn sàng:** `Goc-Pho-Ky-La/EP013/EP013-1440p.mp4` (`61,75s`, `1482f`, `1440×2560`, `65,66 MB`) + `Thumbnail_YT.jpg` (`1080×1920`) + `bgm.wav` / `sfx.wav` / `mix_full.wav` + `description_yt.txt` / `caption_fb.txt` / `upload_info.txt`.
- **EP014 (Dự kiến: 05/01/2027 19:30 VN — Chưa đăng, chờ duyệt lên lịch):** *Ở con hẻm này, cây đàn piano cũ bỏ ngoài trời cứ 10 giờ tối lại tự phát ra tiếng nhạc... 🎹🐱*
  - **Thành phẩm sẵn sàng:** `Goc-Pho-Ky-La/EP014/EP014-1440p.mp4` (`63,58s`, `1526f`, `1440×2560`, `64,91 MB`) + `Thumbnail_YT.jpg` (`1080×1920`) + `bgm.wav` / `sfx.wav` / `mix_full.wav` + `description_yt.txt` / `caption_fb.txt` / `upload_info.txt`.
- *(Ngày 21 — 06/01/2027: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP015 (Dự kiến: 07/01/2027 19:30 VN — Chưa đăng, chờ duyệt lên lịch):** *Ở góc phố này, có một hiệu sách cũ không dán giá, khách muốn trả bao nhiêu cũng được... 📚🪙*
  - **Thành phẩm sẵn sàng:** `Goc-Pho-Ky-La/EP015/EP015-1440p.mp4` (`63,42s`, `1522f`, `1440×2560`, `58,97 MB`) + `Thumbnail_YT.jpg` (`1080×1920`) + `bgm.wav` / `sfx.wav` / `mix_full.wav` + `description_yt.txt` / `caption_fb.txt` / `upload_info.txt`.
- **EP016 (Dự kiến: 08/01/2027 19:30 VN — Chưa đăng, chờ duyệt lên lịch):** *Ở góc phố này, máy bán hàng hỏng điện 5 năm rồi nhưng ấn nút nào cũng rơi ra sữa nóng... 🥛✨*
  - **Thành phẩm sẵn sàng:** `Goc-Pho-Ky-La/EP016/EP016-1440p.mp4` (`62,46s`, `1499f`, `1440×2560`, `60,42 MB`) + `Thumbnail_YT.jpg` (`1080×1920`) + `bgm.wav` / `sfx.wav` / `mix_full.wav` + `description_yt.txt` / `caption_fb.txt` / `upload_info.txt`.
- *(Ngày 24 — 09/01/2027: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP017 (Dự kiến: 10/01/2027 19:30 VN — Chưa đăng, chờ duyệt lên lịch):** *Ở thị trấn này, chiếc gương đồng ngoài ngõ không soi ra mặt buồn mà chỉ hiện ra nụ cười... 🪞💛*
  - **Thành phẩm sẵn sàng:** `Goc-Pho-Ky-La/EP017/EP017-1440p.mp4` (`62,04s`, `1489f`, `1440×2560`, `54,33 MB`) + `Thumbnail_YT.jpg` (`1080×1920`) + `bgm.wav` / `sfx.wav` / `mix_full.wav` + `description_yt.txt` / `caption_fb.txt` / `upload_info.txt`.
- **EP018 (Dự kiến: 11/01/2027 19:30 VN — Chưa đăng, chờ duyệt lên lịch):** *Ở góc phố này, ngọn hải đăng cách biển 50 cây số nhưng đêm nào cũng xoay đèn sáng rực... 🗼🌙*
  - **Thành phẩm sẵn sàng:** `Goc-Pho-Ky-La/EP018/EP018-1440p.mp4` (`63,21s`, `1517f`, `1440×2560`, `55,97 MB`) + `Thumbnail_YT.jpg` (`1080×1920`) + `bgm.wav` / `sfx.wav` / `mix_full.wav` + `description_yt.txt` / `caption_fb.txt` / `upload_info.txt`.
- *(Ngày 27 — 12/01/2027: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP019 (Dự kiến: 13/01/2027 19:30 VN — Chưa đăng, chờ duyệt lên lịch):** *Ở thị trấn này, tiệm giặt ủi cứ nửa đêm lại treo đầy áo thơm không chủ trước cửa... 👕✨*
  - **Thành phẩm sẵn sàng:** `Goc-Pho-Ky-La/EP019/EP019-1440p.mp4` (`68,25s`, `1638f`, `1440×2560`, `72,45 MB`) + `Thumbnail_YT.jpg` (`1080×1920`) + `bgm.wav` / `sfx.wav` / `mix_full.wav` + `description_yt.txt` / `caption_fb.txt` / `upload_info.txt`.
- **EP020 (Dự kiến: 14/01/2027 19:30 VN — Chưa đăng, chờ duyệt lên lịch):** *Ở góc phố này, cây cổ thụ khô héo mùa đông nào cũng tự nở hoa đủ màu... 🌸🌳*
  - **Thành phẩm sẵn sàng:** `Goc-Pho-Ky-La/EP020/EP020-1440p.mp4` (`67,25s`, `1614f`, `1440×2560`, `82,27 MB`) + `Thumbnail_YT.jpg` (`1080×1920`) + `bgm.wav` / `sfx.wav` / `mix_full.wav` + `description_yt.txt` / `caption_fb.txt` / `upload_info.txt`.

### Kênh 3 — Snack Trouble (`@snacktrouble2026`) *(chu kỳ: **2 ngày đăng – nghỉ 1 ngày**, khung giờ **23:00 UTC / 06:00 sáng VN**)*
- **EP001 (`the-tnt-cake-trap`):** *He Swapped the Cake Trap With a Brick… BIG Mistake! 🎂💥 | Snack Trouble* — ID `AMCwStwLpAM` (Đã đăng `2026-12-17T23:00:00Z`)
- **EP002 (`the-magnet-cookie-jar`):** *He Used a GIANT MAGNET to Steal My Cookies… BIG Mistake! 🧲🍪 | Snack Trouble* — ID `3yZXuHNuafE` (Đã đăng `2026-12-18T23:00:00Z`)
- **EP003 (`the-spring-pizza-box`):** *He Dodge-Tricked My Pizza Trap… Then Looked UP! 🍕💥 | Snack Trouble* — ID `P_69OM58x7g` (Lên lịch `2026-12-20T23:00:00Z`)
- **EP004 (`the-popcorn-volcano`):** *He Cranked My Popcorn Machine to MAX… BIG Mistake! 🍿💥 | Snack Trouble* — ID `VwiHd_49XlE` (Lên lịch `2026-12-21T23:00:00Z`)
- **EP005 (`the-drone-burger-heist`):** *He Used a DRONE to Steal My Burger… BIG Mistake! 🍔🚁 | Snack Trouble* — ID `7imJTYEqRgI` (Lên lịch `2026-12-23T23:00:00Z`)
- **EP006 (`the-beach-ice-cream-heist`):** *He Stole a 5-Scoop Ice Cream on the Beach… BIG Mistake! 🍦🦀 | Snack Trouble* — ID `D3cAPDoioD8` (Lên lịch `2026-12-24T23:00:00Z`)
- **EP007 (`the-cinema-snack-ninja`):** *He Used a GRABBER CLAW in a Movie Theater… BIG Mistake! 🎬🧀 | Snack Trouble* — ID `tmOt75q9oNc` (Lên lịch `2026-12-26T23:00:00Z`)
- **13 tập đã render hoàn thiện (`*-Final.mp4` + Thumbnail + `publish.json`), sẵn sàng lên lịch tiếp (`upload-snack`):**
  1. `the-campground-marshmallow-catapult` — *He Built a Marshmallow CATAPULT at Camp… BIG Mistake! 🔥🦝 | Snack Trouble*
  2. `the-great-sausage-chase` — *That Cat Stole Chef Marco's Sausages... Until We Saw WHY 🥺🌭 | Snack Trouble*
  3. `the-sky-high-burger-duel` — *He Used SPRINGS to Win the Burger Tower Duel... BIG Mistake! 🍔💥 | Snack Trouble*
  4. `the-laser-snack-vault` — *He Built an "Unbeatable" Laser Vault... And Trapped HIMSELF! 🚨😂 | Snack Trouble*
  5. `the-ghost-pepper-dare` — *He Ate a 1,000,000 Scoville Ghost Pepper... Wait For the Lake! 🌶️💨 | Snack Trouble*
  6. `dont-drop-the-wedding-cake` — *"DO NOT Drop This $500 Wedding Cake!" ...Watch The High-Five! 🎂💀 | Snack Trouble*
  7. `the-fishing-dock-lunch-tug` — *He Used My BURGER as Fishing Bait... Wait For What Bit! 🍔🐟 | Snack Trouble*
  8. `the-skateboard-pizza-express` — *He Tried a Skateboard Pizza Launch Over a Foam Pit... Watch Who Caught It! 🛹🍕 | Snack Trouble*
  9. `the-runaway-ice-cream-cart` — *He Kicked the Wheel Stopper on a Steep Hill... NO BRAKES! 🍦💨 | Snack Trouble*
  10. `the-midnight-fridge-raid` — *He Snuck to the Fridge at 2 AM... Someone Was ALREADY Inside! 🥪🔦 | Snack Trouble*
  11. `the-conveyor-sushi-roulette` — *He Stole Every Gold Sushi Plate... Until the WASABI Trap! 🍣🔥 | Snack Trouble*
  12. `the-giant-bubblegum-balloon` — *He Chewed the WHOLE Pack of Turbo Bubblegum... Watch the Pigeon! 🫧🐦 | Snack Trouble*
  13. `the-pool-floatie-snack-island` — *He Guarded His Nachos in the Middle of the Pool... Watch the Cat! 🏊‍♂️🧀 | Snack Trouble*
