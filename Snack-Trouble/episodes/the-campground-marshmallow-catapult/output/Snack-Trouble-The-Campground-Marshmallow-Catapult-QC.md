# Quality Control Report — The Campground Marshmallow Catapult

## Technical Specifications
- **Duration:** 32.000000s (768 frames @ 24 fps)
- **Resolution:** 1440 × 2560 (9:16 vertical)
- **Video Codec:** H.264 (`libx264`, `yuv420p`, BT.709, CRF 15)
- **Audio:** AAC stereo, 48000 Hz, 192 kbps
- **Final File Size (`Final.mp4`):** 19.76 MB
- **SFX-Only File Size (`SFX-Only.mp4`):** 19.76 MB
- **Loudness (`ebur128`):**
  - Integrated: `-14.9 LUFS` (Final) / `-14.8 LUFS` (SFX-Only)
  - Loudness Range (LRA): `2.2 LU`
  - True Peak: `-3.8 dBFS` (Final) / `-3.9 dBFS` (SFX-Only)
- **Decode Integrity (`ffmpeg -v error -xerror -f null -`):** PASS (0 errors on both Final and SFX-Only)
- **Render Backend:** Native C++17 CPU Voxel Renderer + OpenMP (`threads=8`)
  - Final Mix render time: `75.8s` (`10.13 fps`)
  - SFX-Only render time: `81.9s` (`9.37 fps`)

## Visual & Story Checklist
- [x] **PASS** Starry campfire night sky (`camp_set`), orange A-frame tent, flickering campfire, and glowing crescent moon
- [x] **PASS** Character proportions locked across all 12 camera cuts
- [x] **PASS** Multi-voice US English lip-sync (`Jax`, `Bruno`, `Maya`) with zero overlaps (`Jax:253`, `Bruno:76`, `Maya:126` active frames)
- [x] **PASS** Prop continuity verified (`smore_tower_prop`, `camp_rock_prop`, `log_catapult_prop`, `raccoon_prop`) — refined `19.2s` framing and `29.4..30.4s` raccoon snatch timing in 720p QC so faces stay unobstructed
- [x] **PASS** Custom 9:16 thumbnail (`TOO LATE!`, 312 KB, zero episode numbers)
- [x] **PASS** Natural English metadata with zero episode numbering
