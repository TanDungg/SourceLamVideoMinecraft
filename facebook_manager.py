import argparse
import datetime as dt
import json
import sys
import time
from pathlib import Path
import requests

BASE_DIR = Path(__file__).resolve().parent
CFG_PATH = BASE_DIR / "secrets" / "facebook_config.json"
GRAPH_VER = "v21.0"
GRAPH_URL = f"https://graph.facebook.com/{GRAPH_VER}"


def load_cfg() -> dict:
    if not CFG_PATH.exists():
        sys.exit(f"Thiếu file cấu hình: {CFG_PATH}")
    return json.loads(CFG_PATH.read_text(encoding="utf-8"))


def save_cfg(cfg: dict):
    CFG_PATH.write_text(json.dumps(cfg, ensure_ascii=False, indent=2), encoding="utf-8")


def require_page_token(cfg: dict) -> tuple[str, str]:
    page_id = cfg.get("page_id", "").strip()
    token = cfg.get("page_access_token", "").strip()
    if not page_id or not token:
        sys.exit("Chưa có page_access_token! Hãy điền app_id, app_secret, user_access_token vào secrets/facebook_config.json rồi chạy: python facebook_manager.py init")
    return page_id, token


def cmd_init(args):
    """Exchange short-lived User Token -> Long-lived User Token -> Permanent Never-Expiring Page Access Token."""
    cfg = load_cfg()
    app_id = cfg.get("app_id", "").strip()
    app_secret = cfg.get("app_secret", "").strip()
    short_token = cfg.get("user_access_token", "").strip()
    if "PASTE_" in app_id or "PASTE_" in app_secret or "PASTE_" in short_token:
        sys.exit("Hãy điền đầy đủ app_id, app_secret và user_access_token vào secrets/facebook_config.json trước!")

    # Step 1: Exchange for long-lived User Access Token (~60 days)
    r1 = requests.get(
        f"{GRAPH_URL}/oauth/access_token",
        params={
            "grant_type": "fb_exchange_token",
            "client_id": app_id,
            "client_secret": app_secret,
            "fb_exchange_token": short_token,
        },
        timeout=30,
    ).json()
    if "access_token" not in r1:
        sys.exit(f"Lỗi đổi Long-lived User Token: {json.dumps(r1, ensure_ascii=False)}")
    long_user_token = r1["access_token"]
    print("1/2 Đã đổi Long-lived User Access Token thành công!")

    # Step 2: Fetch permanent Page Access Token from /me/accounts (and fallback /me/businesses owned_pages)
    r2 = requests.get(
        f"{GRAPH_URL}/me/accounts",
        params={"access_token": long_user_token, "fields": "id,name,access_token,followers_count,fan_count", "limit": 50},
        timeout=30,
    ).json()
    pages = list(r2.get("data", []))
    if not pages:
        # Check Business Portfolios owned_pages / client_pages if business_management is granted
        rb = requests.get(
            f"{GRAPH_URL}/me/businesses",
            params={"access_token": long_user_token, "fields": "id,name,owned_pages{id,name,access_token,fan_count,followers_count},client_pages{id,name,access_token,fan_count,followers_count}"},
            timeout=30,
        ).json()
        for b in rb.get("data", []):
            pages.extend(b.get("owned_pages", {}).get("data", []))
            pages.extend(b.get("client_pages", {}).get("data", []))
    if not pages:
        sys.exit(f"Không tìm thấy Page nào! Chi tiết /me/accounts: {json.dumps(r2, ensure_ascii=False)}")

    target_id = cfg.get("page_id", "").strip()
    chosen = None
    print("Danh sách Page tìm thấy:")
    for p in pages:
        print(f"  - {p.get('name')} (ID={p.get('id')}, fans={p.get('fan_count', 0)})")
        if p.get("id") == target_id:
            chosen = p
    if not chosen:
        chosen = pages[0]
        print(f"Lưu ý: Không khớp chính xác ID {target_id}, tự động chọn Page đầu tiên: {chosen['name']} (ID={chosen['id']})")

    cfg["page_id"] = chosen["id"]
    cfg["page_name"] = chosen["name"]
    cfg["page_access_token"] = chosen["access_token"]
    cfg["user_access_token"] = ""  # clear temporary user token
    save_cfg(cfg)
    print(f"2/2 Đã lưu Permanent Page Access Token cho Page '{chosen['name']}' (ID={chosen['id']})!")


