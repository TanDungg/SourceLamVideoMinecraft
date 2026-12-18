# Pip & An • Bộ dựng phim 3D cho Antigravity

## Bắt đầu trên Windows 64 bit

Giải nén toàn bộ thư mục vào ổ SSD, chẳng hạn D:\Pip-An-Studio. Mở thư mục trong Antigravity. Dán yêu cầu sau.

> Đọc README.md và AGENTS.md. Kiểm tra Python, g++ hỗ trợ OpenMP và FFmpeg. Báo tôi nếu thiếu công cụ. Chạy thử rain và boot ở 720p, kiểm tra hình và tiếng, rồi đọc output/results.txt để đề xuất cấu hình. Chưa đăng YouTube.

Có thể nhấp đúp test.cmd để ghi thông tin máy vào output/hardware.txt và thử dựng 3 giây phim mưa. Nếu thiếu công cụ, bước đọc cấu hình vẫn có thể chạy. Tập lệnh không cài phần mềm và không gửi dữ liệu đi.

## Chuẩn bị nếu máy chưa có công cụ

- Python 3.10 trở lên, dùng lệnh python hoặc py -3.
- GNU g++ 64-bit có OpenMP. Có thể dùng MSYS2 UCRT64. Trong cửa sổ UCRT64 chạy `pacman -S --needed mingw-w64-ucrt-x86_64-gcc`. Thêm thư mục chứa g++.exe, thường là C:\msys64\ucrt64\bin, vào PATH người dùng.
- FFmpeg có libx264, AAC, loudnorm và ffprobe. Thêm thư mục bin chứa ffmpeg.exe và ffprobe.exe vào PATH. Mở lại Antigravity sau khi sửa PATH.
- Kiểm tra bằng `python --version`, `g++ --version`, `ffmpeg -version`, `ffprobe -version`. Nếu chỉ có py, thay python bằng py -3.

## Lệnh chạy tại thư mục dự án

```
python studio.py rain
python studio.py boot
python studio.py rain --width 1080 --threads 3
python studio.py rain --full --width 1080 --threads 3
python studio.py rain --full --width 1440 --threads 3 --sfx
python studio.py boot --full --width 1440 --threads 3
```

Mỗi lần chạy ghi MP4 mới vào output. Mặc định dựng 72 khung hình, 24 fps, khổ dọc 720 × 1280. rain trích giây 22–25, boot trích giây 11–14. Bỏ --sfx để dùng cả nhạc và hiệu ứng. Chỉ phim mưa có bản tách hiệu ứng.

Thời gian đo gồm dựng và mã hóa, không gồm biên dịch. Để ước tính sơ bộ lấy thời gian thử nhân 14 cho phim mưa hoặc 9,17 cho phim ủng ở cùng độ phân giải và số luồng. Riêng phim ủng bản đầy đủ 1440 dùng lấy mẫu cao hơn nên cần đo trực tiếp. Cảnh ngoài trời, nước và mưa có chi phí khác nhau. Nếu thiếu RAM, thử --threads 1 và --width 540. Dùng Ctrl+C để dừng, video đang ghi có thể chưa hoàn chỉnh.

## Phạm vi

Đây là hai phim có cảnh và động tác viết bằng C++, xuất trực tiếp sang FFmpeg. Máy dùng CPU và RAM, chưa triển khai CUDA hay NVENC. Có thể sửa cảnh bằng Antigravity. Để tạo tập mới cần viết hành động và bố cục mới, làm âm thanh, kiểm tra rồi xuất. Không bao gồm đăng tự động, tài khoản, khóa truy cập hoặc tính năng tự tạo phim từ một câu lệnh.

- boot.cpp dựng Chiếc ủng đỏ, 660 khung, 27,5 giây.
- opening.cpp dựng 420 khung đầu của Chiếc ô đỏ. Phần tiếp theo dùng rain.cpp từ khung 420 đến hết khung 1007, tổng 42 giây.
- mix.wav, longmix.wav và longfx.wav là các bản âm thanh sẵn dùng. Chỉ cần NumPy và SciPy khi tạo lại nhạc. Trong thư mục audio-source chạy python music.py và python score.py rồi kiểm tra WAV mới trước khi thay file tương ứng ở thư mục gốc.
- Kết quả có thể khác nhẹ về màu, mức tiếng và nén so với bản đã đăng lịch. Đã thử chạy mã trên Linux. Cần kiểm tra trên Windows của bạn.
