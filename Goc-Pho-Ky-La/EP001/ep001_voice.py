import json
import subprocess as sp
import wave
from pathlib import Path
from piper import PiperVoice, SynthesisConfig

EP_DIR = Path(__file__).resolve().parent
VOICES_DIR = EP_DIR.parent / "voices"
CLIPS_DIR = EP_DIR / "voice_clips"
CLIPS_DIR.mkdir(parents=True, exist_ok=True)

MODEL_PATH = VOICES_DIR / "minhquang.onnx"
CONFIG_PATH = VOICES_DIR / "config.json"

# (id, scene_tag, pause_after_sec, narration_text, subtitle_chunks)
LINES = [
    (
        "L01", "hook_street", 0.55,
        "Ở thị trấn này, mỗi lần bạn nói dối, một màu sắc trên người bạn sẽ biến mất mãi mãi.",
        ["Ở thị trấn này,", "mỗi lần bạn nói dối,", "một màu sắc trên người bạn", "sẽ biến mất mãi mãi."]
    ),
    (
        "L02", "gray_crowd", 0.50,
        "Vì thế, hầu hết người lớn ở đây đều chỉ còn lại một màu xám xịt, lạnh lẽo.",
        ["Vì thế, hầu hết người lớn ở đây", "đều chỉ còn lại", "một màu xám xịt, lạnh lẽo."]
    ),
    (
        "L03", "colorful_mom", 0.55,
        "Nhưng mẹ tôi thì khác. Suốt tuổi thơ của tôi, mẹ là người duy nhất vẫn luôn rực rỡ sắc màu.",
        ["Nhưng mẹ tôi thì khác.", "Suốt tuổi thơ của tôi,", "mẹ là người duy nhất", "vẫn luôn rực rỡ sắc màu."]
    ),
    (
        "L04", "mom_turns_gray", 0.60,
        "Cho đến một ngày, tôi bàng hoàng nhận ra, đôi tay, chiếc áo, rồi cả khuôn mặt mẹ cũng dần chuyển sang màu xám.",
        ["Cho đến một ngày,", "tôi bàng hoàng nhận ra...", "đôi tay, chiếc áo, rồi khuôn mặt mẹ", "cũng dần chuyển sang màu xám."]
    ),
    (
        "L05", "boy_disappointed", 0.70,
        "Tôi đã rất thất vọng. Tôi nghĩ rằng mẹ cũng giống bao người khác, đã nói dối tôi rất nhiều điều.",
        ["Tôi đã rất thất vọng.", "Tôi nghĩ mẹ cũng như bao người,", "đã nói dối tôi rất nhiều điều."]
    ),
    (
        "L06", "twist_intro", 0.55,
        "Nhưng mãi sau này lớn lên, tôi mới hiểu ra sự thật đằng sau những màu sắc đã mất ấy.",
        ["Nhưng mãi sau này,", "tôi mới hiểu ra sự thật", "đằng sau những màu sắc đã mất ấy."]
    ),
    (
        "L07", "flashback_dinner", 0.65,
        "Đôi tay mẹ hóa xám, từ những tối mẹ gắp hết phần ngon cho tôi rồi cười bảo, mẹ ăn no rồi.",
        ["Đôi tay mẹ hóa xám...", "từ những tối mẹ nhường hết phần ngon", "rồi cười bảo: \"Mẹ ăn no rồi.\""]
    ),
    (
        "L08", "flashback_night", 0.65,
        "Chiếc áo mẹ mất màu, từ những đêm khuya mẹ vẫn thức làm việc nhưng luôn nói, mẹ không mệt đâu.",
        ["Chiếc áo mẹ mất màu...", "từ những đêm khuya mẹ thức làm việc", "nhưng luôn nói: \"Mẹ không mệt đâu.\""]
    ),
    (
        "L09", "flashback_rain", 0.75,
        "Và sắc màu cuối cùng biến mất, vào buổi chiều gió lạnh mẹ khoác áo lên vai tôi rồi khẽ nói, mẹ không lạnh đâu.",
        ["Và sắc màu cuối cùng biến mất...", "vào buổi chiều gió lạnh", "mẹ khoác áo cho tôi rồi khẽ nói:", "\"Mẹ không lạnh đâu.\""]
    ),
    (
        "L10", "ending_hug", 3.40,
        "Hóa ra, có những lời nói dối không hề xấu xa, mà được dệt nên từ tất cả tình yêu thương.",
        ["Hóa ra, có những lời nói dối", "không hề xấu xa...", "mà được dệt nên từ", "tất cả tình yêu thương."]
    ),
]


def probe_duration(path: Path) -> float:
    return float(
        sp.check_output(
            ["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", str(path)],
            text=True,
        ).strip()
    )