def cmd_status(args):
    cfg = load_cfg()
    page_id, token = require_page_token(cfg)
    info = requests.get(
        f"{GRAPH_URL}/{page_id}",
        params={"fields": "id,name,fan_count,followers_count,link", "access_token": token},
        timeout=30,
    ).json()
    if "error" in info:
        sys.exit(f"Lỗi API: {json.dumps(info, ensure_ascii=False)}")
    print(f"=== Facebook Page: {info.get('name')} ===")
    print(f"  Page ID   : {info.get('id')}")
    print(f"  Likes     : {info.get('fan_count', 0)}")
    print(f"  Followers : {info.get('followers_count', 0)}")
    print(f"  Link      : {info.get('link', '')}")

    reels = requests.get(
        f"{GRAPH_URL}/{page_id}/video_reels",
        params={"fields": "id,description,created_time,status,permalink_url", "limit": 5, "access_token": token},
        timeout=30,
    ).json()
    items = reels.get("data", [])
    if items:
        print("  5 Reels gần nhất:")
        for it in items:
            desc = (it.get("description") or "").replace("\n", " ")[:60]
            print(f"    - ID={it['id']} | {it.get('created_time')} | {desc}")
    else:
        print("  Chưa có Reels nào trên Page.")


def cmd_post_reel(args):
    """Official Meta 3-step Facebook Reels Upload & Publish / Schedule API."""
    cfg = load_cfg()
    page_id, token = require_page_token(cfg)
    video_path = Path(args.video)
    if not video_path.exists():
        sys.exit(f"Không tìm thấy video: {video_path}")

    caption = args.caption
    if args.caption_file:
        caption = Path(args.caption_file).read_text(encoding="utf-8").strip()

    # Step 1: Initialize upload session
    print(f"1/3 Khởi tạo phiên tải Reels cho '{video_path.name}'...")
    r1 = requests.post(
        f"{GRAPH_URL}/{page_id}/video_reels",
        data={"upload_phase": "start", "access_token": token},
        timeout=30,
    ).json()
    if "video_id" not in r1:
        sys.exit(f"Lỗi khởi tạo Reels: {json.dumps(r1, ensure_ascii=False)}")
    video_id = r1["video_id"]
    upload_url = r1["upload_url"]
    print(f"  Video ID: {video_id}")

    # Step 2: Upload binary file to rupload.facebook.com
    fsize = video_path.stat().st_size
    print(f"2/3 Đang tải lên {fsize / 1024 / 1024:.2f} MB lên Meta...")
    with open(video_path, "rb") as f:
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
        sys.exit(f"Lỗi upload file lên Meta: {json.dumps(r2, ensure_ascii=False)}")
    print("  Upload file thành công!")

    # Step 3: Finish & Publish (or Schedule!)
    finish_data = {
        "upload_phase": "finish",
        "video_id": video_id,
        "description": caption,
        "access_token": token,
    }
    if args.schedule_unix:
        finish_data["video_state"] = "SCHEDULED"
        finish_data["scheduled_publish_time"] = str(args.schedule_unix)
        print(f"3/3 Đang hẹn lịch đăng Reels (UNIX={args.schedule_unix})...")
    elif args.draft:
        finish_data["video_state"] = "DRAFT"
        print("3/3 Đang lưu Reels ở chế độ Bản nháp (DRAFT)...")
    else:
        finish_data["video_state"] = "PUBLISHED"
        print("3/3 Đang xuất bản Reels lên Fanpage...")

    r3 = requests.post(f"{GRAPH_URL}/{page_id}/video_reels", data=finish_data, timeout=60).json()
    print("Kết quả:", json.dumps(r3, ensure_ascii=False))
    if not r3.get("success"):
        sys.exit(f"Xuất bản Reels thất bại: {json.dumps(r3, ensure_ascii=False)}")

    if args.thumbnail:
        thumb_path = Path(args.thumbnail)
        if not thumb_path.exists():
            print(f"Cảnh báo: Không tìm thấy ảnh bìa {thumb_path}, bỏ qua bước gắn thumbnail.")
        else:
            print("4/4 Đang chờ Meta xử lý xong video để gắn ảnh bìa...")
            for _ in range(30):
                st = requests.get(
                    f"{GRAPH_URL}/{video_id}",
                    params={"fields": "status", "access_token": token},
                    timeout=30,
                ).json()
                proc = st.get("status", {}).get("processing_phase", {}).get("status")
                if proc == "complete":
                    break
                time.sleep(3)
            with open(thumb_path, "rb") as tf:
                rt = requests.post(
                    f"{GRAPH_URL}/{video_id}/thumbnails",
                    data={"access_token": token, "is_preferred": "true"},
                    files={"source": (thumb_path.name, tf, "image/jpeg")},
                    timeout=60,
                ).json()
            print("Kết quả gắn ảnh bìa:", json.dumps(rt, ensure_ascii=False))

    print(f"HOÀN TẤT! Reel ID: {video_id}")


