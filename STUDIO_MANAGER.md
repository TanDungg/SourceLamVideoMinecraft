# Studio Manager — Hệ thống quản lý đa nền tảng (3 kênh Voxel YouTube + Kênh nhạc Nấmm + Fanpage Facebook)

## 1. Danh sách kênh đã kết nối (YouTube Data API v3 + Analytics API)

| Mã kênh (`--channel`) | Tên kênh | Handle | Channel ID | Định dạng & phong cách |
| :--- | :--- | :--- | :--- | :--- |
| `pip_an` | **Pip & An** | `@pipandan` | `UCp04yDxXTP59fls8IYVz2Yw` | Hoạt hình 3D voxel **không lời thoại**, chữa lành, 9:16 2K 24fps, mở rộng đa bối cảnh & đa nhân vật. Nguồn gốc trong `Pip-An-Studio/`. |
| `goc_pho` | **Góc Phố Kỳ Lạ** | `@gocphokylavn` | `UCn0by-tGbyaDPT0NEDVyBxQ` | Hoạt hình 3D voxel kể chuyện kỳ lạ + **giọng Nam offline Piper (`minhquang.onnx`)** + phụ đề phông **Anton** + Plot Twist, 9:16 2K 24fps. Tài sản trong `Goc-Pho-Ky-La/`. |
| `snack_trouble` | **Snack Trouble** | `@snacktrouble2026` | `UC5DmU4BGLiZGHnCe9GTeGKQ` | Hoạt hình hài 3D voxel tiếng Anh (`32s`, `24fps`, `9:16`), 4 giọng nhân vật `edge-tts` (*Jax, Bruno, Maya, Marco*) đồng bộ khẩu hình `voice_envelope.h` + ảnh bìa chữ 3D Impact. Tài sản trong `Snack-Trouble/`. |
| `namm` | **NẤMM** | `@dunglun1998` | `UC6xrQW2xT3_isqbqHhtm0Ww` | Kênh nhạc Suno AI & MV Lyric nằm tại `../SangTacNhac/` (đã kết nối OAuth `secrets/token_namm.json`). |
| `remix` | **Bình Luận Nhanh** | `@lasthourstories2026` | `UCl1TS7aoY-SQnM0LSlDMJwA` | Kênh Shorts bình luận & khoảnh khắc viral tiếng Việt (`9:16`, Piper `minhquang.onnx` + phụ đề **Anton IN HOA chạy từng chữ**). Tài sản tại `../Short-Remix-Lab/`. |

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

