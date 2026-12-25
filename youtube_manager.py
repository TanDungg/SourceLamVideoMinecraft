import argparse
import datetime as dt
import json
import sys
from pathlib import Path

from google.auth.transport.requests import Request
from google.oauth2.credentials import Credentials
from google_auth_oauthlib.flow import InstalledAppFlow
from googleapiclient.discovery import build
from googleapiclient.http import MediaFileUpload

BASE_DIR = Path(__file__).resolve().parent
SECRETS_DIR = BASE_DIR / "secrets"
CLIENT_SECRET_FILE = SECRETS_DIR / "client_secret.json"

SCOPES = [
    "https://www.googleapis.com/auth/youtube.upload",
    "https://www.googleapis.com/auth/youtube.force-ssl",
    "https://www.googleapis.com/auth/yt-analytics.readonly",
]

CHANNELS = {
    "pip_an": {
        "label": "Pip & An",
        "token": SECRETS_DIR / "token_pip_an.json",
        "client_secret": CLIENT_SECRET_FILE,
    },
    "goc_pho": {
        "label": "Góc Phố Kỳ Lạ",
        "token": SECRETS_DIR / "token_goc_pho.json",
        "client_secret": CLIENT_SECRET_FILE,
    },
    "snack_trouble": {
        "label": "Snack Trouble",
        "token": SECRETS_DIR / "token_snack_trouble.json",
        "client_secret": SECRETS_DIR / "client_secret_snack_trouble.json",
    },
    "namm": {
        "label": "Nấmm Music (SangTacNhac)",
        "token": SECRETS_DIR / "token_namm.json",
        "client_secret": CLIENT_SECRET_FILE,
    },
    "remix": {
        "label": "Kênh 5 (Short Remix)",
        "token": SECRETS_DIR / "token_remix.json",
        "client_secret": CLIENT_SECRET_FILE,
    },
}


def resolve_client_secret(channel_key: str) -> Path:
    preferred = CHANNELS[channel_key]["client_secret"]
    if preferred.exists():
        return preferred
    if CLIENT_SECRET_FILE.exists():
        return CLIENT_SECRET_FILE
    sys.exit(
        f"Thiếu file OAuth Client JSON ({preferred} hoặc {CLIENT_SECRET_FILE}). "
        "Hãy đặt client_secret.json vào thư mục secrets/."
    )


def save_token_compat(token_path: Path, creds: Credentials):
    out_data = json.loads(creds.to_json())
    if out_data.get("token"):
        out_data["access_token"] = out_data["token"]
    if creds.expiry:
        exp_dt = creds.expiry if creds.expiry.tzinfo else creds.expiry.replace(tzinfo=dt.timezone.utc)
        out_data["expires_at"] = int(exp_dt.timestamp() * 1000)
    token_path.write_text(json.dumps(out_data, indent=2) + "\n", encoding="utf-8")


def get_credentials(channel_key: str, force_reauth: bool = False) -> Credentials:
    cs_file = resolve_client_secret(channel_key)
    token_path = CHANNELS[channel_key]["token"]
    creds = None

    if token_path.exists() and not force_reauth:
        tdata = json.loads(token_path.read_text(encoding="utf-8"))
        raw_cs = json.loads(cs_file.read_text(encoding="utf-8"))
        cs_cfg = raw_cs.get("installed") or raw_cs.get("web") or {}
        info = dict(tdata)
        if "token" not in info and "access_token" in info:
            info["token"] = info["access_token"]
        info.setdefault("client_id", cs_cfg.get("client_id"))
        info.setdefault("client_secret", cs_cfg.get("client_secret"))
        info.setdefault("token_uri", cs_cfg.get("token_uri", "https://oauth2.googleapis.com/token"))
        granted_scopes = info.get("scopes") or (
            info["scope"].split() if isinstance(info.get("scope"), str) and info.get("scope") else None
        )
        creds = Credentials.from_authorized_user_info(info, scopes=granted_scopes)

    if not creds or not creds.valid:
        if creds and creds.refresh_token and not force_reauth:
            creds.refresh(Request())
        else:
            flow = InstalledAppFlow.from_client_secrets_file(str(cs_file), SCOPES)
            print(f"\n>>> Đang mở trình duyệt để cấp quyền cho kênh: {CHANNELS[channel_key]['label']} ({channel_key})")
            print(">>> Hãy đăng nhập đúng tài khoản & chọn đúng kênh YouTube tương ứng!\n", flush=True)
            creds = flow.run_local_server(
                port=0,
                prompt="select_account consent",
                access_type="offline",
            )
        save_token_compat(token_path, creds)
    return creds