def fmt_ass_time(sec: float) -> str:
    h = int(sec // 3600)
    m = int((sec % 3600) // 60)
    s = sec % 60
    return f"{h}:{m:02d}:{s:05.2f}"


def main():
    print(f"Loading offline Piper voice: {MODEL_PATH.name}")
    voice = PiperVoice.load(str(MODEL_PATH), config_path=str(CONFIG_PATH))
    cfg = SynthesisConfig(noise_scale=0.62, noise_w_scale=0.75, length_scale=1.02)

    timeline = []
    wav_inputs = []
    t_cursor = 0.65

    for line_id, tag, pause_after, text, chunks in LINES:
        raw_wav = CLIPS_DIR / f"{line_id}_piper.wav"
        clean_wav = CLIPS_DIR / f"{line_id}_clean.wav"
        with wave.open(str(raw_wav), "wb") as wf:
            voice.synthesize_wav(text, wf, syn_config=cfg)

        # Clean studio voice polish: trim dead ends, gentle warm low-mid boost + clarity + 48kHz stereo
        sp.run(
            [
                "ffmpeg", "-y", "-v", "error",
                "-i", str(raw_wav),
                "-af", "silenceremove=start_periods=1:start_threshold=-45dB:start_silence=0.03,areverse,silenceremove=start_periods=1:start_threshold=-45dB:start_silence=0.05,areverse,highpass=f=75,equalizer=f=185:width_type=o:width=1.2:g=2.5,equalizer=f=3200:width_type=o:width=1.4:g=1.8,acompressor=threshold=-18dB:ratio=2.5:attack=10:release=120,aresample=48000",
                "-ac", "2", "-c:a", "pcm_s16le",
                str(clean_wav),
            ],
            check=True,
        )
        dur = probe_duration(clean_wav)
        t_start = round(t_cursor, 3)
        t_end = round(t_cursor + dur, 3)
        timeline.append({
            "id": line_id,
            "tag": tag,
            "t_start": t_start,
            "t_end": t_end,
            "dur": round(dur, 3),
            "pause_after": pause_after,
            "text": text,
            "chunks": chunks,
        })
        wav_inputs.append((t_start, clean_wav))
        t_cursor = t_end + pause_after
        print(f"  {line_id} ({tag:16s}): {t_start:5.2f}s -> {t_end:5.2f}s (dur={dur:4.2f}s)")

    total_frames = int(round(t_cursor * 24))
    total_sec = round(total_frames / 24.0, 3)
    print(f"\nTOTAL DURATION: {total_sec:.3f}s ({total_frames} frames @ 24 fps)")

    # Assemble full synchronized voice.wav
    cmd = ["ffmpeg", "-y", "-v", "error", "-f", "lavfi", "-t", str(total_sec), "-i", "anullsrc=r=48000:cl=stereo"]
    for _, wp in wav_inputs:
        cmd += ["-i", str(wp)]
    filters = []
    mix_labels = ["[0:a]"]
    for idx, (ts, _) in enumerate(wav_inputs, start=1):
        ms = int(round(ts * 1000))
        filters.append(f"[{idx}:a]adelay={ms}|{ms}[a{idx}]")
        mix_labels.append(f"[a{idx}]")
    filters.append(f"{''.join(mix_labels)}amix=inputs={len(mix_labels)}:duration=first:normalize=0[outa]")
    voice_out = EP_DIR / "voice.wav"
    cmd += ["-filter_complex", ";".join(filters), "-map", "[outa]", "-ar", "48000", "-ac", "2", "-c:a", "pcm_s16le", str(voice_out)]
    sp.run(cmd, check=True)
    print(f"Saved {voice_out} ({probe_duration(voice_out):.3f}s)")

    # Write clean vertical 9:16 ASS subtitles (PlayRes 1440x2560, lower-third safe zone MarginV=460)
    ass_header = """[Script Info]
ScriptType: v4.00+
PlayResX: 1440
PlayResY: 2560
WrapStyle: 2
ScaledBorderAndShadow: yes

[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: Main,Anton,116,&H00FFFFFF,&H0000D7FF,&H00100E16,&H96000000,0,0,0,0,100,100,2,0,1,9,4,2,80,80,430,1
Style: Quote,Anton,122,&H0062DEFF,&H00FFFFFF,&H00181008,&HA000000,0,0,0,0,100,100,2,0,1,10,5,2,80,80,430,1

[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text
"""
    ass_lines = []
    for item in timeline:
        chunks = item["chunks"]
        weights = [max(4, len(c)) for c in chunks]
        wsum = sum(weights)
        cur = item["t_start"]
        for c, w in zip(chunks, weights):
            cdur = item["dur"] * (w / wsum)
            nxt = cur + cdur
            style = "Quote" if '"' in c else "Main"
            ass_lines.append(
                f"Dialogue: 0,{fmt_ass_time(cur)},{fmt_ass_time(nxt)},{style},,0,0,0,,{{\\fad(80,80)}}{c}"
            )
            cur = nxt

    ass_path = EP_DIR / "subtitles.ass"
    ass_path.write_text(ass_header + "\n".join(ass_lines) + "\n", encoding="utf-8")
    print(f"Saved {ass_path} ({len(ass_lines)} cues)")

    meta = {
        "episode": "EP001",
        "channel": "Góc Phố Kỳ Lạ",
        "title_vi": "Ở thị trấn này, ai nói dối sẽ mất đi một màu sắc",
        "voice": "piper:minhquang",
        "fps": 24,
        "total_sec": total_sec,
        "total_frames": total_frames,
        "lines": timeline,
    }
    (EP_DIR / "timeline.json").write_text(json.dumps(meta, ensure_ascii=False, indent=2), encoding="utf-8")
    print("Saved timeline.json")


if __name__ == "__main__":
    main()
