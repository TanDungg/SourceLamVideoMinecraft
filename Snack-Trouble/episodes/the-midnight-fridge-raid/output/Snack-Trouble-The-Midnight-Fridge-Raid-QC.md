# QC Report — The Midnight Fridge Raid

- **Slug:** `the-midnight-fridge-raid`
- **Status:** PASS
- **Duration:** `32.000000 s` (`768` frames @ `24/1` fps)
- **Resolution:** `1440 × 2560` (9:16 vertical)
- **Codecs:** Video `h264`, Audio `aac` (`48000 Hz`, stereo, 2 channels)
- **Full-Decode Integrity Check:** `ffmpeg -v error -xerror -i Snack-Trouble-The-Midnight-Fridge-Raid-Final.mp4 -f null -` -> `0` errors
- **Loudness (`ebur128`):** Integrated `-15.1 LUFS`, LRA `4.8 LU`, True Peak `-4.1 dBFS`
- **Render Performance (Windows CPU OpenMP 8 threads):**
  - Full Mix 2K: `75.2s` (`10.22 fps`)
  - SFX-Only 2K: `75.7s` (`10.15 fps`)
- **Visual & Story Checks:**
  - Dark 2 AM moonlit kitchen, glowing green night-vision goggles, and three squeaky yellow floor ducks read crisply.
  - Opening refrigerator door casts warm golden interior glow revealing Bruno already inside holding the midnight sandwich cleanly unobstructed.
  - Kitchen light switch snap (`21.80s`) and Chef Marco catching sleepwalking Jax transition smoothly.
  - Zero episode numbers in video, thumbnail (`DON'T SQUEAK!`), or English metadata.
