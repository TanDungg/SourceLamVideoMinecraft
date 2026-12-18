#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

const float pi = M_PI, tau = pi * 2;
inline float sat(float a) { return max(0.f, min(1.f, a)); }
inline float sm(float a, float b, float x) { float y = sat((x - a) / (b - a)); return y * y * (3 - 2 * y); }

struct V {
 float x, y, z;
 V(float a = 0, float b = 0, float c = 0) : x(a), y(b), z(c) {}
 V operator+(V b) const { return V(x + b.x, y + b.y, z + b.z); }
 V operator-(V b) const { return V(x - b.x, y - b.y, z - b.z); }
 V operator*(float b) const { return V(x * b, y * b, z * b); }
 V operator*(V b) const { return V(x * b.x, y * b.y, z * b.z); }
 V operator-() const { return V(-x, -y, -z); }
 float dot(V b) const { return x * b.x + y * b.y + z * b.z; }
 V cross(V b) const { return V(y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x); }
 float len() const { return sqrtf(dot(*this)); }
 V unit() const { return *this * (1 / max(.00001f, len())); }
};

inline V mix(V a, V b, float p) { return a + (b - a) * p; }
inline V col(int h) { return V((h >> 16) & 255, (h >> 8) & 255, h & 255); }
inline int desatHex(int h, float g) {
 g = sat(g);
 float r = float((h >> 16) & 255), gr = float((h >> 8) & 255), b = float(h & 255);
 float lum = 0.299f * r + 0.587f * gr + 0.114f * b;
 float nr = r + (lum * 0.89f - r) * g;
 float ng = gr + (lum * 0.92f - gr) * g;
 float nb = b + (lum * 0.99f - b) * g;
 return (clamp(int(nr + .5f), 0, 255) << 16) | (clamp(int(ng + .5f), 0, 255) << 8) | clamp(int(nb + .5f), 0, 255);
}
inline int tintWarm(int h, float w) {
 w = sat(w);
 float r = float((h >> 16) & 255), gr = float((h >> 8) & 255), b = float(h & 255);
 int ir = clamp(int(r + (255 - r) * w * 0.52f + .5f), 0, 255);
 int ig = clamp(int(gr + (205 - gr) * w * 0.34f + .5f), 0, 255);
 int ib = clamp(int(b + (140 - b) * w * 0.18f + .5f), 0, 255);
 return (ir << 16) | (ig << 8) | ib;
}

V X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);

struct M {
 V p, x, y, z;
 M(V a = {}, V b = X, V c = Y, V d = Z) : p(a), x(b), y(c), z(d) {}
 V vec(V u) const { return x * u.x + y * u.y + z * u.z; }
 V operator()(V v) const { return p + vec(v); }
 M operator*(const M& b) const { return M((*this)(b.p), vec(b.x), vec(b.y), vec(b.z)); }
};

M at(float x, float y, float z) { return M(V(x, y, z)); }
M rz(float a) { return M({}, V(cosf(a), sinf(a), 0), V(-sinf(a), cosf(a), 0), Z); }
M ry(float a) { return M({}, V(cosf(a), 0, -sinf(a)), Y, V(sinf(a), 0, cosf(a))); }
M rx(float a) { return M({}, X, V(0, cosf(a), sinf(a)), V(0, -sinf(a), cosf(a))); }

struct Box { M m; V d, c; int flag, mat; };
V sun = V(-.48f, .52f, .82f).unit();
const int SH = 2048;

struct Cam {
 V p, l, r, u; float f; int w, h;
 void set(V eye, V look, float lens, int width, int height) {
  p = eye; l = (look - p).unit(); r = l.cross(Z).unit(); u = r.cross(l);
  f = width * lens; w = width; h = height;
 }
 V pr(V pos) const { V q = pos - p; return V(q.dot(r), -q.dot(u), q.dot(l)); }
 V proj(V q) const { float z = 1 / q.z; return V(w * .5f + q.x * f * z, h * .5f + q.y * f * z, z); }
 V ray(int x, int y) const { return l + r * ((x + .5f - w * .5f) / f) + u * ((h * .5f - y - .5f) / f); }
};

struct Pixel { float d = 0; int face = -1; };
struct Face { V n, c; int flag, mat; V center, U, Vv; float du, dv; };

inline float tile(float x, float y) {
 uint32_t h = (uint32_t)(int)floorf(x) * 0x9e3779b1u ^ (uint32_t)(int)floorf(y) * 0x85ebca77u;
 h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15;
 return float(h & 1023) / 511.5f - 1;
}

struct Props {
 vector<Box> boxes;
 vector<Face> faces;
 vector<Pixel> pix, sh;
 vector<V> row, out;
 Cam cam, sc;
 int W, H; float t, focus, ap; V target;

 // Atmospheric lighting & dual local warm lights (lamp + lantern!)
 int sceneMode = 0; // 0=gray twilight town, 1=warm afternoon town, 2=dining room, 3=night workroom, 4=rainy cold town, 5=warm night hug
 V warmLightPos = {0, 0, 1.5f};
 float warmLightRad = 2.6f;
 float warmLightStr = 0.f;
 V lanternLightPos = {0, 0, -50.f}; // Active when Boy carries glowing lantern!
 float lanternLightStr = 0.f;

 mt19937 gen{2026};
 float rd(float a = 0, float b = 1) { return a + (b - a) * (gen() / 4294967296.f); }
 int pick(initializer_list<int> a) { return *(a.begin() + gen() % a.size()); }
 int mat = 0;

 void box(M m, V p, V d, int c, int flag = 0, float k = 1) {
  boxes.push_back({m * M(p), d * .5f, col(c) * k, flag, mat});
 }
 // Dissolving voxel helper: sweeps stone-gray upward with a glowing fiery amber-gold border (like Thumbnail!)
 void boxDissolve(M m, V p, V d, int c, float uPos, float drainProg, float gReturn = 0.f) {
  float j = 0.048f * tile(p.x * 37.f + uPos * 19.f, p.y * 43.f + p.z * 29.f);
  float edge = uPos + j;
  if (drainProg > 0.02f && drainProg < 0.98f && fabsf(edge - drainProg) < 0.058f) {
   // Crisp fiery amber-gold transition edge voxel (matching Thumbnail!)
   int glowCol = (fabsf(edge - drainProg) < 0.026f) ? 0xffd66e : 0xf28c2c;
   box(m, p, d, glowCol, 1);
  } else if (edge < drainProg) {
   int dc = desatHex(c, 1.f - 0.68f * gReturn);
   if (gReturn > 0.f) dc = tintWarm(dc, gReturn * 0.35f);
   box(m, p, d, dc, 0);
  } else {
   box(m, p, d, c, 0);
  }
 }
 void beam(M b, V p, V q, float w, float h, int c) {
  V a = (q - p).unit(), n = (abs(a.z) > .96f ? X : Z).cross(a).unit();
  box(b * M((p + q) * .5f, a, n, a.cross(n)), {}, V((q - p).len() + .006f, w, h), c);
 }
 void view(V c, V l, float f, float aperture = 0.82f, float dist = 0) {
  target = l; focus = dist ? dist : (c - l).len(); ap = aperture;
  cam.set(c, l, f, W, H);
  sc.set(l + sun * 36, l, 1, SH, SH);
 }

 void tri(V a, V b, V c, Pixel* buf, int w, int h, int id) {
  int x0 = max(0, int(ceilf(min({a.x, b.x, c.x}) - .5f))), x1 = min(w - 1, int(floorf(max({a.x, b.x, c.x}) - .5f)));
  int y0 = max(0, int(ceilf(min({a.y, b.y, c.y}) - .5f))), y1 = min(h - 1, int(floorf(max({a.y, b.y, c.y}) - .5f)));
  if (x0 > x1 || y0 > y1) return;
  V e = b - a, g = c - a; float k = e.x * g.y - e.y * g.x; if (fabsf(k) < 1e-7f) return;
  float u = g.y / k, v = -g.x / k, r = -e.y / k, s = e.x / k;
  for (int j = y0; j <= y1; j++) {
   float b0 = (x0 + .5f - a.x) * u + (j + .5f - a.y) * v;
   float c0 = (x0 + .5f - a.x) * r + (j + .5f - a.y) * s;
   Pixel* p = buf + j * w + x0;
   for (int i = 0; i <= x1 - x0; i++) {
    float l = b0 + i * u, m = c0 + i * r;
    if (l >= -.00003f && m >= -.00003f && l + m <= 1.00003f) {
     float d = a.z + e.z * l + g.z * m;
     if (d > p[i].d) p[i] = {d, id};
    }
   }
  }
 }

 void draw(int pass) {
  Cam& a = pass == 0 ? cam : sc;
  Pixel* buf = pass == 0 ? pix.data() : sh.data();
  for (const Box& b : boxes) {
   V p = b.m.p, d = b.d; float rad = d.x + d.y + d.z;
   if (pass == 2 && b.flag > 0) continue;
   V cv = a.pr(p);
   if (pass == 0 && (cv.z + rad < .02f || abs(cv.x) > a.w * .5f / a.f * (cv.z + rad) + rad || abs(cv.y) > a.h * .5f / a.f * (cv.z + rad) + rad)) continue;
   if (pass == 2 && (abs(cv.x) > 8.5f + rad || abs(cv.y) > 8.5f + rad)) continue;
   V eye = pass == 2 ? sun : (a.p - p);
   V axes[3] = {b.m.x, b.m.y, b.m.z}, size[3] = {b.m.x * d.x, b.m.y * d.y, b.m.z * d.z};
   for (int i = 0; i < 3; i++) {
    float dp = eye.dot(axes[i]); if (pass != 2 && fabs(dp) < (&d.x)[i]) continue;
    float dir = dp < 0 ? -1.f : 1.f; V norm = axes[i] * dir;
    V mid = p + size[i] * dir, u = size[(i + 1) % 3], v = size[(i + 2) % 3];
    V quad[4] = {mid - u - v, mid + u - v, mid + u + v, mid - u + v}, q[8]; int m = 0;
    for (V& pt : quad) pt = a.pr(pt);
    for (int j = 0; j < 4; j++) {
     V A = quad[j], B = quad[(j + 1) % 4];
     if (pass == 2) { q[m++] = V(SH * .5f + A.x * (SH / 17.f), SH * .5f + A.y * (SH / 17.f), 60 - A.z); continue; }
     if (A.z >= .025f) q[m++] = a.proj(A);
     if ((A.z >= .025f) != (B.z >= .025f)) q[m++] = a.proj(mix(A, B, (.025f - A.z) / (B.z - A.z)));
    }
    if (m < 3) continue;
    int id = faces.size();
    if (pass != 2) faces.push_back({norm, b.c, b.flag, b.mat, mid, axes[(i + 1) % 3], axes[(i + 2) % 3], (&d.x)[(i + 1) % 3], (&d.x)[(i + 2) % 3]});
    for (int j = 2; j < m; j++) tri(q[0], q[j - 1], q[j], buf, a.w, a.h, id);
   }
  }
 }

 float shadow(V p, float cosA = 1.f) {
  V f = sc.pr(p); float x = SH * .5f + f.x * (SH / 17.f), y = SH * .5f + f.y * (SH / 17.f);
  int i = int(x), j = int(y); if (i < 2 || i >= SH - 2 || j < 2 || j >= SH - 2) return 1;
  float d = 60 - f.z + .018f / max(.13f, cosA); const Pixel* s = &sh[j * SH + i]; float v = 0;
  for (int k = -1; k <= 1; k++) for (int l = -1; l <= 1; l++) v += s[k * SH + l].d <= d;
  return .111111f * v;
 }

