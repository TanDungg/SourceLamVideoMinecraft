import argparse
import json
import re
import sys
from pathlib import Path

from googleapiclient.errors import HttpError
from googleapiclient.http import MediaFileUpload

import youtube_manager as ym

BASE_DIR = Path(__file__).resolve().parent

PIP_AN_SCHEDULE = [
    ("EP005", "2026-12-23T22:00:00Z"),
    ("EP006", "2026-12-24T22:00:00Z"),
    ("EP007", "2026-12-26T22:00:00Z"),
    ("EP008", "2026-12-27T22:00:00Z"),
    ("EP009", "2026-12-29T22:00:00Z"),
    ("EP010", "2026-12-30T22:00:00Z"),
    ("EP011", "2027-01-01T22:00:00Z"),
    ("EP012", "2027-01-02T22:00:00Z"),
    ("EP013", "2027-01-04T22:00:00Z"),
    ("EP014", "2027-01-05T22:00:00Z"),
    ("EP015", "2027-01-07T22:00:00Z"),
]

GOC_PHO_SCHEDULE = [
    ("EP009", "2026-12-29T03:00:00Z"),
    ("EP010", "2026-12-30T03:00:00Z"),
    ("EP011", "2027-01-01T03:00:00Z"),
    ("EP012", "2027-01-02T03:00:00Z"),
    ("EP013", "2027-01-04T03:00:00Z"),
    ("EP014", "2027-01-05T03:00:00Z"),
    ("EP015", "2027-01-07T03:00:00Z"),
    ("EP016", "2027-01-08T03:00:00Z"),
    ("EP017", "2027-01-10T03:00:00Z"),
    ("EP018", "2027-01-11T03:00:00Z"),
    ("EP019", "2027-01-13T03:00:00Z"),
    ("EP020", "2027-01-14T03:00:00Z"),
]

SNACK_TROUBLE_SCHEDULE = [
    ("the-campground-marshmallow-catapult", "2026-12-27T23:00:00Z"),
    ("the-great-sausage-chase", "2026-12-29T23:00:00Z"),
    ("the-sky-high-burger-duel", "2026-12-30T23:00:00Z"),
    ("the-laser-snack-vault", "2027-01-01T23:00:00Z"),
    ("the-ghost-pepper-dare", "2027-01-02T23:00:00Z"),
    ("dont-drop-the-wedding-cake", "2027-01-04T23:00:00Z"),
    ("the-fishing-dock-lunch-tug", "2027-01-05T23:00:00Z"),
    ("the-skateboard-pizza-express", "2027-01-07T23:00:00Z"),
    ("the-runaway-ice-cream-cart", "2027-01-08T23:00:00Z"),
    ("the-midnight-fridge-raid", "2027-01-10T23:00:00Z"),
    ("the-conveyor-sushi-roulette", "2027-01-11T23:00:00Z"),
    ("the-giant-bubblegum-balloon", "2027-01-13T23:00:00Z"),
    ("the-pool-floatie-snack-island", "2027-01-14T23:00:00Z"),
]


def load_pip_an_item(ep: str, publish_at: str) -> dict:
    d = BASE_DIR / "Pip-An-Studio" / ep
    info_txt = (d / "upload_info.txt").read_text(encoding="utf-8")
    m_title = re.search(r"TITLE:\s*\n(.+)", info_txt)
    m_tags = re.search(r"TAGS:\s*\n(.+)", info_txt)
    if not m_title or not m_tags:
        raise ValueError(f"Không parse được TITLE/TAGS từ {d / 'upload_info.txt'}")
    return {
        "channel": "pip_an",
        "key": ep,
        "video": d / f"PipAn-{ep}-1440p.mp4",
        "thumbnail": d / "Thumbnail_YT.jpg",
        "title": m_title.group(1).strip(),
        "description": (d / "description_yt.txt").read_text(encoding="utf-8").strip(),
        "tags": [t.strip() for t in m_tags.group(1).split(",") if t.strip()],
        "categoryId": "1",
        "lang": "en",
        "publishAt": publish_at,
        "resultFile": d / "upload_result.json",
    }


