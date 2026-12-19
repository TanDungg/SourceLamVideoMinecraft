# Pip & An + Góc Phố Kỳ Lạ + Snack Trouble — Hệ thống Sản xuất Hoạt hình 3D Micro-Voxel Tự động

Kho mã nguồn hoàn chỉnh để biên dịch, render hoạt hình 3D Micro-Voxel chuẩn **9:16 dọc (24fps)**, tổng hợp giọng đọc tiếng Việt & tiếng Anh, đồng bộ khẩu hình, phối nhạc/SFX tách kênh, kiểm định QA và tự động quản lý đăng/lên lịch cho **3 kênh YouTube + Fanpage Facebook**:

| Kênh | Handle / Nền tảng | Phong cách & đặc trưng | Kho tập hiện có |
| :--- | :--- | :--- | :--- |
| **Kênh 1 — Pip & An** | YouTube `@pipandan` | Hoạt hình 3D Micro-Voxel **không lời thoại**, chữa lành, 42 giây, 2K 24fps, ảnh bìa Micro-Voxel không chữ | `EP001 → EP015` *(gốc `boot.cpp`, `opening.cpp`, `rain.cpp` + `EP003–EP015`)* |
| **Kênh 2 — Góc Phố Kỳ Lạ** | YouTube `@gocphokylavn` & Facebook Page **Góc Phố Kỳ Lạ** | Kể chuyện kỳ lạ + **Plot Twist chữa lành**, giọng Nam offline **Piper (`minhquang.onnx`)**, phụ đề phông **Anton**, nhạc/SFX tách kênh, ảnh bìa 3D Pixar có chữ vòm tiếng Việt | `EP001 → EP020` |
| **Kênh 3 — Snack Trouble** | YouTube `@snacktrouble2026` | Hoạt hình hài 3D Voxel tiếng Anh, 32 giây, 4 giọng `edge-tts` (*Jax, Bruno, Maya, Marco*) đồng bộ khẩu hình `voice_envelope.h`, ảnh bìa chữ 3D Impact | `20 tập` trong `Snack-Trouble/episodes/` *(7 tập đã hẹn lịch + 13 tập sẵn sàng đăng)* |

> **Lưu ý về dung lượng & bảo mật trên Git:**
> Kho Git này chỉ lưu **mã nguồn (`.cpp`, `.py`), kịch bản/phụ đề (`.ass`, `.json`, `.txt`), phông chữ (`.ttf`), ảnh bìa (`Thumbnail_YT.jpg`) và bộ nhận diện kênh**.
> Toàn bộ file nặng (`.mp4`, `.wav`, `.exe`, `minhquang.onnx`) và thư mục khóa bảo mật **`secrets/`** đều được chặn trong `.gitignore` — bạn sẽ tái tạo hoặc chép riêng theo hướng dẫn bên dưới khi chuyển sang máy tính khác.

---

## 1. Cấu trúc thư mục dự án

```text
SourceLamVideoMinecraft/
├── README.md                 # Tài liệu này (hướng dẫn cài đặt & chạy ở máy khác)
├── STUDIO_MANAGER.md         # Sổ theo dõi toàn bộ danh sách tập, Video ID & lịch đăng
├── requirements.txt          # Danh sách thư viện Python cần cài
├── youtube_manager.py        # CLI quản lý 2 kênh YouTube (status, analytics, upload, set-thumbnail, comments)
├── facebook_manager.py       # CLI quản lý Fanpage Facebook Reels
├── tools/                    # Bộ công cụ di động chạy được trên mọi máy
│   ├── download_voice.py     # Tải model giọng đọc Nam offline minhquang.onnx (60.6 MB)
│   ├── gen_gocpho_ep009_015.py   # Tái tạo voice/subtitles/bgm/sfx/mix_full cho Góc Phố EP009–EP015
│   ├── gen_gocpho_ep016_020.py   # Tái tạo voice/subtitles/bgm/sfx/mix_full cho Góc Phố EP016–EP020
│   ├── gen_pipan_ep005_010.py    # Tái tạo bgm/sfx/mix cho Pip & An EP005–EP010
│   ├── gen_pipan_ep011_015.py    # Tái tạo bgm/sfx/mix cho Pip & An EP011–EP015
│   ├── make_keyframes.py         # Xuất bảng 12 khung hình kiểm duyệt (Góc Phố Kỳ Lạ)
│   ├── make_pipan_keyframes.py   # Xuất bảng 12 khung hình kiểm duyệt (Pip & An)
│   ├── qa_gocpho.py              # Kiểm định QA tự động 2K + phụ đề cho Góc Phố Kỳ Lạ
│   └── qa_pipan.py               # Kiểm định QA tự động 2K cho Pip & An
├── Pip-An-Studio/            # Kênh 1 (giữ nguyên bộ gốc boot.cpp, opening.cpp, rain.cpp, studio.py)
│   ├── audio-source/         # Bộ tổng hợp nhạc gốc
│   └── EP003/ .. EP015/      # Mã nguồn C++, build_ep0XX.py, Thumbnail_YT.jpg, metadata từng tập
├── Goc-Pho-Ky-La/            # Kênh 2
│   ├── fonts/                # Đã đóng gói sẵn Anton-Regular.ttf & PaytoneOne-Regular.ttf
│   ├── voices/               # Đã có sẵn config.json (chạy download_voice.py để tải minhquang.onnx)
│   ├── Avatar.png, Banner.png, Banner_FB.png
│   └── EP001/ .. EP020/      # Mã nguồn C++, build_ep0XX.py, subtitles.ass, timeline.json, Thumbnail_YT.jpg...
├── Snack-Trouble/            # Kênh 3
│   ├── engine/ & assets/     # Engine C++ voxel_core.hpp, nhân vật, đạo cụ & bối cảnh dùng chung
│   ├── sfx/                  # Thư viện 12 file hiệu ứng âm thanh gốc đóng gói nội bộ
│   ├── tools/                # ep_audio_lib.py (edge-tts + lip-sync envelope) & make_thumb.py
│   ├── studio.py             # CLI tự động build audio -> compile C++ -> render MP4 9:16
│   └── episodes/             # 20 tập (scene.cpp, audio.py, output/publish.json & Thumbnail)
└── secrets/                  # (KHÔNG nằm trên Git — tạo mới hoặc chép thủ công từ máy cũ)
    ├── client_secret.json
    ├── client_secret_snack_trouble.json
    ├── token_pip_an.json
    ├── token_goc_pho.json
    ├── token_snack_trouble.json
    └── facebook_config.json
```

