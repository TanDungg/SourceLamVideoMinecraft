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

LINES = [
    (
        "L01", "hook_bluelamp", 0.45,
        "Ở góc phố này, cả con đường đều sáng đèn vàng, duy chỉ có một cây đèn đường luôn phát ra ánh sáng xanh lam kỳ lạ.",
        ["Ở góc phố này,", "cả con đường đều sáng đèn vàng...", "duy chỉ có một cây đèn phát ánh sáng xanh lam!"]
    ),
    (
        "L02", "cry_rumor", 0.45,
        "Người ta đồn nó bị ma ám, vì hễ ai đứng dưới tán đèn xanh ấy quá năm giây, dù đang vui đến mấy cũng bỗng dưng bật khóc nức nở.",
        ["Người ta đồn nó bị ma ám!", "Ai đứng dưới tán đèn xanh quá 5 giây", "cũng bỗng dưng bật khóc nức nở."]
    ),
    (
        "L03", "boy_steps_in", 0.45,
        "Tối hôm đó, vì không tin lời đồn, tôi cố tình bước thẳng tới đứng dưới cột đèn xanh lạnh lẽo ấy. Một giây, hai giây, ba giây...",
        ["Không tin lời đồn, tôi bước thẳng vào", "dưới tán đèn xanh lạnh lẽo ấy.", "Một giây... hai giây... ba giây..."]
    ),
    (
        "L04", "blue_beam", 0.50,
        "Gió bỗng ngừng thổi! Ánh sáng xanh trên cao rọi thẳng xuống đỉnh đầu, rồi trên bức tường đá trước mặt bỗng hiện ra một luồng sáng kỳ lạ.",
        ["Gió bỗng ngừng thổi!", "Ánh đèn xanh rọi thẳng xuống,", "chiếu lên tường đá một luồng sáng kỳ lạ!"]
    ),
    (
        "L05", "twist_lens", 0.55,
        "Đó không phải lời nguyền nào cả! Bên trong chao đèn ẩn một thấu kính nhỏ, chiếu rõ dòng chữ viết tay mộc mạc lên bức tường cũ.",
        ["Đó không phải lời nguyền nào cả!", "Trong chao đèn ẩn một thấu kính nhỏ,", "chiếu dòng chữ viết tay lên bức tường cũ."]
    ),
    (
        "L06", "healing_msg", 0.55,
        "Dòng chữ viết: Hôm nay bạn đã vất vả nhiều rồi. Nếu mệt quá thì cứ khóc một chút đi, không sao đâu nhé!",
        ["\"Hôm nay bạn đã vất vả nhiều rồi.\"", "\"Nếu mệt quá thì cứ khóc một chút đi,\"", "\"không sao đâu nhé!\""]
    ),
    (
        "L07", "old_keeper", 0.50,
        "Hóa ra nhiều năm trước, một người thợ sửa đèn từng trải qua những đêm tuyệt vọng nhất đã âm thầm đặt chiếc lăng kính ấy ở góc phố vắng.",
        ["Hóa ra nhiều năm trước...", "một bác thợ sửa đèn từng rất cô đơn", "đã âm thầm đặt lăng kính ấy tại đây."]
    ),
    (
        "L08", "why_blue", 0.50,
        "Bác chọn ánh đèn xanh dịu mắt để bất kỳ ai đang gồng mình mạnh mẽ giữa cuộc đời đều có một góc nhỏ được phép yếu lòng.",
        ["Bác chọn ánh đèn xanh dịu mắt", "để ai đang gồng mình mạnh mẽ", "đều có một góc nhỏ được phép yếu lòng."]
    ),
    (
        "L09", "boy_relieved", 0.55,
        "Khóe mắt tôi cũng bất giác cay xè, nhưng cả lồng ngực lại thấy nhẹ bẫng và ấm áp lạ thường.",
        ["Khóe mắt tôi bất giác cay xè...", "nhưng trong lòng lại thấy nhẹ bẫng", "và ấm áp đến lạ thường."]
    ),
    (
        "L10", "ending_cta", 2.15,
        "Nếu cuộc sống dạo này hơi nặng nề, cứ nghỉ một nhịp bạn nhé. Hôm nay bạn có đang giấu nỗi mệt mỏi nào một mình không?",
        ["Nếu dạo này hơi nặng nề, cứ nghỉ một nhịp nhé.", "Hôm nay bạn có đang giấu", "nỗi mệt mỏi nào một mình không?"]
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
    voice = PiperVoice.load(str(MODEL_PATH), config_path=str(CONFIG_PATH))
    cfg = SynthesisConfig(noise_scale=0.62, noise_w_scale=0.75, length_scale=0.95)
    timeline, wav_inputs = [], []
    t_cursor = 0.48
    for line_id, tag, pause_after, text, chunks in LINES:
        raw_wav = CLIPS_DIR / f"{line_id}_piper.wav"
        clean_wav = CLIPS_DIR / f"{line_id}_clean.wav"
        with wave.open(str(raw_wav), "wb") as wf:
            voice.synthesize_wav(text, wf, syn_config=cfg)
        sp.run(
            [
                "ffmpeg", "-y", "-v", "error", "-i", str(raw_wav),
                "-af", "silenceremove=start_periods=1:start_threshold=-45dB:start_silence=0.03,areverse,silenceremove=start_periods=1:start_threshold=-45dB:start_silence=0.05,areverse,highpass=f=75,equalizer=f=185:width_type=o:width=1.2:g=2.5,equalizer=f=3200:width_type=o:width=1.4:g=1.8,acompressor=threshold=-18dB:ratio=2.5:attack=10:release=120,aresample=48000",
                "-ac", "2", "-c:a", "pcm_s16le", str(clean_wav),
            ],
            check=True,
        )
        dur = probe_duration(clean_wav)
        t_start, t_end = round(t_cursor, 3), round(t_cursor + dur, 3)
        timeline.append({"id": line_id, "tag": tag, "t_start": t_start, "t_end": t_end, "dur": round(dur, 3), "pause_after": pause_after, "text": text, "chunks": chunks})
        wav_inputs.append((t_start, clean_wav))
        t_cursor = t_end + pause_after
        print(f"  {line_id} ({tag:14s}): {t_start:5.2f}s -> {t_end:5.2f}s (dur={dur:4.2f}s)")

    total_frames = int(round(t_cursor * 24))
    total_sec = round(total_frames / 24.0, 3)
    print(f"\nEP007 TOTAL DURATION: {total_sec:.3f}s ({total_frames} frames @ 24 fps)")
    cmd = ["ffmpeg", "-y", "-v", "error", "-f", "lavfi", "-t", str(total_sec), "-i", "anullsrc=r=48000:cl=stereo"]
    for _, wp in wav_inputs:
        cmd += ["-i", str(wp)]
    filters, mix_labels = [], ["[0:a]"]
    for idx, (ts, _) in enumerate(wav_inputs, start=1):
        ms = int(round(ts * 1000))
        filters.append(f"[{idx}:a]adelay={ms}|{ms}[a{idx}]")
        mix_labels.append(f"[a{idx}]")
    filters.append(f"{''.join(mix_labels)}amix=inputs={len(mix_labels)}:duration=first:normalize=0[outa]")
    cmd += ["-filter_complex", ";".join(filters), "-map", "[outa]", "-ar", "48000", "-ac", "2", "-c:a", "pcm_s16le", str(EP_DIR / "voice.wav")]
    sp.run(cmd, check=True)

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
        weights = [max(4, len(c)) for c in item["chunks"]]
        wsum, cur = sum(weights), item["t_start"]
        for c, w in zip(item["chunks"], weights):
            nxt = cur + item["dur"] * (w / wsum)
            style = "Quote" if ('"' in c or "!" in c) else "Main"
            ass_lines.append(f"Dialogue: 0,{fmt_ass_time(cur)},{fmt_ass_time(nxt)},{style},,0,0,0,,{{\\fad(80,80)}}{c}")
            cur = nxt
    (EP_DIR / "subtitles.ass").write_text(ass_header + "\n".join(ass_lines) + "\n", encoding="utf-8")
    (EP_DIR / "timeline.json").write_text(json.dumps({
        "episode": "EP007", "channel": "Góc Phố Kỳ Lạ",
        "title_vi": "Ở góc phố này, có một cây đèn đường màu xanh ai đứng dưới cũng bật khóc",
        "voice": "piper:minhquang", "fps": 24, "total_sec": total_sec, "total_frames": total_frames, "lines": timeline
    }, ensure_ascii=False, indent=2), encoding="utf-8")


if __name__ == "__main__":
    main()
