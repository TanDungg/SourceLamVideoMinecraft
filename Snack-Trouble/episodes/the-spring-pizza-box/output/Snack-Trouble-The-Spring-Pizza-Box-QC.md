# Quality Control Report — The Spring Pizza Box (Episode #3)

## Measured Specs
- **Final Video (Full Mix):** `D:\Snack-Trouble-Voxel\episodes\the-spring-pizza-box\output\Snack-Trouble-The-Spring-Pizza-Box-Final.mp4`
- **SFX + Voice Mix (No BGM):** `D:\Snack-Trouble-Voxel\episodes\the-spring-pizza-box\output\Snack-Trouble-The-Spring-Pizza-Box-SFX-Only.mp4`
- **Thumbnail (9:16 1080×1920):** `D:\Snack-Trouble-Voxel\episodes\the-spring-pizza-box\output\Snack-Trouble-The-Spring-Pizza-Box-Thumbnail.jpg`
- **Contact Sheet (1fps):** `D:\Snack-Trouble-Voxel\episodes\the-spring-pizza-box\output\Snack-Trouble-The-Spring-Pizza-Box-ContactSheet.jpg`
- **Backend:** Native C++17 CPU Voxel Renderer + OpenMP (`8 threads`, Intel Core i7-12700) + `edge_tts` + Python NumPy/SciPy + FFmpeg `libx264` (NO Google Flow / NO Veo)
- **Resolution / FPS / Duration:** `1440 × 2560`, `24/1 fps`, `768` frames (`32.000000s`)
- **Codec / Color:** `h264`, `yuv420p`, `bt709`, `CRF 15`, `aac 48000 Hz stereo`
- **File Sizes:** Final Mix `20,323,892` bytes (`~19.38 MB`), SFX-Only `20,321,670` bytes (`~19.38 MB`)
- **Render Time (2K):** Final Mix `76.4s` (`10.05 fps`), SFX-Only `77.0s` (`9.98 fps`)
- **Loudness (`ebur128`):**
  - Final Mix: Integrated `-15.1 LUFS`, LRA `4.7 LU`, True Peak `-3.8 dBFS`
  - SFX-Only: Integrated `-15.1 LUFS`, LRA `4.7 LU`, True Peak `-3.9 dBFS`
- **FFmpeg Full Decode Check:** `ffmpeg -v error -xerror -i ... -f null -` -> exit `0` (0 errors on both files)

## Production Summary & QC Fixes Verified
- **Voice & Lip-Sync:** 13 English US `edge_tts` lines (`Jax: 236 active frames`, `Bruno: 130 active frames`, 0 overlaps) driving `JAX_MOUTH` / `BRUNO_MOUTH` + voice-ducked F-major pizzeria BGM + real `.wav` & procedural Foley (spring boing, ceiling squelch, Vine boom, sauce drip plop, falling whistle, massive cheesy splat, wah-wah trombone, sliding pepperoni plop).
- **Verified Visual Fixes:**
  1. Offset pizza box to `(0.16, 0.02)`, moved Jax to `x = -0.38`, relaxed spring height after launch, and allowed box lid hinge (`lidOpen` up to `1.8f`) to fold cleanly back behind the box so characters remain unobstructed.
  2. Held Bruno's real pepperoni slice horizontal on a white plate (`mix(handL, handR, 0.5)`) in front of his chest during the ending shots.
  3. Kept Shot 3 framing left-balanced so glowing `💡` lightbulb stays completely unclipped inside the window.
