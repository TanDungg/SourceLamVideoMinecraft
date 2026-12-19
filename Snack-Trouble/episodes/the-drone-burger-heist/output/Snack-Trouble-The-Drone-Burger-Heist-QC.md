# Quality Control Report — The Drone Burger Heist (EP005 internal slug: `the-drone-burger-heist`)

## Measured Specs
- **Final Video (Full Mix):** `D:\Snack-Trouble-Voxel\episodes\the-drone-burger-heist\output\Snack-Trouble-The-Drone-Burger-Heist-Final.mp4`
- **SFX + Voice Mix (No BGM):** `D:\Snack-Trouble-Voxel\episodes\the-drone-burger-heist\output\Snack-Trouble-The-Drone-Burger-Heist-SFX-Only.mp4`
- **Thumbnail (9:16 1080×1920):** `D:\Snack-Trouble-Voxel\episodes\the-drone-burger-heist\output\Snack-Trouble-The-Drone-Burger-Heist-Thumbnail.jpg`
- **Contact Sheet (1fps):** `D:\Snack-Trouble-Voxel\episodes\the-drone-burger-heist\output\Snack-Trouble-The-Drone-Burger-Heist-ContactSheet.jpg`
- **Backend:** Native C++17 CPU Voxel Renderer + OpenMP (`8 threads`, Intel Core i7-12700) + `edge_tts` + Python NumPy/SciPy + FFmpeg `libx264` (NO Google Flow / NO Veo)
- **Set:** Sunny Backyard Patio (`patio_set` in `sets_extra.hpp`)
- **Resolution / FPS / Duration:** `1440 × 2560`, `24/1 fps`, `768` frames (`32.000000s`)
- **Codec / Color:** `h264`, `yuv420p`, `bt709`, `CRF 15`, `aac 48000 Hz stereo`
- **File Sizes:** Final Mix `23,603,245` bytes (`~22.51 MB`), SFX-Only `23,601,709` bytes (`~22.51 MB`)
- **Render Time (2K):** Final Mix `66.2s` (`11.59 fps`), SFX-Only `66.3s` (`11.59 fps`)
- **Loudness (`ebur128`):**
  - Final Mix: Integrated `-15.0 LUFS`, LRA `3.4 LU`, True Peak `-4.2 dBFS`
  - SFX-Only: Integrated `-15.0 LUFS`, LRA `3.2 LU`, True Peak `-4.2 dBFS`
- **FFmpeg Full Decode Check:** `ffmpeg -v error -xerror -i ... -f null -` -> exit `0` (0 errors on both files)

## Production Summary & QC Verified
- **Voice & Lip-Sync:** 13 English US `edge_tts` lines (`Jax: 247 active frames`, `Bruno: 140 active frames`, 0 overlaps) driving `JAX_MOUTH` / `BRUNO_MOUTH` + voice-ducked G-major sunny patio BGM + real `.wav` & procedural Foley (quadcopter rotor buzz & wild spinout wobble, grapple click, super water blaster stream + electric zap, ketchup/mustard crash splat, wah-wah trombone, finale battered drone sputter bonk).
- **Verified Clean Continuity:** Triple cheeseburger stays intact through drone hoist -> water-blast drop onto Bruno's side of the picnic table -> held cleanly on plate by winking Bruno, while ketchup/mustard bottles tip beside ketchup-streaked, lettuce-topped Jax.
