# QC Report — The Laser Snack Vault

- **Slug:** `the-laser-snack-vault`
- **Status:** PASS
- **Duration:** `32.000000 s` (`768` frames @ `24/1` fps)
- **Resolution:** `1440 × 2560` (9:16 vertical)
- **Codecs:** Video `h264`, Audio `aac` (`48000 Hz`, stereo, 2 channels)
- **Full-Decode Integrity Check:** `ffmpeg -v error -xerror -i Snack-Trouble-The-Laser-Snack-Vault-Final.mp4 -f null -` -> `0` errors
- **Loudness (`ebur128`):** Integrated `-15.1 LUFS`, LRA `4.9 LU`, True Peak `-4.2 dBFS`
- **Render Performance (Windows CPU OpenMP 8 threads):**
  - Full Mix 2K: `75.2s` (`10.22 fps`)
  - SFX-Only 2K: `78.1s` (`9.83 fps`)
- **Visual & Story Checks:**
  - Dark brushed-steel corridor, glowing cyan trim strips, pulsing red laser grid, and panicked keypad alarm angle render crisply.
  - Overhead `trap_cage_prop` clears heads while retracted and locks Bruno cleanly around `(0, 0.85)` at `19.05s`.
  - Finale role reversal keeps Jax & golden cookie clearly separated from caged Bruno (`23.2..32.0s`).
  - Zero episode numbers in video, thumbnail (`WRONG CODE!`), or English metadata.