def load_goc_pho_item(ep: str, publish_at: str) -> dict:
    d = BASE_DIR / "Goc-Pho-Ky-La" / ep
    info_txt = (d / "upload_info.txt").read_text(encoding="utf-8")
    m_title = re.search(r"TITLE:\s*(.+)", info_txt)
    m_tags = re.search(r"TAGS:\s*(.+)", info_txt)
    if not m_title or not m_tags:
        raise ValueError(f"Không parse được TITLE/TAGS từ {d / 'upload_info.txt'}")
    return {
        "channel": "goc_pho",
        "key": ep,
        "video": d / f"{ep}-1440p.mp4",
        "thumbnail": d / "Thumbnail_YT.jpg",
        "title": m_title.group(1).strip(),
        "description": (d / "description_yt.txt").read_text(encoding="utf-8").strip(),
        "tags": [t.strip() for t in m_tags.group(1).split(",") if t.strip()],
        "categoryId": "1",
        "lang": "vi",
        "publishAt": publish_at,
        "resultFile": d / "upload_result.json",
    }


def load_snack_item(slug: str, publish_at: str) -> dict:
    out_dir = BASE_DIR / "Snack-Trouble" / "episodes" / slug / "output"
    pub = json.loads((out_dir / "publish.json").read_text(encoding="utf-8"))
    return {
        "channel": "snack_trouble",
        "key": slug,
        "video": (out_dir / pub["videoFile"]).resolve(),
        "thumbnail": (out_dir / pub["thumbnailFile"]).resolve(),
        "title": pub["title"].strip(),
        "description": pub.get("description", ""),
        "tags": pub.get("tags", []),
        "categoryId": str(pub.get("categoryId", "23")),
        "lang": "en-US",
        "publishAt": publish_at,
        "resultFile": out_dir / "upload_result.json",
    }


def build_projects() -> list[tuple[str, list[tuple[str, list[dict]]]]]:
    proj_a_pip = [load_pip_an_item(ep, ts) for ep, ts in PIP_AN_SCHEDULE]
    proj_a_goc = [load_goc_pho_item(ep, ts) for ep, ts in GOC_PHO_SCHEDULE]
    proj_b_snack = [load_snack_item(slug, ts) for slug, ts in SNACK_TROUBLE_SCHEDULE]
    return [
        ("secure-garden-518004-p1", [("pip_an", proj_a_pip), ("goc_pho", proj_a_goc)]),
        ("snack-trouble-516007", [("snack_trouble", proj_b_snack)]),
    ]


def classify_api_limit(err: HttpError) -> tuple[str, str]:
    """Return ('channel' | 'project' | 'none', reason)."""
    text = str(err)
    reasons: list[str] = []
    try:
        payload = json.loads(err.content.decode("utf-8", errors="ignore"))
        for e in payload.get("error", {}).get("errors", []):
            r = e.get("reason", "")
            if r:
                reasons.append(r)
    except Exception:
        pass
    joined = text + " " + " ".join(reasons)
    if "uploadLimitExceeded" in joined:
        return "channel", "uploadLimitExceeded"
    for marker in ("quotaExceeded", "dailyLimitExceeded"):
        if marker in joined:
            return "project", marker
    return "none", ",".join(reasons) or f"HTTP {getattr(err.resp, 'status', '?')}"


def fetch_existing_titles(yt) -> dict[str, str]:
    ch = yt.channels().list(part="contentDetails", mine=True).execute()["items"][0]
    uploads_pl = ch["contentDetails"]["relatedPlaylists"]["uploads"]
    vids: list[str] = []
    page_token = None
    while True:
        pl = yt.playlistItems().list(
            part="contentDetails",
            playlistId=uploads_pl,
            maxResults=50,
            pageToken=page_token,
        ).execute()
        vids.extend(it["contentDetails"]["videoId"] for it in pl.get("items", []))
        page_token = pl.get("nextPageToken")
        if not page_token:
            break
    titles: dict[str, str] = {}
    for i in range(0, len(vids), 50):
        resp = yt.videos().list(part="snippet", id=",".join(vids[i:i + 50])).execute()
        for v in resp.get("items", []):
            titles[v["snippet"].get("title", "").strip()] = v["id"]
    return titles


