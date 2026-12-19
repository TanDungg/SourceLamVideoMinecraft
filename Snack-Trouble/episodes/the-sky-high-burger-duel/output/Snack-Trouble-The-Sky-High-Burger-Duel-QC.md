# QC Report — The Sky-High Burger Duel

- **Slug:** `the-sky-high-burger-duel`
- **Status:** PASS
- **Duration:** `32.000000 s` (`768` frames @ `24/1` fps)
- **Resolution:** `1440 × 2560` (9:16 vertical)
- **Codecs:** Video `h264`, Audio `aac` (`48000 Hz`, stereo, 2 channels)
- **Full-Decode Integrity Check:** `ffmpeg -v error -xerror -i Snack-Trouble-The-Sky-High-Burger-Duel-Final.mp4 -f null -` -> `0` errors
- **Loudness (`ebur128`):** Integrated `-15.0 LUFS`, LRA `3.2 LU`, True Peak `-3.9 dBFS`
- **Render Performance (Windows CPU OpenMP 8 threads):**
  - Full Mix 2K: `67.9s` (`11.31 fps`)
  - SFX-Only 2K: `68.7s` (`11.18 fps`)
- **Visual & Story Checks:**
  - Vertical crane shot (`3.2..16.2s`) frames both competing burger towers cleanly against the carnival backdrop and height meter.
  - Yellow coil springs inside Jax's stack rebound into a double domino burger crash (`confetti_burst`).
  - Referee Maya displays caught mini-burger upright cleanly (`23.6..32.0s`).
  - Zero episode numbers in video, thumbnail (`DON'T BREATHE!`), or English metadata.
