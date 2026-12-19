import fs from 'node:fs';
import path from 'node:path';
import {fileURLToPath} from 'node:url';

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const SECRETS_DIR = path.resolve(__dirname, '..', 'secrets');
const CLIENT_SECRET_PATH = path.join(SECRETS_DIR, 'client_secret_snack_trouble.json');
const TOKEN_PATH = path.join(SECRETS_DIR, 'token_snack_trouble.json');
const EXPECTED_CHANNEL_ID = 'UC5DmU4BGLiZGHnCe9GTeGKQ';
const EPISODES_ROOT = path.join(__dirname, 'episodes');

function loadClientCredentials() {
  const raw = JSON.parse(fs.readFileSync(CLIENT_SECRET_PATH, 'utf8'));
  const cfg = raw.installed || raw.web;
  if (!cfg?.client_id || !cfg?.client_secret) {
    throw new Error(`Invalid client_secret.json at ${CLIENT_SECRET_PATH}`);
  }
  return cfg;
}

async function getAccessToken() {
  const cfg = loadClientCredentials();
  const tokenData = JSON.parse(fs.readFileSync(TOKEN_PATH, 'utf8'));
  if (tokenData.access_token && tokenData.expires_at && Date.now() < tokenData.expires_at) {
    return tokenData.access_token;
  }
  const body = new URLSearchParams({
    client_id: cfg.client_id,
    client_secret: cfg.client_secret,
    refresh_token: tokenData.refresh_token,
    grant_type: 'refresh_token',
  });
  const res = await fetch('https://oauth2.googleapis.com/token', {
    method: 'POST',
    headers: {'Content-Type': 'application/x-www-form-urlencoded'},
    body,
  });
  const json = await res.json();
  if (!res.ok) {
    throw new Error(`Token refresh failed (${res.status}): ${JSON.stringify(json)}`);
  }
  const updated = {
    ...tokenData,
    access_token: json.access_token,
    expires_at: Date.now() + (json.expires_in - 60) * 1000,
  };
  fs.writeFileSync(TOKEN_PATH, `${JSON.stringify(updated, null, 2)}\n`, 'utf8');
  return updated.access_token;
}

async function ytApi(endpoint, {method = 'GET', token, body = null} = {}) {
  const url = `https://www.googleapis.com/youtube/v3/${endpoint}`;
  const res = await fetch(url, {
    method,
    headers: {
      Authorization: `Bearer ${token}`,
      ...(body ? {'Content-Type': 'application/json'} : {}),
    },
    body: body ? JSON.stringify(body) : undefined,
  });
  const text = await res.text();
  const data = text ? JSON.parse(text) : null;
  if (!res.ok) {
    throw new Error(`YouTube API ${method} ${endpoint} failed (${res.status}): ${JSON.stringify(data)}`);
  }
  return data;
}

async function verifyChannel(token) {
  const res = await ytApi('channels?part=snippet&mine=true', {token});
  const ch = res.items?.[0];
  if (!ch) throw new Error('No YouTube channel found on authenticated account.');
  if (ch.id !== EXPECTED_CHANNEL_ID) {
    throw new Error(`Channel mismatch: got ${ch.id} (${ch.snippet?.title}), expected ${EXPECTED_CHANNEL_ID}`);
  }
  console.log(`[auth] Verified channel: ${ch.snippet?.title} (${ch.id})`);
}

async function uploadThumbnail(token, videoId, thumbPath) {
  const buf = fs.readFileSync(thumbPath);
  const ext = path.extname(thumbPath).toLowerCase();
  const mime = ext === '.png' ? 'image/png' : 'image/jpeg';
  const res = await fetch(
    `https://www.googleapis.com/upload/youtube/v3/thumbnails/set?videoId=${encodeURIComponent(videoId)}`,
    {
      method: 'POST',
      headers: {
        Authorization: `Bearer ${token}`,
        'Content-Type': mime,
        'Content-Length': String(buf.length),
      },
      body: buf,
    },
  );
  const text = await res.text();
  if (!res.ok) {
    throw new Error(`Thumbnail upload failed (${res.status}): ${text}`);
  }
  console.log(`[thumb] Uploaded ${path.basename(thumbPath)} (${(buf.length / 1024).toFixed(0)} KB)`);
}

