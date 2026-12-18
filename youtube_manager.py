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
    "pip_an": {"label": "Pip & An", "token": SECRETS_DIR / "token_pip_an.json"},
    "goc_pho": {"label": "Góc Phố Kỳ Lạ", "token": SECRETS_DIR / "token_goc_pho.json"},
}


def get_credentials(channel_key: str, force_reauth: bool = False) -> Credentials:
    if not CLIENT_SECRET_FILE.exists():
        sys.exit(
            f"Thiếu file {CLIENT_SECRET_FILE}. Hãy tải OAuth Desktop JSON từ Google Cloud và đổi tên thành client_secret.json."
        )
    token_path = CHANNELS[channel_key]["token"]
    creds = None
    if token_path.exists() and not force_reauth:
        creds = Credentials.from_authorized_user_file(str(token_path), SCOPES)

    if not creds or not creds.valid:
        if creds and creds.expired and creds.refresh_token and not force_reauth:
            creds.refresh(Request())
        else:
            flow = InstalledAppFlow.from_client_secrets_file(str(CLIENT_SECRET_FILE), SCOPES)
            print(f"\n>>> Đang mở trình duyệt để cấp quyền cho kênh: {CHANNELS[channel_key]['label']} ({channel_key})")
            print(">>> Hãy đăng nhập đúng tài khoản & chọn đúng kênh YouTube tương ứng!\n", flush=True)
            creds = flow.run_local_server(
                port=0,
                prompt="select_account consent",
                access_type="offline",
            )
        token_path.write_text(creds.to_json(), encoding="utf-8")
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
            print(f"=== {CHANNELS[k]['label']} ({k}) === CHƯA KẾT NỐI (chạy lệnh: python youtube_manager.py auth --channel {k})")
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


def cmd_upload(args):
    yt, _ = build_clients(args.channel)
    video_path = Path(args.video)
    if not video_path.exists():
        sys.exit(f"Không tìm thấy file video: {video_path}")

    desc = args.description
    if args.description_file:
        desc = Path(args.description_file).read_text(encoding="utf-8")

    tags = [t.strip() for t in args.tags.split(",") if t.strip()] if args.tags else []
    status_body = {
        "privacyStatus": "private" if args.publish_at else args.privacy,
        "selfDeclaredMadeForKids": args.made_for_kids,
    }
    if args.publish_at:
        status_body["publishAt"] = args.publish_at

    body = {
        "snippet": {
            "title": args.title,
            "description": desc,
            "tags": tags,
            "categoryId": str(args.category),
            "defaultLanguage": args.lang,
        },
        "status": status_body,
    }

    media = MediaFileUpload(str(video_path), chunksize=8 * 1024 * 1024, resumable=True, mimetype="video/mp4")
    req = yt.videos().insert(part="snippet,status", body=body, media_body=media)
    print(f"Đang tải lên '{video_path.name}' vào kênh {CHANNELS[args.channel]['label']}...")
    response = None
    while response is None:
        status, response = req.next_chunk()
        if status:
            print(f"  Tiến độ: {int(status.progress() * 100)}%", flush=True)
    vid_id = response["id"]
    print(f"Upload thành công! Video ID: {vid_id} | https://youtu.be/{vid_id}")
    print("Status trả về:", json.dumps(response.get("status", {}), ensure_ascii=False))

    if args.thumbnail:
        thumb = Path(args.thumbnail)
        if thumb.exists():
            try:
                yt.thumbnails().set(videoId=vid_id, media_body=MediaFileUpload(str(thumb))).execute()
                print(f"Đã gắn Thumbnail: {thumb.name}")
            except Exception as e:
                print(f"Lưu ý: Không gắn được Thumbnail qua API (thường do kênh mới chưa xác minh SĐT hoặc giới hạn Shorts): {e}")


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


def main():
    p = argparse.ArgumentParser(description="Quản lý 2 kênh YouTube (Pip & An / Góc Phố Kỳ Lạ)")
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

    p_up = sub.add_parser("upload", help="Đăng video MP4 lên kênh")
    p_up.add_argument("--channel", choices=list(CHANNELS.keys()), required=True)
    p_up.add_argument("--video", required=True)
    p_up.add_argument("--title", required=True)
    p_up.add_argument("--description", default="")
    p_up.add_argument("--description-file", default="")
    p_up.add_argument("--tags", default="")
    p_up.add_argument("--privacy", choices=["private", "unlisted", "public"], default="private")
    p_up.add_argument("--publish-at", default="", help="ISO-8601 UTC, vd: 2026-12-20T12:00:00Z")
    p_up.add_argument("--thumbnail", default="")
    p_up.add_argument("--category", type=int, default=1, help="1 = Film & Animation")
    p_up.add_argument("--lang", default="vi")
    p_up.add_argument("--made-for-kids", action="store_true")
    p_up.set_defaults(func=cmd_upload)

    p_th = sub.add_parser("set-thumbnail", help="Cập nhật thumbnail cho video đã tải lên")
    p_th.add_argument("--channel", choices=list(CHANNELS.keys()), required=True)
    p_th.add_argument("--video-id", required=True)
    p_th.add_argument("--thumbnail", required=True)
    p_th.set_defaults(func=cmd_set_thumbnail)

    args = p.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
