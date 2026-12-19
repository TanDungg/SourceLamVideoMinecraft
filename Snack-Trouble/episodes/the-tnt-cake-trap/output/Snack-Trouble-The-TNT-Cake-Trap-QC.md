# Quality Control Report — The TNT Cake Trap (Pilot #1 v2)

## Measured Specs
- **Final Video (Full Mix):** `D:\Snack-Trouble-Voxel\episodes\the-tnt-cake-trap\output\Snack-Trouble-The-TNT-Cake-Trap-Final.mp4`
- **SFX + Voice Mix (No BGM):** `D:\Snack-Trouble-Voxel\episodes\the-tnt-cake-trap\output\Snack-Trouble-The-TNT-Cake-Trap-SFX-Only.mp4`
- **Contact Sheet (1fps):** `D:\Snack-Trouble-Voxel\episodes\the-tnt-cake-trap\output\Snack-Trouble-The-TNT-Cake-Trap-ContactSheet.jpg`
- **Lip-Sync Envelope Header:** `D:\Snack-Trouble-Voxel\episodes\the-tnt-cake-trap\output\voice_envelope.h` (`Jax active frames: 231`, `Bruno active frames: 118`)
- **Backend:** Native C++17 CPU Voxel Renderer + OpenMP (`8 threads`, Intel Core i7-12700) + `edge_tts` + Python NumPy/SciPy Audio + FFmpeg `libx264` (NO Google Flow / NO Veo)
- **Resolution:** `1440 × 2560` (9:16 2K)
- **Frame Rate & Frames:** `24.00 fps`, exact `768` frames (`32.000000s`)
- **Video Codec / Color:** `h264`, `yuv420p`, `bt709`, `CRF 15`, `+faststart`
- **File Sizes:** Final Mix `21,685,854` bytes (`~20.68 MB`), SFX-Only `21,681,556` bytes (`~20.68 MB`)
- **Render Speed & Time (2K):** Final Mix `75.2s` (`10.21 fps`), SFX-Only `80.7s` (`9.52 fps`)
- **Audio Codec:** `aac`, `48000 Hz`, stereo (`2 channels`), `192 kbps`
- **Loudness (`ebur128`):**
  - Final Mix: Integrated `-15.1 LUFS`, LRA `3.8 LU`, True Peak `-3.8 dBFS`
  - SFX-Only: Integrated `-15.1 LUFS`, LRA `3.9 LU`, True Peak `-3.7 dBFS`
- **FFmpeg Full Decode Check:** `ffmpeg -v error -xerror -i ... -f null -` -> exit `0` (0 errors on both files)

## v2 Upgrades (Voice, SFX & Character Emotion)
1. **Character Voice & Lip-Sync (`audio.py` -> `voice_envelope.h` -> `scene.cpp`):**
   - **Bruno** (`en-US-AndrewMultilingualNeural`, pitch `-8Hz`, rate `+8%`, 5 lines) & **Jax** (`en-US-GuyNeural`, pitch `+11Hz`, rate `+10%..+18%`, 11 lines) synthesized locally with zero overlap across `32.0s`.
   - 110 Hz highpass + 2.8 kHz presence lift + `-14 dBFS` RMS normalization + smooth voice-ducked BGM (`-52%` / ~`-6 dB` during speech).
   - Frame-accurate RMS lip-sync (`JAX_MOUTH[768]`, `BRUNO_MOUTH[768]`) drives jaw/mouth opening, white upper teeth, and pink tongue in 3D C++.
2. **Enriched Comedy SFX & Real Foley (`audio.py`):**
   - Layered real `.wav` SFX (`pop`, `bonk`, `boom`, `ding`, `whoosh`, `history/boom`, `history/tick`) + procedural Foley: cartoon tiptoe plucks, record-scratch gasp, lightbulb chime, heavy brick slam, hop boings, Twist Vine Boom (`15.0s`), remote click, escalating alarm + swept pressure hiss swell (`17.6–21.18s`), multi-layer cream explosion splat, comic sad wah-wah trombone (`23.75s`), cheeky wink pop, and final nose-cream plop (`30.25s`).
3. **Expressive 3D Voxel Acting & Emotion Icons (`assets/characters.hpp` + `scene.cpp`):**
   - Added `CharExpr` (`mouthOpen`, `eyeX`, `eyeY`, `blink`, `browLift`, `browAsym`, `headRoll`, `squash`, `shiver`, `blushBoost`) + natural auto-blinking, pinched terrified pupils, half-lidded deadpan glare, and squash-and-stretch.
   - Added 3D voxel emotion pops: shock `!`, glowing lightbulb `💡`, forehead sweat drop during tremor, pulsing crimson `#` anger vein, and orbiting golden sparkles.
   - Visual QC fixes verified on 720p & 2K frames: raised Shot 1 camera slightly so Bruno's talking mouth stays visible above the cake, lifted `!` and `💡` icons cleanly above Jax's hair, and confined window sun dust motes near the back window (`y = 1.35..2.01`) so no bright specks appear over faces.

## Checklist
- [x] **PASS** — Story hook, conflict, twist, and comedic ending clearly conveyed visually + vocally
- [x] **PASS** — 16 English US voice lines play cleanly with zero overlap and accurate 3D lip-sync
- [x] **PASS** — Rich comedy SFX, Foley stingers, and voice-ducked BGM balanced at `-15.1 LUFS`
- [x] **PASS** — Expressive eyes, brows, blinks, squash-stretch, shiver, and 3D emotion icons verified cleanly in close-ups
- [x] **PASS** — Zero unwanted text captions, HUD, watermarks, or episode numbers
- [x] **PASS** — Final 2K MP4 & SFX-Only MP4 decode with zero errors
