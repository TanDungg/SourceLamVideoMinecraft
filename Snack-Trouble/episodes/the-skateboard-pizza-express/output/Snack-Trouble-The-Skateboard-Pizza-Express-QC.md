# QC Report — The Skateboard Pizza Express

- **Slug:** `the-skateboard-pizza-express`
- **Status:** PASS
- **Duration:** `32.000000 s` (`768` frames @ `24/1` fps)
- **Resolution:** `1440 × 2560` (9:16 vertical)
- **Codecs:** Video `h264`, Audio `aac` (`48000 Hz`, stereo, 2 channels)
- **Full-Decode Integrity Check:** `ffmpeg -v error -xerror -i Snack-Trouble-The-Skateboard-Pizza-Express-Final.mp4 -f null -` -> `0` errors
- **Loudness (`ebur128`):** Integrated `-14.9 LUFS`, LRA `9.3 LU`, True Peak `-3.6 dBFS`
- **Render Performance (Windows CPU OpenMP 8 threads):**
  - Full Mix 2K: `76.4s` (`10.05 fps`)
  - SFX-Only 2K: `70.0s` (`10.96 fps`)
- **Visual & Story Checks:**
  - Sunset skatepark quarter-ramp launch frames Jax's full body, airborne skateboard, and flying pepperoni pizza box clearly.
  - Soft neon `foam_pit_prop` landing and Maya catching/opening the pizza box upright (`21.45..32.0s`) read crisply with Chef Marco unobstructed on the right.
  - Zero episode numbers in video, thumbnail (`MY PIZZA!`), or English metadata.
