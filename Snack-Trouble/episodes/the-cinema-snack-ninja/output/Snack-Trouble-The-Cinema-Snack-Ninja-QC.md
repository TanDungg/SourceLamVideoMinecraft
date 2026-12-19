# Quality Control Report — The Cinema Snack Ninja

## Technical Specifications
- **Duration:** 32.000000s (768 frames @ 24 fps)
- **Resolution:** 1440 × 2560 (9:16 vertical)
- **Video Codec:** H.264 (`libx264`, `yuv420p`, BT.709, CRF 15)
- **Audio:** AAC stereo, 48000 Hz, 192 kbps
- **Final File Size (`Final.mp4`):** 17.47 MB
- **SFX-Only File Size (`SFX-Only.mp4`):** 17.46 MB
- **Loudness (`ebur128`):**
  - Integrated: `-15.1 LUFS` (mix & sfx-only)
  - Loudness Range (LRA): `3.1 LU`
  - True Peak: `-5.0 dBFS` (Final) / `-3.9 dBFS` (SFX-Only)
- **Decode Integrity (`ffmpeg -v error -xerror -f null -`):** PASS (0 errors on both Final and SFX-Only)
- **Render Backend:** Native C++17 CPU Voxel Renderer + OpenMP (`threads=8`)
  - Final Mix render time: `95.6s` (`8.04 fps`)
  - SFX-Only render time: `103.6s` (`7.41 fps`)

## Visual & Story Checklist
- [x] **PASS** Story has a clear hook (0–4.5s: Midnight neon cinema seats, Maya & Bruno with VIP nachos, Jax peeks from back row with NVG goggles)
- [x] **PASS** Character proportions locked across all 12 camera cuts
- [x] **PASS** Multi-voice US English lip-sync (`Jax`, `Bruno`, `Maya`) with zero overlaps (`Jax:277`, `Bruno:80`, `Maya:72` active frames)
- [x] **PASS** Prop continuity verified (`nacho_tray_prop`, `cheese_tub_prop`, `extender_claw_prop`, `nvg_goggles_prop`) — adjusted Mochi swipe trajectory & Maya sparkle offset in 720p QC so Jax's face stays unobstructed at `t=30.6s`
- [x] **PASS** Custom 9:16 thumbnail (`OH NO!`, 249 KB, zero episode numbers)
- [x] **PASS** Natural English metadata with zero episode numbering
