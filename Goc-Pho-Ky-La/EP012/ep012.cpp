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
inline float mixf(float a, float b, float p) { return a + (b - a) * p; }
inline V col(int h) { return V((h >> 16) & 255, (h >> 8) & 255, h & 255); }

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
V sun = V(-.45f, .48f, .78f).unit();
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

 int sceneMode = 1; // 1 = foggy midnight indigo station, 2 = warm golden reveal / bedroom
 V lightA = {0, 0, -50.f}; float strA = 0.f;
 V lightB = {0, 0, -50.f}; float strB = 0.f;
 V lightBCol = V(126, 80, 24); // warm gold OR emerald green signal!

 mt19937 gen{20272};
 int pick(initializer_list<int> a) { return *(a.begin() + gen() % a.size()); }
 int mat = 0;

 void box(M m, V p, V d, int c, int flag = 0, float k = 1) {
  boxes.push_back({m * M(p), d * .5f, col(c) * k, flag, mat});
 }
 void beam(M b, V p, V q, float w, float h, int c, int flag = 0) {
  V a = (q - p).unit(), n = (abs(a.z) > .96f ? X : Z).cross(a).unit();
  box(b * M((p + q) * .5f, a, n, a.cross(n)), {}, V((q - p).len() + .006f, w, h), c, flag);
 }
 void view(V c, V l, float f, float aperture = 0.65f, float dist = 0) {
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
  V base = (sceneMode == 2)
   ? mix(V(78, 86, 126), V(16, 26, 62), sat(r.z * 2.1f))
   : mix(V(52, 70, 114), V(12, 20, 52), sat(r.z * 2.2f));
  if (r.z > .06f) {
   float st = tile(r.x * 46.f / max(.1f, r.z), r.y * 46.f / max(.1f, r.z));
   if (st > 0.964f) base = base + V(136, 150, 192) * ((st - 0.964f) * 20.f);
  }
  return base;
 }

 V lit(const Face& f, V p, V r, float z, float ao = 1) {
  float a = f.n.dot(sun);
  float b = a > 0 ? a * shadow(p, a) : 0;
  float top = f.n.z, side = f.n.x;
  V amb = V(.75f, .80f, .95f) + V(.10f, .11f, .13f) * top + V(.05f, .04f, .04f) * side;
  V c = f.c * (amb * ao + V(.30f, .28f, .28f) * b);

  if (f.flag == 1) {
   float elev = sat(.5f + (p.z - f.center.z) / (.01f + 2 * (f.du * fabsf(f.U.z) + f.dv * fabsf(f.Vv.z))));
   return f.c * V(1.26f, 1.22f + (1 - elev) * .12f, 1.18f + (1 - elev) * .22f);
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
   if (f.mat == 0) amp = .052f * tile(gx * 18, gy * 18) + .026f * tile(gx * 9, gy * 9);
   else if (f.mat == 1) amp = .060f * tile(gx * 56, gy * 7) + .024f * tile(gx * 80, gy * 18);
   else if (f.mat == 2) amp = .022f * tile(gx * 68, gy * 68) + .014f * tile(gx * 32, gy * 32);
   else if (f.mat == 3) amp = .072f * tile(gx * 58, gy * 24);
   float up = sat(.5f + .5f * (u * f.U.z / (f.du + .00001f) + v * f.Vv.z / (f.dv + .00001f)));
   c = c * (1 + amp * (1 - sm(.009f, .034f, fw)) + .10f * (up - .5f) + amount * (.075f * light - .025f));
   c = c + V(28, 28, 32) * (edge * (.25f + b) + amount * (.32f + max(0.f, light) * .85f));
  }

  auto addPt = [&](V lp, float lstr, float rad, V lcol) {
   if (lstr <= 0.01f) return;
   V lv = lp - p; float ld = lv.len();
   float fall = 1.f - sm(0.08f, rad, ld); fall *= fall;
   float ndl = max(0.28f, f.n.dot(lv * (1.f / max(.01f, ld))));
   c = c + lcol * (fall * ndl * lstr);
  };
  addPt(lightA, strA, 3.0f, V(128, 82, 24));
  addPt(lightB, strB, 4.4f, lightBCol);

  if (sceneMode == 1) {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 1.00f : 0.76f;
   c = c * V(.66f, .76f, .96f) * chBoost + V(6, 12, 26);
  } else {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 1.08f : 0.86f;
   c = c * V(.88f, .86f, .92f) * chBoost + V(12, 11, 16);
  }

  float fogRate = (sceneMode == 1) ? 0.028f : 0.018f;
  float haze = 1.f - expf(-max(0.f, z - 4.0f) * fogRate);
  V fogCol = (sceneMode == 2) ? V(74, 82, 118) : V(58, 76, 118);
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
  pix.assign(W * H, Pixel{}); sh.assign(SH * SH, Pixel{});
  faces.clear(); boxes.clear();
  faces.reserve(98000); boxes.reserve(25000);
  lightA = {0, 0, -50.f}; strA = 0.f;
  lightB = {0, 0, -50.f}; strB = 0.f;
  lightBCol = V(126, 80, 24);
  scene(); draw(2); draw(0);
  row.resize(W * H); out.resize(W * H);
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
  static const float kw[9] = {0.175f, 0.160f, 0.125f, 0.085f, 0.050f, 0.025f, 0.011f, 0.004f, 0.001f};
  for (int pass = 0; pass < 2; pass++) {
   for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++) {
    V sum = glowA[y * bw + x] * kw[0];
    for (int k = 1; k < 9; k++) sum = sum + (glowA[y * bw + max(0, x - k)] + glowA[y * bw + min(bw - 1, x + k)]) * kw[k];
    glowB[y * bw + x] = sum;
   }
   for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++) {
    V sum = glowB[y * bw + x] * kw[0];
    for (int k = 1; k < 9; k++) sum = sum + (glowB[max(0, y - k) * bw + x] + glowB[min(bh - 1, y + k) * bw + x]) * kw[k];
    glowA[y * bw + x] = sum;
   }
  }
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
   int i = y * W + x; V c = row[i]; float d = pix[i].d;
   float a = sat((fabsf(1 - focus * d) - .30f) * 1.02f) * ap * W * .0016f;
   if (a > .85f) {
    V sum = c; float weight = 1;
    for (int j = 0; j < 12; j++) {
     static const auto disk = []() { array<V, 12> m; for (int k = 0; k < 12; k++) m[k] = V(cosf(k * 2.4f), sinf(k * 2.4f)) * sqrtf((k + .5f) / 12.f); return m; }();
     int l = clamp(int(x + disk[j].x * a + .5f), 0, W - 1), b = clamp(int(y + disk[j].y * a + .5f), 0, H - 1), idx = b * W + l;
     if (d < 1 / focus && pix[idx].d > d + .16f / focus) continue;
     sum = sum + row[idx]; weight += 1;
    }
    c = sum * (1 / weight);
   }
   float fx = (x + .5f) / 8.f - .5f, fy = (y + .5f) / 8.f - .5f;
   int x0 = clamp(int(floorf(fx)), 0, bw - 1), x1 = min(bw - 1, x0 + 1), y0 = clamp(int(floorf(fy)), 0, bh - 1), y1 = min(bh - 1, y0 + 1);
   V bloom = mix(mix(glowA[y0 * bw + x0], glowA[y0 * bw + x1], sat(fx - x0)), mix(glowA[y1 * bw + x0], glowA[y1 * bw + x1], sat(fx - x0)), sat(fy - y0));
   c = c + bloom * 0.56f;
   float U = (x - W * .5f) / W, v = (y - H * .5f) / H;
   c = c * (1 - .22f * (U * U + v * v));
   for (int l = 0; l < 3; l++) { float& q = (&c.x)[l]; if (q > 228) q = 228 + (q - 228) * 28.f / (28.f + q - 228); }
   out[i] = c;
  }
 }

 void lanternProp(V pos, float yaw, float glowStr, bool emerald = false) {
  M lm = at(pos.x, pos.y, pos.z - 0.14f) * rz(yaw + 0.08f * sinf(t * 3.2f));
  mat = 0;
  box(lm, {0, 0, .135f}, {.09f, .02f, .022f}, 0x26222c);
  for (int s : {-1, 1}) box(lm, {s * .045f, 0, .105f}, {.02f, .02f, .065f}, 0x26222c);
  box(lm, {0, 0, .068f}, {.115f, .115f, .028f}, 0x263830);
  box(lm, {0, 0, .048f}, {.155f, .155f, .026f}, 0x223028);
  box(lm, {0, 0, -.092f}, {.150f, .150f, .030f}, 0x223028);
  for (int ix : {-1, 1}) for (int iy : {-1, 1}) box(lm, {ix * .062f, iy * .062f, -.022f}, {.020f, .020f, .135f}, 0x26222c);
  box(lm, {0, 0, -.022f}, {.102f, .102f, .118f}, emerald ? 0x4cff8c : 0xffc852, 1);
  box(lm, {0, 0, -.026f}, {.055f, .055f, .072f}, emerald ? 0xc8ffe0 : 0xfff5be, 1);
  if (emerald) {
   lightB = {pos.x, pos.y, pos.z - 0.14f}; strB = glowStr; lightBCol = V(38, 146, 78);
  } else {
   lightA = {pos.x, pos.y, pos.z - 0.16f}; strA = glowStr;
  }
 }

 // === SETTING 1: MISTY ABANDONED BRICK TRAIN STATION + RUSTED TRACKS + HILLSIDE COTTAGE ===
 void trainStation(bool hillWindowLit, bool whistleSteam) {
  M I; mat = 0;
  // Gravel trackbed & mossy ground
  for (int i = -6; i <= 8; i++) for (int j = -4; j <= 10; j++) {
   int c = pick({0x3a4252, 0x424a5c, 0x323a4a});
   box(I, {i * 0.85f, j * 0.85f, -.05f}, {0.83f, 0.83f, 0.10f}, c);
  }
  // Rusted parallel steel railway rails + rotting timber sleepers along x = 1.15!
  mat = 1;
  for (int k = -4; k <= 14; k++) {
   float ry0 = k * 0.58f;
   box(I, {1.15f, ry0, .05f}, {1.38f, .16f, .09f}, 0x4c3a30); // wooden tie
   if (k % 2 == 0) box(I, {0.95f + (k % 3) * 0.25f, ry0 + 0.22f, .12f}, {.14f, .14f, .22f}, 0x2b5636); // wild weeds!
  }
  mat = 0;
  box(I, {0.65f, 3.0f, .13f}, {.08f, 12.5f, .09f}, 0x6c483c); // rusted left rail
  box(I, {1.65f, 3.0f, .13f}, {.08f, 12.5f, .09f}, 0x6c483c); // rusted right rail

  // Elevated Mossy Stone Station Platform on LEFT (x = -3.4..-0.2, z_top = 0.56)!
  box(I, {-1.85f, 2.2f, .26f}, {3.30f, 10.5f, .52f}, 0x5c6272);
  box(I, {-0.26f, 2.2f, .53f}, {.16f, 10.5f, .08f}, 0x868c9c); // pale platform safety stone curb

  // Vintage Brick Station Wall + Arches + Weathered Green Iron Canopy (pillars strictly outside hero y=0..4.5 zone!)
  box(I, {-3.45f, 2.4f, 2.0f}, {.45f, 9.6f, 3.8f}, 0x74443c);
  for (float py : {-1.4f, 5.2f}) {
   box(I, {-0.65f, py, 1.72f}, {.14f, .14f, 2.35f}, 0x2a463c); // green iron canopy pillars
   box(I, {-2.05f, py, 2.95f}, {2.95f, .14f, .14f}, 0x2a463c);
  }
  box(I, {-1.95f, 2.2f, 3.12f}, {3.35f, 9.8f, .16f}, 0x26443a); // weathered green canopy roof!
  // Vintage Hanging Brass Station Clock showing 8:00 cleanly suspended at y = 4.95 (never crossing hero faces!)
  box(I, {-0.58f, 4.95f, 2.48f}, {.12f, .58f, .58f}, 0x9c7432);
  box(I, {-0.51f, 4.95f, 2.48f}, {.04f, .48f, .48f}, 0xfff0cc, 1); // glowing 8:00 clock dial!
  box(I, {-0.48f, 4.95f, 2.58f}, {.03f, .03f, .18f}, 0x1c1a22); // minute hand at 12!
  box(I, {-0.48f, 5.04f, 2.42f}, {.03f, .15f, .04f}, 0x1c1a22); // hour hand at 8!

  // Mossy Brick Railway Tunnel Arch at far end (y = 7.2)
  box(I, {-0.8f, 7.2f, 1.85f}, {2.2f, .9f, 3.7f}, 0x62403a);
  box(I, {3.1f, 7.2f, 1.85f}, {2.2f, .9f, 3.7f}, 0x62403a);
  box(I, {1.15f, 7.2f, 3.15f}, {3.2f, .9f, 1.3f}, 0x62403a);
  box(I, {1.15f, 7.65f, 1.35f}, {2.2f, .2f, 2.7f}, 0x0e1422); // dark tunnel mouth
  // Overgrown ivy hanging along brick tunnel top
  for (int k = 0; k < 6; k++) box(I, {-.1f + k * .5f, 6.72f, 2.65f - (k % 2) * .22f}, {.34f, .14f, .42f}, 0x285432);

  // === DISTANT DARK HILLSIDE WITH LITTLE COTTAGE + RESPONSIVE GOLDEN WINDOW (x = 1.6, y = 10.5, z = 4.2)! ===
  box(I, {1.4f, 10.6f, 2.6f}, {10.5f, 2.8f, 3.6f}, 0x1e2c3e);
  M cm = at(1.85f, 9.65f, 4.45f);
  box(cm, {0, 0, .55f}, {1.65f, 1.25f, 1.10f}, 0x5c5458);
  for (int k = 0; k < 4; k++) box(cm, {0, 0, 1.15f + k * .18f}, {1.85f - k * .42f, 1.38f, .20f}, 0x3a3240);
  // THE WIFE'S RESPONSIVE GOLDEN WINDOW ON THE HILL!
  box(cm, {0, -.64f, .58f}, {.48f, .08f, .46f}, hillWindowLit ? 0xffd46a : 0x222c3c, hillWindowLit ? 1 : 0);

  // Rolling mist / whistle steam drifting out along the rusted tracks!
  if (whistleSteam) {
   for (int k = 0; k < 14; k++) {
    float ph = fmodf(t * 0.35f + k * 0.071f, 1.f);
    float sx = 0.85f + sinf(t * 1.6f + k) * 0.65f;
    float sy = mixf(6.6f, 1.8f, ph);
    float sz = 0.55f + ph * 1.45f;
    float ssz = mixf(0.28f, 0.08f, ph);
    box(I, {sx, sy, sz}, {ssz, ssz, ssz}, 0xc8daf0, 1);
   }
  }
 }

 // === SETTING 2: COZY HILLSIDE COTTAGE BEDROOM (Beat 7 — SOLID CEILING + WALLS, ZERO SKY LEAKS!) ===
 void cottageBedroom() {
  M I; mat = 1;
  box(I, {0, 0, -.05f}, {6.8f, 6.8f, .10f}, 0x6c462e);
  box(I, {0, 0, 3.25f}, {6.8f, 6.8f, .18f}, 0x563622); // SOLID ceiling!
  box(I, {0, 2.75f, 1.60f}, {6.8f, .22f, 3.30f}, 0x8a6448); // warm wallpaper wall
  for (int sx : {-1, 1}) box(I, {sx * 2.75f, 0, 1.60f}, {.22f, 6.8f, 3.30f}, 0x7c583e);
  // Warm Wooden Bed with Patchwork Quilt & Fluffy Pillows!
  box(I, {0.f, 1.85f, .32f}, {1.65f, 1.75f, .48f}, 0x5c3822);
  box(I, {0.f, 2.65f, .78f}, {1.72f, .14f, 1.15f}, 0x5c3822); // headboard
  mat = 2;
  box(I, {0.f, 1.75f, .64f}, {1.54f, 1.55f, .24f}, 0xb85258); // cozy rose patchwork quilt!
  box(I, {0.f, 2.38f, .78f}, {1.25f, .42f, .22f}, 0xf6eee0); // fluffy pillow!
  // Glowing bedside lamp on nightstand!
  mat = 1; box(I, {1.28f, 2.15f, .38f}, {.62f, .58f, .76f}, 0x623d24);
  mat = 0; box(I, {1.28f, 2.15f, .96f}, {.34f, .34f, .30f}, 0xffe084, 1);
  lightB = V(1.15f, 1.95f, 1.15f); strB = 1.65f; lightBCol = V(132, 86, 26);
  // Bedroom window looking out at night sky stars on left wall
  box(I, {-1.45f, 2.62f, 1.75f}, {.92f, .08f, .98f}, 0x26385c);
  box(I, {-1.45f, 2.58f, 1.75f}, {.98f, .08f, .08f}, 0x563824);
  box(I, {-1.45f, 2.58f, 1.75f}, {.08f, .08f, 1.02f}, 0x563824);
 }

 // === KINDLY SILVER-HAIRED GRANDMA SMILING PEACEFULLY IN BED (Beat 7) ===
 void sleepingGrandma(M m) {
  mat = 2;
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  M torso = m * at(0, 0, .82f) * ry(0.18f);
  B(torso, 0, 0, .18f, .28f, .42f, .38f, 0xe8b8c0); // cozy pink knitted bed shawl
  M face = torso * at(.02f, 0, .54f);
  B(face, 0, 0, 0, .38f, .40f, .38f, 0xf6c29a);
  for (int s : {-1, 1}) {
   float y = s * .095f;
   B(face, .202f, s * .138f, -.068f, .018f, .072f, .032f, 0xf89688); // rosy cheeks
   // Peaceful happy smiling closed-arc eyes!
   B(face, .206f, y, -.005f, .022f, .082f, .022f, 0x382424);
  }
  B(face, .208f, 0, -.115f, .022f, .092f, .022f, 0xb0484e); // warm peaceful smile!
  mat = 3;
  B(face, -.04f, 0, .19f, .42f, .46f, .15f, 0xe8ecf4); // silver hair bun!
  B(face, -.16f, 0, .26f, .22f, .22f, .20f, 0xdce2ec);
  mat = 0;
 }

 // === CHARACTER 1: SIGNATURE MICRO-VOXEL BOY ===
 void boy(M m, float pose, float feeling, float walk, float lookYaw, bool holdLantern) {
  mat = 2;
  float cycle = walk * tau, bob = walk < 0 ? 0.f : .024f * abs(cosf(cycle));
  M h = m * at(0, 0, .58f + bob);
  M torso = h * ry(pose * .38f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  int hdA = 0x1e6f6e, hdB = 0x248280, hdDk = 0x155252;
  B(h, 0, 0, 0, .24f, .33f, .16f, 0x26344d);
  B(torso, 0, 0, .21f, .25f, .36f, .37f, hdA);
  B(torso, 0, 0, .23f, .262f, .34f, .31f, hdB);
  B(torso, 0, 0, .05f, .27f, .38f, .075f, hdDk);
  B(torso, .130f, 0, .23f, .020f, .055f, .32f, 0x3b3532);
  B(torso, -.095f, 0, .38f, .18f, .43f, .14f, hdDk);
  B(torso, .02f, 0, .41f, .245f, .31f, .085f, 0xf0b238);
  B(torso, .03f, 0, .455f, .215f, .27f, .060f, 0xd99626);
  B(torso, .04f, .03f, .38f, .255f, .16f, .065f, 0xffc64d);
  B(torso, .01f, 0, .495f, .165f, .165f, .095f, 0xf2b484);

  for (int s : {-1, 1}) {
   M side = torso * at(0, s * .225f, .325f);
   bool isL = holdLantern && (s == -1);
   float a = isL ? -0.36f : (walk >= 0 ? .55f * cosf(cycle) * s : -.18f);
   M upper = side * ry(a) * rx(.14f * s);
   B(upper, 0, 0, -.085f, .128f, .128f, .215f, hdA);
   M fore = upper * at(0, 0, -.17f) * ry(isL ? -0.40f : -.22f);
   B(fore, 0, 0, -.075f, .122f, .126f, .155f, hdA);
   B(fore, 0, 0, -.148f, .130f, .132f, .036f, hdDk);
   B(fore, 0, 0, -.200f, .098f, .102f, .095f, 0xf8b684);
   if (isL) lanternProp(fore({.04f, 0, -.23f}), atan2f(m.x.y, m.x.x), 0.90f, false);

   float ph = walk >= 0 ? fmod(cycle + (s == 1 ? pi : 0), tau) : 0.f;
   float fz = walk >= 0 ? .075f * max(0.f, sinf(ph)) : 0.f;
   float fx = walk >= 0 ? (ph < pi ? -.17f * cosf(ph) : .17f - .34f * (ph - pi) / pi) : 0.f;
   V ankle(fx, s * .098f, .11f + fz - .58f - bob), knee = ankle * .5f + V(.032f + fz, .03f * s, .01f);
   beam(h, {0, s * .098f, 0}, knee, .142f, .142f, 0x283854);
   beam(h, knee, ankle, .118f, .118f, 0x23314a);
   M foot = m * at(fx, s * .098f, fz);
   B(foot, .022f, 0, .058f, .21f, .125f, .078f, 0xb83834);
   B(foot, .022f, 0, .016f, .225f, .135f, .032f, 0xf4f0e8);
  }
  M face = torso * at(.015f, 0, .685f) * ry(pose * .42f + .018f * sinf(t * 2.8f)) * rz(lookYaw + .022f * sinf(t * 2.3f));
  B(face, 0, 0, .01f, .39f, .42f, .40f, 0xffc394);
  B(face, .01f, 0, -.01f, .43f, .38f, .34f, 0xffc698);
  B(face, 0, 0, -.02f, .36f, .46f, .34f, 0xfdb98a);
  B(face, .225f, 0, -.058f, .048f, .044f, .044f, 0xf4a678);
  for (int s : {-1, 1}) {
   B(face, .01f, s * .238f, -.045f, .078f, .052f, .095f, 0xf4a87a);
   B(face, .212f, s * .148f, -.092f, .018f, .078f, .034f, 0xfc9880);
   float y = s * .104f;
   B(face, .216f, y, -.016f, .016f, .092f, .096f, 0xfff8f0);
   B(face, .224f, y - s * .006f, -.018f, .020f, .060f, .082f, 0x24161a);
   B(face, .236f, y - .016f, .006f, .012f, .024f, .026f, 0xffffff);
   B(face, .220f, y, .036f, .024f, .098f, .016f, 0x24161a);
   box(face * at(.222f, y, .074f) * rx(.22f * min(0.f, feeling) * s), {}, {.024f, .076f, .022f}, 0x2a222c);
  }
  B(face, .214f, 0, -.136f, .018f, .068f, .015f, 0x7c343c);
  for (int s : {-1, 1}) B(face, .216f, s * .040f, -.130f + feeling * .018f, .016f, .020f, .016f, 0x7c343c);
  mat = 3;
  int h1 = 0x1d202e, h2 = 0x272b3d, h3 = 0x32374c;
  B(face, -.045f, 0, .185f, .44f, .49f, .16f, h1);
  B(face, -.030f, 0, .265f, .36f, .42f, .095f, h2);
  B(face, -.185f, 0, -.01f, .13f, .47f, .33f, h1);
  const float bangLen[9] = {.11f, .15f, .09f, .16f, .21f, .14f, .11f, .16f, .10f};
  for (int i = 0; i < 9; i++)
   B(face, .185f + (i == 4 ? .025f : 0.f), (i - 4) * .054f, .215f - bangLen[i] * .42f, .095f, .056f, bangLen[i], (i % 3 == 0 ? h3 : (i % 2 ? h2 : h1)));
  for (int s : {-1, 1}) { B(face, .04f, s * .245f, .09f, .16f, .065f, .19f, h2); B(face, -.07f, s * .255f, .02f, .18f, .062f, .24f, h1); }
  mat = 0;
 }

 // === CHARACTER 2: RETIRED OLD STATIONMASTER (Railway Cap, Brass Whistle & Glowing Green Signal Lantern!) ===
 void stationMaster(M m, bool blowWhistle, bool waveGreen, bool pointHill) {
  mat = 2;
  M h = m * at(0, 0, 0.78f);
  M torso = h * ry(0.05f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  int coat = 0x203452, coatB = 0x2c466c;
  B(h, 0, 0, 0, .28f, .40f, .18f, 0x1a263a);
  B(torso, 0, 0, .26f, .30f, .44f, .48f, coat);
  B(torso, .02f, 0, .26f, .31f, .40f, .42f, coatB);
  for (float bz : {.16f, .28f, .40f}) B(torso, .16f, 0, bz, .03f, .04f, .04f, 0xf2c248); // shiny gold railway buttons!
  for (int s : {-1, 1}) {
   bool isGreen = (s == -1);
   bool isRight = (s == 1);
   float a = isGreen ? (waveGreen ? (-2.15f + 0.35f * sinf(t * 4.5f)) : -0.58f)
                     : (blowWhistle ? -1.45f : (pointHill ? -1.75f : -.22f));
   M arm = torso * at(0, s * .27f, .42f) * ry(a);
   B(arm, 0, 0, -.16f, .14f, .14f, .34f, coatB);
   B(arm, 0, 0, -.36f, .105f, .105f, .105f, 0xf2b890);
   if (isGreen) lanternProp(arm({.05f, 0, -.42f}), atan2f(m.x.y, m.x.x), 1.45f, true);
   beam(h, {0, s * .12f, 0}, {0, s * .12f, -.66f}, .16f, .16f, 0x1a263a);
   B(m * at(0, s * .12f, 0), .03f, 0, .06f, .24f, .14f, .10f, 0x26201e);
  }
  M face = torso * at(.02f, 0, .74f);
  B(face, 0, 0, 0, .40f, .42f, .40f, 0xf4bc92);
  for (int s : {-1, 1}) {
   float y = s * .10f;
   B(face, .212f, s * .142f, -.075f, .018f, .072f, .032f, 0xf69882);
   B(face, .214f, y, -.008f, .016f, .080f, .080f, 0xfff8f2);
   B(face, .222f, y, -.010f, .020f, .052f, .070f, 0x2a1e1e);
   B(face, .232f, y - .012f, .008f, .011f, .022f, .022f, 0xffffff);
   B(face, .220f, y, .064f, .026f, .084f, .024f, 0xe8ecf4);
  }
  mat = 3;
  B(face, .216f, 0, -.092f, .034f, .18f, .036f, 0xe8ecf4);
  B(face, .18f, 0, -.20f, .12f, .28f, .12f, 0xdce0ea);
  B(face, -.16f, 0, .02f, .15f, .44f, .28f, 0xdce0ea);
  mat = 2;
  B(face, .222f, 0, -.134f, .020f, .082f, .020f, 0xa24046);
  // Gleaming BRASS RAILWAY WHISTLE at mouth when blowing!
  if (blowWhistle) {
   box(face, {.29f, 0, -.115f}, {.18f, .055f, .055f}, 0xffcc48, 1);
  }
  // Vintage Navy Stationmaster Peaked Cap with Red Band & Gold Emblem!
  B(face, 0, 0, .22f, .46f, .48f, .14f, 0x1b2c48);
  B(face, 0, 0, .15f, .45f, .47f, .04f, 0xb82e32);
  B(face, .18f, 0, .145f, .24f, .40f, .045f, 0x10141c);
  box(face, {.236f, 0, .235f}, {.03f, .12f, .065f}, 0xffcc48, 1);
  mat = 0;
 }

 // === 10-BEAT MASTER STORYBOARD FOR EP012 (0.00s -> 64.375s, 1545 frames) ===
 void scene() {
  gen.seed(20272);

  if (t < 5.61f) {
   // BEAT 1 (0.00..5.61s) — Hook: Misty abandoned brick station platform, overgrown rusted railway tracks & 8:00 clock!
   float u = sm(0.f, 5.61f, t);
   sceneMode = 1;
   trainStation(false, false);
   view(mix(V(1.45f, -2.15f, 1.75f), V(0.85f, -0.85f, 1.62f), u),
        V(0.25f, 3.25f, 1.55f), 0.72f, 0.50f);

  } else if (t < 12.39f) {
   // BEAT 2 (5.61..12.39s) — 8:00 PM! Ghostly whistle mist billows out along the empty rusted tracks!
   float u = sm(5.61f, 12.39f, t);
   sceneMode = 1;
   trainStation(false, true);
   view(mix(V(0.65f, -0.75f, 1.58f), V(1.35f, 0.55f, 1.48f), u),
        V(0.95f, 5.25f, 1.62f), 0.74f, 0.48f);

  } else if (t < 18.29f) {
   // BEAT 3 (12.39..18.29s) — Boy carrying warm brass lantern walks cautiously along misty stone platform!
   float u = sm(12.39f, 18.29f, t);
   sceneMode = 1;
   trainStation(false, true);
   float by = mixf(-0.45f, 1.65f, u);
   boy(at(-1.25f, by, 0.54f) * rz(1.35f), 0.10f, -0.35f, t * 2.0f, -0.15f, true);
   view(mix(V(0.85f, -1.35f, 1.68f), V(0.55f, 0.25f, 1.62f), u),
        V(-0.85f, by + 0.65f, 1.48f), 0.76f, 0.48f);

  } else if (t < 24.15f) {
   // BEAT 4 (18.29..24.15s) — FLASH! Emerald-green signal lantern swings brightly at far end of misty platform!
   float u = sm(18.29f, 24.15f, t);
   sceneMode = 1;
   trainStation(false, true);
   stationMaster(at(-0.85f, 4.15f, 0.54f) * rz(-1.35f), true, true, false);
   boy(at(-1.35f, 1.75f, 0.54f) * rz(1.25f), 0.08f, -0.55f, -1.f, -0.15f, true);
   view(mix(V(0.65f, 0.35f, 1.65f), V(0.35f, 1.45f, 1.58f), u),
        V(-0.65f, 3.85f, 1.65f), 0.76f, 0.46f);

  } else if (t < 30.84f) {
   // BEAT 5 (24.15..30.84s) — WARM TWIST REVEAL! Kindly retired old Stationmaster blowing brass whistle with glowing green lamp!
   float u = sm(24.15f, 30.84f, t);
   sceneMode = 2;
   trainStation(false, true);
   stationMaster(at(-0.95f, 3.65f, 0.54f) * rz(-1.25f), true, false, false);
   view(mix(V(0.45f, 1.75f, 1.78f), V(-0.15f, 2.05f, 1.74f), u),
        V(-0.95f, 3.65f, 1.68f), 0.82f, 0.44f);

  } else if (t < 36.44f) {
   // BEAT 6 (30.84..36.44s) — Stationmaster points warmly up to the distant hillside cottage — its golden window lights ON in reply!
   float u = sm(30.84f, 36.44f, t);
   bool litCottage = t >= 32.6f;
   sceneMode = 2;
   trainStation(litCottage, false);
   stationMaster(at(-0.85f, 3.35f, 0.54f) * rz(0.85f), false, false, true);
   boy(at(-1.55f, 2.75f, 0.54f) * rz(0.75f), -0.10f, 0.85f, -1.f, 0.12f, true);
   view(mix(V(0.75f, 0.75f, 1.85f), V(0.85f, 1.65f, 2.05f), u),
        mix(V(0.25f, 5.25f, 2.65f), V(1.45f, 9.55f, 4.95f), u), 0.70f, 0.48f);

  } else if (t < 44.21f) {
   // BEAT 7 (36.44..44.21s) — HEARTWARMING CUTAWAY! Cozy hillside bedroom: Elderly Grandma smiles serenely under quilt hearing whistle!
   float u = sm(36.44f, 44.21f, t);
   sceneMode = 2;
   cottageBedroom();
   sleepingGrandma(at(0.f, 2.15f, 0.08f) * rz(-1.57f));
   view(mix(V(-0.95f, -0.05f, 1.56f), V(0.35f, 0.15f, 1.50f), u),
        V(0.05f, 1.95f, 1.24f), 0.78f, 0.44f);

  } else if (t < 50.49f) {
   // BEAT 8 (44.21..50.49s) — Back on misty platform: Retired Stationmaster faithfully blowing brass whistle beneath 8:00 station clock!
   float u = sm(44.21f, 50.49f, t);
   sceneMode = 2;
   trainStation(true, true);
   stationMaster(at(-0.95f, 3.35f, 0.54f) * rz(-1.35f), true, false, false);
   boy(at(-1.85f, 3.05f, 0.54f) * rz(-1.05f), 0.04f, 0.90f, -1.f, -0.15f, true);
   view(mix(V(0.85f, 1.05f, 1.82f), V(0.35f, 1.35f, 1.78f), u),
        V(-1.15f, 3.25f, 1.76f), 0.76f, 0.46f);

  } else if (t < 56.17f) {
   // BEAT 9 (50.49..56.17s) — Radiant close-up: Stationmaster smiles joyfully waving glowing green signal lantern toward the glowing hill!
   float u = sm(50.49f, 56.17f, t);
   sceneMode = 2;
   trainStation(true, false);
   stationMaster(at(-0.95f, 3.25f, 0.54f) * rz(-1.35f), false, true, false);
   boy(at(-1.85f, 2.95f, 0.54f) * rz(-1.15f), -0.02f, 1.0f, -1.f, -0.15f, true);
   view(mix(V(0.45f, 1.15f, 1.78f), V(-0.35f, 1.25f, 1.74f), u),
        V(-1.15f, 3.15f, 1.72f), 0.80f, 0.44f);

  } else {
   // BEAT 10 (56.17..64.375s) — Wide cinematic pull-back: Stationmaster & Boy waving together beneath glowing 8:00 clock & distant lit hill cottage!
   float u = sm(56.17f, 64.375f, t);
   sceneMode = 2;
   trainStation(true, false);
   stationMaster(at(-0.95f, 3.25f, 0.54f) * rz(-1.35f), false, true, false);
   boy(at(-1.85f, 2.95f, 0.54f) * rz(-1.15f), -0.02f, 1.0f, -1.f, -0.15f, true);
   view(mix(V(0.65f, 0.55f, 1.85f), V(1.65f, -1.85f, 2.35f), u),
        mix(V(-0.85f, 3.25f, 1.75f), V(0.15f, 4.45f, 2.25f), u), 0.70f, 0.54f);
  }
 }
};

int main(int c, char** v) {
#ifdef _WIN32
 _setmode(_fileno(stdout), _O_BINARY);
#endif
 int w = c > 1 ? atoi(v[1]) : 540, h = w * 16 / 9;
 bool a = c > 2 && v[2][0] == 'a';
 int N = 1545; // 64.375s @ 24fps
 int f0 = c > 3 ? atoi(v[3]) : 0, f1 = c > 4 ? atoi(v[4]) : N;
 vector<uint8_t> img(w * h * 3);
 if (a) {
  auto t0 = chrono::steady_clock::now();
  int T = omp_get_max_threads();
  vector<Props> pool(T);
  vector<vector<uint8_t>> batch(T, vector<uint8_t>(w * h * 3));
  for (int f = f0; f < f1; f += T) {
   int n = min(T, f1 - f);
#pragma omp parallel for schedule(static, 1)
   for (int k = 0; k < n; k++) {
    auto& P = pool[k];
    P.render(w, h, (f + k) / 24.f);
    for (int i = 0; i < w * h; i++) {
     batch[k][i * 3] = clamp(int(P.out[i].x), 0, 255);
     batch[k][i * 3 + 1] = clamp(int(P.out[i].y), 0, 255);
     batch[k][i * 3 + 2] = clamp(int(P.out[i].z), 0, 255);
    }
   }
   for (int k = 0; k < n; k++) fwrite(batch[k].data(), 1, w * h * 3, stdout);
   if (((f - f0) / T) % 8 == 0) {
    float s = chrono::duration<float>(chrono::steady_clock::now() - t0).count();
    fprintf(stderr, "%d/%d %.3fs\n", f - f0, f1 - f0, s);
   }
  }
  float s = chrono::duration<float>(chrono::steady_clock::now() - t0).count();
  fprintf(stderr, "TOTAL %.3f sec\n", s);
  return 0;
 }
 Props P;
 P.render(w, h, c > 2 ? atof(v[2]) : 27.5f);
 for (int i = 0; i < w * h; i++) {
  img[i * 3] = clamp(int(P.out[i].x), 0, 255);
  img[i * 3 + 1] = clamp(int(P.out[i].y), 0, 255);
  img[i * 3 + 2] = clamp(int(P.out[i].z), 0, 255);
 }
 printf("P6\n%d %d\n255\n", w, h);
 fwrite(img.data(), 1, w * h * 3, stdout);
}