def set_thumbnail_and_save(yt, item: dict, result: dict) -> tuple[bool, str | None]:
    thumb: Path = item["thumbnail"]
    mime = "image/jpeg" if thumb.suffix.lower() in (".jpg", ".jpeg") else "image/png"
    res = yt.thumbnails().set(
        videoId=result["videoId"],
        media_body=MediaFileUpload(str(thumb), mimetype=mime),
    ).execute()
    thumb_items = res.get("items", [])
    if not thumb_items:
        raise RuntimeError(f"thumbnails.set không trả về items cho {result['videoId']}")
    sizes = {k: f"{v.get('width')}x{v.get('height')}" for k, v in thumb_items[0].items()}
    result["thumbnailSet"] = True
    result["thumbnailSize"] = sizes
    item["resultFile"].write_text(json.dumps(result, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    return True, json.dumps(sizes)


def upload_one(yt, item: dict) -> dict:
    body = {
        "snippet": {
            "title": item["title"],
            "description": item["description"],
            "tags": item["tags"],
            "categoryId": str(item["categoryId"]),
            "defaultLanguage": item["lang"],
            "defaultAudioLanguage": item["lang"],
        },
        "status": {
            "privacyStatus": "private",
            "publishAt": item["publishAt"],
            "selfDeclaredMadeForKids": False,
        },
    }
    media = MediaFileUpload(
        str(item["video"]),
        chunksize=8 * 1024 * 1024,
        resumable=True,
        mimetype="video/mp4",
    )
    req = yt.videos().insert(part="snippet,status", body=body, media_body=media)
    response = None
    while response is None:
        status, response = req.next_chunk()
        if status:
            print(f"    tiến độ: {int(status.progress() * 100)}%", flush=True)
    vid_id = response["id"]
    result = {
        "channel": item["channel"],
        "key": item["key"],
        "videoId": vid_id,
        "title": item["title"],
        "privacyStatus": response.get("status", {}).get("privacyStatus", "private"),
        "publishAt": response.get("status", {}).get("publishAt") or item["publishAt"],
        "studioUrl": f"https://studio.youtube.com/video/{vid_id}/edit",
        "shortsUrl": f"https://youtube.com/shorts/{vid_id}",
        "thumbnailSet": False,
    }
    # Lưu ngay trước khi gọi thumbnails.set để không bao giờ mất Video ID
    item["resultFile"].write_text(json.dumps(result, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    return result


def validate_item(item: dict) -> list[str]:
    errs: list[str] = []
    if not item["video"].exists():
        errs.append("thiếu video")
    if not item["thumbnail"].exists():
        errs.append("thiếu thumbnail")
    if len(item["title"]) > 100:
        errs.append(f"title>100 ({len(item['title'])})")
    if re.search(r"\bEP\s*\d+|\bEpisode\s*\d+|\bTập\s*\d+", item["title"], re.I):
        errs.append("title chứa số tập")
    if len(",".join(item["tags"])) > 480:
        errs.append("tags>480 chars")
    if not item["description"].strip():
        errs.append("description rỗng")
    return errs


def main():
    ap = argparse.ArgumentParser(description="Upload & schedule batch for 3 Voxel YouTube channels")
    ap.add_argument("--dry-run", action="store_true", help="Chỉ kiểm tra file và metadata, không gọi API upload")
    ap.add_argument(
        "--channel",
        choices=["all", "pip_an", "goc_pho", "snack_trouble"],
        default="all",
        help="Chọn chạy riêng 1 kênh hoặc tất cả",
    )
    args = ap.parse_args()

    all_projects = build_projects()
    if args.channel == "all":
        projects = all_projects
    else:
        projects = []
        for proj_name, channel_groups in all_projects:
            filtered = [(ck, items) for ck, items in channel_groups if ck == args.channel]
            if filtered:
                projects.append((proj_name, filtered))

    if args.dry_run:
        total = 0
        bad = 0
        for proj_name, channel_groups in projects:
            print(f"\n=== [DRY-RUN] Project: {proj_name} ===")
            for ch_key, items in channel_groups:
                print(f"  -- Channel: {ch_key} ({len(items)} tập) --")
                for it in items:
                    total += 1
                    errs = validate_item(it)
                    rf = it["resultFile"]
                    state = "NEW"
                    if rf.exists():
                        r = json.loads(rf.read_text(encoding="utf-8"))
                        state = "DONE" if r.get("thumbnailSet") else "RETRY_THUMB"
                    if errs:
                        bad += 1
                    size_mb = it["video"].stat().st_size / (1024 * 1024) if it["video"].exists() else 0
                    print(
                        f"    [{state}] {it['key']} | {it['publishAt']} | {size_mb:.1f}MB | "
                        f"tags={len(it['tags'])} | errs={errs or 'OK'} | {it['title']}"
                    )
        print(f"\nDRY-RUN SUMMARY: total={total}, invalid={bad}")
        sys.exit(1 if bad else 0)

    uploaded_now: list[dict] = []
    thumbs_fixed_now: list[dict] = []
    skipped_done: list[tuple[str, str]] = []
    skipped_dup: list[tuple[str, str, str]] = []
    pending_quota: list[tuple[str, str, str, str]] = []
    fatal_errors: list[str] = []

    for proj_name, channel_groups in projects:
        print(f"\n================ PROJECT: {proj_name} ================", flush=True)
        proj_quota_hit = False
        quota_reason = ""

        for ch_key, items in channel_groups:
            if proj_quota_hit:
                for it in items:
                    if it["resultFile"].exists():
                        r = json.loads(it["resultFile"].read_text(encoding="utf-8"))
                        if r.get("thumbnailSet"):
                            skipped_done.append((ch_key, it["key"]))
                            continue
                    pending_quota.append((proj_name, ch_key, it["key"], it["publishAt"]))
                continue

            print(f"\n--- Channel: {ch_key} ({len(items)} tập) ---", flush=True)
            channel_limit_hit = False
            try:
                yt, _ = ym.build_clients(ch_key)
                existing_titles = fetch_existing_titles(yt)
                print(f"  Đã tải danh sách {len(existing_titles)} video hiện có trên kênh.", flush=True)
            except HttpError as e:
                scope, reason = classify_api_limit(e)
                if scope in ("project", "channel"):
                    print(f"  [LIMIT:{scope}] {ch_key} chạm giới hạn ({reason}) khi đọc kênh.", flush=True)
                    if scope == "project":
                        proj_quota_hit = True
                        quota_reason = reason
                    else:
                        channel_limit_hit = True
                    for it in items:
                        if it["resultFile"].exists():
                            r = json.loads(it["resultFile"].read_text(encoding="utf-8"))
                            if r.get("thumbnailSet"):
                                skipped_done.append((ch_key, it["key"]))
                                continue
                        pending_quota.append((proj_name, ch_key, it["key"], it["publishAt"]))
                    continue
                fatal_errors.append(f"{ch_key} init HttpError ({reason}): {e}")
                continue
            except Exception as e:
                fatal_errors.append(f"{ch_key} init error: {e}")
                continue

            for idx, it in enumerate(items):
                if proj_quota_hit or channel_limit_hit:
                    if it["resultFile"].exists():
                        r = json.loads(it["resultFile"].read_text(encoding="utf-8"))
                        if r.get("thumbnailSet"):
                            skipped_done.append((ch_key, it["key"]))
                            continue
                    pending_quota.append((proj_name, ch_key, it["key"], it["publishAt"]))
                    continue

                errs = validate_item(it)
                if errs:
                    fatal_errors.append(f"{ch_key}/{it['key']} validation failed: {errs}")
                    continue

                rf: Path = it["resultFile"]
                if rf.exists():
                    result = json.loads(rf.read_text(encoding="utf-8"))
                    if result.get("thumbnailSet"):
                        print(f"  [SKIP-DONE] {it['key']} (ID={result.get('videoId')})", flush=True)
                        skipped_done.append((ch_key, it["key"]))
                        continue
                    print(f"  [RETRY-THUMB] {it['key']} (ID={result.get('videoId')})...", flush=True)
                    try:
                        _, sizes = set_thumbnail_and_save(yt, it, result)
                        print(f"    -> Thumbnail OK: {sizes}", flush=True)
                        thumbs_fixed_now.append(result)
                    except HttpError as e:
                        scope, reason = classify_api_limit(e)
                        if scope == "project":
                            print(f"  [QUOTA] Chạm giới hạn project ({reason}) khi gắn thumbnail {it['key']}", flush=True)
                            proj_quota_hit = True
                            quota_reason = reason
                            pending_quota.append((proj_name, ch_key, it["key"], it["publishAt"]))
                        elif scope == "channel":
                            print(f"  [LIMIT] Kênh {ch_key} chạm giới hạn ({reason}) khi gắn thumbnail {it['key']}", flush=True)
                            channel_limit_hit = True
                            pending_quota.append((proj_name, ch_key, it["key"], it["publishAt"]))
                        else:
                            fatal_errors.append(f"{ch_key}/{it['key']} thumb HttpError ({reason}): {e}")
                    continue

                if it["title"] in existing_titles:
                    dup_id = existing_titles[it["title"]]
                    print(f"  [SKIP-DUP] {it['key']} trùng tiêu đề với video sẵn có ID={dup_id}", flush=True)
                    skipped_dup.append((ch_key, it["key"], dup_id))
                    continue

                print(f"  [UPLOAD] {ch_key}/{it['key']} -> {it['publishAt']} | {it['title']}", flush=True)
                try:
                    result = upload_one(yt, it)
                    print(f"    -> Upload OK: ID={result['videoId']} | publishAt={result['publishAt']}", flush=True)
                    existing_titles[it["title"]] = result["videoId"]
                except HttpError as e:
                    scope, reason = classify_api_limit(e)
                    if scope == "project":
                        print(f"  [QUOTA] Project {proj_name} chạm giới hạn ({reason}) tại {ch_key}/{it['key']}", flush=True)
                        proj_quota_hit = True
                        quota_reason = reason
                        pending_quota.append((proj_name, ch_key, it["key"], it["publishAt"]))
                        continue
                    if scope == "channel":
                        print(f"  [LIMIT] Kênh {ch_key} chạm giới hạn upload/24h ({reason}) tại {it['key']}", flush=True)
                        channel_limit_hit = True
                        pending_quota.append((proj_name, ch_key, it["key"], it["publishAt"]))
                        continue
                    fatal_errors.append(f"{ch_key}/{it['key']} upload HttpError ({reason}): {e}")
                    print(f"  [ERROR] {ch_key}/{it['key']} upload HttpError ({reason}): {e}", flush=True)
                    break

                try:
                    _, sizes = set_thumbnail_and_save(yt, it, result)
                    print(f"    -> Thumbnail OK: {sizes}", flush=True)
                    uploaded_now.append(result)
                except HttpError as e:
                    scope, reason = classify_api_limit(e)
                    uploaded_now.append(result)
                    if scope == "project":
                        print(f"  [QUOTA] Đã upload {it['key']} (ID={result['videoId']}) nhưng hết quota gắn thumbnail ({reason})", flush=True)
                        proj_quota_hit = True
                        quota_reason = reason
                    elif scope == "channel":
                        print(f"  [LIMIT] Đã upload {it['key']} (ID={result['videoId']}) nhưng kênh chạm giới hạn khi gắn thumbnail ({reason})", flush=True)
                        channel_limit_hit = True
                    else:
                        fatal_errors.append(f"{ch_key}/{it['key']} thumb HttpError ({reason}): {e}")
                        print(f"  [ERROR] {ch_key}/{it['key']} thumb HttpError ({reason}): {e}", flush=True)
                except Exception as e:
                    uploaded_now.append(result)
                    fatal_errors.append(f"{ch_key}/{it['key']} thumb error: {e}")
                    print(f"  [ERROR] {ch_key}/{it['key']} thumb error: {e}", flush=True)

        if proj_quota_hit:
            print(f"  >>> Đã tạm dừng project {proj_name} do {quota_reason}.", flush=True)

    print("\n================ BATCH SUMMARY ================", flush=True)
    thumbs_ok = sum(1 for r in uploaded_now if r.get("thumbnailSet"))
    print(f"Uploaded đợt này   : {len(uploaded_now)} (thumbnailSet=True: {thumbs_ok}/{len(uploaded_now)})")
    print(f"Retry thumbnail OK : {len(thumbs_fixed_now)}")
    print(f"Đã xong từ trước  : {len(skipped_done)}")
    print(f"Bỏ qua trùng title : {len(skipped_dup)}")
    print(f"Chờ reset quota    : {len(pending_quota)}")
    print(f"Lỗi nghiêm trọng   : {len(fatal_errors)}")

    if uploaded_now:
        print("\n--- CHI TIẾT ĐÃ UPLOAD ĐỢT NÀY ---")
        for r in uploaded_now:
            print(f"  {r['channel']} | {r['key']} | ID={r['videoId']} | publishAt={r['publishAt']} | thumb={r.get('thumbnailSet')} | {r.get('thumbnailSize','')}")
    if thumbs_fixed_now:
        print("\n--- CHI TIẾT ĐÃ GẮN BÙ THUMBNAIL ---")
        for r in thumbs_fixed_now:
            print(f"  {r['channel']} | {r['key']} | ID={r['videoId']} | thumb={r.get('thumbnailSet')} | {r.get('thumbnailSize','')}")
    if pending_quota:
        print("\n--- CÒN CHỜ RESET QUOTA (15:00 VN) ---")
        for p, c, k, ts in pending_quota:
            print(f"  [{p}] {c} | {k} | {ts}")
    if skipped_dup:
        print("\n--- BỎ QUA TRÙNG TIÊU ĐỀ ---")
        for c, k, did in skipped_dup:
            print(f"  {c} | {k} | existing ID={did}")
    if fatal_errors:
        print("\n--- LỖI NGHIÊM TRỌNG ---")
        for fe in fatal_errors:
            print(f"  ! {fe}")
        sys.exit(2)


if __name__ == "__main__":
    main()
