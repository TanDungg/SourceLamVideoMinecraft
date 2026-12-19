# Quality Control Report — The Magnet Cookie Jar (Episode #2)

## Measured Specs
- **Final Video (Full Mix):** `D:\Snack-Trouble-Voxel\episodes\the-magnet-cookie-jar\output\Snack-Trouble-The-Magnet-Cookie-Jar-Final.mp4`
- **SFX + Voice Mix (No BGM):** `D:\Snack-Trouble-Voxel\episodes\the-magnet-cookie-jar\output\Snack-Trouble-The-Magnet-Cookie-Jar-SFX-Only.mp4`
- **Thumbnail (9:16 1080×1920):** `D:\Snack-Trouble-Voxel\episodes\the-magnet-cookie-jar\output\Snack-Trouble-The-Magnet-Cookie-Jar-Thumbnail.jpg`
- **Contact Sheet (1fps):** `D:\Snack-Trouble-Voxel\episodes\the-magnet-cookie-jar\output\Snack-Trouble-The-Magnet-Cookie-Jar-ContactSheet.jpg`
- **Backend:** Native C++17 CPU Voxel Renderer + OpenMP (`8 threads`, Intel Core i7-12700) + `edge_tts` + Python NumPy/SciPy + FFmpeg `libx264` (NO Google Flow / NO Veo)
- **Resolution / FPS / Duration:** `1440 × 2560`, `24/1 fps`, `768` frames (`32.000000s`)
- **Codec / Color:** `h264`, `yuv420p`, `bt709`, `CRF 15`, `aac 48000 Hz stereo`
- **File Sizes:** Final Mix `23,389,566` bytes (`~22.31 MB`), SFX-Only `23,384,672` bytes (`~22.30 MB`)
- **Render Time (2K):** Final Mix `74.0s` (`10.37 fps`), SFX-Only `77.5s` (`9.91 fps`)
- **Loudness (`ebur128`):**
  - Final Mix: Integrated `-15.0 LUFS`, LRA `3.3 LU`, True Peak `-3.8 dBFS`
  - SFX-Only: Integrated `-15.0 LUFS`, LRA `3.3 LU`, True Peak `-3.8 dBFS`
- **FFmpeg Full Decode Check:** `ffmpeg -v error -xerror -i ... -f null -` -> exit `0` (0 errors on both files)

## Production Summary & QC Fixes Verified
- **Voice & Lip-Sync:** 13 English US `edge_tts` lines (`Jax: 242 active frames`, `Bruno: 119 active frames`, 0 overlaps) driving `JAX_MOUTH` / `BRUNO_MOUTH` + voice-ducked D-major caper BGM + real `.wav` & procedural Foley (magnet hum ramp, cookware whooshes, triple metallic boom + white flour burst, wah-wah trombone, cookie crunch, finale forehead spoon tink).
- **Verified Visual Fixes:**
  1. Placed extracted cookie tin cleanly outside the locked cage (`(0.68, -0.06)` / `(0.64, -0.04)`) after the explosion so it never appears back inside the locked bars.
  2. Shifted Shot 3 framing left so the floating `!` and glowing `💡` lightbulb appear completely unclipped inside the window.
  3. Hid cyan magnetic arcs before the peak-panic close-up (`t >= 18.4s`) so Jax's panicked eyes, sweat drop, flying pan, and kettle remain crystal clear.
