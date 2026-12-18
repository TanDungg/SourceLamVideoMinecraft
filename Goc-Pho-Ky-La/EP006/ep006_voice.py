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
        "L01", "hook_bakery", 0.45,
        "Ở góc phố này, có một tiệm bánh cũ luôn sáng đèn suốt đêm tuyết rơi, nhưng mười năm nay bà chủ chưa từng bán bánh cho bất kỳ ai.",
        ["Ở góc phố này,", "có tiệm bánh sáng đèn suốt đêm tuyết rơi,", "nhưng 10 năm chưa từng bán cho ai!"]
    ),
    (
        "L02", "refuse_buyers", 0.45,
        "Mỗi tối mùi bánh nướng thơm lừng khắp phố. Nhưng hễ ai đẩy cửa hỏi mua, bà cụ tóc bạc đều chỉ lắc đầu từ chối.",
        ["Mỗi tối mùi bánh nướng thơm lừng phố.", "Nhưng hễ ai đẩy cửa hỏi mua,", "bà cụ tóc bạc đều lắc đầu từ chối."]
    ),
    (
        "L03", "rumor_peek", 0.45,
        "Người ta đồn bà nướng bánh cho những vị khách vô hình. Đêm Giáng Sinh tuyết phủ trắng xóa, tôi nép bên khung kính rình xem.",
        ["Người ta đồn bà nướng bánh cho khách vô hình.", "Đêm Giáng Sinh tuyết rơi trắng xóa,", "tôi nép bên khung kính rình xem."]
    ),
    (
        "L04", "lights_out", 0.50,
        "Đúng nửa đêm, đèn tiệm bỗng tắt phụt! Bà cụ lặng lẽ ôm chiếc giỏ mây to tướng, rón rén mở cửa sau bước vào con hẻm tối.",
        ["Đúng nửa đêm, đèn tiệm tắt phụt!", "Bà cụ ôm chiếc giỏ mây to tướng,", "rón rén bước ra con hẻm tối đen."]
    ),
    (
        "L05", "follow_snow", 0.50,
        "Tim tôi đập mạnh. Tôi lặng lẽ bám theo từng dấu chân in hằn trên lớp tuyết dày lạnh buốt.",
        ["Tim tôi đập mạnh...", "Tôi lặng lẽ bám theo từng dấu chân", "in hằn trên lớp tuyết dày lạnh buốt."]
    ),
    (
        "L06", "twist_share", 0.55,
        "Bà không hề giấu bánh đi đâu cả. Tới từng bậc thềm nơi những người vô gia cư đang co ro ngủ thiếp, bà nhẹ nhàng đặt một ổ bánh nóng hổi.",
        ["Bà không hề giấu bánh đi đâu cả!", "Tới từng bậc thềm lạnh giá,", "bà đặt từng ổ bánh nóng cho người vô gia cư."]
    ),
    (
        "L07", "warm_note", 0.50,
        "Bà còn khẽ đắp lại chiếc khăn len cũ cho cậu bé bán diêm đang run cầm cập, rồi mỉm cười rời đi không một tiếng động.",
        ["Bà khẽ đắp lại khăn len cho cậu bé,", "rồi lặng lẽ mỉm cười rời đi", "không để lại một tiếng động nào."]
    ),
    (
        "L08", "true_meaning", 0.55,
        "Hóa ra tiệm bánh ấy không bán lấy tiền. Bà nướng bánh mỗi đêm chỉ để những người cô đơn nhất đêm đông không bao giờ phải đói bụng.",
        ["Hóa ra tiệm bánh không bán lấy tiền!", "Bà nướng bánh chỉ để người cô đơn đêm đông", "không bao giờ phải ngủ với cái bụng đói."]
    ),
    (
        "L09", "boy_moved", 0.55,
        "Nhìn bóng lưng nhỏ bé của bà dưới ánh đèn Giáng Sinh vàng ấm, sống mũi tôi bỗng thấy cay xè.",
        ["Nhìn bóng lưng nhỏ bé của bà", "dưới ánh đèn Giáng Sinh vàng ấm,", "sống mũi tôi bỗng thấy cay xè."]
    ),
    (
        "L10", "ending_cta", 2.15,
        "Có những cánh cửa đóng lại không phải vì ích kỷ, mà để giữ trọn hơi ấm cho người cần nhất. Đêm nay bạn muốn gửi lời chúc tới ai?",
        ["Có những cánh cửa đóng lại không vì ích kỷ...", "mà để giữ hơi ấm cho người cần nhất.", "Đêm nay bạn muốn gửi lời chúc tới ai?"]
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
    cfg = SynthesisConfig(noise_scale=0.62, noise_w_scale=0.75, length_scale=0.95)

    timeline = []
    wav_inputs = []
    t_cursor = 0.48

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
        print(f"  {line_id} ({tag:14s}): {t_start:5.2f}s -> {t_end:5.2f}s (dur={dur:4.2f}s)")

    total_frames = int(round(t_cursor * 24))
    total_sec = round(total_frames / 24.0, 3)
    print(f"\nEP006 TOTAL DURATION: {total_sec:.3f}s ({total_frames} frames @ 24 fps)")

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

    (EP_DIR / "subtitles.ass").write_text(ass_header + "\n".join(ass_lines) + "\n", encoding="utf-8")
    meta = {
        "episode": "EP006",
        "channel": "Góc Phố Kỳ Lạ",
        "title_vi": "Ở góc phố này, tiệm bánh sáng đèn suốt đêm tuyết rơi nhưng 10 năm không bán cho ai",
        "voice": "piper:minhquang",
        "fps": 24,
        "total_sec": total_sec,
        "total_frames": total_frames,
        "lines": timeline,
    }
    (EP_DIR / "timeline.json").write_text(json.dumps(meta, ensure_ascii=False, indent=2), encoding="utf-8")
    print("Saved EP006 voice.wav, subtitles.ass & timeline.json")


if __name__ == "__main__":
    main()