---

## 2. Hướng dẫn cài đặt & làm việc trên máy tính khác (từ con số 0)

### Bước 1: Clone mã nguồn về máy mới
```powershell
git clone https://github.com/TanDungg/SourceLamVideoMinecraft.git
cd SourceLamVideoMinecraft
```

### Bước 2: Cài đặt công cụ hệ thống (Python, MinGW `g++`, FFmpeg)

#### Trên Windows 10 / 11 (khuyến nghị chạy PowerShell):
```powershell
# 1. Cài Python 3.11
winget install -e --id Python.Python.3.11

# 2. Cài MinGW-w64 (g++ hỗ trợ OpenMP -fopenmp để render 3D C++ đa nhân)
winget install -e --id BrechtSanders.WinLibs.POSIX.UCRT

# 3. Cài FFmpeg bản đầy đủ (có libass để đốt phụ đề .ass + phông Anton)
winget install -e --id Gyan.FFmpeg
```
> Sau khi cài xong, **đóng và mở lại PowerShell mới** rồi kiểm tra cả 3 lệnh hoạt động:
```powershell
python --version
g++ --version
ffmpeg -version
```

#### Trên Linux (Ubuntu / Debian):
```bash
sudo apt update
sudo apt install -y python3 python3-pip python3-venv g++ ffmpeg libass-dev
```

#### Trên macOS (Homebrew):
```bash
brew install python@3.11 gcc ffmpeg
```
*(Trên macOS, nếu dùng `g++-14` thay vì Apple Clang để hỗ trợ `-fopenmp`, hãy alias hoặc chỉ định đúng binary `g++` từ Homebrew.)*

---

### Bước 3: Cài thư viện Python
Khuyến nghị dùng môi trường ảo (hoặc cài trực tiếp bằng `pip`):
```powershell
python -m pip install --upgrade pip
pip install -r requirements.txt
```

---

### Bước 4: Tải model giọng đọc tiếng Việt offline (`minhquang.onnx`)
Chạy duy nhất 1 lệnh từ thư mục gốc dự án để tải model giọng Nam Piper (~60,6 MB) vào đúng `Goc-Pho-Ky-La/voices/minhquang.onnx`:
```powershell
python tools/download_voice.py
```

---

### Bước 5: Chuyển quyền kết nối YouTube & Facebook (`secrets/`) sang máy mới
Do `secrets/` không bao giờ được đẩy lên GitHub, bạn có **2 cách**:

- **Cách A — Nhanh nhất (Khuyến nghị):** Copy nguyên thư mục `secrets/` từ máy cũ (qua USB hoặc Google Drive cá nhân, *tuyệt đối không gửi công khai*) đặt vào đúng thư mục gốc `SourceLamVideoMinecraft/secrets/`. Xong kiểm tra ngay:
  ```powershell
  python youtube_manager.py status --channel all
  ```