def cmd_reel_status(args):
    cfg = load_cfg()
    _, token = require_page_token(cfg)
    r = requests.get(
        f"{GRAPH_URL}/{args.video_id}",
        params={
            "fields": "id,status,description,scheduled_publish_time,permalink_url,length",
            "access_token": token,
        },
        timeout=30,
    ).json()
    print(json.dumps(r, ensure_ascii=False, indent=2))


def cmd_set_thumbnail(args):
    cfg = load_cfg()
    _, token = require_page_token(cfg)
    thumb_path = Path(args.thumbnail)
    if not thumb_path.exists():
        sys.exit(f"Không tìm thấy ảnh bìa: {thumb_path}")
    with open(thumb_path, "rb") as tf:
        r = requests.post(
            f"{GRAPH_URL}/{args.video_id}/thumbnails",
            data={"access_token": token, "is_preferred": "true"},
            files={"source": (thumb_path.name, tf, "image/jpeg")},
            timeout=60,
        ).json()
    print("Kết quả gắn ảnh bìa:", json.dumps(r, ensure_ascii=False))


def cmd_update_page(args):
    """Update Page about/website/avatar/cover (requires pages_manage_metadata scope)."""
    cfg = load_cfg()
    page_id, token = require_page_token(cfg)

    meta_data = {"access_token": token}
    if args.about_file:
        meta_data["about"] = Path(args.about_file).read_text(encoding="utf-8").strip()
    elif args.about:
        meta_data["about"] = args.about
    if args.website:
        meta_data["website"] = args.website
    if len(meta_data) > 1:
        r_meta = requests.post(f"{GRAPH_URL}/{page_id}", data=meta_data, timeout=30).json()
        print("Cập nhật Giới thiệu/Website:", json.dumps(r_meta, ensure_ascii=False))

    if args.avatar:
        av = Path(args.avatar)
        if not av.exists():
            sys.exit(f"Không tìm thấy avatar: {av}")
        with open(av, "rb") as f:
            r_av = requests.post(
                f"{GRAPH_URL}/{page_id}/picture",
                data={"access_token": token},
                files={"source": (av.name, f, "image/png")},
                timeout=60,
            ).json()
        print("Cập nhật Avatar:", json.dumps(r_av, ensure_ascii=False))

    if args.cover:
        cv = Path(args.cover)
        if not cv.exists():
            sys.exit(f"Không tìm thấy cover: {cv}")
        with open(cv, "rb") as f:
            r_up = requests.post(
                f"{GRAPH_URL}/{page_id}/photos",
                data={"access_token": token, "published": "false"},
                files={"source": (cv.name, f, "image/png")},
                timeout=60,
            ).json()
        print("Tải ảnh bìa lên album:", json.dumps(r_up, ensure_ascii=False))
        photo_id = r_up.get("id")
        if photo_id:
            r_cv = requests.post(
                f"{GRAPH_URL}/{page_id}",
                data={"cover": photo_id, "offset_y": "0", "access_token": token},
                timeout=30,
            ).json()
            print("Gắn ảnh bìa Page:", json.dumps(r_cv, ensure_ascii=False))


