# Quality Control Report — The Beach Ice Cream Heist

## Technical Specifications
- **Duration:** 32.000000s (768 frames @ 24 fps)
- **Resolution:** 1440 × 2560 (9:16 vertical)
- **Video Codec:** H.264 (`libx264`, `yuv420p`, BT.709, CRF 15)
- **Audio:** AAC stereo, 48000 Hz, 192 kbps
- **Final File Size (`Final.mp4`):** 33.74 MB
- **SFX-Only File Size (`SFX-Only.mp4`):** 33.74 MB
- **Loudness (`ebur128`):**
  - Integrated: `-14.9 LUFS` (mix & sfx-only)
  - Loudness Range (LRA): `2.6 LU`
  - True Peak: `-3.4 dBFS`
- **Decode Integrity (`ffmpeg -v error -xerror -f null -`):** PASS (0 errors on both Final and SFX-Only)
- **Render Backend:** Native C++17 CPU Voxel Renderer + OpenMP (`threads=8`)
  - Final Mix render time: `65.2s` (`11.78 fps`)
  - SFX-Only render time: `57.1s` (`13.44 fps`)

## Visual & Story Checklist
- [x] **PASS** Story has a clear hook (0–2.4s: Chef Marco presents 5-scoop mega cone to Maya on tropical beach)
- [x] **PASS** Character proportions locked across all 12 camera cuts
- [x] **PASS** Multi-voice US English lip-sync (`Chef Marco`, `Maya`, `Jax`) with zero overlaps (`Marco:75`, `Maya:119`, `Jax:243` active frames)
- [x] **PASS** Prop continuity verified (`sand_cone_prop`, `ice_cream_tower_prop`, `beach_ball_prop`, `crab_prop`) — fixed 720p sand cone clipping at `t=6.2s` and moved `mochi_cat` onto right corner of table for clear finale framing
- [x] **PASS** Custom 9:16 thumbnail (`WATCH OUT!`, 361 KB, zero episode numbers)
- [x] **PASS** Natural English metadata with zero episode numbering