- **Cách B — Cấp quyền mới hoàn toàn trên máy mới:**
  1. Tạo thư mục `secrets/` và đặt file `client_secret.json` (tải từ Google Cloud Console → OAuth Desktop Client) vào đó.
  2. Chạy đăng nhập lần lượt cho 2 kênh (trình duyệt sẽ tự mở để bạn chọn đúng kênh):
     ```powershell
     python youtube_manager.py auth --channel pip_an
     python youtube_manager.py auth --channel goc_pho
     ```
  3. *(Tùy chọn Facebook)*: Thiết lập lại Page token bằng `python facebook_manager.py --help`.

---

## 3. Quy trình tái tạo âm thanh & render video 2K ở máy mới

Vì file `.wav` và `.mp4` không lưu trên Git, mỗi khi bạn muốn xuất lại video của một tập có sẵn trên máy mới, chỉ cần chạy **2 bước**: **(1) Tạo lại âm thanh `.wav`** → **(2) Render video 2K `.mp4`**.

### A. Kênh 1 — **Pip & An** (`42s`, `1440×2560`, 24fps, không lời thoại)

1. **Tái tạo nhạc nền & hiệu ứng (`bgm.wav`, `sfx.wav`, `mix.wav`):**
   - Với `EP003`, `EP004`:
     ```powershell
     python Pip-An-Studio/EP003/ep003_audio.py
     python Pip-An-Studio/EP004/ep004_audio.py
     ```
   - Với `EP005 → EP010`:
     ```powershell
     python tools/gen_pipan_ep005_010.py
     ```
   - Với `EP011 → EP015`:
     ```powershell
     python tools/gen_pipan_ep011_015.py
     ```

2. **Kiểm tra nhanh 12 khung hình (tùy chọn, ~3 giây):**
   ```powershell
   python tools/make_pipan_keyframes.py EP015
   # Ảnh xem trước lưu tại: tmp_previews/pipan_ep015_keyframes.jpg
   ```

3. **Render video chuẩn 2K (`1440×2560`):**
   *(Chỉnh `--threads` theo số luồng CPU máy mới, ví dụ `8`, `12` hoặc `16`)*
   ```powershell
   python Pip-An-Studio/EP015/build_ep015.py --width 1440 --threads 12
   ```

4. **Chạy kiểm định QA tự động:**
   ```powershell
   python tools/qa_pipan.py EP015
   ```

---

### B. Kênh 2 — **Góc Phố Kỳ Lạ** (Giọng Nam offline + phụ đề Anton + `1440×2560`)

1. **Tái tạo giọng đọc Piper, phụ đề `.ass`, nhạc nền & SFX (`voice.wav`, `bgm.wav`, `sfx.wav`, `mix_full.wav`):**
   - Với `EP001 → EP008` (chạy từng cặp `voice` rồi `music` trong thư mục tập):
     ```powershell
     python Goc-Pho-Ky-La/EP008/ep008_voice.py
     python Goc-Pho-Ky-La/EP008/ep008_music.py
     ```
   - Với `EP009 → EP015`:
     ```powershell
     python tools/gen_gocpho_ep009_015.py
     ```
   - Với `EP016 → EP020`:
     ```powershell
     python tools/gen_gocpho_ep016_020.py
     ```

2. **Kiểm tra nhanh 12 khung hình (tùy chọn, ~4 giây):**
   ```powershell
   python tools/make_keyframes.py EP020
   # Ảnh xem trước lưu tại: tmp_previews/gocpho_ep020_keyframes.jpg
   ```

3. **Render video chuẩn 2K có đốt phụ đề Anton (`1440×2560`):**
   ```powershell
   python Goc-Pho-Ky-La/EP020/build_ep020.py --width 1440 --threads 12
   ```

4. **Chạy kiểm định QA tự động (kiểm tra độ phân giải, số khung hình, âm thanh AAC 48kHz, ảnh bìa & xuất dải kiểm tra phụ đề):**
   ```powershell
   python tools/qa_gocpho.py EP016 EP017 EP018 EP019 EP020
   ```

---

### C. Kênh 3 — **Snack Trouble** (`32s`, 24fps, 4 giọng tiếng Anh `edge-tts` + đồng bộ khẩu hình)

1. **Tự động tổng hợp thoại `edge-tts`, khẩu hình `voice_envelope.h`, biên dịch `scene.cpp` & render video hoàn chỉnh bằng 1 lệnh duy nhất:**
   ```powershell
   python Snack-Trouble/studio.py the-campground-marshmallow-catapult --width 1080 --threads 12 --full --out Snack-Trouble-The-Campground-Marshmallow-Catapult-Final.mp4
   ```
2. **Tạo ảnh bìa chữ 3D Impact `1080×1920` từ khung hình cao trào:**
   ```powershell
   python Snack-Trouble/tools/make_thumb.py `
     "Snack-Trouble/episodes/the-campground-marshmallow-catapult/output/Snack-Trouble-The-Campground-Marshmallow-Catapult-Final.mp4" `
     18.5 `
     "Snack-Trouble/episodes/the-campground-marshmallow-catapult/output/Snack-Trouble-The-Campground-Marshmallow-Catapult-Thumbnail.jpg" `
     "MARSHMALLOW" "CATAPULT?!"
   ```
