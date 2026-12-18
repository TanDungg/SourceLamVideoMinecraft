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
        "L01", "hook_bus", 0.45,
        "Ở góc phố này, đúng mười hai giờ đêm luôn có một chuyến xe buýt cổ tự dừng lại trước trạm, nhưng trên ghế tài xế chẳng có một bóng người.",
        ["Ở góc phố này,", "đúng 12 giờ đêm luôn có chuyến xe buýt cổ,", "nhưng ghế tài xế chẳng có bóng người!"]
    ),
    (
        "L02", "ghost_rumor", 0.45,
        "Cả thị trấn rỉ tai nhau đó là chuyến xe ma chở người đi lạc vào cõi khác. Không một ai dám bước lên.",
        ["Cả thị trấn đồn đó là chuyến xe ma", "chở người đi lạc vào cõi khác.", "Không một ai dám bước lên."]
    ),
    (
        "L03", "cold_tired", 0.45,
        "Tối đó gió thổi lạnh buốt, đôi chân tôi đã rã rời sau cả buổi tối lạc đường. Cánh cửa xe buýt bỗng từ từ mở ra, hơi ấm dịu nhẹ ùa ra ngoài.",
        ["Tối đó gió thổi lạnh buốt,", "đôi chân tôi đã rã rời vì lạc đường.", "Cửa xe buýt bỗng từ từ mở ra..."]
    ),
    (
        "L04", "board_empty", 0.50,
        "Lấy hết can đảm, tôi bước lên bậc thang. Đúng như lời đồn: ghế lái trống trơn, còn vô lăng lại tự xoay nhẹ kêu cọt kẹt!",
        ["Tôi lấy hết can đảm bước lên xe.", "Ghế lái hoàn toàn trống trơn,", "còn vô lăng lại tự xoay cọt kẹt!"]
    ),
    (
        "L05", "bus_moves", 0.55,
        "Cánh cửa đóng sập lại sau lưng tôi. Chiếc xe lăn bánh đưa tôi lao vào màn đêm mù sương.",
        ["Cánh cửa đóng sập lại sau lưng!", "Chiếc xe lăn bánh đưa tôi", "lao thẳng vào màn đêm mù sương."]
    ),
    (
        "L06", "peek_wheel", 0.55,
        "Tim tôi đập thình thịch. Tôi run rẩy tiến sát lên đầu xe, thò đầu nhìn xuống dưới vô lăng xem thứ gì đang lái nó.",
        ["Tim tôi đập thình thịch...", "Tôi run rẩy tiến lên đầu xe,", "nhìn xuống dưới vô lăng xem ai đang lái."]
    ),
    (
        "L07", "twist_driver", 0.55,
        "Tôi bật cười ngỡ ngàng! Ngồi trên chồng gối dày phía dưới không phải hồn ma, mà là một bác tài xế tí hon già nua đã về hưu.",
        ["Tôi bật cười ngỡ ngàng!", "Ngồi trên chồng gối không phải ma,", "mà là bác tài xế tí hon đã về hưu!"]
    ),
    (
        "L08", "why_hidden", 0.50,
        "Vì tuổi cao lưng còng thấp hơn cả vô lăng, đứng ngoài nhìn vào ai cũng tưởng xe chạy không người lái.",
        ["Vì tuổi cao lưng còng thấp hơn vô lăng,", "đứng ngoài nhìn vào ai cũng tưởng", "chiếc xe chạy không người lái."]
    ),
    (
        "L09", "kind_words", 0.55,
        "Bác cười móm mém bảo: Đêm khuya nhiều người lỡ chuyến cuối lắm, ta chỉ muốn đưa mấy đứa nhỏ về nhà an toàn rồi mới nghỉ hẳn.",
        ["Bác cười móm mém bảo:", "\"Đêm khuya nhiều người lỡ chuyến cuối lắm,\"", "\"ta đưa mấy đứa nhỏ về an toàn rồi mới nghỉ.\""]
    ),
    (
        "L10", "ending_cta", 2.15,
        "Chiếc xe dừng êm ru ngay trước cửa nhà tôi trong ánh đèn ấm áp. Nếu chuyến xe đêm ấy dừng trước mặt bạn, bạn có dám bước lên không?",
        ["Chiếc xe dừng êm ru trước nhà tôi...", "Nếu chuyến xe đêm ấy dừng trước mặt bạn,", "bạn có dám bước lên không?"]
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
    print(f"\nEP005 TOTAL DURATION: {total_sec:.3f}s ({total_frames} frames @ 24 fps)")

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
        "episode": "EP005",
        "channel": "Góc Phố Kỳ Lạ",
        "title_vi": "Ở góc phố này, đúng 12 giờ đêm luôn có chuyến xe buýt không người lái",
        "voice": "piper:minhquang",
        "fps": 24,
        "total_sec": total_sec,
        "total_frames": total_frames,
        "lines": timeline,
    }
    (EP_DIR / "timeline.json").write_text(json.dumps(meta, ensure_ascii=False, indent=2), encoding="utf-8")
    print("Saved EP005 voice.wav, subtitles.ass & timeline.json")


if __name__ == "__main__":
    main()