 V sky(V r) {
  if (sceneMode == 0) {
   // Rich twilight-indigo fairytale town sky matching Thumbnail.png!
   V base = mix(V(102, 118, 152), V(34, 46, 82), sat(r.z * 2.2f));
   if (r.z > .08f) {
    float st = tile(r.x * 38.f / max(.1f, r.z), r.y * 38.f / max(.1f, r.z));
    if (st > 0.94f) base = base + V(120, 128, 155) * ((st - 0.94f) * 14.f);
   }
   return base;
  } else if (sceneMode == 1) {
   float glow = sat((r.dot(sun) - .4f) * 2.f);
   return mix(V(238, 206, 174), V(94, 146, 204), sm(-.05f, .48f, r.z)) + V(100, 80, 48) * (glow * glow * glow);
  } else if (sceneMode == 4) {
   return mix(V(78, 102, 138), V(24, 38, 70), sat(r.z * 2.3f));
  } else if (sceneMode == 5) {
   V base = mix(V(78, 68, 112), V(18, 26, 62), sat(r.z * 2.4f));
   if (r.z > .08f) {
    float st = tile(r.x * 42.f / max(.1f, r.z), r.y * 42.f / max(.1f, r.z));
    if (st > 0.93f) base = base + V(140, 145, 175) * ((st - 0.93f) * 14.f);
   }
   return base;
  }
  return mix(V(38, 48, 82), V(16, 22, 48), sat(r.z * 2.f));
 }

 V lit(const Face& f, V p, V r, float z, float ao = 1) {
  float a = f.n.dot(sun);
  float b = (sceneMode == 2 || sceneMode == 3) ? max(0.f, a) * 0.22f : (a > 0 ? a * shadow(p, a) : 0);
  float top = f.n.z, side = f.n.x;
  V amb = V(.80f, .84f, .94f) + V(.11f, .12f, .12f) * top + V(.06f, .05f, .035f) * side;
  V c = f.c * (amb * ao + V(.46f, .37f, .24f) * b);

  if (f.flag == 1) {
   float elev = sat(.5f + (p.z - f.center.z) / (.01f + 2 * (f.du * fabsf(f.U.z) + f.dv * fabsf(f.Vv.z))));
   return f.c * V(1.26f, 1.20f + (1 - elev) * .12f, 1.18f + (1 - elev) * .25f);
  }
  if (f.flag == 2 || f.flag == 7) return f.c;

  if (f.flag == 0) {
   float fres = 1 - sat(fabsf(f.n.dot(r)));
   float edge = fres * fres * fres;
   V d = p - f.center;
   float u = d.dot(f.U), v = d.dot(f.Vv);
   float du = f.du - fabsf(u), dv = f.dv - fabsf(v);
   float fw = z / cam.f;
   float bev = min(f.mat == 0 ? .007f : .004f, .24f * min(f.du, f.dv));
   float el = 1 - sm(bev * .16f, bev + fw * .7f, min(du, dv));
   V en = (du < dv ? f.U * (u > 0 ? 1 : -1) : f.Vv * (v > 0 ? 1 : -1));
   float light = en.dot(V(-.57f, -.43f, .87f));
   float amount = el * sat(bev / max(1e-5f, fw));
   float gx = u + f.du, gy = v + f.dv;
   float amp = 0;
   if (f.mat == 0) amp = .056f * tile(gx * 18, gy * 18) + .028f * tile(gx * 9, gy * 9);
   else if (f.mat == 1) amp = .062f * tile(gx * 56, gy * 7) + .024f * tile(gx * 80, gy * 18);
   else if (f.mat == 2) amp = .022f * tile(gx * 68, gy * 68) + .014f * tile(gx * 32, gy * 32);
   else if (f.mat == 3) amp = .072f * tile(gx * 58, gy * 24);
   else if (f.mat == 6) amp = .012f * tile(gx * 42, gy * 42);
   float up = sat(.5f + .5f * (u * f.U.z / (f.du + .00001f) + v * f.Vv.z / (f.dv + .00001f)));
   c = c * (1 + amp * (1 - sm(.009f, .034f, fw)) + .10f * (up - .5f) + amount * (.075f * light - .025f));
   c = c + V(32, 29, 25) * (edge * (.25f + b) + amount * (.34f + max(0.f, light) * .88f));
   if (f.mat == 2) {
    float rim = sat(.24f + f.n.dot(V(.22f, -.44f, .85f)));
    c = c + V(14, 11, 8) * (rim * (.35f + .65f * up));
   }
  }

  // Warm local point light from Boy's handheld lantern! (Bounces golden warmth onto Boy, Mom & wet cobbles!)
  if (lanternLightStr > 0.01f) {
   V lv = lanternLightPos - p;
   float ld = lv.len();
   float fall = (1.f - sm(0.08f, 2.35f, ld));
   fall *= fall;
   float ndl = max(0.18f, f.n.dot(lv * (1.f / max(.01f, ld))));
   c = c + V(95, 58, 16) * (fall * ndl * lanternLightStr);
  }

  // Scene-specific atmospheric lighting & wet cobblestone golden lamp reflections
  if (sceneMode == 0) {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 1.04f : 0.84f;
   c = c * V(.78f, .84f, .96f) * chBoost + V(7, 11, 22);
   // Subtle warm golden streetlamp sheen on wet cobblestones (like Thumbnail!)
   if (p.z < .03f && f.mat == 0) {
    float lampNear = 0.5f + 0.5f * cosf(p.x * (tau / 5.0f));
    float sheen = powf(sat(lampNear * (0.65f + 0.35f * sinf(p.y * 28.f + p.x * 11.f))), 3.5f);
    c = c + V(46, 29, 10) * sheen * (0.45f + 0.55f * sat(1.f - fabsf(p.y) / 2.6f));
   }
  } else if (sceneMode == 2) {
   float dl = (p - warmLightPos).len();
   float spot = 1.f - sm(0.4f, warmLightRad, dl);
   c = c * mix(V(.60f, .62f, .76f), V(1.13f, .98f, .84f), spot) + V(28, 13, 2) * spot;
  } else if (sceneMode == 3) {
   float dl = (p - warmLightPos).len();
   float spot = 1.f - sm(0.25f, warmLightRad, dl);
   c = c * mix(V(.32f, .42f, .66f), V(1.16f, .97f, .78f), spot) + V(40, 19, 3) * spot + V(4, 8, 18);
  } else if (sceneMode == 4) {
   float dl = (p - warmLightPos).len();
   float spot = 1.f - sm(0.35f, 2.2f, dl);
   c = c * mix(V(.46f, .58f, .78f), V(1.02f, .94f, .86f), max(spot * 0.7f, (f.mat >= 2 ? 0.58f : 0.f))) + V(8, 16, 28);
   if (p.z < .03f && f.mat == 0) {
    float gl = powf(sat(.48f + .48f * cosf(1.5f * (p.x + .12f * sinf(p.y * 42)))), 4.5f);
    c = c * V(.72f, .82f, .98f) + V(54, 34, 12) * gl;
   }
  } else if (sceneMode == 5) {
   float dl = (p - warmLightPos).len();
   float spot = 1.f - sm(0.25f, warmLightRad, dl);
   c = c * mix(V(.44f, .50f, .74f), V(1.15f, .98f, .82f), max(spot, (f.mat >= 2 ? 0.48f : 0.f))) + V(44, 21, 4) * (spot * warmLightStr) + V(6, 10, 22);
   if (p.z < .03f && f.mat == 0) {
    float sheen = powf(sat(0.55f + 0.45f * cosf(p.x * (tau / 5.0f))), 3.f);
    c = c + V(48, 30, 10) * sheen;
   }
  }

  float haze = (sceneMode == 2 || sceneMode == 3) ? 0.f : (1 - expf(-max(0.f, z - 3.8f) * .024f));
  V fogCol = (sceneMode == 1) ? V(215, 205, 194) : (sceneMode == 4 ? V(88, 112, 146) : (sceneMode == 5 ? V(54, 62, 102) : V(108, 122, 152)));
  return mix(c, fogCol, haze);
 }

 float aoAt(int x, int y, V r, V n, float z) {
  int base = y * W + x; float ao = 0;
  float rad = min(W * .06f, cam.f * .09f / z);
  for (int i = 0; i < 12; i++) {
   static const float ax[] = {1, 0, -1, 0, .7f, -.7f, -.7f, .7f, 1, 0, -1, 0};
   static const float ay[] = {0, 1, 0, -1, .7f, .7f, -.7f, -.7f, 0, 1, 0, -1};
   float rs = i < 4 ? max(1.f, rad * .12f) : i < 8 ? rad * .42f : rad;
   int dx = roundf(rs * ax[i]), dy = roundf(rs * ay[i]);
   if (x + dx < 0 || x + dx >= W || y + dy < 0 || y + dy >= H) continue;
   float dd = pix[base + dy * W + dx].d; if (!dd) continue;
   float oz = 1 / dd; if (fabsf(oz - z) > .21f) continue;
   V delta = r * (oz - z) + (cam.r * dx - cam.u * dy) * (oz / cam.f);
   float dist = delta.len(); if (dist < .0003f) continue;
   ao += max(0.f, n.dot(delta) / dist - .09f) * sat(1 - dist / .21f);
  }
  return 1 - min(.42f, ao * .096f);
 }

 void render(int w, int h, float time) {
  W = w; H = h; t = time;
  pix.assign(W * H, Pixel{});
  sh.assign(SH * SH, Pixel{});
  faces.clear(); boxes.clear();
  faces.reserve(95000); boxes.reserve(24000);
  lanternLightPos = {0, 0, -50.f};
  lanternLightStr = 0.f;
  scene();
  draw(2);
  draw(0);
  row.resize(W * H); out.resize(W * H);

  // Fast downsampled emissive glow buffer (W/8 x H/8) for soft cinematic Bloom!
  int bw = max(1, W / 8), bh = max(1, H / 8);
  vector<V> glowA(bw * bh, V{}), glowB(bw * bh, V{});

  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
   int i = y * W + x; V r = cam.ray(x, y); auto px = pix[i];
   float z = px.d ? 1 / px.d : 150; V p = cam.p + r * z;
   if (px.face < 0) row[i] = sky(r.unit());
   else {
    const auto& f = faces[px.face];
    V c = lit(f, p, r.unit(), z, aoAt(x, y, r, f.n, z));
    row[i] = c;
    if (f.flag == 1) {
     int bx = min(bw - 1, x / 8), by = min(bh - 1, y / 8);
     glowA[by * bw + bx] = glowA[by * bw + bx] + c * (1.f / 64.f);
    }
   }
  }