3. **Đăng & hẹn lịch tự động lên kênh `@snacktrouble2026`:**
   ```powershell
   python youtube_manager.py upload-snack --slug the-campground-marshmallow-catapult --publish-at 2026-12-27T23:00:00Z
   ```

---

## 4. Đăng bài, gắn ảnh bìa & hẹn lịch tự động

Toàn bộ lịch và metadata từng tập đã lưu sẵn trong `description_yt.txt`, `caption_fb.txt`, `upload_info.txt` của mỗi tập và tổng hợp trong `STUDIO_MANAGER.md`.

```powershell
# Xem tình trạng cả 2 kênh YouTube
python youtube_manager.py status --channel all

# Đăng & hẹn lịch 1 video 2K kèm ảnh bìa lên YouTube Shorts
python youtube_manager.py upload `
  --channel goc_pho `
  --video "Goc-Pho-Ky-La/EP009/EP009-1440p.mp4" `
  --title "Ở góc phố này, chiếc ô màu đỏ luôn tự bật mở mỗi khi trời đổ mưa... ☂️🐶" `
  --description-file "Goc-Pho-Ky-La/EP009/description_yt.txt" `
  --tags "Góc Phố Kỳ Lạ,Ở góc phố này,hoạt hình 3D,plot twist,chữa lành,Shorts" `
  --thumbnail "Goc-Pho-Ky-La/EP009/Thumbnail_YT.jpg" `
  --publish-at "2026-12-29T12:30:00Z"

# Gắn bổ sung ảnh bìa cho video đã tải lên
python youtube_manager.py set-thumbnail `
  --channel goc_pho `
  --video-id "<VIDEO_ID>" `
  --thumbnail "Goc-Pho-Ky-La/EP009/Thumbnail_YT.jpg"
```

---

## 5. Quy chuẩn sản xuất tập mới (dành cho bạn hoặc AI Agent trên máy mới)

Khi bạn mở kho này bằng **Antigravity / AI Coding Agent** ở bất kỳ máy tính nào khác để sản xuất tiếp **`EP016+` (Pip & An)** hoặc **`EP021+` (Góc Phố Kỳ Lạ)**, chỉ cần nhắn agent đọc `README.md` và `STUDIO_MANAGER.md`. Các quy chuẩn bắt buộc cần giữ nguyên:

1. **Biên dịch C++ trên Windows MinGW:** Luôn dùng đúng cờ:
   ```text
   g++ -std=gnu++17 -w -O3 -ffast-math -fopenmp <src.cpp> -o <out.exe>
   ```
   **Tuyệt đối KHÔNG thêm `-march=native`** vì một số bản MinGW-w64 trên Windows gặp lỗi assembler với tập lệnh AVX.
2. **Mỗi tập chỉ xuất duy nhất 1 bản master 2K (`1440×2560`, 24fps, H.264 BT.709, AAC 48kHz, `-15 LUFS`)**, tránh tốn ổ cứng.
3. **Luôn kiểm duyệt bảng 12 khung hình (`tools/make_keyframes.py` hoặc `tools/make_pipan_keyframes.py`) TRƯỚC khi render 2K** để chỉnh bố cục, ánh sáng, bloom và góc máy ngay trong vài giây.
4. **Đồng bộ nhận diện 2 kênh:**
   - **Pip & An:** 42,0 giây (`1008` frames), không lời thoại, giữ nguyên tạo hình Micro-Voxel đồng bộ cho toàn bộ nhân vật & động vật, ảnh bìa `1080×1920` Micro-Voxel **không chữ**, giữ nguyên các file gốc `Pip-An-Studio/boot.cpp`, `opening.cpp`, `rain.cpp`, `studio.py`, `audio-source/*.py`.
   - **Góc Phố Kỳ Lạ:** 10 nhịp kể chuyện (~60–70 giây) đồng bộ chặt theo `timeline.json` của giọng Nam offline `minhquang.onnx`, phụ đề phông **Anton**, nhân vật dẫn chuyện áo hoodie xanh ngọc + khăn len vàng + đèn lồng đồng phát sáng, ảnh bìa 3D Pixar `1080×1920` có tiêu đề vòm tiếng Việt chuẩn dấu 100%.
5. **Chu kỳ đăng mặc định:** **2 ngày đăng – nghỉ 1 ngày** (`19:30 VN` = `12:30 UTC` cho Góc Phố Kỳ Lạ; `18:00 UTC` = `01:00 VN` cho Pip & An). Luôn cập nhật trạng thái vào `STUDIO_MANAGER.md`.
