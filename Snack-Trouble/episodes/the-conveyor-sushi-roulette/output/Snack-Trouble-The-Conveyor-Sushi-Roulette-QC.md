# QC Report — The Conveyor Sushi Roulette

- **Slug:** `the-conveyor-sushi-roulette`
- **Status:** PASS
- **Duration:** `32.000000 s` (`768` frames @ `24/1` fps)
- **Resolution:** `1440 × 2560` (9:16 vertical)
- **Codecs:** Video `h264`, Audio `aac` (`48000 Hz`, stereo, 2 channels)
- **Full-Decode Integrity Check:** `ffmpeg -v error -xerror -i Snack-Trouble-The-Conveyor-Sushi-Roulette-Final.mp4 -f null -` -> `0` errors
- **Loudness (`ebur128`):** Integrated `-14.9 LUFS`, LRA `4.3 LU`, True Peak `-2.9 dBFS`
- **Render Performance (Windows CPU OpenMP 8 threads):**
  - Full Mix 2K: `75.6s` (`10.16 fps`)
  - SFX-Only 2K: `76.4s` (`10.05 fps`)
- **Visual & Story Checks:**
  - Neon Tokyo revolving sushi bar, moving belt slats, stacked stolen plates, and rising Royal Gold Cloche Dome render clearly.
  - Glowing green Wasabi Volcano reveal (`14.3..15.4s`), `wasabi_burst`, fiery `heatRed` Jax, and twin ear steam jets deliver high-contrast comedy.
  - Zero episode numbers in video, thumbnail (`WRONG PLATE!`), or English metadata.
