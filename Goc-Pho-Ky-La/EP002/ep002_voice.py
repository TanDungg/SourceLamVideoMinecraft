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
        "L01", "hook_market", 0.50,
        "Ở thế giới này, trên đầu mỗi người chỉ hiện đúng một trăm từ mỗi ngày.",
        ["Ở thế giới này,", "trên đầu mỗi người", "chỉ hiện đúng 100 từ mỗi ngày."]
    ),
    (
        "L02", "zero_mute", 0.50,
        "Mỗi lần bạn mở miệng nói, con số ấy lại giảm dần. Hết sạch một trăm từ, bạn sẽ mất tiếng cho tới tận nửa đêm.",
        ["Mỗi lần bạn mở miệng nói,", "con số ấy lại giảm dần.", "Hết sạch 100 từ,", "bạn sẽ mất tiếng tới tận nửa đêm."]
    ),
    (
        "L03", "dad_bakery", 0.55,
        "Nhưng có một người kỳ lạ lắm, đó là bố tôi. Cả ngày bán bánh, bố chỉ mỉm cười gật đầu chứ chẳng nói một lời nào.",
        ["Nhưng có một người kỳ lạ lắm...", "đó là bố tôi.", "Cả ngày bán bánh,", "bố chỉ cười chứ chẳng nói một lời."]
    ),
    (
        "L04", "dinner_97", 0.55,
        "Đến tận bữa tối, trên đầu bố vẫn còn nguyên một trăm từ. Bố chỉ gắp thức ăn cho tôi rồi khẽ nói, ăn đi con.",
        ["Đến tận bữa tối,", "trên đầu bố vẫn còn nguyên 100 từ.", "Bố chỉ gắp thức ăn rồi khẽ nói:", "\"Ăn đi con.\""]
    ),
    (
        "L05", "boy_hurt", 0.65,
        "Con số nhảy xuống chín mươi bảy rồi đứng im. Tôi tủi thân lắm, tôi nghĩ chắc bố chẳng muốn nói chuyện với mình nữa.",
        ["Con số nhảy xuống 97 rồi đứng im.", "Tôi tủi thân lắm...", "tôi nghĩ bố chẳng muốn", "nói chuyện với mình nữa."]
    ),
    (
        "L06", "night_peek", 0.55,
        "Cho đến khuya hôm đó, tôi vô tình đi ngang qua căn phòng nhỏ của bà nội, và thấy ánh đèn vẫn còn sáng.",
        ["Cho đến khuya hôm đó,", "tôi vô tình đi ngang qua phòng bà nội...", "và thấy ánh đèn vẫn còn sáng."]
    ),
    (
        "L07", "grandma_reveal", 0.55,
        "Bên trong, bố đang ngồi nắm chặt tay bà, kiên nhẫn kể từng câu chuyện nhỏ. Con số trên đầu bố cứ thế tụt dần.",
        ["Bên trong, bố đang nắm chặt tay bà,", "kiên nhẫn kể từng câu chuyện nhỏ.", "Con số trên đầu bố", "cứ thế tụt dần..."]
    ),
    (
        "L08", "alzheimer_twist", 0.60,
        "Thì ra bà bị đãng trí, cứ mỗi sáng thức dậy bà lại quên hết mọi người. Bố tiết kiệm cả ngày, chỉ để mỗi tối nhắc lại tên cả nhà cho bà nhớ.",
        ["Thì ra bà bị đãng trí...", "mỗi sáng lại quên hết mọi người.", "Bố tiết kiệm cả ngày,", "chỉ để mỗi tối nhắc tên cả nhà cho bà nhớ."]
    ),
    (
        "L09", "countdown_zero", 0.70,
        "Cho đến ba từ cuối cùng, con yêu mẹ. Con số về không, còn bà thì mỉm cười ngủ thiếp đi bình yên.",
        ["Cho đến 3 từ cuối cùng:", "\"Con yêu mẹ.\"", "Con số về 0...", "bà mỉm cười ngủ thiếp đi bình yên."]
    ),
    (
        "L10", "ending_cta", 2.50,
        "Còn bạn, nếu hôm nay chỉ còn đúng ba từ cuối cùng, bạn sẽ nói với ai?",
        ["Còn bạn...", "nếu hôm nay chỉ còn đúng 3 từ,", "bạn sẽ nói với ai?"]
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
    cfg = SynthesisConfig(noise_scale=0.62, noise_w_scale=0.75, length_scale=1.00)

    timeline = []
    wav_inputs = []
    t_cursor = 0.55

    for line_id, tag, pause_after, text, chunks in LINES:
        raw_wav = CLIPS_DIR / f"{line_id}_piper.wav"
        clean_wav = CLIPS_DIR / f"{line_id}_clean.wav"
        with wave.open(str(raw_wav), "wb") as wf:
            voice.synthesize_wav(text, wf, syn_config=cfg)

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
        "episode": "EP002",
        "channel": "Góc Phố Kỳ Lạ",
        "title_vi": "Ở thế giới này, trên đầu mỗi người chỉ có 100 từ mỗi ngày",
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