def build_clients(channel_key: str, force_reauth: bool = False):
    creds = get_credentials(channel_key, force_reauth=force_reauth)
    yt = build("youtube", "v3", credentials=creds)
    yta = build("youtubeAnalytics", "v2", credentials=creds)
    return yt, yta


def show_status(channel_key: str, yt):
    resp = yt.channels().list(part="snippet,statistics,contentDetails", mine=True).execute()
    items = resp.get("items", [])
    if not items:
        print(f"[{channel_key}] Không tìm thấy kênh YouTube nào gắn với tài khoản đã chọn!")
        return
    ch = items[0]
    sn = ch["snippet"]
    st = ch["statistics"]
    print(f"=== {CHANNELS[channel_key]['label']} ({channel_key}) ===")
    print(f"  Tên kênh   : {sn.get('title')}")
    print(f"  Handle     : {sn.get('customUrl', 'N/A')}")
    print(f"  Channel ID : {ch['id']}")
    print(f"  Subscribers: {st.get('subscriberCount', 'hidden')}")
    print(f"  Total Views: {st.get('viewCount', '0')}")
    print(f"  Videos     : {st.get('videoCount', '0')}")

    uploads_id = ch["contentDetails"]["relatedPlaylists"]["uploads"]
    pl = yt.playlistItems().list(part="contentDetails", playlistId=uploads_id, maxResults=5).execute()
    vids = [it["contentDetails"]["videoId"] for it in pl.get("items", [])]
    if vids:
        vresp = yt.videos().list(part="snippet,status,statistics", id=",".join(vids)).execute()
        print("  5 video gần nhất:")
        for v in vresp.get("items", []):
            vs = v["status"]
            vst = v.get("statistics", {})
            pub = vs.get("publishAt") or v["snippet"].get("publishedAt", "")
            print(
                f"    - [{vs.get('privacyStatus')}] {v['snippet']['title']} "
                f"(ID={v['id']}, views={vst.get('viewCount', 0)}, likes={vst.get('likeCount', 0)}, pub={pub})"
            )
    else:
        print("  Chưa có video nào trên kênh.")


def cmd_auth(args):
    yt, _ = build_clients(args.channel, force_reauth=True)
    show_status(args.channel, yt)


def cmd_status(args):
    targets = list(CHANNELS.keys()) if args.channel == "all" else [args.channel]
    for k in targets:
        if not CHANNELS[k]["token"].exists():
            print(
                f"=== {CHANNELS[k]['label']} ({k}) === CHƯA KẾT NỐI "
                f"(chạy lệnh: python youtube_manager.py auth --channel {k})"
            )
            continue
        yt, _ = build_clients(k)
        show_status(k, yt)


def cmd_analytics(args):
    _, yta = build_clients(args.channel)
    end_date = dt.date.today()
    start_date = end_date - dt.timedelta(days=args.days)
    resp = (
        yta.reports()
        .query(
            ids="channel==MINE",
            startDate=start_date.isoformat(),
            endDate=end_date.isoformat(),
            metrics="views,estimatedMinutesWatched,averageViewDuration,subscribersGained,subscribersLost,likes,comments",
        )
        .execute()
    )
    print(f"=== Analytics {CHANNELS[args.channel]['label']} ({start_date} -> {end_date}) ===")
    headers = [h["name"] for h in resp.get("columnHeaders", [])]
    rows = resp.get("rows", [])
    if not rows:
        print("  Chưa có dữ liệu thống kê trong khoảng thời gian này.")
        return
    for h, val in zip(headers, rows[0]):
        print(f"  {h}: {val}")