# Đổi thời gian hẹn lịch (publishAt) cho video private đã tải lên
python youtube_manager.py reschedule --channel goc_pho --video-id <VIDEO_ID> --publish-at 2026-12-21T03:00:00Z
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
- **EP004:** *He Built a Bridge Across the Snow for a Tiny Friend ❄️🐾 | Pip & An* — ID `8q16IH_YU4c` (https://youtu.be/8q16IH_YU4c) • Bản 2K đồng bộ 100% Micro-Voxel (`Pip-An-Studio/EP004/PipAn-EP004-1440p.mp4`, 42,00s, 53,35 MB) + đã gắn ảnh bìa `1080×1920` (`Pip-An-Studio/EP004/Thumbnail_YT.jpg`, `shortsAspectRatio`) + tách kênh `bgm.wav` / `sfx.wav` • **Đã lên lịch `2026-12-21T22:00:00Z` (`05:00 VN 22/12`, đổi từ `18:00 UTC` để thử nghiệm kéo view)**.
- *(Ngày 22/12/2026: **Nghỉ 1 ngày** theo chu kỳ giãn cách 2 ngày đăng – nghỉ 1 ngày)*
- **EP005:** *Why Did the Baby Fox Steal His Red Scarf? 🧣🦊 | Pip & An* — ID `2EbCig-daKM` (https://youtu.be/2EbCig-daKM) • `PipAn-EP005-1440p.mp4` (`42,00s`, `52,07 MB`) + đã gắn ảnh bìa `1080×1920` (`Thumbnail_YT.jpg`) • **Đã lên lịch `2026-12-23T22:00:00Z` (`05:00 VN 24/12`)**.
- **EP006:** *The Tiny Squirrel and the Missing Christmas Star ⭐🎄 | Pip & An* — ID `nrsDUNxGm7w` (https://youtu.be/nrsDUNxGm7w) • Đặc biệt Đêm Giáng Sinh • `PipAn-EP006-1440p.mp4` (`42,00s`, `51,48 MB`) + đã gắn ảnh bìa `1080×1920` (`Thumbnail_YT.jpg`) • **Đã lên lịch `2026-12-24T22:00:00Z` (`05:00 VN 25/12`)**.
- *(Ngày 25/12/2026: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP007:** *Pip Found a New Home for a Tiny Lost Crab 🐚🦀 | Pip & An* — ID `4_lJZE0SM0I` (https://youtu.be/4_lJZE0SM0I) • `PipAn-EP007-1440p.mp4` (`42,00s`, `40,08 MB`) + đã gắn ảnh bìa `1080×1920` (`Thumbnail_YT.jpg`) • **Đã lên lịch `2026-12-26T22:00:00Z` (`05:00 VN 27/12`)**.
- **EP008:** *How Fireflies Led a Lost Baby Owl Back Home 🦉✨ | Pip & An* — ID `MDAXiVwipto` (https://youtu.be/MDAXiVwipto) • `PipAn-EP008-1440p.mp4` (`42,00s`, `45,29 MB`) + đã gắn ảnh bìa `1080×1920` (`Thumbnail_YT.jpg`) • **Đã lên lịch `2026-12-27T22:00:00Z` (`05:00 VN 28/12`)**.
- *(Ngày 28/12/2026: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP009:** *The Puppy Who Rescued a Little Red Paper Boat ⛵🌧️ | Pip & An* — ID `8SUzkTVgKm0` (https://youtu.be/8SUzkTVgKm0) • `PipAn-EP009-1440p.mp4` (`42,00s`, `73,78 MB`) + đã gắn ảnh bìa `1080×1920` (`Thumbnail_YT.jpg`) • **Đã lên lịch `2026-12-29T22:00:00Z` (`05:00 VN 30/12`)**.
- **EP010:** *How They Freed the Kite Stuck on the Old Windmill 🪁🌾 | Pip & An* — ID `bv8O1QF1CVE` (https://youtu.be/bv8O1QF1CVE) • `PipAn-EP010-1440p.mp4` (`42,00s`, `63,20 MB`) + đã gắn ảnh bìa `1080×1920` (`Thumbnail_YT.jpg`) • **Đã lên lịch `2026-12-30T22:00:00Z` (`05:00 VN 31/12`)**.
- *(Ngày 31/12/2026: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP011:** *Why Did the Puppy Chase a Fallen Sky Lantern? 🏮✨ | Pip & An* — ID `8B6H3RaZZpU` (https://youtu.be/8B6H3RaZZpU) • Đặc biệt Năm Mới • `PipAn-EP011-1440p.mp4` (`42,00s`, `42,59 MB`) + đã gắn ảnh bìa `1080×1920` (`Thumbnail_YT.jpg`) • **Đã lên lịch `2027-01-01T22:00:00Z` (`05:00 VN 02/01/2027`)**.
- **EP012:** *The Puppy Who Stopped a Little Train for Ducklings 🚂🦆 | Pip & An* — ID `12lDJO41vJY` (https://youtu.be/12lDJO41vJY) • `PipAn-EP012-1440p.mp4` (`42,00s`, `52,90 MB`) + đã gắn ảnh bìa `1080×1920` (`Thumbnail_YT.jpg`) • **Đã lên lịch `2027-01-02T22:00:00Z` (`05:00 VN 03/01/2027`)**.
- *(Ngày 03/01/2027: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP013:** *He Helped a Baby Turtle Climb Back to the Cherry Blossom Pond 🌸🐢 | Pip & An* — ID `9DLoXRizmqs` (https://youtu.be/9DLoXRizmqs) • `PipAn-EP013-1440p.mp4` (`42,00s`, `58,74 MB`) + đã gắn ảnh bìa `1080×1920` (`Thumbnail_YT.jpg`) • **Đã lên lịch `2027-01-04T22:00:00Z` (`05:00 VN 05/01/2027`)**.
- **EP014:** *Why Did the Puppy Guard a Basket of Warm Milk? 🌻🐱 | Pip & An* — ID `Sisz7FP8ffY` (https://youtu.be/Sisz7FP8ffY) • `PipAn-EP014-1440p.mp4` (`42,00s`, `57,84 MB`) + đã gắn ảnh bìa `1080×1920` (`Thumbnail_YT.jpg`) • **Đã lên lịch `2027-01-05T22:00:00Z` (`05:00 VN 06/01/2027`)**.
- *(Ngày 06/01/2027: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP015 (Dự kiến: `2027-01-07T22:00:00Z` / 05:00 VN 08/01/2027 — Chờ reset giới hạn upload 24h `uploadLimitExceeded`):** *The Night Pip and An Caught a Falling Star 🔭🌠 | Pip & An*
  - **Thành phẩm sẵn sàng:** `Pip-An-Studio/EP015/PipAn-EP015-1440p.mp4` (`42,00s`, `1008f`, `1440×2560`, `37,77 MB`) + ảnh bìa Micro-Voxel không chữ `Pip-An-Studio/EP015/Thumbnail_YT.jpg` (`1080×1920`) + tách kênh `bgm.wav` / `sfx.wav` / `mix.wav` + `description_yt.txt` / `upload_info.txt` (chạy tiếp `python batch_schedule.py`).

### Kênh 2 — Góc Phố Kỳ Lạ (`@gocphokylavn`) & Facebook **Góc Phố Kỳ Lạ** *(chu kỳ: **2 ngày đăng – nghỉ 1 ngày**, khung giờ **10:00 VN / `03:00 UTC`** — đổi từ `19:30 VN` từ EP004 để thử nghiệm kéo view)*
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
- **EP004 (Ngày 5 — 21/12/2026 10:00 VN YT / 19:30 VN FB):** *Ở góc phố này, bốt điện thoại đứt dây 20 năm vẫn tự đổ chuông lúc 11 giờ đêm... ☎️🌧️*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `ZCyjKLLAHlE` (https://youtu.be/ZCyjKLLAHlE) • `EP004-1440p.mp4` (`55,83s`, `91,60 MB`) + `Thumbnail_YT.jpg` (`1080×1920`, `shortsAspectRatio`) • `processed` • Lịch `2026-12-21T03:00:00Z` (`10:00 VN`).
  - **Facebook Reels:** Reel ID `2333624897196195` (Post `122118532635528474`) • `ready` / `scheduled` • Sạch bản quyền (`matches_found: false`) • Đã gắn `Thumbnail_YT.jpg` (`is_preferred: true`) • Lịch `2026-12-21T12:30:00+0000` *(giữ nguyên `19:30 VN` do Facebook API lỗi `code 190` chưa tự đổi được)*.
- *(Ngày 6 — 22/12/2026: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP005 (Ngày 7 — 23/12/2026 10:00 VN YT / 19:30 VN FB):** *Ở góc phố này, đúng 12 giờ đêm luôn có chuyến xe buýt không người lái... 🚌🌙*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `fsida6nInZE` (https://youtu.be/fsida6nInZE) • `EP005-1440p.mp4` (`62,46s`, `76,81 MB`) + `Thumbnail_YT.jpg` (`1080×1920`, `shortsAspectRatio`) • `processed` • Lịch `2026-12-23T03:00:00Z` (`10:00 VN`).
  - **Facebook Reels:** Reel ID `1177762977998727` (Post `122118535353528474`) • Đã hẹn lịch `2026-12-23T12:30:00+0000` *(giữ nguyên `19:30 VN` do Facebook API lỗi `code 190` chưa tự đổi được)* • Đã gắn `Thumbnail_YT.jpg` (`{"success": true}`).
- **EP006 (Ngày 8 — 24/12/2026 10:00 VN — Đêm Giáng Sinh):** *Ở góc phố này, tiệm bánh sáng đèn suốt đêm tuyết rơi nhưng 10 năm không bán cho ai... 🥐❄️*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `TDzB-nKDg58` (https://youtu.be/TDzB-nKDg58) • `EP006-1440p.mp4` (`61,29s`, `81,50 MB`) + `Thumbnail_YT.jpg` (`1080×1920`, `shortsAspectRatio`) • `processed` • Lịch `2026-12-24T03:00:00Z` (`10:00 VN`).
  - **Facebook Reels:** Reel ID `1832832334636019` • `ready/scheduled` • Sạch bản quyền (`matches_found: false`) • Đã gắn `Thumbnail_YT.jpg` (`{"success": true}`) • **Đã lên lịch `2026-12-24T03:00:00+0000` (`10:00 VN`)**.
- *(Ngày 9 — 25/12/2026: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP007 (Ngày 10 — 26/12/2026 10:00 VN):** *Ở góc phố này, có một cây đèn đường màu xanh ai đứng dưới cũng bật khóc... 💙🌃*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `vjSWxBRqE1I` (https://youtu.be/vjSWxBRqE1I) • `EP007-1440p.mp4` (`62,04s`, `66,32 MB`) + `Thumbnail_YT.jpg` (`1080×1920`, `shortsAspectRatio`) • Lịch `2026-12-26T03:00:00Z` (`10:00 VN`).
  - **Facebook Reels:** Reel ID `1891810042003170` • `ready/scheduled` • Sạch bản quyền (`matches_found: false`) • Đã gắn `Thumbnail_YT.jpg` (`{"success": true}`) • **Đã lên lịch `2026-12-26T03:00:00+0000` (`10:00 VN`)**.
- **EP008 (Ngày 11 — 27/12/2026 10:00 VN):** *Ở góc phố này, thùng thư bỏ hoang 30 năm thả thư vào là sáng hôm sau biến mất... ✉️🌙*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `WaG9rvi8uak` (https://youtu.be/WaG9rvi8uak) • `EP008-1440p.mp4` (`64,17s`, `65,91 MB`) + `Thumbnail_YT.jpg` (`1080×1920`, `shortsAspectRatio`) • Lịch `2026-12-27T03:00:00Z` (`10:00 VN`).
  - **Facebook Reels:** Reel ID `2141861757266300` • `ready/scheduled` • Sạch bản quyền (`matches_found: false`) • Đã gắn `Thumbnail_YT.jpg` (`{"success": true}`) • **Đã lên lịch `2026-12-27T03:00:00+0000` (`10:00 VN`)**.
- *(Ngày 12 — 28/12/2026: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP009 (Ngày 13 — 29/12/2026 10:00 VN):** *Ở góc phố này, chiếc ô màu đỏ luôn tự bật mở mỗi khi trời đổ mưa... ☂️🌧️*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `ej8WMh0Lgjg` (https://youtu.be/ej8WMh0Lgjg) • `EP009-1440p.mp4` (`61,17s`, `75,26 MB`) + đã gắn ảnh bìa `1080×1920` (`Thumbnail_YT.jpg`) • **Đã lên lịch `2026-12-29T03:00:00Z` (`10:00 VN`)**.
  - **Facebook Reels:** Reel ID `1629728812237947` • `ready/scheduled` • Sạch bản quyền (`matches_found: false`) • Đã gắn `Thumbnail_YT.jpg` (`{"success": true}`) • **Đã lên lịch `2026-12-29T03:00:00+0000` (`10:00 VN`)**.
- **EP010 (Ngày 14 — 30/12/2026 10:00 VN):** *Ở thị trấn này, có một chiếc ghế đá giữa trời tuyết âm 10 độ nhưng lúc nào cũng ấm nóng... ❄️♨️*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `OWQVF36DScI` (https://youtu.be/OWQVF36DScI) • `EP010-1440p.mp4` (`60,83s`, `80,38 MB`) + đã gắn ảnh bìa `1080×1920` (`Thumbnail_YT.jpg`) • **Đã lên lịch `2026-12-30T03:00:00Z` (`10:00 VN`)**.
  - **Facebook Reels:** Sẵn sàng tải lên Meta Business Suite (`Goc-Pho-Ky-La/EP010/EP010-1440p.mp4` + `Thumbnail_YT.jpg` + `caption_fb.txt`).
- *(Ngày 15 — 31/12/2026: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP011 (Ngày 16 — 01/01/2027 10:00 VN — Đặc biệt Năm Mới):** *Ở góc phố này, cứ đúng đêm Giao thừa lại có trăm chiếc đèn lồng bay lên từ gác mái bỏ trống... 🏮🎆*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `a4nGtC2TQs0` (https://youtu.be/a4nGtC2TQs0) • `EP011-1440p.mp4` (`62,04s`, `64,46 MB`) + đã gắn ảnh bìa `1080×1920` (`Thumbnail_YT.jpg`) • **Đã lên lịch `2027-01-01T03:00:00Z` (`10:00 VN`)**.
  - **Facebook Reels:** Sẵn sàng tải lên Meta Business Suite (`Goc-Pho-Ky-La/EP011/EP011-1440p.mp4` + `Thumbnail_YT.jpg` + `caption_fb.txt`).
- **EP012 (Ngày 17 — 02/01/2027 10:00 VN):** *Ở thị trấn này, ga tàu bỏ hoang 15 năm rồi nhưng đúng 8 giờ tối còi tàu vẫn hú vang... 🚂🌙*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `HKAVprh2pbg` (https://youtu.be/HKAVprh2pbg) • `EP012-1440p.mp4` (`64,38s`, `69,36 MB`) + đã gắn ảnh bìa `1080×1920` (`Thumbnail_YT.jpg`) • **Đã lên lịch `2027-01-02T03:00:00Z` (`10:00 VN`)**.
  - **Facebook Reels:** Sẵn sàng tải lên Meta Business Suite (`Goc-Pho-Ky-La/EP012/EP012-1440p.mp4` + `Thumbnail_YT.jpg` + `caption_fb.txt`).
- *(Ngày 18 — 03/01/2027: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP013 (Ngày 19 — 04/01/2027 10:00 VN):** *Ở góc phố này, có một tiệm đồng hồ mà mọi chiếc đồng hồ đều chạy chậm đúng 5 phút... 🕰️✨*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `sY1nKJvLQtA` (https://youtu.be/sY1nKJvLQtA) • `EP013-1440p.mp4` (`61,75s`, `65,66 MB`) + đã gắn ảnh bìa `1080×1920` (`Thumbnail_YT.jpg`) • **Đã lên lịch `2027-01-04T03:00:00Z` (`10:00 VN`)**.
  - **Facebook Reels:** Sẵn sàng tải lên Meta Business Suite (`Goc-Pho-Ky-La/EP013/EP013-1440p.mp4` + `Thumbnail_YT.jpg` + `caption_fb.txt`).
- **EP014 (Ngày 20 — 05/01/2027 10:00 VN):** *Ở con hẻm này, cây đàn piano cũ bỏ ngoài trời cứ 10 giờ tối lại tự phát ra tiếng nhạc... 🎹🐱*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `xvbNHBjboU4` (https://youtu.be/xvbNHBjboU4) • `EP014-1440p.mp4` (`63,58s`, `64,91 MB`) + đã gắn ảnh bìa `1080×1920` (`Thumbnail_YT.jpg`) • **Đã lên lịch `2027-01-05T03:00:00Z` (`10:00 VN`)**.
  - **Facebook Reels:** Sẵn sàng tải lên Meta Business Suite (`Goc-Pho-Ky-La/EP014/EP014-1440p.mp4` + `Thumbnail_YT.jpg` + `caption_fb.txt`).
- *(Ngày 21 — 06/01/2027: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP015 (Ngày 22 — 07/01/2027 10:00 VN):** *Ở góc phố này, có một hiệu sách cũ không dán giá — khách muốn trả bao nhiêu cũng được... 📚🪙*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `WFk0uPMcHlE` (https://youtu.be/WFk0uPMcHlE) • `EP015-1440p.mp4` (`63,42s`, `58,97 MB`) + đã gắn ảnh bìa `1080×1920` (`Thumbnail_YT.jpg`) • **Đã lên lịch `2027-01-07T03:00:00Z` (`10:00 VN`)**.
  - **Facebook Reels:** Sẵn sàng tải lên Meta Business Suite (`Goc-Pho-Ky-La/EP015/EP015-1440p.mp4` + `Thumbnail_YT.jpg` + `caption_fb.txt`).
- **EP016 (Ngày 23 — 08/01/2027 10:00 VN):** *Ở góc phố này, máy bán hàng hỏng điện 5 năm rồi nhưng ấn nút nào cũng rơi ra sữa nóng... 🥛✨*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `XClkmXL9Soc` (https://youtu.be/XClkmXL9Soc) • `EP016-1440p.mp4` (`62,46s`, `60,42 MB`) + đã gắn ảnh bìa `1080×1920` (`Thumbnail_YT.jpg`) • **Đã lên lịch `2027-01-08T03:00:00Z` (`10:00 VN`)**.
  - **Facebook Reels:** Sẵn sàng tải lên Meta Business Suite (`Goc-Pho-Ky-La/EP016/EP016-1440p.mp4` + `Thumbnail_YT.jpg` + `caption_fb.txt`).
- *(Ngày 24 — 09/01/2027: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP017 (Ngày 25 — 10/01/2027 10:00 VN):** *Ở thị trấn này, chiếc gương đồng ngoài ngõ không soi ra mặt buồn mà chỉ hiện ra nụ cười... 🪞💛*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `Vn3vD3iCYOI` (https://youtu.be/Vn3vD3iCYOI) • `EP017-1440p.mp4` (`62,04s`, `54,33 MB`) + đã gắn ảnh bìa `1080×1920` (`Thumbnail_YT.jpg`) • **Đã lên lịch `2027-01-10T03:00:00Z` (`10:00 VN`)**.
  - **Facebook Reels:** Sẵn sàng tải lên Meta Business Suite (`Goc-Pho-Ky-La/EP017/EP017-1440p.mp4` + `Thumbnail_YT.jpg` + `caption_fb.txt`).
- **EP018 (Ngày 26 — 11/01/2027 10:00 VN):** *Ở góc phố này, ngọn hải đăng cách biển 50 cây số nhưng đêm nào cũng xoay đèn sáng rực... 🗼🌙*
  - **YouTube Shorts (`@gocphokylavn`):** Video ID `WpSldQBPgRI` (https://youtu.be/WpSldQBPgRI) • `EP018-1440p.mp4` (`63,21s`, `55,97 MB`) + đã gắn ảnh bìa `1080×1920` (`Thumbnail_YT.jpg`) • **Đã lên lịch `2027-01-11T03:00:00Z` (`10:00 VN`)**.
  - **Facebook Reels:** Sẵn sàng tải lên Meta Business Suite (`Goc-Pho-Ky-La/EP018/EP018-1440p.mp4` + `Thumbnail_YT.jpg` + `caption_fb.txt`).
- *(Ngày 27 — 12/01/2027: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **EP019 (Dự kiến: 13/01/2027 10:00 VN — Chờ reset giới hạn upload 24h `uploadLimitExceeded`):** *Ở thị trấn này, tiệm giặt ủi cứ nửa đêm lại treo đầy áo thơm không chủ trước cửa... 👕✨*
  - **Thành phẩm sẵn sàng:** `Goc-Pho-Ky-La/EP019/EP019-1440p.mp4` (`68,25s`, `1638f`, `1440×2560`, `72,45 MB`) + `Thumbnail_YT.jpg` (`1080×1920`) + `bgm.wav` / `sfx.wav` / `mix_full.wav` + `description_yt.txt` / `caption_fb.txt` / `upload_info.txt` (chạy tiếp `python batch_schedule.py`).
- **EP020 (Dự kiến: 14/01/2027 10:00 VN — Chờ reset giới hạn upload 24h `uploadLimitExceeded`):** *Ở góc phố này, cây cổ thụ khô héo mùa đông nào cũng tự nở hoa đủ màu... 🌸🌳*
  - **Thành phẩm sẵn sàng:** `Goc-Pho-Ky-La/EP020/EP020-1440p.mp4` (`67,25s`, `1614f`, `1440×2560`, `82,27 MB`) + `Thumbnail_YT.jpg` (`1080×1920`) + `bgm.wav` / `sfx.wav` / `mix_full.wav` + `description_yt.txt` / `caption_fb.txt` / `upload_info.txt` (chạy tiếp `python batch_schedule.py`).

### Kênh 3 — Snack Trouble (`@snacktrouble2026`) *(chu kỳ: **2 ngày đăng – nghỉ 1 ngày**, khung giờ **23:00 UTC / 06:00 sáng VN**)*
- **EP001 (`the-tnt-cake-trap`):** *He Swapped the Cake Trap With a Brick… BIG Mistake! 🎂💥 | Snack Trouble* — ID `AMCwStwLpAM` (Đã đăng `2026-12-17T23:00:00Z`)
- **EP002 (`the-magnet-cookie-jar`):** *He Used a GIANT MAGNET to Steal My Cookies… BIG Mistake! 🧲🍪 | Snack Trouble* — ID `3yZXuHNuafE` (Đã đăng `2026-12-18T23:00:00Z`)
- **EP003 (`the-spring-pizza-box`):** *He Dodge-Tricked My Pizza Trap… Then Looked UP! 🍕💥 | Snack Trouble* — ID `P_69OM58x7g` (Lên lịch `2026-12-20T23:00:00Z`)
- **EP004 (`the-popcorn-volcano`):** *He Cranked My Popcorn Machine to MAX… BIG Mistake! 🍿💥 | Snack Trouble* — ID `VwiHd_49XlE` (Lên lịch `2026-12-21T23:00:00Z`)
- **EP005 (`the-drone-burger-heist`):** *He Used a DRONE to Steal My Burger… BIG Mistake! 🍔🚁 | Snack Trouble* — ID `7imJTYEqRgI` (Lên lịch `2026-12-23T23:00:00Z`)
- **EP006 (`the-beach-ice-cream-heist`):** *He Stole a 5-Scoop Ice Cream on the Beach… BIG Mistake! 🍦🦀 | Snack Trouble* — ID `D3cAPDoioD8` (Lên lịch `2026-12-24T23:00:00Z`)
- **EP007 (`the-cinema-snack-ninja`):** *He Used a GRABBER CLAW in a Movie Theater… BIG Mistake! 🎬🧀 | Snack Trouble* — ID `tmOt75q9oNc` (Lên lịch `2026-12-26T23:00:00Z`)
- **EP008 (`the-campground-marshmallow-catapult`):** *He Built a Marshmallow CATAPULT at Camp… BIG Mistake! 🔥🦝 | Snack Trouble* — ID `TDp5-gDFB2k` (https://youtu.be/TDp5-gDFB2k) • Đã gắn ảnh bìa `1080×1920` • **Lên lịch `2026-12-27T23:00:00Z` (`06:00 VN 28/12`)**
- **EP009 (`the-great-sausage-chase`):** *That Cat Stole Chef Marco's Sausages... Until We Saw WHY 🥺🌭 | Snack Trouble* — ID `4MvLbwVaWdI` (https://youtu.be/4MvLbwVaWdI) • Đã gắn ảnh bìa `1080×1920` • **Lên lịch `2026-12-29T23:00:00Z` (`06:00 VN 30/12`)**
- **EP010 (`the-sky-high-burger-duel`):** *He Used SPRINGS to Win the Burger Tower Duel... BIG Mistake! 🍔💥 | Snack Trouble* — ID `eU0dl1YBQw0` (https://youtu.be/eU0dl1YBQw0) • Đã gắn ảnh bìa `1080×1920` • **Lên lịch `2026-12-30T23:00:00Z` (`06:00 VN 31/12`)**
- **EP011 (`the-laser-snack-vault`):** *He Built an "Unbeatable" Laser Vault... And Trapped HIMSELF! 🚨😂 | Snack Trouble* — ID `pgU9aQRfxKs` (https://youtu.be/pgU9aQRfxKs) • Đã gắn ảnh bìa `1080×1920` • **Lên lịch `2027-01-01T23:00:00Z` (`06:00 VN 02/01/2027`)**
- **EP012 (`the-ghost-pepper-dare`):** *He Ate a 1,000,000 Scoville Ghost Pepper... Wait For the Lake! 🌶️💨 | Snack Trouble* — ID `drMCWWdZbD0` (https://youtu.be/drMCWWdZbD0) • Đã gắn ảnh bìa `1080×1920` • **Lên lịch `2027-01-02T23:00:00Z` (`06:00 VN 03/01/2027`)**
- **EP013 (`dont-drop-the-wedding-cake`):** *"DO NOT Drop This $500 Wedding Cake!" ...Watch The High-Five! 🎂💀 | Snack Trouble* — ID `3Z0OXEA4SWU` (https://youtu.be/3Z0OXEA4SWU) • Đã gắn ảnh bìa `1080×1920` • **Lên lịch `2027-01-04T23:00:00Z` (`06:00 VN 05/01/2027`)**
- **EP014 (`the-fishing-dock-lunch-tug`):** *He Used My BURGER as Fishing Bait... Wait For What Bit! 🍔🐟 | Snack Trouble* — ID `7HrrcqRR2L8` (https://youtu.be/7HrrcqRR2L8) • Đã gắn ảnh bìa `1080×1920` • **Lên lịch `2027-01-05T23:00:00Z` (`06:00 VN 06/01/2027`)**
- **EP015 (`the-skateboard-pizza-express`):** *He Tried a Skateboard Pizza Launch Over a Foam Pit... Watch Who Caught It! 🛹🍕 | Snack Trouble* — ID `raODGP5d4VU` (https://youtu.be/raODGP5d4VU) • Đã gắn ảnh bìa `1080×1920` • **Lên lịch `2027-01-07T23:00:00Z` (`06:00 VN 08/01/2027`)**
- **EP016 (`the-runaway-ice-cream-cart`):** *He Kicked the Wheel Stopper on a Steep Hill... NO BRAKES! 🍦💨 | Snack Trouble* — ID `2A21lEPH58k` (https://youtu.be/2A21lEPH58k) • Đã gắn ảnh bìa `1080×1920` • **Lên lịch `2027-01-08T23:00:00Z` (`06:00 VN 09/01/2027`)**
- **EP017 (`the-midnight-fridge-raid`):** *He Snuck to the Fridge at 2 AM... Someone Was ALREADY Inside! 🥪🔦 | Snack Trouble* — ID `_e7vUP30eoo` (https://youtu.be/_e7vUP30eoo) • Đã gắn ảnh bìa `1080×1920` • **Lên lịch `2027-01-10T23:00:00Z` (`06:00 VN 11/01/2027`)**
- **3 tập còn chờ reset giới hạn upload 24h (`uploadLimitExceeded` — chạy tiếp `python batch_schedule.py`):**
  1. `the-conveyor-sushi-roulette` (dự kiến `2027-01-11T23:00:00Z`) — *He Stole Every Gold Sushi Plate... Until the WASABI Trap! 🍣🔥 | Snack Trouble*
  2. `the-giant-bubblegum-balloon` (dự kiến `2027-01-13T23:00:00Z`) — *He Chewed the WHOLE Pack of Turbo Bubblegum... Watch the Pigeon! 🫧🐦 | Snack Trouble*
  3. `the-pool-floatie-snack-island` (dự kiến `2027-01-14T23:00:00Z`) — *He Guarded His Nachos in the Middle of the Pool... Watch the Cat! 🏊‍♂️🌮 | Snack Trouble*

### Kênh 4 — Nấmm Music (`SangTacNhac/` & YouTube `@dunglun1998` & TikTok `@namm2306`) *(YouTube MV `16:9`: chu kỳ **1 video/tuần**, khung giờ **09:00 VN / `02:00 UTC`**)*
- **Ngày 1/30 làm nhạc AI — *Mình Về Nhà Thôi* (Chorus TikTok `9:16` & Full MV `16:9`):**
  - **TikTok (`@namm2306` / `Nấmm2306`):** `SangTacNhac/minh_ve_nha_thoi/Minh_Ve_Nha_Thoi_Chorus_TikTok_1080x1920.mp4` (`36,20s`, `1080×1920`, `30fps`, `17,3 MB`, 56-bar FFT spectrum + Anton 3-stage rolling karaoke + `SVN-Dancing Script` / `VNF Quicksand`) + ảnh bìa `Minh_Ve_Nha_Thoi_TikTok_Thumbnail_1080x1920.jpg` + nhãn *Nội dung do AI tạo* • **Đã lên lịch `2026-12-19 11:00 VN` (`GMT+7`)**.
  - **Bản Full Audio Master:** `SangTacNhac/minh_ve_nha_thoi/Minh_Ve_Nha_Thoi_Namm.mp3` (`04:22`, Suno Pro).
  - **YouTube Official Full MV Lyric `16:9` (`@dunglun1998`):** Video ID `xY6Y0LNir4k` (https://youtu.be/xY6Y0LNir4k) • `Minh_Ve_Nha_Thoi_Namm_Official_Lyric_Video_1080p.mp4` (`1920×1080`, `30fps`, `262,96s` / `7888f`, `132,1 MB`, `-15 LUFS`, `category=10`) + đã gắn ảnh bìa `1920×1080` (`Minh_Ve_Nha_Thoi_YouTube_Thumbnail_1080p.jpg`) • **Đã lên lịch `2026-12-24T02:00:00Z` (`09:00 VN 24/12`)**.
- **Ngày 2/30 làm nhạc AI — *Tết Về Nhà Đi Con* (Đoạn vàng 1 TikTok `9:16` & Full MV `16:9` nâng cấp):**
  - **TikTok (`@namm2306` / `Nấmm2306`):** `SangTacNhac/tet_ve_nha_di_con/Tet_Ve_Nha_Di_Con_TikTok_1080x1920.mp4` (`37,50s`, `1080×1920`, `30fps`, `18,2 MB`, 56-bar FFT spectrum + Anton 3-stage rolling karaoke + `SVN-Dancing Script` / `VNF Quicksand`) + ảnh bìa `Tet_Ve_Nha_Di_Con_TikTok_Thumbnail_1080x1920.jpg` + nhãn *Nội dung do AI tạo* + Caption Mẫu 2 • **Đã lên lịch `2026-12-20 10:00 VN` (`GMT+7`)**.
  - **YouTube Official Full MV Lyric `16:9` (`@dunglun1998` — Bản nâng cấp):** Video ID `95-hjNXfO10` (https://youtu.be/95-hjNXfO10) • `Tet_Ve_Nha_Di_Con_Namm_Official_Lyric_Video_1080p.mp4` (`1920×1080`, `30fps`, `264,40s` / `7932f`, `132,81 MB`, `-15.0 LUFS`, sạch watermark `Veo`, sửa câu `03:35`, `category=10`) + đã gắn ảnh bìa `1920×1080` (`Tet_Ve_Nha_Di_Con_YouTube_Thumbnail_1080p.jpg`) • **Đã lên lịch `2026-12-31T02:00:00Z` (`09:00 VN 31/12` — Giao thừa Dương lịch)**.
- **Ngày 3/30 làm nhạc AI — *Chẳng Cần Nói Chia Tay* (Bridge build-up → woah → Final Chorus TikTok `9:16` & Full MV `16:9`):**
  - **Bản Full Audio Master:** `SangTacNhac/tap_cach_quen_em/Chang_Can_Noi_Chia_Tay_Namm.mp3` (`03:53.20`, Remix/Cover Suno Pro).
  - **TikTok (`@namm2306` / `Nấmm2306`):** `SangTacNhac/tap_cach_quen_em/Chang_Can_Noi_Chia_Tay_TikTok_1080x1920.mp4` (`54,80s` / `1644f`, `1080×1920`, `30fps`, `20,46 MB`, `-15.0 LUFS`, tiêu đề 2 dòng 2 tông glow `SVN-Dancing Script` + `NẤMM` `VNF Quicksand` + 56-bar FFT spectrum + Anton 3-stage rolling karaoke 17 dòng, 0 lỗi decode) + ảnh bìa `Chang_Can_Noi_Chia_Tay_TikTok_Thumbnail_1080x1920.jpg` + nhãn *Nội dung do AI tạo* + Caption Mẫu 1 + Video ID `7720938140243889426` • **Đã lên lịch `2026-12-21 10:00 VN` (`GMT+7`)**.
  - **YouTube Official Full MV Lyric `16:9` (`@dunglun1998`):** Video ID `PonDLwdFleM` (https://youtu.be/PonDLwdFleM) • `Chang_Can_Noi_Chia_Tay_Namm_Official_Lyric_Video_1080p.mp4` (`1920×1080`, `30fps`, `233,20s` / `6996f`, `98,34 MB`, `-15.0 LUFS`, `category=10`) + đã gắn ảnh bìa `1920×1080` (`Chang_Can_Noi_Chia_Tay_YouTube_Thumbnail_1080p.jpg`) • **Đã lên lịch `2027-01-07T02:00:00Z` (`09:00 VN 07/01/2027`)**.
- **Ngày 4/30 làm nhạc AI — *Tạm Xa Là Bao Lâu* (Bridge → Drop Piano → Final Chorus TikTok `9:16`):**
  - **Bản Full Audio Master:** `SangTacNhac/loi_hua_tam_xa/Tam_Xa_La_Bao_Lau_Namm.mp3` (`04:34.03`, Cover Suno v6.1).
  - **TikTok (`@namm2306` / `Nấmm2306`):** `SangTacNhac/loi_hua_tam_xa/Tam_Xa_La_Bao_Lau_TikTok_1080x1920.mp4` (`61,00s` / `1830f`, `1080×1920`, `30fps`, `24,97 MB`, `-15.0 LUFS`, tiêu đề 2 dòng 2 tông glow `SVN-Dancing Script` + `NẤMM` `VNF Quicksand` + 56-bar FFT spectrum + Anton 3-stage rolling karaoke 16 dòng, 0 lỗi decode) + ảnh bìa `Tam_Xa_La_Bao_Lau_TikTok_Thumbnail_1080x1920.jpg` + nhãn *Nội dung do AI tạo* + Caption Mẫu 1 + Video ID `7721951734414773511` • **Đã lên lịch `2026-12-22 10:00 VN` (`GMT+7`)**.
- **Ngày 5/30 làm nhạc AI — *Chút Nắng Đầu Ngày* (Voice Nữ Afro-Pop — Pre-Drop → Chorus 1 TikTok `9:16`):**
  - **Bản Full Audio Master:** `SangTacNhac/bat_den_nhip_tim_em/Chut_Nang_Dau_Ngay_Namm.mp3` (`03:19.01`, Suno v6.1).
  - **TikTok (`@namm2306` / `Nấmm2306`):** `SangTacNhac/bat_den_nhip_tim_em/Chut_Nang_Dau_Ngay_TikTok_1080x1920.mp4` (`34,00s` / `1020f`, `1080×1920`, `30fps`, `19,16 MB`, `-15.0 LUFS`, đoạn `00:38.75 → 01:12.75`, tiêu đề 2 dòng 2 tông glow `SVN-Dancing Script` + `NẤMM` `VNF Quicksand` + 56-bar FFT spectrum + Anton 3-stage rolling karaoke 12 dòng, 0 lỗi decode) + ảnh bìa `Chut_Nang_Dau_Ngay_TikTok_Thumbnail_1080x1920.jpg` + nhãn *Nội dung do AI tạo* + Caption Mẫu 1 + Video ID `7722030971867909383` • **Đã lên lịch `2026-12-23 10:00 VN` (`GMT+7`)**.
- **Ngày 6/30 làm nhạc AI — *Anh Nợ Em Một Lời Xin Lỗi* (Modern Pop-R&B Ballad 2026 — Bridge → Drop Piano Final Chorus → 2 câu Outro TikTok `9:16`):**
  - **Bản Full Audio Master:** `SangTacNhac/che_do_may_bay/Anh_No_Em_Mot_Loi_Xin_Loi_Namm.mp3` (`04:17.35`, Suno v6.1).
  - **TikTok (`@namm2306` / `Nấmm2306`):** `SangTacNhac/che_do_may_bay/Anh_No_Em_Mot_Loi_Xin_Loi_TikTok_1080x1920.mp4` (`68,50s` / `2055f`, `1080×1920`, `30fps`, `26,25 MB`, `-15.0 LUFS`, đoạn `02:55.00 → 04:03.50`, tiêu đề 2 dòng 2 tông glow `SVN-Dancing Script` + `NẤMM` `VNF Quicksand` + **sóng nhạc mới Mẫu 3: 40-cột LED Dot-Matrix + Peak-Hold trọng lực** + Anton 3-stage rolling karaoke 16 dòng, 0 lỗi decode) + ảnh bìa đồng bộ `Anh_No_Em_Mot_Loi_Xin_Loi_TikTok_Thumbnail_1080x1920.jpg` + nhãn *Nội dung do AI tạo* + Caption Mẫu 1 + Video ID `7722390825774206216` • **Đã lên lịch `2026-12-24 10:00 VN` (`GMT+7`)**.
- **Ngày 7/30 làm nhạc AI — *Giam Anh Trong Mùa Mưa* (Lời Việt《跳楼机》— Pre-Chorus 2 → Break → Final Chorus Drop → Piano Outro TikTok `9:16`):**
  - **Bản Full Audio Master:** `SangTacNhac/giam_anh_trong_mua_mua/Giam_Anh_Trong_Mua_Mua_Namm.mp3` (`03:19.37`, Suno 114 BPM).
  - **TikTok (`@namm2306` / `Nấmm2306`):** `SangTacNhac/giam_anh_trong_mua_mua/Giam_Anh_Trong_Mua_Mua_TikTok_1080x1920.mp4` (`62,00s` / `1860f`, `1080×1920`, `30fps`, `24,71 MB`, `-15.0 LUFS`, đoạn `02:13.00 → 03:15.00`, ảnh nền Makoto Shinkai mưa hoàng hôn + hiệu ứng mưa rơi + 40-cột LED Dot-Matrix Peak-Hold + Anton 3-stage rolling karaoke 12 dòng, 0 lỗi decode) + ảnh bìa đồng bộ `Giam_Anh_Trong_Mua_Mua_TikTok_Thumbnail_1080x1920.jpg` + nhãn *Nội dung do AI tạo* + Caption Mẫu 1 + Video ID `7723037061699161362` • **Đã lên lịch `2026-12-25 10:00 VN` (`GMT+7`)**.
- **Thư mục gom thành phẩm dễ xem:** `SangTacNhac/Thanh_Pham_Hoan_Thien/` (`TikTok_9x16/`, `YouTube_16x9/`, `Audio_Master_MP3/`, `README_DANH_SACH.md`).

### Kênh 5 — Bình Luận Nhanh (`Short-Remix-Lab/`, Channel ID `UCl1TS7aoY-SQnM0LSlDMJwA`) *(Shorts bình luận tiếng Việt, chu kỳ **2 ngày đăng – nghỉ 1 ngày**, khung giờ **19:00 VN / `12:00 UTC`**)*
- **Đã xóa video cũ:** `zxTOBDcV2jc` (*Zombie Outbreak: 7 Days to Build a Bunker*, `private`) đã xóa sạch khỏi kênh.
- **Short 1 (`yt_rb3N-HIODGM`):** *IShowSpeed Chính Thức Chốt Tour Châu Á — Có Tên Việt Nam! 🇻🇳🔥 #Shorts* — ID `UrT9wUapwLw` (https://youtu.be/UrT9wUapwLw) • `1080×1920`, `45,20s`, `18,50 MB` + đã gắn ảnh bìa `Thumbnail_YT.jpg` (`qhd: 2560×1440`) • **Đã lên lịch `2026-12-23T12:00:00Z` (`19:00 VN 23/12`)**.
- **Short 2 (`speed_billionaire`):** *IShowSpeed Ngồi Cạnh Tỷ Phú Hà Du Quân Mà Không Hề Hay Biết! 😱💰 #Shorts* — ID `pKks30AZtzc` (https://youtu.be/pKks30AZtzc) • `1080×1920`, `48,20s`, `31,05 MB` + đã gắn ảnh bìa `Thumbnail_YT.jpg` (`qhd: 2560×1440`) • **Đã lên lịch `2026-12-24T12:00:00Z` (`19:00 VN 24/12`)**.
- *(Ngày 3 — `25/12/2026`: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **Short 3 (`yt_FLp7zBsNtaY`):** *Thử Thách Đấu Trường Bóng Đỏ 2,5 Tỷ Của MrBeast Và Cái Kết Vỡ Òa #shorts* — ID `dWu9e0MD31o` (https://youtu.be/dWu9e0MD31o) • `1080×1920`, `30fps`, `42,80s` (`1284f`), `36,05 MB`, `-14.5 LUFS` + đã gắn ảnh bìa `Thumbnail_YT.jpg` • **Đã lên lịch `2026-12-26T12:00:00Z` (`19:00 VN 26/12`)**.
- **Short 4 (`yt_iitET2IZ0rE`):** *IShowSpeed Lần Đầu Đấu Trường Wipeout 2,5 Tỷ Với MrBeast Và KSI #shorts* — ID `DK3dkbdrJMg` (https://youtu.be/DK3dkbdrJMg) • `1080×1920`, `30fps`, `48,60s` (`1458f`), `42,29 MB`, `-15.1 LUFS` + đã gắn ảnh bìa `Thumbnail_YT.jpg` • **Đã lên lịch `2026-12-27T12:00:00Z` (`19:00 VN 27/12`)**.
- *(Ngày 6 — `28/12/2026`: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
- **Short 5 (`yt_yhB3BgJyGl8`):** *Sinh Tồn 7 Ngày Trên Bè Gỗ Giữa Đại Dương Bão Táp Cùng MrBeast #shorts* — ID `U49dM91z04c` (https://youtu.be/U49dM91z04c) • `1080×1920`, `30fps`, `43,90s` (`1317f`), `36,38 MB`, `-15.3 LUFS` + đã gắn ảnh bìa `Thumbnail_YT.jpg` • **Đã lên lịch `2026-12-29T12:00:00Z` (`19:00 VN 29/12`)**.
- **Short 6 (`yt_ndAQfTzlVjc`):** *Sinh Tồn 7 Ngày Mắc Kẹt Dưới Hang Sâu 5KM Và Kỳ Quan Phát Sáng #shorts* — ID `kQVda20L65Y` (https://youtu.be/kQVda20L65Y) • `1080×1920`, `30fps`, `46,20s` (`1386f`), `34,87 MB`, `-15.0 LUFS` + đã gắn ảnh bìa `Thumbnail_YT.jpg` • **Đã lên lịch `2026-12-30T12:00:00Z` (`19:00 VN 30/12`)**.
- *(Ngày 9 — `31/12/2026`: **Nghỉ 1 ngày** theo chu kỳ 2 ngày đăng – nghỉ 1 ngày)*
