# QC Report — The Fishing Dock Lunch Tug

- **Slug:** `the-fishing-dock-lunch-tug`
- **Status:** PASS
- **Duration:** `32.000000 s` (`768` frames @ `24/1` fps)
- **Resolution:** `1440 × 2560` (9:16 vertical)
- **Codecs:** Video `h264`, Audio `aac` (`48000 Hz`, stereo, 2 channels)
- **Full-Decode Integrity Check:** `ffmpeg -v error -xerror -i Snack-Trouble-The-Fishing-Dock-Lunch-Tug-Final.mp4 -f null -` -> `0` errors
- **Loudness (`ebur128`):** Integrated `-14.9 LUFS`, LRA `6.5 LU`, True Peak `-3.8 dBFS`
- **Render Performance (Windows CPU OpenMP 8 threads):**
  - Full Mix 2K: `86.8s` (`8.84 fps`)
  - SFX-Only 2K: `85.8s` (`8.95 fps`)
- **Visual & Story Checks:**
  - Elevated ocean fishing pier deck (`z = 0.24f`) clears `waterLevel = -0.02f`; shortened front dock pilings never block Bruno or Jax.
  - Fishing rod bends forward out over the ocean harbor water (`fishing_rod_prop`) toward animated splash lure.
  - Giant orange salmon, soggy green boot, and escaping belly-sliding penguin with Bruno's burger read clearly.
  - Zero episode numbers in video, thumbnail (`PULL HARDER!`), or English metadata.
