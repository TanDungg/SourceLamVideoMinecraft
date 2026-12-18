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
        "L01", "hook_booth", 0.45,
        "Ở góc phố này, có một bốt điện thoại đỏ đã bị cắt đứt dây từ hai mươi năm trước.",
        ["Ở góc phố này,", "có một bốt điện thoại đỏ", "đã bị cắt đứt dây từ 20 năm trước."]
    ),
    (
        "L02", "midnight_ring", 0.45,
        "Vậy mà cứ đúng mười một giờ đêm, chuông bên trong lại tự reng lên từng hồi. Ai đi ngang qua cũng rùng mình bỏ chạy.",
        ["Vậy mà cứ đúng 11 giờ đêm,", "chuông bên trong lại tự reng!", "Ai đi ngang qua cũng rùng mình bỏ chạy."]
    ),
    (
        "L03", "rain_shelter", 0.45,
        "Tối hôm đó, trời bất ngờ đổ mưa tầm tã. Tôi vội chạy tấp vào bốt điện thoại cũ để trú mưa.",
        ["Tối hôm đó,", "trời bất ngờ đổ mưa tầm tã.", "Tôi vội chạy vào bốt điện thoại trú mưa."]
    ),
    (
        "L04", "sudden_ring", 0.55,
        "Đúng lúc tôi nhìn thấy sợi dây điện đã đứt lìa, chiếc điện thoại bỗng rung lên bần bật rồi đổ chuông chói tai!",
        ["Đúng lúc nhìn thấy sợi dây đã đứt lìa...", "chiếc điện thoại bỗng rung bần bật", "rồi đổ chuông chói tai!"]
    ),
    (
        "L05", "pick_up_tense", 0.55,
        "Tim tôi đập thình thịch. Tôi lấy hết can đảm, run rẩy nhấc ống nghe lạnh ngắt lên áp sát vào tai.",
        ["Tim tôi đập thình thịch...", "Tôi lấy hết can đảm,", "run rẩy nhấc ống nghe áp sát vào tai."]
    ),
    (
        "L06", "twist_voice", 0.55,
        "Nhưng đầu dây bên kia không hề có ma. Một giọng nói ấm áp vang lên: Con có mang áo mưa không? Nhớ về sớm kẻo lạnh nhé.",
        ["Nhưng đầu dây bên kia không có ma!", "\"Con có mang áo mưa không?\"", "\"Nhớ về sớm kẻo lạnh nhé.\""]
    ),
    (
        "L07", "secret_panel", 0.50,
        "Tôi sững người cúi xuống kiểm tra hộp sắt dưới máy. Bên trong giấu một chiếc máy ghi âm cũ nối với tấm pin nhỏ trên nóc.",
        ["Tôi sững người mở hộp sắt dưới máy.", "Bên trong giấu chiếc máy ghi âm cũ", "nối với tấm pin nhỏ trên nóc bốt."]
    ),
    (
        "L08", "old_repairman", 0.55,
        "Hóa ra hai mươi năm trước, một ông lão thợ điện sống một mình đã lặng lẽ lắp nó trước khi dọn đi xa.",
        ["Hóa ra 20 năm trước...", "một ông lão thợ điện sống một mình", "đã lặng lẽ lắp nó trước khi đi xa."]
    ),
    (
        "L09", "warm_purpose", 0.55,
        "Ông muốn bất kỳ ai lạc bước giữa đêm mưa lạnh cũng đều nghe thấy một lời hỏi thăm dịu dàng như tiếng người nhà.",
        ["Ông muốn bất kỳ ai lạc bước đêm mưa", "cũng nghe thấy một lời hỏi thăm", "dịu dàng như tiếng người nhà."]
    ),
    (
        "L10", "ending_cta", 2.20,
        "Cơn mưa ngoài kia bỗng thấy ấm lạ thường. Nếu bốt điện thoại ấy đổ chuông đêm nay, bạn có dám nhấc máy không?",
        ["Cơn mưa ngoài kia bỗng ấm lạ thường...", "Nếu bốt điện thoại ấy đổ chuông đêm nay,", "bạn có dám nhấc máy không?"]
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
    cfg = SynthesisConfig(noise_scale=0.62, noise_w_scale=0.75, length_scale=0.98)

    timeline = []
    wav_inputs = []
    t_cursor = 0.50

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
            style = "Quote" if ('"' in c or "!" in c) else "Main"
            ass_lines.append(
                f"Dialogue: 0,{fmt_ass_time(cur)},{fmt_ass_time(nxt)},{style},,0,0,0,,{{\\fad(80,80)}}{c}"
            )
            cur = nxt

    ass_path = EP_DIR / "subtitles.ass"
    ass_path.write_text(ass_header + "\n".join(ass_lines) + "\n", encoding="utf-8")
    print(f"Saved {ass_path} ({len(ass_lines)} cues)")

    meta = {
        "episode": "EP004",
        "channel": "Góc Phố Kỳ Lạ",
        "title_vi": "Ở góc phố này, có một bốt điện thoại đứt dây vẫn tự đổ chuông lúc 11 giờ đêm",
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
