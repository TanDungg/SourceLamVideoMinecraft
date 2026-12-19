# QC Report — The Giant Bubblegum Balloon

- **Slug:** `the-giant-bubblegum-balloon`
- **Status:** PASS
- **Duration:** `32.000000 s` (`768` frames @ `24/1` fps)
- **Resolution:** `1440 × 2560` (9:16 vertical)
- **Codecs:** Video `h264`, Audio `aac` (`48000 Hz`, stereo, 2 channels)
- **Full-Decode Integrity Check:** `ffmpeg -v error -xerror -i Snack-Trouble-The-Giant-Bubblegum-Balloon-Final.mp4 -f null -` -> `0` errors
- **Loudness (`ebur128`):** Integrated `-15.1 LUFS`, LRA `4.4 LU`, True Peak `-4.4 dBFS`
- **Render Performance (Windows CPU OpenMP 8 threads):**
  - Full Mix 2K: `59.8s` (`12.83 fps`)
  - SFX-Only 2K: `62.5s` (`12.29 fps`)
- **Visual & Story Checks:**
  - Giant glossy pink bubblegum sphere (`pink_bubble_prop`) inflates cleanly above Jax's head so his panicked expression stays unobstructed while rising 2m into the sky.
  - Curious pigeon pecks the bubble at `17.80s` (`frosting_burst`), bouncing Jax off the striped shop awning neatly onto the park bench while wearing a tiny pink gum crown.
  - Zero episode numbers in video, thumbnail (`TOO BIG!`), or English metadata.