  // 2-pass separable Gaussian bloom blur on W/8 x H/8 buffer (super fast ~3ms!)
  static const float kw[9] = {0.175f, 0.160f, 0.125f, 0.085f, 0.050f, 0.025f, 0.011f, 0.004f, 0.001f};
  for (int pass = 0; pass < 2; pass++) {
   for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++) {
    V sum = glowA[y * bw + x] * kw[0];
    for (int k = 1; k < 9; k++) {
     int x1 = max(0, x - k), x2 = min(bw - 1, x + k);
     sum = sum + (glowA[y * bw + x1] + glowA[y * bw + x2]) * kw[k];
    }
    glowB[y * bw + x] = sum;
   }
   for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++) {
    V sum = glowB[y * bw + x] * kw[0];
    for (int k = 1; k < 9; k++) {
     int y1 = max(0, y - k), y2 = min(bh - 1, y + k);
     sum = sum + (glowB[y1 * bw + x] + glowB[y2 * bw + x]) * kw[k];
    }
    glowA[y * bw + x] = sum;
   }
  }

  // DoF + Soft Bloom Composite + Vignette + Warm Grade + Highlight Rolloff
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
   int i = y * W + x; V c = row[i]; float d = pix[i].d;
   float a = sat((fabsf(1 - focus * d) - .28f) * 1.05f) * ap * W * .0018f;
   if (a > .85f) {
    V sum = c; float weight = 1;
    for (int j = 0; j < 12; j++) {
     static const auto disk = []() { array<V, 12> m; for (int k = 0; k < 12; k++) m[k] = V(cosf(k * 2.4f), sinf(k * 2.4f)) * sqrtf((k + .5f) / 12.f); return m; }();
     int l = clamp(int(x + disk[j].x * a + .5f), 0, W - 1);
     int b = clamp(int(y + disk[j].y * a + .5f), 0, H - 1);
     int idx = b * W + l;
     if (d < 1 / focus && pix[idx].d > d + .16f / focus) continue;
     sum = sum + row[idx]; weight += 1;
    }
    c = sum * (1 / weight);
   }
   // Bilinear sample soft bloom halo!
   float fx = (x + .5f) / 8.f - .5f, fy = (y + .5f) / 8.f - .5f;
   int x0 = clamp(int(floorf(fx)), 0, bw - 1), x1 = min(bw - 1, x0 + 1);
   int y0 = clamp(int(floorf(fy)), 0, bh - 1), y1 = min(bh - 1, y0 + 1);
   float tx = sat(fx - x0), ty = sat(fy - y0);
   V b0 = mix(glowA[y0 * bw + x0], glowA[y0 * bw + x1], tx);
   V b1 = mix(glowA[y1 * bw + x0], glowA[y1 * bw + x1], tx);
   V bloom = mix(b0, b1, ty);
   c = c + bloom * 0.48f;

   float U = (x - W * .5f) / W, v = (y - H * .5f) / H;
   c = c * (1 - .22f * (U * U + v * v));
   float hugGlow = sm(48.8f, 52.8f, t) * (.09f + .26f * sat(.9f - v * 1.6f - U * U * 2.6f));
   c = c * V(1 + hugGlow * .28f, 1 + hugGlow * .08f, 1 - hugGlow * .16f) + V(28, 12, 2) * hugGlow;
   float fb = (t >= 31.0f && t < 41.4f) ? 0.08f : 0.f;
   c = c * V(1 + fb, 1 + fb * .3f, 1 - fb * .5f);
   for (int l = 0; l < 3; l++) { float& q = (&c.x)[l]; if (q > 228) q = 228 + (q - 228) * 28.f / (28.f + q - 228); }
   out[i] = c;
  }
 }

 // --- ASSETS & EFFECTS ---
 void colorParticles(V center, float dt, int colA, int colB, int count = 52) {
  if (dt < 0.f || dt > 2.6f) return;
  float fade = 1.f - sm(1.3f, 2.6f, dt);
  if (fade <= .01f) return;
  for (int k = 0; k < count; k++) {
   float ang = k * 2.39996f;
   float r0 = 0.06f + 0.22f * ((k * 7) % 11) / 10.f;
   float spd = 0.26f + 0.38f * ((k * 5) % 9) / 8.f;
   float rise = dt * spd + 0.06f * sinf(dt * 4 + k);
   float spread = r0 + dt * (0.14f + 0.12f * ((k * 3) % 5) / 4.f);
   float sz = (0.017f + 0.016f * (k % 3)) * fade;
   V pos = center + V(cosf(ang + dt * 0.7f) * spread, sinf(ang + dt * 0.7f) * spread, rise);
   box(at(pos.x, pos.y, pos.z) * rz(dt * 3 + k) * ry(dt * 2 + k), {}, {sz, sz, sz}, (k % 3 == 0 ? 0xffe485 : (k % 2 ? colA : colB)), 1);
  }
 }

 void heartVoxel(V p, float scale) {
  if (scale <= 0.01f) return;
  float d = 0.048f * scale;
  M h = at(p.x, p.y, p.z) * rz(.08f * sinf(t * 4.5f));
  string pat[] = {"0110110", "1111111", "1111111", "0111110", "0011100", "0001000"};
  for (int i = 0; i < 6; i++) for (int k = 0; k < 7; k++) if (pat[i][k] == '1') {
   box(h, {(k - 3) * d, 0, (2 - i) * d}, {d * 1.02f, d * 1.25f, d * 1.02f},
       (i == 1 && k == 1) ? 0xffd0b0 : (i >= 3 ? 0xe82848 : 0xff5268), 1);
  }
 }

 void handheldLantern(V handPos, float yaw, float glowStr = 0.85f) {
  M lm = at(handPos.x, handPos.y, handPos.z - 0.14f) * rz(yaw + 0.08f * sinf(t * 3.5f));
  mat = 0;
  // Iron handle ring
  box(lm, {0, 0, .135f}, {.09f, .02f, .022f}, 0x26222c);
  for (int s : {-1, 1}) box(lm, {s * .045f, 0, .105f}, {.02f, .02f, .065f}, 0x26222c);
  // Stepped vintage lantern roof cap & base
  box(lm, {0, 0, .068f}, {.115f, .115f, .028f}, 0x322b36);
  box(lm, {0, 0, .048f}, {.155f, .155f, .026f}, 0x2a2430);
  box(lm, {0, 0, -.092f}, {.150f, .150f, .030f}, 0x2a2430);
  // 4 corner struts
  for (int ix : {-1, 1}) for (int iy : {-1, 1})
   box(lm, {ix * .062f, iy * .062f, -.022f}, {.020f, .020f, .135f}, 0x26222c);
  // Bright glowing warm amber candle glass core (flag=1 -> creates soft Bloom!)
  box(lm, {0, 0, -.022f}, {.102f, .102f, .118f}, 0xffc852, 1);
  box(lm, {0, 0, -.026f}, {.055f, .055f, .072f}, 0xfff5be, 1);
  // Register live point light at lantern position!
  lanternLightPos = {handPos.x, handPos.y, handPos.z - 0.16f};
  lanternLightStr = glowStr;
 }

 void streetLamp(float x, float y, float h, bool warm) {
  M I;
  mat = 0;
  box(I, {x, y, h * .5f}, {.095f, .095f, h}, 0x252a38);
  box(I, {x, y, .18f}, {.22f, .22f, .36f}, 0x1e2230);
  box(I, {x, y, .40f}, {.15f, .15f, .10f}, 0x2a3040);
  box(I, {x, y, h}, {.24f, .24f, .07f}, 0x202432);
  box(I, {x, y, h + .17f}, {.19f, .19f, .27f}, warm ? 0xffd578 : 0xc4d0dc, 1);
  if (warm) box(I, {x, y, h + .17f}, {.10f, .10f, .16f}, 0xfff7cc, 1);
  for (int i : {-1, 1}) for (int j : {-1, 1})
   box(I, {x + i * .10f, y + j * .10f, h + .17f}, {.024f, .024f, .28f}, 0x202432);
  box(I, {x, y, h + .34f}, {.32f, .32f, .075f}, 0x272b3a);
  box(I, {x, y, h + .42f}, {.15f, .15f, .08f}, 0x32374a);
 }

 void townStreet(float desatEnv, bool warmLamps, bool rainy) {
  M I;
  mat = 0;
  // Detailed beveled micro-cobblestone avenue (like Thumbnail!) grounded around z = 0.0
  for (int i = -24; i <= 24; i++) {
   for (int j = -4; j <= 4; j++) {
    float cx = i * 0.64f + (j % 2 ? 0.30f : 0.f);
    float cy = j * 0.54f;
    float dz = 0.004f * tile(i * 3.f, j * 5.f);
    int c = desatHex(pick({0x565e70, 0x626a7c, 0x4c5464, 0x6b7384, 0x5d6474}), desatEnv * 0.72f);
    box(I, {cx, cy, -.045f + dz}, {0.61f, 0.51f, 0.09f}, c);
   }
  }
  // Raised stone sidewalks on both sides (y = +/- 2.6..4.8, z = 0.08)
  for (int si : {-1, 1}) {
   for (int i = -20; i <= 20; i++) {
    int curb = desatHex(pick({0x7c8290, 0x89909e, 0x727885}), desatEnv * 0.8f);
    box(I, {i * 1.0f, si * 3.45f, .04f}, {0.98f, 2.2f, .08f}, curb);
    if (i % 5 == 0) streetLamp(i * 1.0f, si * 2.48f, 1.88f, warmLamps);
   }
   // Charming 2-story European townhouses lining the street (extended -6..5)
   for (int j = -6; j <= 5; j++) {
    float hx = j * 3.85f;
    float hy = si * 5.85f;
    M hm = at(hx, hy, 0.08f) * rz(si > 0 ? 0.f : pi);
    int wall = desatHex(pick({0xc9b49c, 0xb8a38f, 0xb09b8d, 0xc4ae90}), desatEnv * 0.80f);
    int roof = desatHex(pick({0x703936, 0x3b495e, 0x63403c, 0x3f4e60}), desatEnv * 0.80f);
    int trim = desatHex(0x4c362e, desatEnv * 0.82f);
    box(hm, {0, 0, 1.75f}, {3.55f, 3.0f, 3.5f}, wall);
    for (int k = 0; k < 7; k++) {
     box(hm, {0, 0, 3.55f + k * .22f}, {3.65f - k * .46f, 3.05f, .23f}, wall);
     for (int s : {-1, 1})
      box(hm, {s * (1.85f - .24f * k), 0, 3.52f + k * .22f}, {.38f, 3.35f, .26f}, roof);
    }
    for (float bx : {-1.72f, -.58f, .58f, 1.72f}) box(hm, {bx, -1.52f, 1.75f}, {.11f, .12f, 3.5f}, trim);
    for (float bz : {.22f, 1.75f, 3.42f}) box(hm, {0, -1.52f, bz}, {3.6f, .13f, .11f}, trim);
    for (float wx : {-1.12f, 0.f, 1.12f}) for (float wz : {.95f, 2.55f}) {
     box(hm, {wx, -1.56f, wz}, {.76f, .14f, .92f}, trim);
     if (wx == 0.f && wz < 1.5f) {
      box(hm, {0, -1.57f, .68f}, {.78f, .14f, 1.36f}, desatHex(0x4f3024, desatEnv));
      box(hm, {.24f, -1.66f, .68f}, {.08f, .08f, .08f}, desatHex(0xe8b848, desatEnv));
      continue;
     }
     int winCol = warmLamps ? 0xffbf58 : desatHex(0x8ea4be, 0.65f);
     box(hm, {wx, -1.64f, wz}, {.60f, .06f, .76f}, winCol, warmLamps ? 1 : 0);
     box(hm, {wx, -1.69f, wz}, {.06f, .06f, .80f}, trim);
     box(hm, {wx, -1.69f, wz}, {.66f, .06f, .06f}, trim);
     // Window sill & flower box
     box(hm, {wx, -1.72f, wz - .48f}, {.82f, .20f, .09f}, trim);
    }
    // Striped shop awning on alternating houses
    if ((j + 10) % 2 == 0) {
     int awnA = desatHex(0x8f3a40, desatEnv * 0.8f), awnB = desatHex(0xd8cbb8, desatEnv * 0.8f);
     for (int s = 0; s < 5; s++)
      box(hm * at(-0.96f + s * .22f, -1.82f, 1.55f) * rx(0.32f), {}, {.21f, .52f, .06f}, (s % 2 ? awnA : awnB));
    }
    // Hanging warm street lantern
    if (warmLamps && (j % 2 == 0)) {
     box(hm, {1.45f, -1.82f, 1.95f}, {.18f, .18f, .28f}, 0xffbe52, 1);
     box(hm, {1.45f, -1.82f, 2.12f}, {.22f, .22f, .05f}, 0x262230);
    }
   }
  }
  // Iconic misty Clock Tower at end of street (x = 17.5)
  {
   M ct = at(17.5f, 0.f, 0.f);
   int stone = desatHex(0x646c7e, desatEnv * 0.68f);
   box(ct, {0, 0, 3.6f}, {3.2f, 3.2f, 7.2f}, stone);
   box(ct, {0, 0, 7.6f}, {3.5f, 3.5f, 1.0f}, desatHex(0x4b5366, desatEnv * 0.68f));
   for (int k = 0; k < 6; k++) box(ct, {0, 0, 8.2f + k * .48f}, {3.0f - k * .46f, 3.0f - k * .46f, .50f}, desatHex(0x353e54, desatEnv * 0.68f));
   box(ct, {-1.64f, 0, 6.2f}, {.10f, 1.45f, 1.45f}, warmLamps ? 0xffe4a8 : 0xcbd4e0, 1);
   box(ct, {-1.70f, 0, 6.45f}, {.08f, .10f, .55f}, 0x24202e);
   box(ct, {-1.70f, .20f, 6.2f}, {.08f, .45f, .10f}, 0x24202e);
  }
  if (rainy) {
   mat = 0;
   for (int j = 0; j < 2600; j++) {
    float rxp = rd(-6.5f, 6.5f), ryp = rd(-3.0f, 3.0f), rzp = fmodf(rd(0, 4.5f) + 320.f - t * rd(4.8f, 7.6f), 4.5f);
    if ((V(rxp, ryp, rzp) - cam.p).len() < .55f) continue;
    if (rzp > .15f) box(at(rxp, ryp, rzp) * ry(-.07f), {}, {.006f, .006f, rd(.07f, .16f)}, pick({0x7fa2c8, 0x9ec0e0, 0x6b88ad}), 7);
   }
  }
 }

 void diningRoom() {
  M I;
  mat = 1;
  for (int j = -10; j <= 10; j++) box(I, {j * .28f, 0, -.05f}, {.276f, 6.2f, .10f}, j % 2 ? 0x9c5a34 : 0x8f502c);
  for (int j = 0; j < 20; j++) box(I, {0, 1.88f, j * .19f}, {6.4f, .14f, .188f}, j % 2 ? 0x7d4c38 : 0x724432);
  for (int j = 0; j < 20; j++) box(I, {-2.65f, 0, j * .19f}, {.14f, 4.4f, .188f}, j % 2 ? 0x784836 : 0x6e4030);
  box(I, {0.2f, 1.78f, 1.38f}, {1.62f, .12f, 1.16f}, 0x452c24);
  box(I, {0.2f, 1.74f, 1.38f}, {1.48f, .04f, 1.02f}, 0x263e66, 2);
  for (int k = 0; k < 18; k++) box(I, {0.2f + rd(-.65f, .65f), 1.71f, 1.38f + rd(-.42f, .42f)}, {.022f, .01f, .022f}, 0xdce8ff, 1);
  box(I, {0.2f, 1.70f, 1.38f}, {.06f, .06f, 1.06f}, 0x4e3226);
  box(I, {0.2f, 1.70f, 1.38f}, {1.54f, .06f, .06f}, 0x4e3226);
  box(I, {0.2f, 1.66f, 0.78f}, {1.80f, .24f, .08f}, 0x9c623a);
  box(I, {0, 0.1f, 2.35f}, {.035f, .035f, .95f}, 0x2a2228);
  box(I, {0, 0.1f, 1.88f}, {.42f, .42f, .14f}, 0xc86438);
  box(I, {0, 0.1f, 1.77f}, {.26f, .26f, .14f}, 0xffd278, 1);
  box(I, {0, 0.1f, 0.58f}, {1.38f, 0.92f, 0.08f}, 0xb56d3d);
  for (int sx : {-1, 1}) for (int sy : {-1, 1})
   box(I, {sx * 0.58f, 0.1f + sy * 0.36f, 0.28f}, {.09f, .09f, 0.56f}, 0x7d4526);
  for (int sx : {-1, 1}) {
   float cx = sx * 0.94f;
   box(I, {cx, 0.1f, 0.34f}, {.42f, .42f, .06f}, 0x8f522e);
   for (int lx : {-1, 1}) for (int ly : {-1, 1})
    box(I, {cx + lx * .16f, 0.1f + ly * .16f, 0.16f}, {.06f, .06f, .32f}, 0x6e3d22);
   box(I, {cx + sx * .18f, 0.1f, 0.64f}, {.06f, .42f, .56f}, 0x854a28);
  }
  mat = 0;
 }

 void nightWorkRoom() {
  M I;
  mat = 1;
  for (int j = -10; j <= 10; j++) box(I, {j * .28f, 0, -.05f}, {.276f, 6.2f, .10f}, j % 2 ? 0x7a482c : 0x6f4026);
  for (int j = 0; j < 20; j++) box(I, {0, 1.88f, j * .19f}, {6.4f, .14f, .188f}, j % 2 ? 0x454a66 : 0x3d425c);
  box(I, {-1.65f, 1.75f, 0.96f}, {0.95f, .18f, 1.92f}, 0x523226);
  box(I, {-1.65f, 1.72f, 0.96f}, {0.78f, .10f, 1.80f}, 0x1e2236, 2);
  box(I, {0.65f, 1.76f, 1.72f}, {.56f, .09f, .56f}, 0x5a3626);
  box(I, {0.65f, 1.72f, 1.72f}, {.44f, .06f, .44f}, 0xfff0d0, 1);
  box(I, {0.65f, 1.68f, 1.81f}, {.036f, .04f, .19f}, 0x241c2a);
  box(I, {0.69f, 1.68f, 1.79f}, {.030f, .04f, .13f}, 0x8a2828);
  box(I, {0.45f, 0.95f, 0.58f}, {1.45f, 0.80f, 0.08f}, 0x915633);
  for (int sx : {-1, 1}) for (int sy : {-1, 1})
   box(I, {0.45f + sx * .62f, 0.95f + sy * .30f, 0.28f}, {.08f, .08f, .56f}, 0x613820);
  box(I, {0.96f, 1.05f, 0.65f}, {.18f, .18f, .06f}, 0x45322c);
  beam(I, {0.96f, 1.05f, 0.66f}, {0.82f, 1.02f, 1.05f}, .045f, .045f, 0x5c4238);
  box(I, {0.74f, 0.98f, 1.02f}, {.26f, .24f, .18f}, 0xd67438);
  box(I, {0.74f, 0.98f, 0.92f}, {.16f, .16f, .14f}, 0xffd578, 1);
  mat = 2;
  box(I, {0.32f, 0.88f, 0.65f}, {.38f, .30f, .06f}, 0x248280);
  box(I, {0.02f, 1.12f, 0.67f}, {.07f, .07f, .10f}, 0xe85d63);
  box(I, {0.14f, 1.15f, 0.67f}, {.07f, .07f, .10f}, 0xffca54);
  mat = 1;
  box(I, {0.35f, 0.28f, 0.34f}, {.42f, .42f, .06f}, 0x7a4426);
  for (int lx : {-1, 1}) for (int ly : {-1, 1})
   box(I, {0.35f + lx * .16f, 0.28f + ly * .16f, 0.16f}, {.06f, .06f, .32f}, 0x5c321c);
  mat = 0;
 }

 // === CHARACTER 1: MICRO-VOXEL BOY (Exact match to Avatar.png & Thumbnail.png!) ===
 void boy(M m, float pose, float feeling, float armLift, float walk, float lookYaw,
          bool wearMomCoat = false, bool holdLantern = false, bool sitting = false) {
  mat = 2;
  float cycle = walk * tau;
  float bob = (sitting || walk < 0) ? 0.f : .024f * abs(cosf(cycle));
  M h = m * at(0, 0, sitting ? .37f : (.58f + bob));
  M torso = h * ry(pose * .35f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };

  int hdA = wearMomCoat ? 0xe05559 : 0x1e6f6e;
  int hdB = wearMomCoat ? 0xec676a : 0x248280;
  int hdDk = wearMomCoat ? 0xb83c42 : 0x155252;
  int scA = 0xf0b238, scB = 0xd99626;

  // Dark denim pants pelvis
  B(h, 0, 0, 0, .24f, .33f, .16f, 0x26344d);
  // Layered micro-voxel hoodie torso (with pocket, hem, zipper & stepped shoulders)
  B(torso, 0, 0, .21f, .25f, .36f, .37f, hdA);
  B(torso, 0, 0, .23f, .262f, .34f, .31f, hdB);
  B(torso, 0, 0, .05f, .27f, .38f, .075f, hdDk); // bottom rib hem
  // Front kangaroo pockets (left & right stepped)
  for (int s : {-1, 1}) {
   B(torso, .132f, s * .10f, .125f, .026f, .12f, .11f, hdDk);
   B(torso, .138f, s * .10f, .125f, .016f, .105f, .092f, hdB);
  }
  // Center zipper & inner dark shirt tee
  B(torso, .130f, 0, .23f, .020f, .055f, .32f, 0x3b3532);
  B(torso, .138f, 0, .22f, .014f, .016f, .30f, 0x1a1e26);
  // Chunky hood draped in stepped layers behind neck (exact Avatar look!)
  B(torso, -.095f, 0, .38f, .18f, .43f, .14f, hdDk);
  B(torso, -.135f, 0, .41f, .11f, .37f, .11f, hdB);
  for (int s : {-1, 1}) B(torso, -.01f, s * .19f, .40f, .16f, .085f, .11f, hdA);
  // Layered chunky golden-amber scarf wrapped tightly around neck (ZERO neck gap!)
  B(torso, .02f, 0, .41f, .245f, .31f, .085f, scA);
  B(torso, .03f, 0, .455f, .215f, .27f, .060f, scB);
  B(torso, .04f, .03f, .38f, .255f, .16f, .065f, 0xffc64d);
  B(torso, .01f, 0, .495f, .165f, .165f, .095f, 0xf2b484); // clean neck into head
  // Cream hoodie drawstrings
  for (int s : {-1, 1}) {
   B(torso, .142f, s * .082f, .315f, .018f, .018f, .145f, 0xd8cdb4);
   B(torso, .144f, s * .082f, .240f, .022f, .022f, .026f, 0xb8ad94);
  }

  for (int s : {-1, 1}) {
   M side = torso * at(0, s * .225f, .325f);
   bool isLanternArm = holdLantern && (s == -1);
   float a = isLanternArm ? -0.32f : (sitting ? (-.52f - armLift * .65f) : (walk >= 0 ? .55f * cosf(cycle) * s : (-.15f - armLift * 1.15f)));
   M upper = side * ry(a) * rx(.14f * s);
   B(upper, 0, 0, -.085f, .128f, .128f, .215f, hdA);
   B(upper, 0, 0, -.075f, .135f, .120f, .165f, hdB);
   M fore = upper * at(0, 0, -.17f) * ry(isLanternArm ? -0.38f : (sitting ? -.45f : (-.22f - armLift * .45f)));
   B(fore, 0, 0, -.075f, .122f, .126f, .155f, hdA);
   B(fore, 0, 0, -.148f, .130f, .132f, .036f, hdDk); // rib cuff
   // Stepped hand with thumb voxel!
   B(fore, 0, 0, -.200f, .098f, .102f, .095f, 0xf8b684);
   B(fore, .038f, -s * .038f, -.190f, .036f, .032f, .048f, 0xf0a876);
   if (isLanternArm) {
    V handWorld = fore({.04f, 0, -.23f});
    handheldLantern(handWorld, atan2f(m.x.y, m.x.x), 0.90f);
   }

   // Legs + brown sneakers with white soles (exact Thumbnail!)
   if (sitting) {
    beam(h, {0, s * .095f, 0}, {.24f, s * .098f, .02f}, .14f, .14f, 0x263550);
    beam(h, {.24f, s * .098f, .02f}, {.28f, s * .098f, -.29f}, .115f, .115f, 0x263550);
    B(h, .31f, s * .098f, -.325f, .21f, .125f, .082f, 0x7c4b2b);
    B(h, .31f, s * .098f, -.365f, .225f, .134f, .032f, 0xf2eee6);
   } else {
    float ph = walk >= 0 ? fmod(cycle + (s == 1 ? pi : 0), tau) : 0.f;
    float fz = walk >= 0 ? .075f * max(0.f, sinf(ph)) : 0.f;
    float fx = walk >= 0 ? (ph < pi ? -.17f * cosf(ph) : .17f - .34f * (ph - pi) / pi) : 0.f;
    V ankle(fx, s * .098f, .11f + fz - .58f - bob);
    V knee = ankle * .5f + V(.032f + fz, .03f * s, .01f);
    beam(h, {0, s * .098f, 0}, knee, .142f, .142f, 0x283854);
    beam(h, knee, ankle, .118f, .118f, 0x23314a);
    M foot = m * at(fx, s * .098f, fz);
    B(foot, .022f, 0, .058f, .21f, .125f, .078f, 0x7a4829); // brown sneaker body
    B(foot, .065f, 0, .066f, .11f, .105f, .048f, 0x945b35); // toe vamp
    B(foot, .040f, 0, .096f, .065f, .055f, .020f, 0xf2eee6); // white laces
    B(foot, .022f, 0, .016f, .225f, .135f, .032f, 0xf4f0e8); // crisp white sole!
   }
  }

  // === MICRO-VOXEL STEPPED HEAD & LAYERED MESSY HAIR (Exact Avatar.png!) ===
  M face = torso * at(.015f, 0, .685f) * ry(pose * .60f + .022f * sinf(t * 2.8f)) * rz(lookYaw + .028f * sinf(t * 2.3f));
  // Beveled stepped head (inner full core + narrower front/chin/cheeks so head looks softly rounded!)
  B(face, 0, 0, .01f, .39f, .42f, .40f, 0xffc394);
  B(face, .01f, 0, -.01f, .43f, .38f, .34f, 0xffc698);
  B(face, 0, 0, -.02f, .36f, .46f, .34f, 0xfdb98a);
  B(face, .04f, 0, -.185f, .31f, .34f, .075f, 0xf8b482); // tapered chin!
  // 3D stepped voxel nose
  B(face, .225f, 0, -.058f, .048f, .044f, .044f, 0xf4a678);
  B(face, .240f, 0, -.068f, .028f, .034f, .026f, 0xf8b286);

  // Expressive Avatar/Thumbnail eyes, blush, brows & mouth
  for (int s : {-1, 1}) {
   B(face, .01f, s * .238f, -.045f, .078f, .052f, .095f, 0xf4a87a); // cute voxel ears
   B(face, .212f, s * .148f, -.092f, .018f, .078f, .034f, 0xfc9880); // warm peach blush
   float blink = fabsf(sinf(t * 1.7f + .2f));
   float y = s * .104f;
   if (blink < .07f || feeling > .78f) {
    B(face, .222f, y, -.018f, .022f, .074f, .018f, 0x2a1b24);
    for (int k : {-1, 1}) B(face, .218f, y + k * .034f, -.032f, .018f, .018f, .020f, 0x2a1b24);
   } else {
    // Deep recessed socket + crisp white sclera + big dark glossy iris + 2 pixel highlights!
    B(face, .216f, y, -.016f, .016f, .092f, .096f, 0xfff8f0);
    B(face, .224f, y - s * .006f, -.018f, .020f, .064f, .086f, 0x24161a);
    B(face, .232f, y - s * .006f, -.044f, .010f, .052f, .022f, 0x5c362c); // warm brown lower iris rim
    B(face, .236f, y - .016f, .006f, .012f, .024f, .026f, 0xffffff);     // main crisp glint
    B(face, .236f, y + .014f, -.034f, .010f, .012f, .012f, 0xffeedc);    // secondary glint
    B(face, .220f, y, .036f, .024f, .098f, .016f, 0x24161a);             // upper lash line
    if (feeling < -.55f) {
     float drip = fmodf(t * 1.3f + s + 1.f, 1.f);
     B(face, .234f, y, -.068f - drip * .068f, .018f, .024f, .030f, 0x9ce8fc);
    }
   }
   box(face * at(.222f, y, .072f) * rx(.22f * min(0.f, feeling) * s), {}, {.024f, .076f, .022f}, 0x2a222c);
  }
  // Sculpted expressive mouth (gentle smile OR shocked open mouth!)
  if (feeling < -0.45f) {
   B(face, .212f, 0, -.136f, .022f, .062f, .042f, 0x5c242c);
   B(face, .218f, 0, -.150f, .016f, .044f, .014f, 0xc8646a);
  } else {
   B(face, .214f, 0, -.136f, .018f, .068f, .015f, 0x7c343c);
   for (int s : {-1, 1}) B(face, .216f, s * .040f, -.130f + feeling * .014f, .016f, .020f, .016f, 0x7c343c);
  }

  // === LAYERED TOUSLED MICRO-VOXEL HAIR (28 stepped tufts — exact Avatar.png!) ===
  mat = 3;
  int h1 = 0x1d202e, h2 = 0x272b3d, h3 = 0x32374c;
  B(face, -.045f, 0, .185f, .44f, .49f, .16f, h1);
  B(face, -.030f, 0, .265f, .36f, .42f, .095f, h2);
  B(face, -.185f, 0, -.01f, .13f, .47f, .33f, h1);
  // Messy stepped top spikes & crown tufts!
  B(face, .04f, -.08f, .325f, .11f, .09f, .085f, h3);
  B(face, -.04f, .09f, .335f, .12f, .10f, .095f, h2);
  B(face, .10f, .04f, .305f, .10f, .12f, .075f, h3);
  B(face, -.12f, -.04f, .315f, .13f, .14f, .080f, h2);
  // Jagged forehead bangs (9 staggered micro-locks!)
  const float bangLen[9] = {.11f, .15f, .09f, .16f, .21f, .14f, .11f, .16f, .10f};
  for (int i = 0; i < 9; i++) {
   float yy = (i - 4) * .054f;
   float le = bangLen[i];
   B(face, .185f + (i == 4 ? .025f : 0.f), yy, .215f - le * .42f, .095f, .056f, le, (i % 3 == 0 ? h3 : (i % 2 ? h2 : h1)));
  }
  // Side messy ear-tufts
  for (int s : {-1, 1}) {
   B(face, .04f, s * .245f, .09f, .16f, .065f, .19f, h2);
   B(face, -.07f, s * .255f, .02f, .18f, .062f, .24f, h1);
   B(face, .11f, s * .232f, .03f, .07f, .048f, .14f, h3);
  }
  mat = 0;
 }

 // === CHARACTER 2: MICRO-VOXEL MOM (Exact Thumbnail cardigan, pleated midi skirt, wavy chestnut hair & glowing dissolve edge!) ===
 void mom(M m, float pose, float feeling, float armReach, float walk, float lookYaw,
          float gHands, float gBody, float gHead, float gReturn = 0.f, bool sitting = false, bool kneeling = false) {
  auto CF = [&](int hex) {
   int d = desatHex(hex, gHead * (1.f - 0.65f * gReturn));
   return gReturn > 0.f ? tintWarm(d, gReturn * 0.25f) : d;
  };
  mat = 2;
  float cycle = walk * tau;
  float bob = (sitting || kneeling || walk < 0) ? 0.f : .024f * abs(cosf(cycle));
  float baseZ = sitting ? .40f : (kneeling ? .44f : (.78f + bob));
  M h = m * at(0, 0, baseZ);
  M torso = h * ry(pose * .36f);

  // --- PLEATED MIDI SKIRT (Dissolves upward from bottom hem u=0.05..0.45 with fiery golden border!) ---
  if (!sitting && !kneeling) {
   // 5 stacked stepped skirt tiers + vertical pleats (exact Thumbnail silhouette!)
   for (int tier = 0; tier < 5; tier++) {
    float tz = -0.34f + tier * 0.088f;
    float w = 0.36f - tier * 0.018f;
    float d = 0.48f - tier * 0.022f;
    float u = 0.08f + tier * 0.09f; // lower skirt dissolves FIRST!
    boxDissolve(torso, {0, 0, tz}, {w, d, 0.092f}, (tier % 2 ? 0xc29e88 : 0xb5907a), u, gBody, gReturn);
    // Vertical skirt pleat ridges
    for (int p = -2; p <= 2; p++)
     boxDissolve(torso, {.175f - tier * .008f, p * .085f, tz}, {.025f, .036f, .090f}, 0xa47f6a, u, gBody, gReturn);
   }
  } else {
   boxDissolve(torso, {0, 0, -.04f}, {.34f, .46f, .24f}, 0xb5907a, 0.22f, gBody, gReturn);
  }

  // --- CORAL-RED CARDIGAN OVER CREAM V-NECK SWEATER (u=0.45..0.95 — exact Thumbnail!) ---
  // Inner cream blouse tucked slightly behind cardigan lapels so only crisp V-neck shows!
  boxDissolve(torso, {-.005f, 0, .30f}, {.235f, .24f, .44f}, 0xf6e6c4, 0.72f, gBody, gReturn);
  // Left & Right coral-red cardigan panels cleanly in front leaving narrow cream V-neck!
  for (int s : {-1, 1}) {
   // Lower cardigan panels (z = .05..0.28) meeting cleanly at center buttons
   boxDissolve(torso, {.012f, s * .102f, .17f}, {.275f, .195f, .27f}, 0xdf5258, 0.50f, gBody, gReturn);
   boxDissolve(torso, {.022f, s * .104f, .10f}, {.280f, .185f, .13f}, 0xcc444a, 0.45f, gBody, gReturn);
   // Upper cardigan lapels opening gently into V-neck at chest
   boxDissolve(torso, {.012f, s * .128f, .37f}, {.270f, .148f, .22f}, 0xe65c60, 0.76f, gBody, gReturn);
   boxDissolve(torso, {.132f, s * .072f, .36f}, {.038f, .048f, .20f}, 0xc84248, 0.78f, gBody, gReturn);
   // Front hip pocket on each side of cardigan!
   boxDissolve(torso, {.150f, s * .115f, .11f}, {.024f, .105f, .105f}, 0xc43f46, 0.48f, gBody, gReturn);
   boxDissolve(torso, {.154f, s * .115f, .165f}, {.020f, .110f, .022f}, 0xf07878, 0.52f, gBody, gReturn);
  }
  // Back of cardigan solid coral-red
  boxDissolve(torso, {-.08f, 0, .28f}, {.14f, .40f, .48f}, 0xdc4f55, 0.65f, gBody, gReturn);
  // Cardigan buttons along lower center
  for (int k = 0; k < 3; k++)
   boxDissolve(torso, {.154f, 0, .09f + k * .085f}, {.020f, .026f, .026f}, 0xffe0a0, 0.50f + k * 0.08f, gBody, gReturn);
  // Cream ruffled collar & solid neck into head!
  boxDissolve(torso, {.01f, 0, .50f}, {.22f, .28f, .075f}, 0xfaf0d6, 0.90f, gBody, gReturn);
  box(torso, {.01f, 0, .575f}, {.16f, .16f, .12f}, CF(0xf4b98d));

  // Glowing golden heart accent on chest when color returns at the ending hug!
  if (gReturn > 0.05f) {
   box(torso, {.152f, 0, .30f}, {.032f, .14f * gReturn, .14f * gReturn}, 0xff9d70, 1);
  }

  for (int s : {-1, 1}) {
   M side = torso * at(0, s * .25f, .42f);
   float a = sitting ? (-.62f - armReach * .65f) : (kneeling ? (-.75f - armReach * .4f) : (walk >= 0 ? .52f * cosf(cycle) * s : (-.18f - armReach * 1.05f)));
   M upper = side * ry(a) * rx(.12f * s);
   boxDissolve(upper, {0, 0, -.11f}, {.126f, .126f, .25f}, 0xe45a5f, 0.78f, gBody, gReturn);
   M fore = upper * at(0, 0, -.21f) * ry(sitting ? -.35f : (-.24f - armReach * .48f));
   // Forearm cuff & hand dissolve via gHands with glowing golden cuff seam (EXACTLY like Thumbnail!)
   boxDissolve(fore, {0, 0, -.065f}, {.120f, .122f, .14f}, 0xea6368, 0.75f, gHands, gReturn);
   boxDissolve(fore, {0, 0, -.165f}, {.128f, .128f, .062f}, 0xf28280, 0.45f, gHands, gReturn); // glowing dissolve cuff!
   boxDissolve(fore, {0, 0, -.240f}, {.098f, .102f, .105f}, 0xffc698, 0.18f, gHands, gReturn); // hand!
   boxDissolve(fore, {.038f, -s * .036f, -.230f}, {.036f, .032f, .048f}, 0xf2b486, 0.14f, gHands, gReturn); // thumb!

   // Legs & low boots (grounded cleanly at z = 0)
   if (sitting) {
    beam(h, {0, s * .10f, 0}, {.26f, s * .10f, .02f}, .14f, .14f, desatHex(0x6e5456, gBody));
    beam(h, {.26f, s * .10f, .02f}, {.30f, s * .10f, -.33f}, .11f, .11f, desatHex(0x6e5456, gBody));
    boxDissolve(h, {.34f, s * .10f, -.37f}, {.22f, .12f, .08f}, 0x5c3a2e, 0.04f, gBody, gReturn);
   } else if (kneeling) {
    beam(h, {0, s * .11f, 0}, {.18f, s * .11f, -.36f}, .15f, .15f, desatHex(0x6e5456, gBody));
    beam(h, {.18f, s * .11f, -.36f}, {-.16f, s * .11f, -.38f}, .13f, .13f, desatHex(0x5c3a2e, gBody));
   } else {
    float ph = walk >= 0 ? fmod(cycle + (s == 1 ? pi : 0), tau) : 0.f;
    float fz = walk >= 0 ? .07f * max(0.f, sinf(ph)) : 0.f;
    float fx = walk >= 0 ? (ph < pi ? -.19f * cosf(ph) : .19f - .38f * (ph - pi) / pi) : 0.f;
    V ankle(fx, s * .10f, .10f + fz - .78f - bob);
    V knee = ankle * .5f + V(.03f + fz, .02f * s, .01f);
    beam(h, {0, s * .10f, -.18f}, ankle, .115f, .115f, desatHex(0x7c6864, gBody * (1.f - 0.65f * gReturn)));
    M foot = m * at(fx, s * .10f, fz);
    boxDissolve(foot, {.025f, 0, .062f}, {.23f, .13f, .105f}, 0x5c3b2e, 0.03f, gBody, gReturn);
    boxDissolve(foot, {.025f, 0, .014f}, {.24f, .138f, .028f}, 0x3b2a26, 0.02f, gBody, gReturn);
   }
  }

  // === MICRO-VOXEL STEPPED FEMININE FACE & WAVY CHESTNUT HAIR (Exact Thumbnail.png!) ===
  M face = torso * at(.018f, 0, .795f) * ry(pose * .58f + .020f * sinf(t * 2.5f)) * rz(lookYaw + .024f * sinf(t * 2.1f));
  // Softly contoured stepped head
  boxDissolve(face, {0, 0, .01f}, {.39f, .42f, .40f}, 0xffc89c, 0.45f, gHead, gReturn);
  boxDissolve(face, {.01f, 0, -.01f}, {.43f, .38f, .34f}, 0xffcba0, 0.40f, gHead, gReturn);
  boxDissolve(face, {0, 0, -.02f}, {.36f, .45f, .34f}, 0xfdc092, 0.42f, gHead, gReturn);
  boxDissolve(face, {.04f, 0, -.182f}, {.30f, .33f, .072f}, 0xf8ba8c, 0.25f, gHead, gReturn); // soft chin
  boxDissolve(face, {.224f, 0, -.055f}, {.044f, .038f, .040f}, 0xf4aa7c, 0.42f, gHead, gReturn); // cute nose

  // Expressive gentle eyes, lashes, brows & tender smile
  for (int s : {-1, 1}) {
   box(face, {.212f, s * .148f, -.092f}, {.018f, .078f, .032f}, CF(0xfc9888));
   float blink = fabsf(sinf(t * 1.55f + .9f));
   float y = s * .104f;
   if (blink < .07f || feeling > .75f) {
    box(face, {.222f, y, -.016f}, {.022f, .072f, .016f}, CF(0x3a2228));
    for (int k : {-1, 1}) box(face, {.218f, y + k * .034f, -.030f}, {.018f, .016f, .018f}, CF(0x3a2228));
   } else {
    box(face, {.216f, y, -.016f}, {.016f, .088f, .090f}, CF(0xfff8f2));
    box(face, {.224f, y - s * .005f, -.018f}, {.020f, .060f, .082f}, CF(0x2e1a1e));
    box(face, {.232f, y - s * .005f, -.042f}, {.010f, .048f, .020f}, CF(0x6b3f30));
    box(face, {.236f, y - .015f, .006f}, {.012f, .022f, .024f}, CF(0xffffff));
    box(face, {.220f, y, .034f}, {.024f, .094f, .016f}, CF(0x2e1a1e));
   }
   box(face * at(.222f, y, .068f) * rx(.14f * min(0.f, feeling) * s), {}, {.022f, .074f, .018f}, CF(0x523024));
  }
  box(face, {.216f, 0, -.134f}, {.018f, .068f, .014f}, CF(0xc24c58));
  for (int s : {-1, 1}) box(face, {.218f, s * .038f, -.128f + feeling * .014f}, {.016f, .018f, .016f}, CF(0xb84652));

  // === LAYERED WAVY CHESTNUT-BROWN HAIR (Exact Thumbnail.png!) ===
  mat = 3;
  int m1 = 0x5c3626, m2 = 0x6e422e, m3 = 0x4b2b1e;
  boxDissolve(face, {-.05f, 0, .185f}, {.46f, .52f, .16f}, m1, 0.80f, gHead, gReturn);
  boxDissolve(face, {-.04f, 0, .265f}, {.38f, .44f, .090f}, m2, 0.88f, gHead, gReturn);
  boxDissolve(face, {-.19f, 0, -.02f}, {.15f, .50f, .38f}, m3, 0.65f, gHead, gReturn);
  // Flowing wavy low ponytail / half-up waves in back (like Thumbnail!)
  boxDissolve(face, {-.28f, 0, -.05f}, {.18f, .28f, .22f}, m1, 0.60f, gHead, gReturn);
  boxDissolve(face, {-.33f, 0, -.16f}, {.16f, .24f, .20f}, m2, 0.48f, gHead, gReturn);
  boxDissolve(face, {-.30f, 0, -.26f}, {.13f, .18f, .14f}, m3, 0.38f, gHead, gReturn);
  boxDissolve(face, {-.26f, .09f, .03f}, {.05f, .14f, .04f}, 0xffcc58, 0.72f, gHead, gReturn); // warm hairpin
  // Soft parted wavy side bangs framing cheeks
  for (int s : {-1, 1}) {
   boxDissolve(face, {.06f, s * .245f, .04f}, {.20f, .078f, .28f}, m2, 0.70f, gHead, gReturn);
   boxDissolve(face, {.02f, s * .255f, -.10f}, {.18f, .072f, .20f}, m1, 0.55f, gHead, gReturn);
   boxDissolve(face, {.16f, s * .14f, .18f}, {.14f, .21f, .12f}, m2, 0.82f, gHead, gReturn);
   boxDissolve(face, {.18f, s * .21f, .10f}, {.09f, .08f, .14f}, m1, 0.76f, gHead, gReturn);
  }
  mat = 0;
 }

 // --- CHARACTER 3: MICRO-VOXEL TOWNSFOLK (Exact same facial, hair, outfit & dissolve standard as Boy & Mom!) ---
 // style: 0=gentleman (trench coat + scarf + fedora), 1=woman (belted coat + midi skirt + wavy bun),
 //        2=elder (overcoat + mustache + flat cap), 3=young resident (collared jacket + messy hair + sneakers)
 void citizen(M m, float walk, float gray, int coatCol, int hairCol, int style = 0) {
  auto C = [&](int hex) { return desatHex(hex, gray); };
  mat = 2;
  float cy = walk * tau;
  float bob = walk >= 0 ? .024f * abs(cosf(cy)) : 0.f;
  M h = m * at(0, 0, .78f + bob);
  int coatDk = ((int(((coatCol >> 16) & 255) * 0.80f) << 16) | (int(((coatCol >> 8) & 255) * 0.80f) << 8) | int((coatCol & 255) * 0.80f));
  int scarfCol = (style == 0) ? 0xdcb464 : (style == 2 ? 0x9c5a4a : 0xe4dcd0);

  // --- LOWER GARMENT (Midi pleated skirt for style==1, trench hem for style==0/2, jacket hem for style==3) ---
  if (style == 1) {
   for (int tier = 0; tier < 4; tier++) {
    float tz = -.28f + tier * .085f;
    boxDissolve(h, {0, 0, tz}, {.34f - tier * .016f, .44f - tier * .020f, .090f}, (tier % 2 ? 0x8f827c : 0x7e726d), 0.12f + tier * 0.08f, gray);
   }
  } else if (style == 0 || style == 2) {
   // Layered trench coat tail
   boxDissolve(h, {0, 0, -.04f}, {.31f, .43f, .24f}, coatDk, 0.24f, gray);
   for (int s : {-1, 1}) boxDissolve(h, {.02f, s * .11f, -.04f}, {.30f, .19f, .24f}, coatCol, 0.28f, gray);
  } else {
   boxDissolve(h, {0, 0, .03f}, {.29f, .40f, .10f}, coatDk, 0.30f, gray);
  }

  // --- UPPER COAT / LAPELS / SCARF / POCKETS / BUTTONS ---
  // Inner shirt/sweater visible at V-neck
  boxDissolve(h, {-.005f, 0, .30f}, {.235f, .24f, .44f}, 0xece4d4, 0.62f, gray);
  for (int s : {-1, 1}) {
   boxDissolve(h, {.012f, s * .104f, .18f}, {.275f, .198f, .27f}, coatCol, 0.46f, gray);
   boxDissolve(h, {.012f, s * .128f, .37f}, {.270f, .150f, .22f}, coatCol, 0.68f, gray);
   boxDissolve(h, {.132f, s * .072f, .36f}, {.036f, .048f, .20f}, coatDk, 0.70f, gray); // lapel
   boxDissolve(h, {.148f, s * .112f, .13f}, {.024f, .102f, .098f}, coatDk, 0.44f, gray); // pocket
  }
  boxDissolve(h, {-.08f, 0, .28f}, {.14f, .40f, .48f}, coatCol, 0.56f, gray);
  for (int k = 0; k < 3; k++) boxDissolve(h, {.152f, 0, .08f + k * .09f}, {.020f, .024f, .024f}, 0x3b3538, 0.42f + k * 0.08f, gray);
  // Scarf / collar + solid neck into head!
  boxDissolve(h, {.02f, 0, .485f}, {.25f, .32f, .082f}, scarfCol, 0.76f, gray);
  if (style == 0 || style == 2) boxDissolve(h, {.135f, .05f, .41f}, {.042f, .085f, .15f}, scarfCol, 0.72f, gray); // draped scarf end
  boxDissolve(h, {.01f, 0, .565f}, {.16f, .16f, .12f}, 0xeeb88e, 0.80f, gray);

  // --- ARTICULATED ARMS, CUFFS, STEPPED HANDS & LEGS/BOOTS ---
  for (int s : {-1, 1}) {
   float a = walk >= 0 ? .50f * cosf(cy) * s : 0.f;
   M upper = h * at(0, s * .255f, .42f) * ry(a) * rx(.10f * s);
   boxDissolve(upper, {0, 0, -.11f}, {.126f, .126f, .25f}, coatCol, 0.62f, gray);
   M fore = upper * at(0, 0, -.21f) * ry(-.22f);
   boxDissolve(fore, {0, 0, -.075f}, {.120f, .122f, .16f}, coatCol, 0.48f, gray);
   boxDissolve(fore, {0, 0, -.165f}, {.128f, .128f, .042f}, coatDk, 0.42f, gray); // cuff
   boxDissolve(fore, {0, 0, -.228f}, {.096f, .100f, .098f}, 0xf5bf94, 0.36f, gray); // hand
   boxDissolve(fore, {.036f, -s * .034f, -.220f}, {.034f, .030f, .044f}, 0xeba97e, 0.34f, gray); // thumb

   float ph = walk >= 0 ? fmod(cy + (s == 1 ? pi : 0), tau) : 0.f;
   float fz = walk >= 0 ? .065f * max(0.f, sinf(ph)) : 0.f;
   float fx = walk >= 0 ? (ph < pi ? -.19f * cosf(ph) : .19f - .38f * (ph - pi) / pi) : 0.f;
   V ankle(fx, s * .105f, .10f + fz - .78f - bob);
   V knee = ankle * .5f + V(.03f + fz, .02f * s, .01f);
   beam(h, {0, s * .105f, -.05f}, knee, .136f, .136f, C(0x363e4f));
   beam(h, knee, ankle, .114f, .114f, C(0x2f3646));
   M foot = m * at(fx, s * .105f, fz);
   boxDissolve(foot, {.024f, 0, .060f}, {.23f, .13f, .096f}, (style == 3 ? 0x6b452d : 0x3b3230), 0.06f, gray);
   boxDissolve(foot, {.024f, 0, .015f}, {.24f, .138f, .030f}, (style == 3 ? 0xe6e2da : 0x262224), 0.03f, gray);
  }

  // --- MICRO-VOXEL STEPPED HEAD, EXPRESSIVE EYES & LAYERED HAIR/HAT (Matches Boy & Mom 100%!) ---
  M head = h * at(.015f, 0, .795f) * ry(.02f * sinf(t * 2.2f + m.p.x));
  boxDissolve(head, {0, 0, .01f}, {.39f, .42f, .40f}, 0xf6c094, 0.86f, gray);
  boxDissolve(head, {.01f, 0, -.01f}, {.43f, .38f, .34f}, 0xf8c398, 0.85f, gray);
  boxDissolve(head, {0, 0, -.02f}, {.36f, .45f, .34f}, 0xf0b88c, 0.85f, gray);
  boxDissolve(head, {.04f, 0, -.182f}, {.30f, .33f, .072f}, 0xebb184, 0.82f, gray); // stepped chin
  boxDissolve(head, {.224f, 0, -.055f}, {.046f, .040f, .042f}, 0xeaa276, 0.86f, gray); // 3D stepped nose!

  // Expressive eyes with white sclera, glossy iris, white pixel highlight, lash & brow!
  for (int s : {-1, 1}) {
   boxDissolve(head, {.01f, s * .235f, -.045f}, {.076f, .050f, .092f}, 0xeca478, 0.86f, gray); // ears
   float y = s * .102f;
   box(head, {.216f, y, -.016f}, {.016f, .084f, .086f}, C(0xfbf5ee));
   box(head, {.224f, y - s * .005f, -.018f}, {.020f, .056f, .078f}, C(0x281e24));
   box(head, {.235f, y - .014f, .005f}, {.011f, .020f, .022f}, C(0xffffff)); // white eye glint
   box(head, {.220f, y, .032f}, {.024f, .090f, .015f}, C(0x281e24));        // upper lash
   // Slightly tired/somber brows when grayed out
   box(head * at(.222f, y, .064f) * rx(0.12f * gray * s), {}, {.022f, .072f, .018f}, C(hairCol));
  }
  // Mouth (or mustache for elder style==2)
  if (style == 2) {
   boxDissolve(head, {.222f, 0, -.104f}, {.026f, .135f, .034f}, hairCol, 0.87f, gray);
   box(head, {.216f, 0, -.142f}, {.016f, .055f, .014f}, C(0x6e4246));
  } else {
   box(head, {.216f, 0, -.134f}, {.018f, .062f, .014f}, C(0x7c444a));
  }

  // Layered micro-voxel hair & distinct hats per style!
  mat = 3;
  boxDissolve(head, {-.045f, 0, .185f}, {.45f, .50f, .155f}, hairCol, 0.91f, gray);
  boxDissolve(head, {-.185f, 0, -.01f}, {.14f, .48f, .34f}, hairCol, 0.89f, gray);
  for (int s : {-1, 1}) boxDissolve(head, {.03f, s * .242f, .07f}, {.17f, .065f, .20f}, hairCol, 0.90f, gray);

  if (style == 0) {
   // Side-parted bangs + vintage fedora with ribbon band
   for (int i = 0; i < 6; i++)
    boxDissolve(head, {.175f, (i - 2.5f) * .072f, .18f}, {.09f, .070f, .095f}, hairCol, 0.92f, gray);
   mat = 2;
   boxDissolve(head, {0, 0, .248f}, {.58f, .58f, .048f}, 0x353b4a, 0.94f, gray); // brim
   boxDissolve(head, {0, 0, .332f}, {.40f, .40f, .145f}, 0x42495c, 0.96f, gray); // crown
   boxDissolve(head, {0, 0, .282f}, {.415f, .415f, .038f}, 0x222632, 0.95f, gray); // hat ribbon
  } else if (style == 1) {
   // Woman's wavy layered bob + low bun + side locks
   boxDissolve(head, {-.04f, 0, .26f}, {.38f, .44f, .085f}, hairCol, 0.93f, gray);
   boxDissolve(head, {-.28f, 0, -.06f}, {.17f, .24f, .20f}, hairCol, 0.88f, gray);
   for (int s : {-1, 1}) {
    boxDissolve(head, {.02f, s * .25f, -.08f}, {.17f, .070f, .20f}, hairCol, 0.87f, gray);
    boxDissolve(head, {.16f, s * .14f, .18f}, {.13f, .20f, .11f}, hairCol, 0.92f, gray);
   }
  } else if (style == 2) {
   // Elder's vintage peaked flat cap
   mat = 2;
   boxDissolve(head, {-.02f, 0, .255f}, {.48f, .48f, .11f}, 0x484d59, 0.95f, gray);
   boxDissolve(head, {.21f, 0, .215f}, {.16f, .38f, .036f}, 0x343842, 0.94f, gray); // visor
  } else {
   // Young resident's messy layered micro-voxel hair
   boxDissolve(head, {-.03f, 0, .262f}, {.36f, .42f, .090f}, hairCol, 0.93f, gray);
   for (int i = 0; i < 7; i++) {
    float le = .10f + .035f * ((i * 3) % 3);
    boxDissolve(head, {.185f, (i - 3) * .065f, .205f - le * .4f}, {.09f, .062f, le}, hairCol, 0.92f, gray);
   }
  }
  mat = 0;
 }

 void scene() {
  // Exact timing synced to timeline.json (55.333s total, 1328 frames @ 24fps)
  if (t < 5.30f) {
   // === SCENE 1 (0.00..5.30s): HOOK — Pedestrian loses vibrant blue color with glowing dissolve seam! ===
   sceneMode = 0;
   townStreet(0.88f, true, false);
   float px = -1.2f + t * 0.42f;
   float drain = sm(3.15f, 4.45f, t);
   citizen(at(px, 0.f, 0.f), t * 0.85f, drain, 0x2878df, 0x3b2c26, 0);
   colorParticles({px, 0.f, 1.05f}, t - 3.15f, 0x4ca8ff, 0x99d6ff, 54);
   citizen(at(3.5f - t * 0.35f, 1.35f, 0.f) * rz(pi), t * 0.78f, 1.f, 0x6b7280, 0x3a3e48, 1);
   citizen(at(-3.2f + t * 0.32f, -1.45f, 0.f), t * 0.72f, 1.f, 0x5c6370, 0x2c303a, 2);
   citizen(at(5.8f - t * 0.30f, -1.25f, 0.f) * rz(pi), t * 0.70f, 1.f, 0x737a87, 0x444852, 3);
   view({px + 2.35f - .25f * sm(0, 5.3f, t), -1.15f + .25f * sm(0, 5.3f, t), 1.38f}, {px + .1f, 0.f, 1.12f}, 1.08f, 0.78f);

  } else if (t < 9.65f) {
   // === SCENE 2 (5.30..9.65s): GRAY CROWD — Sweeping shot of diverse micro-voxel stone-gray citizens ===
   sceneMode = 0;
   float s = t - 5.30f;
   townStreet(0.95f, false, false);
   for (int k = 0; k < 10; k++) {
    float dir = (k % 2 == 0) ? 1.f : -1.f;
    float baseX = -5.5f + k * 1.65f + dir * s * (0.42f + 0.08f * (k % 3));
    float py = ((k % 3) - 1) * 1.18f + 0.25f * sinf(k * 2.1f);
    citizen(at(baseX, py, 0.f) * rz(dir > 0 ? 0.f : pi), t * (0.72f + 0.06f * (k % 3)), 1.f,
            0x6a707e, 0x363a45, k % 4);
   }
   view({-4.6f + s * 0.55f, -2.05f, 2.55f - s * 0.12f}, {1.2f + s * 0.45f, 0.1f, 1.05f}, 1.02f, 0.65f);

  } else if (t < 14.75f) {
   // === SCENE 3 (9.65..14.75s): COLORFUL MOM — Radiant Mom & Boy (with lantern) among diverse gray crowd ===
   sceneMode = 1;
   float s = t - 9.65f;
   townStreet(0.70f, true, false);
   float wx = -1.8f + s * 0.52f;
   mom(at(wx, 0.36f, 0.f), 0.04f, 0.85f, 0.05f, s * 0.85f, -0.18f, 0.f, 0.f, 0.f);
   boy(at(wx + 0.12f, -0.36f, 0.f), 0.02f, 0.85f, 0.05f, s * 1.05f, 0.22f, false, true);
   citizen(at(4.5f - s * 0.55f, 1.65f, 0.f) * rz(pi), t * 0.8f, 1.f, 0x6b707c, 0x3b3e48, 0);
   citizen(at(-3.8f + s * 0.45f, -1.75f, 0.f), t * 0.76f, 1.f, 0x5c626e, 0x30333c, 1);
   citizen(at(6.2f - s * 0.48f, -1.55f, 0.f) * rz(pi), t * 0.74f, 1.f, 0x727885, 0x3d414b, 2);
   view({wx + 2.45f, -0.95f + .35f * sm(0, 5.1f, s), 1.32f}, {wx + .05f, 0.05f, 1.15f}, 1.10f, 0.72f);

  } else if (t < 21.05f) {
   // === SCENE 4 (14.75..21.05s): ICONIC THUMBNAIL SCENE! Boy with lantern watches Mom dissolve upward with fiery golden seam ===
   sceneMode = 0;
   float s = t - 14.75f;
   townStreet(0.84f, true, false);
   float gH = sm(16.65f, 17.85f, t);
   float gB = sm(17.70f, 19.15f, t);
   float gF = sm(19.15f, 20.30f, t);
   // Mom standing on right angled 3/4 toward camera & Boy (exact Thumbnail pose!)
   mom(at(0.48f, 0.12f, 0.f) * rz(pi + 0.42f), 0.05f, 0.30f - 0.30f * gF, 0.24f, -1.f, -0.18f, gH, gB, gF);
   // Boy standing on left angled 3/4 holding glowing lantern looking up at Mom!
   boy(at(-0.56f, 0.04f, 0.f) * rz(-0.36f), -0.05f, -0.25f - 0.65f * sm(16.7f, 19.6f, t), 0.f, -1.f, 0.22f, false, true);
   // Glowing coral-pink & golden color motes lifting off each dissolving zone!
   colorParticles({0.36f, 0.22f, 0.90f}, t - 16.65f, 0xffd088, 0xff9266, 44);
   colorParticles({0.55f, 0.00f, 0.85f}, t - 17.70f, 0xff5c68, 0xffb85c, 54);
   colorParticles({0.55f, 0.00f, 1.56f}, t - 19.15f, 0xffcaa0, 0xffa852, 54);
   // Framed cleanly to showcase BOTH Boy with glowing lantern & Mom dissolving!
   float zoom = sm(0.f, 6.3f, s);
   view({-0.55f + 0.15f * zoom, -2.55f + 0.45f * zoom, 1.24f + 0.12f * zoom},
        {0.05f + 0.22f * zoom, 0.f, 1.04f + 0.20f * zoom}, 1.00f + 0.16f * zoom, 0.82f);

  } else if (t < 26.25f) {
   // === SCENE 5 (21.05..26.25s): BOY DISAPPOINTED — Turns and walks away with glowing lantern ===
   sceneMode = 0;
   float s = t - 21.05f;
   townStreet(0.92f, true, false);
   float turnP = sm(1.1f, 2.0f, s);
   float walkDist = max(0.f, s - 1.95f) * 0.58f;
   float bx = -0.62f - walkDist;
   mom(at(0.55f, 0.f, 0.f) * rz(pi), 0.12f, -0.55f, 0.05f, -1.f, 0.f, 1.f, 1.f, 1.f);
   boy(at(bx, 0.f, 0.f) * rz(pi * turnP), 0.14f, -0.92f, 0.f, s > 1.95f ? (s - 1.95f) * 0.92f : -1.f, 0.f, false, true);
   if (s < 2.1f) {
    view({bx + 1.15f, -0.95f, 1.24f}, {bx, 0.f, 1.14f}, 1.32f, 0.88f);
   } else {
    view({bx - 0.85f, -2.05f, 1.32f}, {(bx + 0.55f) * 0.5f, 0.05f, 1.15f}, 1.04f, 0.78f);
   }

  } else if (t < 31.00f) {
   // === SCENE 6 (26.25..31.00s): TWIST INTRO — Standing in dining room realizing the truth ===
   sceneMode = 2;
   warmLightPos = {0.f, 0.1f, 1.75f};
   warmLightRad = 3.2f;
   float s = t - 26.25f;
   diningRoom();
   float turnHead = sm(1.2f, 3.6f, s);
   boy(at(-0.35f, 1.15f, 0.f) * rz(-0.45f - 0.95f * turnHead), 0.08f, -0.35f + 0.45f * turnHead, 0.f, -1.f, -0.25f * turnHead);
   view({1.15f - 0.25f * sm(0, 4.7f, s), -0.35f, 1.34f}, {-0.32f, 1.05f, 1.12f}, 1.06f, 0.82f);

  } else if (t < 36.25f) {
   // === SCENE 7 (31.00..36.25s): FLASHBACK 1 — Dinner ("Mẹ ăn no rồi") -> Hands dissolve with glow! ===
   sceneMode = 2;
   warmLightPos = {0.f, 0.1f, 1.75f};
   warmLightRad = 3.2f;
   float s = t - 31.00f;
   diningRoom();
   float pushBowl = sm(0.8f, 2.6f, s);
   float gH = sm(34.45f, 35.55f, t);
   boy(at(-0.94f, 0.1f, 0.f), 0.06f, 0.82f, 0.15f, -1.f, 0.f, false, false, true);
   mom(at(0.94f, 0.1f, 0.f) * rz(pi), 0.14f, 0.90f, 0.35f * pushBowl, -1.f, 0.f, gH, 0.f, 0.f, 0.f, true);
   mat = 6;
   float fullX = 0.08f - 0.44f * pushBowl;
   box(at(fullX, 0.1f, 0.68f), {}, {.26f, .26f, .12f}, 0xe6823c);
   box(at(fullX, 0.1f, 0.74f), {}, {.22f, .22f, .05f}, 0xffcb66);
   box(at(fullX + .03f, 0.13f, 0.77f), {}, {.09f, .09f, .04f}, 0xc84630);
   for (int k = 0; k < 5; k++) {
    float st = fmodf(t * 0.7f + k * 0.2f, 1.f);
    box(at(fullX + .04f * sinf(t * 3 + k), 0.1f + .03f * cosf(t * 2 + k), 0.80f + st * 0.26f), {}, {.035f, .035f, .045f}, 0xffffff, 1);
   }
   box(at(0.42f, 0.1f, 0.67f), {}, {.19f, .19f, .10f}, 0xdce0e8);
   box(at(0.42f, 0.1f, 0.71f), {}, {.15f, .15f, .03f}, 0xf8f6f2);
   colorParticles({0.46f, 0.1f, 0.82f}, t - 34.45f, 0xffd29e, 0xff9b78, 46);
   view({-0.08f + 0.28f * sm(0, 5.2f, s), -2.65f + 0.35f * sm(0, 5.2f, s), 1.48f},
        {0.02f, 0.10f, 0.96f}, 0.92f + 0.10f * sm(0, 5.2f, s), 0.76f);

  } else if (t < 41.40f) {
   // === SCENE 8 (36.25..41.40s): FLASHBACK 2 — Midnight Work ("Mẹ không mệt đâu") -> Cardigan dissolves! ===
   sceneMode = 3;
   warmLightPos = {0.74f, 0.98f, 0.92f};
   warmLightRad = 2.8f;
   float s = t - 36.25f;
   nightWorkRoom();
   float lookAtSon = sm(1.4f, 2.5f, s);
   float gB = sm(39.55f, 40.70f, t);
   mom(at(0.35f, 0.28f, 0.f) * rz(pi * 0.72f + 0.62f * lookAtSon), 0.22f - 0.16f * lookAtSon, 0.88f * lookAtSon,
       0.25f * (1.f - lookAtSon), -1.f, 0.35f * lookAtSon, 1.f, gB, 0.f, 0.f, true);
   boy(at(-1.25f, 1.25f, 0.f) * rz(-0.55f), 0.12f, -0.45f, 0.f, -1.f, 0.f);
   colorParticles({0.35f, 0.35f, 0.95f}, t - 39.55f, 0xff5e68, 0xffb85c, 52);
   view({-1.35f + 0.30f * sm(0, 5.1f, s), -1.75f, 1.48f}, {0.15f, 0.82f, 1.12f}, 0.88f + 0.10f * sm(0, 5.1f, s), 0.75f);

  } else if (t < 47.20f) {
   // === SCENE 9 (41.40..47.20s): FLASHBACK 3 — Cold Rain ("Mẹ không lạnh đâu") -> Face dissolves! ===
   sceneMode = 4;
   warmLightPos = {0.f, 2.2f, 2.0f};
   float s = t - 41.40f;
   townStreet(0.90f, true, true);
   float gF = sm(45.15f, 46.35f, t);
   float shiver = (1.f - sm(0.8f, 2.2f, s)) * 0.012f * sinf(t * 36.f);
   boy(at(-0.48f + shiver, 0.f, 0.f), 0.08f, -0.30f + 0.65f * sm(1.5f, 3.8f, s), 0.1f, -1.f, 0.f, true, false);
   mom(at(0.32f, 0.f, 0.f) * rz(pi), 0.16f, 0.88f, 0.45f, -1.f, 0.f, 1.f, 1.f, gF, 0.f, false, true);
   colorParticles({0.28f, 0.f, 1.24f}, t - 45.15f, 0xffcca0, 0xffb252, 56);
   view({-0.35f + 0.25f * sm(0, 5.8f, s), -1.85f + 0.30f * sm(0, 5.8f, s), 1.08f},
        {-0.05f, 0.f, 0.96f}, 1.14f + 0.12f * sm(0, 5.8f, s), 0.84f);

  } else {
   // === SCENE 10 (47.20..55.33s): ENDING HUG — Warm golden bloom & color returning to Mom! ===
   sceneMode = 5;
   float s = t - 47.20f;
   float runP = sm(0.0f, 1.55f, s);
   float hugP = sm(1.45f, 2.10f, s);
   float gReturn = sm(1.75f, 6.20f, s);
   warmLightPos = {0.22f, 0.f, 1.15f};
   warmLightRad = 2.8f + 2.4f * gReturn;
   warmLightStr = 0.40f + 1.05f * gReturn;
   townStreet(0.84f - 0.36f * gReturn, true, false);

   // Boy sets lantern warmly on cobblestones nearby as he runs to hug Mom!
   handheldLantern({-0.55f, -0.45f, 0.25f}, 0.2f, 0.85f);

   float bx = -1.65f + 1.62f * runP;
   mom(at(0.42f, 0.f, 0.f) * rz(pi), 0.22f * hugP, 0.92f * hugP, 0.55f * hugP, -1.f, 0.f,
       1.f, 1.f, 1.f, gReturn);
   boy(at(bx, 0.f, 0.f), 0.18f * hugP, 0.95f, 0.65f * hugP, s < 1.50f ? s * 1.65f : -1.f, 0.f);

   if (s > 1.65f) {
    float hv = sm(1.65f, 2.55f, s);
    heartVoxel({0.22f, 0.f, 1.92f + 0.24f * hv + 0.03f * sinf(s * 4.f)}, hv);
    for (int k = 0; k < 48; k++) {
     float ang = k * 2.4f + s * 0.45f;
     float rr = 0.45f + 1.45f * ((k * 7) % 13) / 12.f;
     float zz = fmodf(0.3f + k * 0.13f + s * 0.26f, 2.8f);
     box(at(0.22f + cosf(ang) * rr, sinf(ang) * rr, zz), {}, {.024f, .024f, .024f}, (k % 2 ? 0xffd878 : 0xff9280), 1);
    }
   }
   float pull = sm(1.8f, 8.0f, s);
   view({-1.15f - 1.35f * pull, -1.95f - 0.65f * pull, 1.24f + 0.45f * pull},
        {0.22f, 0.f, 1.18f + 0.16f * pull}, 1.06f, 0.62f);
  }
 }
};

