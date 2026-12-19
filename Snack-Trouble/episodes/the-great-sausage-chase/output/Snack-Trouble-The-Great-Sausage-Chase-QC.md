# QC Report — The Great Sausage Chase

- **Slug:** `the-great-sausage-chase`
- **Status:** PASS
- **Duration:** `32.000000 s` (`768` frames @ `24/1` fps)
- **Resolution:** `1440 × 2560` (9:16 vertical)
- **Codecs:** Video `h264`, Audio `aac` (`48000 Hz`, stereo, 2 channels)
- **Full-Decode Integrity Check:** `ffmpeg -v error -xerror -i Snack-Trouble-The-Great-Sausage-Chase-Final.mp4 -f null -` -> `0` errors
- **Loudness (`ebur128`):** Integrated `-14.8 LUFS`, LRA `5.3 LU`, True Peak `-2.2 dBFS`
- **Render Performance (Windows CPU OpenMP 8 threads):**
  - Full Mix 2K: `62.7s` (`12.24 fps`)
  - SFX-Only 2K: `64.4s` (`11.93 fps`)
- **Visual & Story Checks:**
  - Butcher stall counter sausages clearly visible in opening (`0..3.6s`) before Mochi snatches them.
  - Bridge arch traversal (`z >= 0.06f`), water splash droplets at `11.70s`, and river reflections render without Z-fighting.
  - Twist reveal separates Mochi, leftover sausages, and hungry stray puppy cleanly (`16.0..27.6s`).
  - Zero episode numbers in video, thumbnail (`CATCH HIM!`), or English metadata.