def cmd_comments(args):
    yt, _ = build_clients(args.channel)
    ch = yt.channels().list(part="id", mine=True).execute()["items"][0]["id"]
    resp = (
        yt.commentThreads()
        .list(part="snippet", allThreadsRelatedToChannelId=ch, maxResults=args.limit, order="time")
        .execute()
    )
    items = resp.get("items", [])
    print(f"=== Bình luận gần nhất ({CHANNELS[args.channel]['label']}) ===")
    if not items:
        print("  Chưa có bình luận nào.")
        return
    for it in items:
        top = it["snippet"]["topLevelComment"]
        sn = top["snippet"]
        print(f"  [{top['id']}] {sn.get('authorDisplayName')}: {sn.get('textOriginal')} (video={sn.get('videoId')})")


def cmd_reply(args):
    yt, _ = build_clients(args.channel)
    resp = (
        yt.comments()
        .insert(
            part="snippet",
            body={"snippet": {"parentId": args.comment_id, "textOriginal": args.text}},
        )
        .execute()
    )
    print(f"Đã trả lời bình luận thành công! Reply ID: {resp['id']}")


def _upload_video_with_thumb(
    yt,
    channel_label: str,
    video_path: Path,
    title: str,
    description: str,
    tags: list[str],
    category_id: str,
    lang: str,
    privacy: str,
    publish_at: str,
    made_for_kids: bool,
    thumbnail_path: Path | None,
) -> dict:
    status_body = {
        "privacyStatus": "private" if publish_at else privacy,
        "selfDeclaredMadeForKids": made_for_kids,
    }
    if publish_at:
        status_body["publishAt"] = publish_at

    body = {
        "snippet": {
            "title": title,
            "description": description,
            "tags": tags,
            "categoryId": str(category_id),
            "defaultLanguage": lang,
            "defaultAudioLanguage": lang,
        },
        "status": status_body,
    }

    media = MediaFileUpload(str(video_path), chunksize=8 * 1024 * 1024, resumable=True, mimetype="video/mp4")
    req = yt.videos().insert(part="snippet,status", body=body, media_body=media)
    print(f"Đang tải lên '{video_path.name}' vào kênh {channel_label}...")
    response = None
    while response is None:
        status, response = req.next_chunk()
        if status:
            print(f"  Tiến độ: {int(status.progress() * 100)}%", flush=True)
    vid_id = response["id"]
    print(f"Upload thành công! Video ID: {vid_id} | https://youtu.be/{vid_id}")
    print("Status trả về:", json.dumps(response.get("status", {}), ensure_ascii=False))

    if thumbnail_path and thumbnail_path.exists():
        try:
            mime = "image/jpeg" if thumbnail_path.suffix.lower() in (".jpg", ".jpeg") else "image/png"
            yt.thumbnails().set(videoId=vid_id, media_body=MediaFileUpload(str(thumbnail_path), mimetype=mime)).execute()
            print(f"Đã gắn Thumbnail: {thumbnail_path.name}")
        except Exception as e:
            print(f"Lưu ý: Không gắn được Thumbnail qua API: {e}")

    return response


def cmd_upload(args):
    yt, _ = build_clients(args.channel)
    video_path = Path(args.video)
    if not video_path.exists():
        sys.exit(f"Không tìm thấy file video: {video_path}")

    desc = args.description
    if args.description_file:
        desc = Path(args.description_file).read_text(encoding="utf-8")

    tags = [t.strip() for t in args.tags.split(",") if t.strip()] if args.tags else []
    thumb = Path(args.thumbnail) if args.thumbnail else None
    _upload_video_with_thumb(
        yt=yt,
        channel_label=CHANNELS[args.channel]["label"],
        video_path=video_path,
        title=args.title,
        description=desc,
        tags=tags,
        category_id=str(args.category),
        lang=args.lang,
        privacy=args.privacy,
        publish_at=args.publish_at,
        made_for_kids=args.made_for_kids,
        thumbnail_path=thumb,
    )


