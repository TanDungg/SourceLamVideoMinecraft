import argparse
import datetime as dt
import json
import random
import sys
import time
from pathlib import Path
import requests

import facebook_manager as fm

BASE_DIR = Path(__file__).resolve().parent
TZ_VN = dt.timezone(dt.timedelta(hours=7))

FB_REELS_SCHEDULE = [
    ("EP006", "2026-12-24 10:00"),
    ("EP007", "2026-12-26 10:00"),
    ("EP008", "2026-12-27 10:00"),
    ("EP009", "2026-12-29 10:00"),
    ("EP010", "2026-12-30 10:00"),
    ("EP011", "2027-01-01 10:00"),
    ("EP012", "2027-01-02 10:00"),
    ("EP013", "2027-01-04 10:00"),
    ("EP014", "2027-01-05 10:00"),
    ("EP015", "2027-01-07 10:00"),
    ("EP016", "2027-01-08 10:00"),
    ("EP017", "2027-01-10 10:00"),
    ("EP018", "2027-01-11 10:00"),
    ("EP019", "2027-01-13 10:00"),
    ("EP020", "2027-01-14 10:00"),
]


def is_meta_block_or_rate_error(resp: dict) -> bool:
    err = resp.get("error") or {}
    code = err.get("code")
    sub = err.get("error_subcode")
    if code in (4, 17, 32, 190, 200, 368, 613) or sub in (5258005,):
        return True
    return False


def build_items() -> list[dict]:
    items = []
    for ep, vn_str in FB_REELS_SCHEDULE:
        d = BASE_DIR / "Goc-Pho-Ky-La" / ep
        dt_vn = dt.datetime.strptime(vn_str, "%Y-%m-%d %H:%M").replace(tzinfo=TZ_VN)
        items.append({
            "ep": ep,
            "vnTime": vn_str,
            "utcTime": dt_vn.astimezone(dt.timezone.utc).strftime("%Y-%m-%dT%H:%M:%S+0000"),
            "unix": int(dt_vn.timestamp()),
            "video": d / f"{ep}-1440p.mp4",
            "thumb": d / "Thumbnail_YT.jpg",
            "captionFile": d / "caption_fb.txt",
            "resultFile": d / "fb_result.json",
        })
    return items


def fetch_existing_descriptions(page_id: str, token: str) -> dict[str, str]:
    r = requests.get(
        f"{fm.GRAPH_URL}/{page_id}/video_reels",
        params={"fields": "id,description", "limit": 50, "access_token": token},
        timeout=30,
    ).json()
    if "error" in r:
        raise RuntimeError(f"Lỗi đọc video_reels: {json.dumps(r, ensure_ascii=False)}")
    existing = {}
    for it in r.get("data", []):
        first_line = (it.get("description") or "").strip().splitlines()[0].strip() if it.get("description") else ""
        if first_line:
            existing[first_line] = it["id"]
    return existing


def attach_thumbnail(video_id: str, thumb_path: Path, token: str) -> dict:
    for _ in range(30):
        st = requests.get(
            f"{fm.GRAPH_URL}/{video_id}",
            params={"fields": "status", "access_token": token},
            timeout=30,
        ).json()
        if "error" in st:
            return st
        proc = st.get("status", {}).get("processing_phase", {}).get("status")
        if proc == "complete":
            break
        time.sleep(4)
    with open(thumb_path, "rb") as tf:
        return requests.post(
            f"{fm.GRAPH_URL}/{video_id}/thumbnails",
            data={"access_token": token, "is_preferred": "true"},
            files={"source": (thumb_path.name, tf, "image/jpeg")},
            timeout=60,
        ).json()