int main(int argc, char** argv) {
#ifdef _WIN32
 _setmode(_fileno(stdout), _O_BINARY);
#endif
 if (argc < 5) return 2;
 int w = atoi(argv[1]), h = w * 16 / 9;
 int f0 = atoi(argv[3]), f1 = atoi(argv[4]);
 int nframes = f1 - f0;
 double start = omp_get_wtime();

 #pragma omp parallel for schedule(dynamic, 1) ordered
 for (int i = 0; i < nframes; i++) {
  Props scene;
  scene.render(w, h, (f0 + i) / 24.f);
  vector<unsigned char> b(w * h * 3);
  for (int k = 0; k < w * h; k++) {
   V v = scene.out[k];
   b[3 * k + 0] = clamp(int(v.x + .5f), 0, 255);
   b[3 * k + 1] = clamp(int(v.y + .5f), 0, 255);
   b[3 * k + 2] = clamp(int(v.z + .5f), 0, 255);
  }
  #pragma omp ordered
  {
   fwrite(b.data(), 1, b.size(), stdout);
   if (i % 96 == 0) cerr << i << "/" << nframes << " " << omp_get_wtime() - start << "s\n";
  }
 }
 cerr << "TOTAL " << omp_get_wtime() - start << " sec\n";
 return 0;
}
