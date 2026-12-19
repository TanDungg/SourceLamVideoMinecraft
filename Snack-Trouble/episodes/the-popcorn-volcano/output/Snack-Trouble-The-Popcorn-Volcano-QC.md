# Quality Control Report — The Popcorn Volcano (EP004 internal slug: `the-popcorn-volcano`)

## Measured Specs
- **Final Video (Full Mix):** `D:\Snack-Trouble-Voxel\episodes\the-popcorn-volcano\output\Snack-Trouble-The-Popcorn-Volcano-Final.mp4`
- **SFX + Voice Mix (No BGM):** `D:\Snack-Trouble-Voxel\episodes\the-popcorn-volcano\output\Snack-Trouble-The-Popcorn-Volcano-SFX-Only.mp4`
- **Thumbnail (9:16 1080×1920):** `D:\Snack-Trouble-Voxel\episodes\the-popcorn-volcano\output\Snack-Trouble-The-Popcorn-Volcano-Thumbnail.jpg`
- **Contact Sheet (1fps):** `D:\Snack-Trouble-Voxel\episodes\the-popcorn-volcano\output\Snack-Trouble-The-Popcorn-Volcano-ContactSheet.jpg`
- **Backend:** Native C++17 CPU Voxel Renderer + OpenMP (`8 threads`, Intel Core i7-12700) + `edge_tts` + Python NumPy/SciPy + FFmpeg `libx264` (NO Google Flow / NO Veo)
- **Set:** Cozy Sunlit Living Room (`living_room_set` in `sets_extra.hpp`)
- **Resolution / FPS / Duration:** `1440 × 2560`, `24/1 fps`, `768` frames (`32.000000s`)
- **Codec / Color:** `h264`, `yuv420p`, `bt709`, `CRF 15`, `aac 48000 Hz stereo`
- **File Sizes:** Final Mix `22,364,201` bytes (`~21.33 MB`), SFX-Only `22,368,055` bytes (`~21.33 MB`)
- **Render Time (2K):** Final Mix `100.3s` (`7.65 fps`), SFX-Only `124.2s` (`6.18 fps`)
- **Loudness (`ebur128`):**
  - Final Mix: Integrated `-15.1 LUFS`, LRA `3.7 LU`, True Peak `-3.7 dBFS`
  - SFX-Only: Integrated `-15.1 LUFS`, LRA `3.7 LU`, True Peak `-3.5 dBFS`
- **FFmpeg Full Decode Check:** `ffmpeg -v error -xerror -i ... -f null -` -> exit `0` (0 errors on both files)

## Production Summary & QC Fixes Verified
- **Voice & Lip-Sync:** 13 English US `edge_tts` lines (`Jax: 268 active frames`, `Bruno: 99 active frames`, 0 overlaps) driving `JAX_MOUTH` / `BRUNO_MOUTH` + voice-ducked Eb-major caper BGM + real `.wav` & procedural Foley (ratchet dial clicks, escalating popcorn pops, dial snap-off, volcano eruption + kernel hailstorm, wah-wah trombone, finale stray kernel bonk).
- **Verified Visual Fixes:**
  1. Lowered `popcorn_pile_prop` mound height to `0.24m` and swung red popcorn maker lid backward (`lidPop = 2.30f`) after eruption so Jax's buttery popcorn face + `#` vein and Bruno's winking face remain completely unobstructed.
  2. Shifted living room potted plant to `x = -1.68` so it never aligns behind Jax's shoulder.