def cmd_upload_snack(args):
    out_dir = BASE_DIR / "Snack-Trouble" / "episodes" / args.slug / "output"
    pub_file = out_dir / "publish.json"
    if not pub_file.exists():
        sys.exit(f"Không tìm thấy {pub_file}")
    pub = json.loads(pub_file.read_text(encoding="utf-8"))
    video_path = (out_dir / pub["videoFile"]).resolve()
    thumb_path = (out_dir / pub["thumbnailFile"]).resolve()
    if not video_path.exists():
        sys.exit(f"Thiếu file video: {video_path}")
    if not thumb_path.exists():
        sys.exit(f"Thiếu file thumbnail: {thumb_path}")

    yt, _ = build_clients("snack_trouble")
    resp = _upload_video_with_thumb(
        yt=yt,
        channel_label=CHANNELS["snack_trouble"]["label"],
        video_path=video_path,
        title=pub["title"],
        description=pub.get("description", ""),
        tags=pub.get("tags", []),
        category_id=str(pub.get("categoryId", "23")),
        lang="en-US",
        privacy="private",
        publish_at=args.publish_at,
        made_for_kids=False,
        thumbnail_path=thumb_path,
    )
    vid_id = resp["id"]
    result = {
        "slug": args.slug,
        "videoId": vid_id,
        "title": pub["title"],
        "privacyStatus": resp.get("status", {}).get("privacyStatus", "private"),
        "publishAt": resp.get("status", {}).get("publishAt") or args.publish_at,
        "studioUrl": f"https://studio.youtube.com/video/{vid_id}/edit",
        "shortsUrl": f"https://youtube.com/shorts/{vid_id}",
    }
    (out_dir / "upload_result.json").write_text(json.dumps(result, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"Đã lưu kết quả vào {out_dir / 'upload_result.json'}")


def cmd_set_thumbnail(args):
    yt, _ = build_clients(args.channel)
    thumb = Path(args.thumbnail)
    if not thumb.exists():
        sys.exit(f"Không tìm thấy file thumbnail: {thumb}")
    mime = "image/jpeg" if thumb.suffix.lower() in (".jpg", ".jpeg") else "image/png"
    res = yt.thumbnails().set(videoId=args.video_id, media_body=MediaFileUpload(str(thumb), mimetype=mime)).execute()
    print(f"Đã cập nhật Thumbnail cho {args.video_id}!")
    for k, v in res.get("items", [{}])[0].items():
        print(f"  {k}: {v.get('width')}x{v.get('height')}")


def cmd_reschedule(args):
    yt, _ = build_clients(args.channel)
    resp = yt.videos().list(part="snippet,status", id=args.video_id).execute()
    items = resp.get("items", [])
    if not items:
        sys.exit(f"Không tìm thấy video ID={args.video_id} trên kênh {args.channel}")
    item = items[0]
    title = item["snippet"].get("title", "")
    cur_status = item.get("status", {})
    if cur_status.get("privacyStatus") != "private":
        sys.exit(
            f"Video ID={args.video_id} ({title}) hiện đang ở chế độ '{cur_status.get('privacyStatus')}', "
            "chỉ hỗ trợ đổi lịch cho video 'private'."
        )
    old_pub = cur_status.get("publishAt") or "(chưa hẹn lịch)"
    status_body = {
        "privacyStatus": "private",
        "publishAt": args.publish_at,
    }
    for key in ("selfDeclaredMadeForKids", "embeddable", "license", "publicStatsViewable"):
        if key in cur_status:
            status_body[key] = cur_status[key]

    upd = yt.videos().update(part="status", body={"id": args.video_id, "status": status_body}).execute()
    new_pub = upd.get("status", {}).get("publishAt", args.publish_at)
    print(f"Đã đổi lịch Video ID={args.video_id} | {title}")
    print(f"  publishAt: {old_pub} -> {new_pub}")


def main():
    p = argparse.ArgumentParser(description="Quản lý đa kênh YouTube (Pip & An / Góc Phố Kỳ Lạ / Snack Trouble / Nấmm)")
    sub = p.add_subparsers(dest="cmd", required=True)

    p_auth = sub.add_parser("auth", help="Đăng nhập & cấp quyền OAuth cho 1 kênh")
    p_auth.add_argument("--channel", choices=list(CHANNELS.keys()), required=True)
    p_auth.set_defaults(func=cmd_auth)

    p_st = sub.add_parser("status", help="Xem trạng thái & 5 video mới nhất")
    p_st.add_argument("--channel", choices=list(CHANNELS.keys()) + ["all"], default="all")
    p_st.set_defaults(func=cmd_status)

    p_an = sub.add_parser("analytics", help="Xem thống kê YouTube Analytics")
    p_an.add_argument("--channel", choices=list(CHANNELS.keys()), required=True)
    p_an.add_argument("--days", type=int, default=28)
    p_an.set_defaults(func=cmd_analytics)

    p_cm = sub.add_parser("comments", help="Đọc bình luận gần nhất")
    p_cm.add_argument("--channel", choices=list(CHANNELS.keys()), required=True)
    p_cm.add_argument("--limit", type=int, default=20)
    p_cm.set_defaults(func=cmd_comments)

    p_rp = sub.add_parser("reply", help="Trả lời 1 bình luận")
    p_rp.add_argument("--channel", choices=list(CHANNELS.keys()), required=True)
    p_rp.add_argument("--comment-id", required=True)
    p_rp.add_argument("--text", required=True)
    p_rp.set_defaults(func=cmd_reply)

    p_up = sub.add_parser("upload", help="Đăng video MP4 lên kênh bất kỳ")
    p_up.add_argument("--channel", choices=list(CHANNELS.keys()), required=True)
    p_up.add_argument("--video", required=True)
    p_up.add_argument("--title", required=True)
    p_up.add_argument("--description", default="")
    p_up.add_argument("--description-file", default="")
    p_up.add_argument("--tags", default="")
    p_up.add_argument("--privacy", choices=["private", "unlisted", "public"], default="private")
    p_up.add_argument("--publish-at", default="", help="ISO-8601 UTC, vd: 2026-12-27T23:00:00Z")
    p_up.add_argument("--thumbnail", default="")
    p_up.add_argument("--category", type=int, default=1, help="1 = Film & Animation, 23 = Comedy")
    p_up.add_argument("--lang", default="vi")
    p_up.add_argument("--made-for-kids", action="store_true")
    p_up.set_defaults(func=cmd_upload)

    p_us = sub.add_parser("upload-snack", help="Đăng & hẹn lịch nhanh 1 tập Snack Trouble theo publish.json")
    p_us.add_argument("--slug", required=True, help="Tên thư mục tập trong Snack-Trouble/episodes/<slug>")
    p_us.add_argument("--publish-at", required=True, help="ISO-8601 UTC, vd: 2026-12-27T23:00:00Z")
    p_us.set_defaults(func=cmd_upload_snack)

    p_th = sub.add_parser("set-thumbnail", help="Cập nhật thumbnail cho video đã tải lên")
    p_th.add_argument("--channel", choices=list(CHANNELS.keys()), required=True)
    p_th.add_argument("--video-id", required=True)
    p_th.add_argument("--thumbnail", required=True)
    p_th.set_defaults(func=cmd_set_thumbnail)

    p_rs = sub.add_parser("reschedule", help="Đổi thời gian hẹn lịch đăng (publishAt) cho video private")
    p_rs.add_argument("--channel", choices=list(CHANNELS.keys()), required=True)
    p_rs.add_argument("--video-id", required=True)
    p_rs.add_argument("--publish-at", required=True, help="ISO-8601 UTC, vd: 2026-12-21T22:00:00Z")
    p_rs.set_defaults(func=cmd_reschedule)

    args = p.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
