# QC Report — Don't Drop the Wedding Cake

- **Slug:** `dont-drop-the-wedding-cake`
- **Status:** PASS
- **Duration:** `32.000000 s` (`768` frames @ `24/1` fps)
- **Resolution:** `1440 × 2560` (9:16 vertical)
- **Codecs:** Video `h264`, Audio `aac` (`48000 Hz`, stereo, 2 channels)
- **Full-Decode Integrity Check:** `ffmpeg -v error -xerror -i Snack-Trouble-Dont-Drop-The-Wedding-Cake-Final.mp4 -f null -` -> `0` errors
- **Loudness (`ebur128`):** Integrated `-15.0 LUFS`, LRA `4.8 LU`, True Peak `-2.3 dBFS`
- **Render Performance (Windows CPU OpenMP 8 threads):**
  - Full Mix 2K: `81.3s` (`9.44 fps`)
  - SFX-Only 2K: `99.4s` (`7.72 fps`)
- **Visual & Story Checks:**
  - Widened teamwork spacing keeps the 3-tier wedding cake unobstructed while hopping the rolling beach ball and dodging the crab in the puddle.
  - Wedding arch columns placed cleanly behind banquet table (`y = +0.75f`) so reception & final high-five cake-launch onto Chef Marco's hat stay completely clear.
  - Zero episode numbers in video, thumbnail (`DON'T DROP IT!`), or English metadata.