def upload_and_schedule_one(page_id: str, token: str, item: dict, caption: str) -> dict:
    r1 = requests.post(
        f"{fm.GRAPH_URL}/{page_id}/video_reels",
        data={"upload_phase": "start", "access_token": token},
        timeout=30,
    ).json()
    if "video_id" not in r1:
        raise RuntimeError(json.dumps(r1, ensure_ascii=False))
    video_id = r1["video_id"]
    upload_url = r1["upload_url"]

    fsize = item["video"].stat().st_size
    print(f"  -> Đang tải lên {fsize / 1024 / 1024:.2f} MB (ID={video_id})...", flush=True)
    with open(item["video"], "rb") as f:
        r2 = requests.post(
            upload_url,
            headers={
                "Authorization": f"OAuth {token}",
                "offset": "0",
                "file_size": str(fsize),
            },
            data=f,
            timeout=300,
        ).json()
    if not r2.get("success"):
        raise RuntimeError(json.dumps(r2, ensure_ascii=False))

    # Nghỉ ngắn trước bước finish để giống thao tác tự nhiên
    time.sleep(3)
    r3 = requests.post(
        f"{fm.GRAPH_URL}/{page_id}/video_reels",
        data={
            "upload_phase": "finish",
            "video_id": video_id,
            "description": caption,
            "video_state": "SCHEDULED",
            "scheduled_publish_time": str(item["unix"]),
            "access_token": token,
        },
        timeout=60,
    ).json()
    if not r3.get("success"):
        raise RuntimeError(json.dumps(r3, ensure_ascii=False))

    result = {
        "ep": item["ep"],
        "videoId": video_id,
        "scheduledVn": item["vnTime"],
        "scheduledUtc": item["utcTime"],
        "scheduledUnix": item["unix"],
        "thumbnailSet": False,
    }
    item["resultFile"].write_text(json.dumps(result, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")

    rt = attach_thumbnail(video_id, item["thumb"], token)
    if rt.get("success"):
        result["thumbnailSet"] = True
        item["resultFile"].write_text(json.dumps(result, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        print(f"  -> Thumbnail OK: {json.dumps(rt, ensure_ascii=False)}", flush=True)
    else:
        print(f"  -> Cảnh báo thumbnail: {json.dumps(rt, ensure_ascii=False)}", flush=True)
        if is_meta_block_or_rate_error(rt):
            raise RuntimeError(json.dumps(rt, ensure_ascii=False))

    return result


def main():
    ap = argparse.ArgumentParser(description="Hẹn lịch Facebook Reels chậm rãi chống check bot cho Góc Phố Kỳ Lạ")
    ap.add_argument("--limit", type=int, default=4, help="Số tập tối đa mỗi đợt (mặc định 4)")
    ap.add_argument("--min-delay", type=int, default=75, help="Thời gian nghỉ tối thiểu giữa các tập (giây)")
    ap.add_argument("--max-delay", type=int, default=120, help="Thời gian nghỉ tối đa giữa các tập (giây)")
    ap.add_argument("--dry-run", action="store_true", help="Kiểm tra file & trạng thái mà không upload")
    args = ap.parse_args()

    items = build_items()
    if args.dry_run:
        for it in items:
            ok = it["video"].exists() and it["thumb"].exists() and it["captionFile"].exists()
            state = "DONE" if it["resultFile"].exists() else "NEW"
            print(f"[{state}] {it['ep']} | {it['vnTime']} VN ({it['utcTime']}) | ok={ok}")
        return

    cfg = fm.load_cfg()
    page_id, token = fm.require_page_token(cfg)
    existing = fetch_existing_descriptions(page_id, token)
    print(f"Đã tải {len(existing)} Reels hiện có trên Page {page_id}.", flush=True)

    done_now = []
    processed_count = 0
    for it in items:
        if processed_count >= args.limit:
            break
        rf: Path = it["resultFile"]
        if rf.exists():
            r = json.loads(rf.read_text(encoding="utf-8"))
            if r.get("thumbnailSet"):
                print(f"[SKIP-DONE] {it['ep']} (ID={r.get('videoId')})", flush=True)
                continue
            print(f"[RETRY-THUMB] {it['ep']} (ID={r.get('videoId')})...", flush=True)
            rt = attach_thumbnail(r["videoId"], it["thumb"], token)
            if rt.get("success"):
                r["thumbnailSet"] = True
                rf.write_text(json.dumps(r, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
                print(f"  -> Thumbnail OK", flush=True)
            else:
                print(f"  -> Lỗi thumbnail: {rt}", flush=True)
                if is_meta_block_or_rate_error(rt):
                    sys.exit(2)
            processed_count += 1
            continue

        caption = it["captionFile"].read_text(encoding="utf-8").strip()
        first_line = caption.splitlines()[0].strip() if caption else ""
        if first_line and first_line in existing:
            print(f"[SKIP-DUP] {it['ep']} trùng mô tả với Reel ID={existing[first_line]}", flush=True)
            continue

        if processed_count > 0:
            wait_s = random.randint(args.min_delay, args.max_delay)
            print(f"Nghỉ {wait_s}s trước khi đăng {it['ep']} để tránh check bot...", flush=True)
            time.sleep(wait_s)

        print(f"[UPLOAD] {it['ep']} -> {it['vnTime']} VN ({it['utcTime']})", flush=True)
        try:
            res = upload_and_schedule_one(page_id, token, it, caption)
            done_now.append(res)
            processed_count += 1
            print(f"[OK] {it['ep']} -> Reel ID={res['videoId']} | thumb={res['thumbnailSet']}", flush=True)
        except Exception as e:
            print(f"[STOP] Dừng an toàn tại {it['ep']}: {e}", flush=True)
            sys.exit(2)

    print(f"\n=== TỔNG KẾT ĐỢT NÀY: {len(done_now)} Reels đã hẹn lịch thành công ===", flush=True)
    for r in done_now:
        print(f"  {r['ep']} | ID={r['videoId']} | {r['scheduledVn']} VN | thumb={r['thumbnailSet']}")


if __name__ == "__main__":
    main()
