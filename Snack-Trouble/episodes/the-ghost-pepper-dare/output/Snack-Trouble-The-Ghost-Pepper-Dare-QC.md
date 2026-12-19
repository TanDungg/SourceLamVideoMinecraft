# QC Report — The Ghost Pepper Dare

- **Slug:** `the-ghost-pepper-dare`
- **Status:** PASS
- **Duration:** `32.000000 s` (`768` frames @ `24/1` fps)
- **Resolution:** `1440 × 2560` (9:16 vertical)
- **Codecs:** Video `h264`, Audio `aac` (`48000 Hz`, stereo, 2 channels)
- **Full-Decode Integrity Check:** `ffmpeg -v error -xerror -i Snack-Trouble-The-Ghost-Pepper-Dare-Final.mp4 -f null -` -> `0` errors
- **Loudness (`ebur128`):** Integrated `-14.9 LUFS`, LRA `4.9 LU`, True Peak `-3.9 dBFS`
- **Render Performance (Windows CPU OpenMP 8 threads):**
  - Full Mix 2K: `98.0s` (`7.84 fps`)
  - SFX-Only 2K: `101.7s` (`7.55 fps`)
- **Visual & Story Checks:**
  - Fiery red `heatRed` skin transition (`9.4..12.4s`), twin ear `steam_jet_prop` clouds, and panicked trembling read vividly on mobile.
  - Park bench and picnic table placed clearly behind central foreground lawn (`y = +0.22f`) with zero foot/shin clipping.
  - Jetty sprint (`z = 0.14f`) and roaring `boiling_lake_geyser` splash cleanly on open lake water (`useWater = true`, `-0.02f`).
  - Zero episode numbers in video, thumbnail (`SO HOT!`), or English metadata.