async function main() {
  const args = process.argv.slice(2);
  const slug = args[0];
  let scheduleIso = null;
  for (let i = 1; i < args.length; i++) {
    if (args[i] === '--schedule' && args[i + 1]) scheduleIso = args[++i];
  }
  if (!slug || !scheduleIso) {
    throw new Error('Usage: node upload_youtube.mjs <slug> --schedule <ISO_UTC>');
  }

  const outDir = path.join(EPISODES_ROOT, slug, 'output');
  const pubPath = path.join(outDir, 'publish.json');
  const pub = JSON.parse(fs.readFileSync(pubPath, 'utf8'));
  const videoPath = path.resolve(outDir, pub.videoFile);
  const thumbPath = path.resolve(outDir, pub.thumbnailFile);

  if (!fs.existsSync(videoPath)) throw new Error(`Missing videoFile: ${videoPath}`);
  if (!fs.existsSync(thumbPath)) throw new Error(`Missing thumbnailFile: ${thumbPath}`);

  const token = await getAccessToken();
  await verifyChannel(token);

  const stat = fs.statSync(videoPath);
  console.log(`[upload] ${slug} (${(stat.size / 1024 / 1024).toFixed(2)} MB) -> schedule ${scheduleIso}`);
  console.log(`  Title: ${pub.title}`);

  const payload = {
    snippet: {
      title: pub.title,
      description: pub.description,
      tags: pub.tags || [],
      categoryId: String(pub.categoryId || '23'),
      defaultLanguage: 'en-US',
      defaultAudioLanguage: 'en-US',
    },
    status: {
      privacyStatus: 'private',
      publishAt: scheduleIso,
      embeddable: true,
      publicStatsViewable: true,
      selfDeclaredMadeForKids: false,
    },
  };

  const initRes = await fetch(
    'https://www.googleapis.com/upload/youtube/v3/videos?uploadType=resumable&part=snippet,status',
    {
      method: 'POST',
      headers: {
        Authorization: `Bearer ${token}`,
        'Content-Type': 'application/json; charset=UTF-8',
        'X-Upload-Content-Length': String(stat.size),
        'X-Upload-Content-Type': 'video/mp4',
      },
      body: JSON.stringify(payload),
    },
  );
  if (!initRes.ok) {
    throw new Error(`Upload init failed (${initRes.status}): ${await initRes.text()}`);
  }
  const uploadUrl = initRes.headers.get('location');
  if (!uploadUrl) throw new Error('Missing resumable upload Location header.');

  const fileBuf = fs.readFileSync(videoPath);
  const putRes = await fetch(uploadUrl, {
    method: 'PUT',
    headers: {
      'Content-Type': 'video/mp4',
      'Content-Length': String(fileBuf.length),
    },
    body: fileBuf,
  });
  const uploaded = await putRes.json();
  if (!putRes.ok) {
    throw new Error(`Video binary upload failed (${putRes.status}): ${JSON.stringify(uploaded)}`);
  }
  const videoId = uploaded.id;
  console.log(`[upload] Video ID: ${videoId}`);

  // Wait for Shorts processing up to 90s before setting custom thumbnail
  for (let w = 0; w < 18; w++) {
    await new Promise((r) => setTimeout(r, 5000));
    try {
      const st = await ytApi(`videos?part=processingDetails&id=${encodeURIComponent(videoId)}`, {token});
      const ps = st.items?.[0]?.processingDetails?.processingStatus;
      if (ps === 'succeeded' || ps === 'failed' || ps === 'terminated') {
        console.log(`[proc] Status=${ps} after ${(w + 1) * 5}s`);
        break;
      }
    } catch {
      // transient poll error
    }
  }

  try {
    await uploadThumbnail(token, videoId, thumbPath);
  } catch (err) {
    console.log(`[warn] Thumbnail upload skipped/failed: ${err.message}`);
  }

  const verified = await ytApi(`videos?part=status,snippet&id=${encodeURIComponent(videoId)}`, {token});
  const item = verified.items?.[0];
  const result = {
    slug,
    videoId,
    title: item?.snippet?.title || pub.title,
    privacyStatus: item?.status?.privacyStatus,
    publishAt: item?.status?.publishAt || null,
    studioUrl: `https://studio.youtube.com/video/${videoId}/edit`,
    shortsUrl: `https://youtube.com/shorts/${videoId}`,
  };
  fs.writeFileSync(path.join(outDir, 'upload_result.json'), `${JSON.stringify(result, null, 2)}\n`, 'utf8');
  console.log(`[verified] ${result.videoId} | ${result.privacyStatus} | publishAt=${result.publishAt}`);
  console.log(`  Studio: ${result.studioUrl}`);
  console.log(`  Shorts: ${result.shortsUrl}`);
}

main().catch((err) => {
  console.error(`Error: ${err.message}`);
  process.exit(1);
});