def cmd_comments(args):
    cfg = load_cfg()
    page_id, token = require_page_token(cfg)
    posts = requests.get(
        f"{GRAPH_URL}/{page_id}/posts",
        params={"fields": "id,message,created_time,comments.limit(10){id,from,message,created_time}", "limit": args.limit, "access_token": token},
        timeout=30,
    ).json()
    for post in posts.get("data", []):
        msg = (post.get("message") or "").replace("\n", " ")[:55]
        print(f"\nBài viết [{post['id']}]: {msg}")
        for c in post.get("comments", {}).get("data", []):
            author = c.get("from", {}).get("name", "Ẩn danh")
            print(f"  [{c['id']}] {author}: {c.get('message')}")


def cmd_reply(args):
    cfg = load_cfg()
    _, token = require_page_token(cfg)
    r = requests.post(
        f"{GRAPH_URL}/{args.comment_id}/comments",
        data={"message": args.text, "access_token": token},
        timeout=30,
    ).json()
    print("Kết quả trả lời:", json.dumps(r, ensure_ascii=False))


def main():
    p = argparse.ArgumentParser(description="Quản lý & tự động hóa Facebook Page / Reels (Góc Phố Kỳ Lạ)")
    sub = p.add_subparsers(dest="cmd", required=True)

    p_init = sub.add_parser("init", help="Đổi sang Permanent Page Access Token")
    p_init.set_defaults(func=cmd_init)

    p_st = sub.add_parser("status", help="Xem trạng thái Fanpage & 5 Reels mới nhất")
    p_st.set_defaults(func=cmd_status)

    p_reel = sub.add_parser("post-reel", help="Đăng hoặc hẹn lịch Facebook Reel")
    p_reel.add_argument("--video", required=True)
    p_reel.add_argument("--caption", default="")
    p_reel.add_argument("--caption-file", default="")
    p_reel.add_argument("--thumbnail", default="", help="Đường dẫn ảnh bìa (JPEG/PNG) để gắn làm preferred thumbnail")
    p_reel.add_argument("--schedule-unix", type=int, default=0, help="UNIX timestamp hẹn giờ (10 phút -> 29 ngày)")
    p_reel.add_argument("--draft", action="store_true")
    p_reel.set_defaults(func=cmd_post_reel)

    p_rs = sub.add_parser("reel-status", help="Kiểm tra trạng thái chi tiết một Reel theo Video ID")
    p_rs.add_argument("--video-id", required=True)
    p_rs.set_defaults(func=cmd_reel_status)

    p_th = sub.add_parser("set-thumbnail", help="Gắn ảnh bìa ưu tiên cho Facebook Reel đã tải lên")
    p_th.add_argument("--video-id", required=True)
    p_th.add_argument("--thumbnail", required=True)
    p_th.set_defaults(func=cmd_set_thumbnail)

    p_up = sub.add_parser("update-page", help="Cập nhật Giới thiệu, Website, Avatar và Ảnh bìa Page")
    p_up.add_argument("--about", default="")
    p_up.add_argument("--about-file", default="")
    p_up.add_argument("--website", default="")
    p_up.add_argument("--avatar", default="")
    p_up.add_argument("--cover", default="")
    p_up.set_defaults(func=cmd_update_page)

    p_cm = sub.add_parser("comments", help="Đọc bình luận gần nhất")
    p_cm.add_argument("--limit", type=int, default=5)
    p_cm.set_defaults(func=cmd_comments)

    p_rp = sub.add_parser("reply", help="Trả lời bình luận")
    p_rp.add_argument("--comment-id", required=True)
    p_rp.add_argument("--text", required=True)
    p_rp.set_defaults(func=cmd_reply)

    args = p.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
