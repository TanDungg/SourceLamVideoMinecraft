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
        "L01", "hook_postbox", 0.45,
        "Ở góc phố này, có một thùng thư xanh đã bị bỏ hoang suốt ba mươi năm, nhưng hễ ai nhét thư vào khe, sáng hôm sau lá thư đều biến mất không dấu vết.",
        ["Ở góc phố này,", "có thùng thư bỏ hoang suốt 30 năm,", "nhưng thả thư vào là sáng hôm sau biến mất!"]
    ),
    (
        "L02", "mystery_rumor", 0.45,
        "Bưu điện cạnh đó đã đóng cửa từ lâu, chẳng còn nhân viên nào tới thu thư nữa. Người ta đồn thùng thư ấy thông sang một thế giới bí ẩn.",
        ["Bưu điện cạnh đó đã đóng cửa từ lâu.", "Người ta đồn thùng thư ấy", "thông sang một thế giới bí ẩn!"]
    ),
    (
        "L03", "boy_drops", 0.45,
        "Tò mò không chịu nổi, tối hôm đó tôi viết vội một lá thư nhỏ, nhét vào khe sắt rồi nép sau góc tường kiên nhẫn rình xem.",
        ["Tò mò, tối đó tôi viết vội một lá thư,", "nhét vào khe sắt rồi nép sau góc tường", "kiên nhẫn rình xem chuyện gì xảy ra."]
    ),
    (
        "L04", "midnight_key", 0.50,
        "Nửa đêm trôi qua giữa màn sương tĩnh lặng. Một bóng người đeo túi da cũ lặng lẽ bước tới, tra chìa khóa đồng mở nắp sau thùng thư!",
        ["Nửa đêm giữa màn sương tĩnh lặng...", "Một bóng người đeo túi da cũ bước tới,", "tra chìa khóa đồng mở nắp sau thùng thư!"]
    ),
    (
        "L05", "twist_postman", 0.55,
        "Đó không phải thế giới ma thuật nào cả! Dưới ánh đèn đường hiện ra gương mặt hiền hậu của ông lão đưa thư đã nghỉ hưu ba mươi năm trước.",
        ["Đó không phải thế giới ma thuật nào cả!", "Mà là gương mặt hiền hậu của ông lão đưa thư", "đã nghỉ hưu từ 30 năm trước!"]
    ),
    (
        "L06", "reads_letters", 0.50,
        "Ông biết nhiều người trong phố hay lén viết ra những tâm sự chẳng dám kể với ai rồi thả vào chiếc thùng thư cũ này.",
        ["Ông biết nhiều người hay lén viết", "những tâm sự chẳng dám kể với ai", "rồi thả vào chiếc thùng thư cũ này."]
    ),
    (
        "L07", "writes_replies", 0.55,
        "Đêm nào ông cũng lặng lẽ đi gom từng lá thư về đọc, rồi tự tay nắn nót viết thiệp động viên nhỏ đặt lại trước cửa nhà họ.",
        ["Đêm nào ông cũng gom từng lá thư về đọc,", "rồi tự tay viết thiệp động viên nhỏ", "lặng lẽ đặt lại trước cửa nhà họ."]
    ),
    (
        "L08", "morning_reply", 0.55,
        "Sáng hôm sau mở cửa đón nắng sớm, tôi sững sờ thấy ngay bậc thềm nhà mình một phong bì trắng có dấu sáp đỏ tinh khôi.",
        ["Sáng hôm sau mở cửa đón nắng sớm...", "tôi sững sờ thấy ngay trước bậc thềm", "một phong bì trắng có dấu sáp đỏ!"]
    ),
    (
        "L09", "warm_card", 0.55,
        "Bên trong chỉ viết đúng một câu giản dị: Cảm ơn cháu đã viết thư nhé, chúc cháu hôm nay có một ngày thật vui!",
        ["Bên trong chỉ viết đúng một câu:", "\"Cảm ơn cháu đã viết thư nhé,\"", "\"chúc cháu một ngày thật vui!\""]
    ),
    (
        "L10", "ending_cta", 2.15,
        "Hóa ra phép màu chẳng ở đâu xa, mà nằm trong sự tử tế thầm lặng. Nếu có một thùng thư như thế, bạn muốn gửi điều gì?",
        ["Phép màu nằm trong sự tử tế thầm lặng...", "Nếu có một thùng thư như thế,", "bạn sẽ viết điều gì gửi đi?"]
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
    print(f"\nEP008 TOTAL DURATION: {total_sec:.3f}s ({total_frames} frames @ 24 fps)")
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
        "episode": "EP008", "channel": "Góc Phố Kỳ Lạ",
        "title_vi": "Ở góc phố này, thùng thư bỏ hoang 30 năm thả thư vào là sáng hôm sau biến mất",
        "voice": "piper:minhquang", "fps": 24, "total_sec": total_sec, "total_frames": total_frames, "lines": timeline
    }, ensure_ascii=False, indent=2), encoding="utf-8")


if __name__ == "__main__":
    main()
