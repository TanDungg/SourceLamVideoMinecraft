# QC Report — The Pool Floatie Snack Island

- **Slug:** `the-pool-floatie-snack-island`
- **Status:** PASS
- **Duration:** `32.000000 s` (`768` frames @ `24/1` fps)
- **Resolution:** `1440 × 2560` (9:16 vertical)
- **Codecs:** Video `h264`, Audio `aac` (`48000 Hz`, stereo, 2 channels)
- **Full-Decode Integrity Check:** `ffmpeg -v error -xerror -i Snack-Trouble-The-Pool-Floatie-Snack-Island-Final.mp4 -f null -` -> `0` errors
- **Loudness (`ebur128`):** Integrated `-15.0 LUFS`, LRA `5.5 LU`, True Peak `-3.6 dBFS`
- **Render Performance (Windows CPU OpenMP 8 threads):**
  - Full Mix 2K: `53.9s` (`14.24 fps`)
  - SFX-Only 2K: `53.7s` (`14.30 fps`)
- **Visual & Story Checks:**
  - Pool coping and stone deck (`z = 0.14f`) clear `waterLevel = -0.02f`; Bruno lounges cleanly on the pink donut floatie with dry nachos & smoothie.
  - Extender-claw attempt, spring diving board flex, Mochi's ambush hop, and Jax's mid-air belly-flop splash read cleanly inside the 9:16 frame.
  - Finale frames soaked Jax + yellow rubber ducky, dry Bruno on floatie, and cheering Maya together cleanly.
  - Zero episode numbers in video, thumbnail (`BELLY FLOP!`), or English metadata.
