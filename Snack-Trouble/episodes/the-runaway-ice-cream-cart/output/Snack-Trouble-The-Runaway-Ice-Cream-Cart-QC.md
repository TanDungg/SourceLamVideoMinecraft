# QC Report — The Runaway Ice Cream Cart

- **Slug:** `the-runaway-ice-cream-cart`
- **Status:** PASS
- **Duration:** `32.000000 s` (`768` frames @ `24/1` fps)
- **Resolution:** `1440 × 2560` (9:16 vertical)
- **Codecs:** Video `h264`, Audio `aac` (`48000 Hz`, stereo, 2 channels)
- **Full-Decode Integrity Check:** `ffmpeg -v error -xerror -i Snack-Trouble-The-Runaway-Ice-Cream-Cart-Final.mp4 -f null -` -> `0` errors
- **Loudness (`ebur128`):** Integrated `-15.0 LUFS`, LRA `4.2 LU`, True Peak `-1.5 dBFS`
- **Render Performance (Windows CPU OpenMP 8 threads):**
  - Full Mix 2K: `65.1s` (`11.80 fps`)
  - SFX-Only 2K: `71.0s` (`10.82 fps`)
- **Visual & Story Checks:**
  - Steep downhill cobblestone ramp (`downhillZ`), kicked yellow wheel chock, and diagonal downhill tracking shot read dynamically.
  - Bottom speed bump launches three flavored popsicles cleanly to Bruno, Maya, and Mochi at the café plaza while Jax lands head-first in the shaved-ice cart.
  - Zero episode numbers in video, thumbnail (`NO BRAKES!`), or English metadata.
