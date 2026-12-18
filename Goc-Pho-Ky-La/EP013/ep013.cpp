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

 // 1 = twilight blue night, 2 = warm cozy clockshop amber, 4 = warm late-afternoon golden dusk!
 int sceneMode = 1;
 V lightA = {0, 0, -50.f}; float strA = 0.f;
 V lightB = {0, 0, -50.f}; float strB = 0.f;

 mt19937 gen{20273};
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
  if (sceneMode == 4) {
   V base = mix(V(246, 178, 118), V(94, 134, 198), sat(r.z * 1.85f));
   float glow = powf(sat(r.dot(V(.25f, .65f, .38f).unit())), 5.f);
   return base + V(58, 38, 12) * glow;
  }
  V base = (sceneMode == 2)
   ? mix(V(78, 86, 126), V(16, 26, 62), sat(r.z * 2.2f))
   : mix(V(48, 66, 110), V(12, 20, 50), sat(r.z * 2.3f));
  if (r.z > .08f) {
   float st = tile(r.x * 46.f / max(.1f, r.z), r.y * 46.f / max(.1f, r.z));
   if (st > 0.966f) base = base + V(136, 150, 192) * ((st - 0.966f) * 20.f);
  }
  return base;
 }

 V lit(const Face& f, V p, V r, float z, float ao = 1) {
  float a = f.n.dot(sun);
  float b = a > 0 ? a * shadow(p, a) : 0;
  float top = f.n.z, side = f.n.x;
  V amb = (sceneMode == 4)
   ? (V(.92f, .86f, .78f) + V(.10f, .09f, .07f) * top + V(.05f, .04f, .02f) * side)
   : (V(.75f, .80f, .95f) + V(.10f, .11f, .13f) * top + V(.05f, .04f, .04f) * side);
  V c = f.c * (amb * ao + (sceneMode == 4 ? V(.58f, .46f, .32f) : V(.30f, .28f, .28f)) * b);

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
   if (f.mat == 0) amp = .050f * tile(gx * 18, gy * 18) + .024f * tile(gx * 9, gy * 9);
   else if (f.mat == 1) amp = .060f * tile(gx * 56, gy * 7) + .024f * tile(gx * 80, gy * 18);
   else if (f.mat == 2) amp = .022f * tile(gx * 68, gy * 68) + .014f * tile(gx * 32, gy * 32);
   else if (f.mat == 3) amp = .072f * tile(gx * 58, gy * 24);
   float up = sat(.5f + .5f * (u * f.U.z / (f.du + .00001f) + v * f.Vv.z / (f.dv + .00001f)));
   c = c * (1 + amp * (1 - sm(.009f, .034f, fw)) + .10f * (up - .5f) + amount * (.075f * light - .025f));
   c = c + V(28, 28, 32) * (edge * (.25f + b) + amount * (.32f + max(0.f, light) * .85f));
  }

  auto addPt = [&](V lp, float lstr, float rad) {
   if (lstr <= 0.01f) return;
   V lv = lp - p; float ld = lv.len();
   float fall = 1.f - sm(0.08f, rad, ld); fall *= fall;
   float ndl = max(0.28f, f.n.dot(lv * (1.f / max(.01f, ld))));
   c = c + V(132, 86, 24) * (fall * ndl * lstr);
  };
  addPt(lightA, strA, 3.0f);
  addPt(lightB, strB, 4.4f);

  if (sceneMode == 1) {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 1.00f : 0.76f;
   c = c * V(.66f, .76f, .96f) * chBoost + V(6, 12, 26);
  } else if (sceneMode == 2) {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 1.08f : 0.88f;
   c = c * V(.90f, .86f, .90f) * chBoost + V(14, 11, 14);
  } else {
   c = c * V(1.08f, 1.00f, .88f) + V(10, 5, 0);
  }

  float fogRate = (sceneMode == 1) ? 0.026f : (sceneMode == 4 ? 0.014f : 0.018f);
  float haze = 1.f - expf(-max(0.f, z - 3.8f) * fogRate);
  V fogCol = (sceneMode == 4) ? V(242, 186, 134) : (sceneMode == 2 ? V(74, 80, 116) : V(54, 72, 114));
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

 void lanternProp(V pos, float yaw, float glowStr) {
  M lm = at(pos.x, pos.y, pos.z - 0.14f) * rz(yaw + 0.08f * sinf(t * 3.2f));
  mat = 0;
  box(lm, {0, 0, .135f}, {.09f, .02f, .022f}, 0x26222c);
  for (int s : {-1, 1}) box(lm, {s * .045f, 0, .105f}, {.02f, .02f, .065f}, 0x26222c);
  box(lm, {0, 0, .068f}, {.115f, .115f, .028f}, 0x322b36);
  box(lm, {0, 0, .048f}, {.155f, .155f, .026f}, 0x2a2430);
  box(lm, {0, 0, -.092f}, {.150f, .150f, .030f}, 0x2a2430);
  for (int ix : {-1, 1}) for (int iy : {-1, 1}) box(lm, {ix * .062f, iy * .062f, -.022f}, {.020f, .020f, .135f}, 0x26222c);
  box(lm, {0, 0, -.022f}, {.102f, .102f, .118f}, 0xffc852, 1);
  box(lm, {0, 0, -.026f}, {.055f, .055f, .072f}, 0xfff5be, 1);
  lightA = {pos.x, pos.y, pos.z - 0.16f}; strA = glowStr;
 }

 // === HERO PROP 1: ORNATE ANTIQUE BRASS WALL CLOCK (Showing 6:55 — 5 minutes slow! + Swinging Pendulum!) ===
 void brassClock(V p, float sc, float minShift = 0.f, bool pendulum = true) {
  M cm = at(p.x, p.y, p.z);
  mat = 1;
  if (pendulum) box(cm, {0, .05f * sc, -.38f * sc}, {.64f * sc, .14f * sc, 1.18f * sc}, 0x5c361e); // wooden clock case
  mat = 0;
  box(cm, {0, 0, 0}, {.62f * sc, .12f * sc, .62f * sc}, 0xc89634); // gold octagonal bezel
  box(cm, {0, -.04f * sc, 0}, {.50f * sc, .06f * sc, .50f * sc}, 0xfff4d6, 1); // glowing ivory dial!
  // 4 cardinal hour ticks (12, 3, 6, 9)
  box(cm, {0, -.075f * sc, .19f * sc}, {.035f * sc, .02f * sc, .06f * sc}, 0x281e1a);
  box(cm, {0, -.075f * sc, -.19f * sc}, {.035f * sc, .02f * sc, .06f * sc}, 0x281e1a);
  box(cm, {.19f * sc, -.075f * sc, 0}, {.06f * sc, .02f * sc, .035f * sc}, 0x281e1a);
  box(cm, {-.19f * sc, -.075f * sc, 0}, {.06f * sc, .02f * sc, .035f * sc}, 0x281e1a);
  // Hour hand (~7 o'clock) & Minute hand (~11 o'clock = 5 minutes slow!)
  M hHand = cm * at(0, -.08f * sc, 0) * ry(-2.55f); // pointing down-left toward 7!
  box(hHand, {0, 0, .07f * sc}, {.035f * sc, .02f * sc, .14f * sc}, 0x1e1818);
  M mHand = cm * at(0, -.085f * sc, 0) * ry(0.52f + minShift); // pointing up-left to 11 (55 min)!
  box(mHand, {0, 0, .10f * sc}, {.028f * sc, .02f * sc, .20f * sc}, 0x1e1818);
  box(cm, {0, -.09f * sc, 0}, {.05f * sc, .03f * sc, .05f * sc}, 0xb87624);
  // Swinging gleaming brass pendulum!
  if (pendulum) {
   M pm = cm * at(0, -.03f * sc, -.28f * sc) * ry(0.28f * sinf(t * pi));
   box(pm, {0, 0, -.26f * sc}, {.03f * sc, .025f * sc, .52f * sc}, 0xe6b446);
   box(pm, {0, 0, -.54f * sc}, {.18f * sc, .05f * sc, .18f * sc}, 0xffd25c, 1);
  }
 }

 // === HERO PROP 2: INTERLOCKING GOLDEN BRASS CLOCKWORK GEAR (Beat 8 macro close-up!) ===
 void brassGear(V p, float rad, float speed, int teeth = 10) {
  M gm = at(p.x, p.y, p.z) * ry(t * speed);
  mat = 0;
  box(gm, {0, 0, 0}, {rad * 1.48f, .10f, rad * 1.48f}, 0xd8a238);
  box(gm, {0, -.03f, 0}, {rad * 0.65f, .12f, rad * 0.65f}, 0x9c6c22);
  for (int k = 0; k < teeth; k++) {
   float ang = k * (tau / teeth);
   M tm = gm * ry(ang);
   box(tm, {0, 0, rad * 0.86f}, {rad * .22f, .09f, rad * .30f}, 0xf2c24c);
  }
  box(gm, {0, -.05f, 0}, {.12f, .16f, .12f}, 0xffe078, 1);
 }

 void streetLamp(float x, float y, float h, bool litL) {
  M I; mat = 0;
  box(I, {x, y, h * .5f}, {.095f, .095f, h}, 0x222634);
  box(I, {x, y, .18f}, {.22f, .22f, .36f}, 0x1b1e2c);
  box(I, {x, y, h}, {.24f, .24f, .07f}, 0x1f2330);
  box(I, {x, y, h + .17f}, {.19f, .19f, .27f}, litL ? 0xffcf6e : 0x68768c, litL ? 1 : 0);
  for (int i : {-1, 1}) for (int j : {-1, 1}) box(I, {x + i * .10f, y + j * .10f, h + .17f}, {.024f, .024f, .28f}, 0x1f2330);
  box(I, {x, y, h + .34f}, {.32f, .32f, .075f}, 0x252938);
 }

 // === SETTING 1: COBBLESTONE STREET + ANTIQUE CLOCKMAKER SHOPFRONT DISPLAY WINDOW ===
 void clockShopStreet(bool afternoonSun, bool showClockmakerInside) {
  M I; mat = 0;
  for (int i = -14; i <= 14; i++) for (int j = -4; j <= 4; j++) {
   int c = afternoonSun ? pick({0x908274, 0x9c8e80, 0x84766a}) : pick({0x424a60, 0x4c566e, 0x3a4256});
   box(I, {i * 0.64f + (j % 2 ? 0.30f : 0.f), j * 0.54f, -.045f}, {0.61f, 0.51f, 0.09f}, c);
  }
  for (int si : {-1, 1}) {
   for (int i = -13; i <= 13; i++) box(I, {i * 1.0f, si * 3.45f, .04f}, {0.98f, 2.2f, .08f}, afternoonSun ? 0xa69888 : 0x5c6478);
   for (int lx : {-5, 5, -10, 10}) streetLamp(float(lx), si * 2.48f, 1.92f, !afternoonSun);
  }

  // HERO ANTIQUE WOODEN CLOCKMAKER SHOPFRONT (x = 0.0, y = 4.65)!
  M sm0 = at(0.f, 4.65f, 0.08f);
  mat = 1;
  box(sm0, {0, 0, 1.95f}, {4.2f, 3.0f, 3.9f}, 0x5c3822); // rich mahogany shopfront!
  for (int k = 0; k < 7; k++) {
   box(sm0, {0, 0, 3.90f + k * .22f}, {4.2f - k * .56f, 2.98f, .23f}, 0x5c3822); // SOLID mahogany gable wall!
   for (int s : {-1, 1}) box(sm0, {s * (2.15f - .28f * k), 0, 3.90f + k * .22f}, {.42f, 3.35f, .26f}, 0x3a3242);
  }
  // Warm golden illuminated showcase bay window (backdrop at y_world=3.14, clocks pop cleanly in front at y_world=3.02!)
  box(sm0, {0, -1.51f, 1.65f}, {2.65f, .08f, 1.75f}, 0x3a2214);
  box(sm0, {0, -1.56f, 1.65f}, {2.38f, .06f, 1.50f}, 0x7c4e2e); // warm velvet wooden showcase backdrop
  box(sm0, {0, -1.62f, 2.75f}, {2.85f, .18f, .44f}, 0x342014); // gilded wooden shop fascia
  mat = 0;
  box(sm0, {0, -1.72f, 2.75f}, {2.45f, .05f, .24f}, 0xe6b446, 1); // gleaming golden signboard!
  // Wall of gleaming brass clocks all showing 6:55 CLEANLY VISIBLE in front of the glowing shop window!
  brassClock({0.0f, 2.98f, 1.88f}, 1.25f, 0.f, true);
  brassClock({-0.84f, 3.00f, 2.02f}, 0.72f, 0.f, true);
  brassClock({0.84f, 3.00f, 2.02f}, 0.72f, 0.f, true);
  brassClock({-0.84f, 3.00f, 1.18f}, 0.65f, 0.f, false);
  brassClock({0.84f, 3.00f, 1.18f}, 0.65f, 0.f, false);
  // Warm showcase overhead glow bar!
  box(sm0, {0, -1.66f, 2.42f}, {2.25f, .10f, .08f}, 0xffe48e, 1);
  lightB = V(0.f, 2.85f, 1.85f); strB = afternoonSun ? 0.75f : 1.45f;

  // Flanking European town houses
  for (float hx : {-4.4f, 4.4f}) {
   M hm = at(hx, 4.95f, 0.08f);
   box(hm, {0, 0, 1.75f}, {3.6f, 3.0f, 3.5f}, afternoonSun ? 0xcab69c : 0x767074);
   for (int k = 0; k < 6; k++) for (int s : {-1, 1}) box(hm, {s * (1.85f - .26f * k), 0, 3.50f + k * .22f}, {.40f, 3.3f, .26f}, 0x3c4458);
   for (float wx : {-.95f, .95f}) box(hm, {wx, -1.56f, 1.75f}, {.62f, .08f, .78f}, afternoonSun ? 0x6a8cb0 : 0xffbe58, afternoonSun ? 0 : 1);
  }
  if (showClockmakerInside) {
   // Warm silhouette/waving clockmaker visible through shop doorway on right (x = 1.65)!
   box(sm0, {1.65f, -1.52f, 1.10f}, {.82f, .16f, 2.05f}, 0xffcb66, 1);
  }
 }

 // === SETTING 2: COZY CLOCKMAKER'S WORKSHOP INTERIOR (SOLID CEILING + WALLS, ZERO SKY LEAKS!) ===
 void clockShopInterior() {
  M I; mat = 1;
  box(I, {0, 0, -.05f}, {7.0f, 7.0f, .10f}, 0x644028);
  box(I, {0, 0, 3.35f}, {7.0f, 7.0f, .18f}, 0x4e301e); // SOLID ceiling!
  box(I, {0, 2.85f, 1.65f}, {7.0f, .22f, 3.40f}, 0x724b32); // back wall
  for (int sx : {-1, 1}) box(I, {sx * 2.85f, 0, 1.65f}, {.22f, 7.0f, 3.40f}, 0x66422c);
  // Warm wooden workbench (x = 0, y = 1.45, z_top = 0.86)
  box(I, {0, 1.45f, .82f}, {2.25f, .96f, .08f}, 0x865634);
  for (int sx : {-1, 1}) for (int sy : {-1, 1}) box(I, {sx * .98f, 1.45f + sy * .36f, .41f}, {.10f, .10f, .82f}, 0x5c3822);
  // Hanging golden workshop chandelier lamp
  mat = 0;
  box(I, {0, 1.45f, 2.68f}, {.46f, .46f, .26f}, 0xffe48c, 1);
  lightB = V(0.f, 1.45f, 2.15f); strB = 1.70f;
  // Wall of ticking antique brass clocks behind the Clockmaker!
  brassClock({0.0f, 2.70f, 2.25f}, 1.05f, 0.f, true);
  brassClock({-1.25f, 2.70f, 2.15f}, 0.85f, 0.f, true);
  brassClock({1.25f, 2.70f, 2.15f}, 0.85f, 0.f, true);
  // Small gleaming brass pocket watch & golden gear sitting on the counter!
  brassGear({-.55f, 1.25f, .92f}, .20f, 0.75f, 8);
  brassGear({.58f, 1.32f, .92f}, .16f, -0.95f, 8);
 }

 // === CHARACTER 1: SIGNATURE MICRO-VOXEL BOY ===
 void boy(M m, float pose, float feeling, float walk, float lookYaw, bool holdLantern, bool holdWatch = false) {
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
   bool isW = holdWatch && (s == 1);
   float a = isW ? -1.05f : (isL ? -0.36f : (walk >= 0 ? .55f * cosf(cycle) * s : -.18f));
   M upper = side * ry(a) * rx(.14f * s);
   B(upper, 0, 0, -.085f, .128f, .128f, .215f, hdA);
   M fore = upper * at(0, 0, -.17f) * ry(isW ? -0.50f : (isL ? -0.40f : -.22f));
   B(fore, 0, 0, -.075f, .122f, .126f, .155f, hdA);
   B(fore, 0, 0, -.148f, .130f, .132f, .036f, hdDk);
   B(fore, 0, 0, -.200f, .098f, .102f, .095f, 0xf8b684);
   if (isL) lanternProp(fore({.04f, 0, -.23f}), atan2f(m.x.y, m.x.x), 0.90f);
   if (isW) box(fore, {.05f, 0, -.24f}, {.05f, .12f, .12f}, 0xffcc48, 1);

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

 // === CHARACTER 2: KINDLY WHITE-HAIRED CLOCKMAKER GRANDPA (Brass Jeweler's Loupe + Leather Apron!) ===
 void clockMaker(M m, bool loupeUp, bool holdClock) {
  mat = 2;
  M h = m * at(0, 0, 0.76f);
  M torso = h * ry(0.06f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  int vest = 0x425438, shirt = 0xf0e8d8, apron = 0x6c4228;
  B(h, 0, 0, 0, .28f, .40f, .18f, 0x2e2a28);
  B(torso, 0, 0, .26f, .30f, .44f, .48f, vest);
  B(torso, .155f, 0, .20f, .04f, .32f, .42f, apron); // brown artisan leather apron!
  for (int s : {-1, 1}) {
   float a = holdClock && s == 1 ? -1.05f : -.26f;
   M arm = torso * at(0, s * .27f, .42f) * ry(a);
   B(arm, 0, 0, -.16f, .14f, .14f, .34f, shirt); // rolled cream sleeves!
   B(arm, 0, 0, -.36f, .105f, .105f, .105f, 0xf2b890);
   beam(h, {0, s * .12f, 0}, {0, s * .12f, -.66f}, .16f, .16f, 0x2e2a28);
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
  // Iconic Brass Clockmaker Loupe (either over right eye OR flipped warmly up on forehead!)
  float lz = loupeUp ? .12f : -.01f;
  box(face, {.245f, -.10f, lz}, {.08f, .105f, .105f}, 0xd49c36);
  box(face, {.280f, -.10f, lz}, {.025f, .072f, .072f}, 0x86c8e8, 1);
  mat = 3;
  B(face, .216f, 0, -.092f, .034f, .19f, .042f, 0xe8ecf4); // bushy white mustache!
  B(face, -.04f, 0, .20f, .44f, .48f, .14f, 0xe4e8f0);
  B(face, -.16f, 0, .02f, .15f, .44f, .28f, 0xdce0ea);
  mat = 2;
  B(face, .222f, 0, -.134f, .020f, .086f, .022f, 0xa24046);
  mat = 0;
 }

 // === 10-BEAT MASTER STORYBOARD FOR EP013 (0.00s -> 61.750s, 1482 frames) ===
 void scene() {
  gen.seed(20273);

  if (t < 6.43f) {
   // BEAT 1 (0.00..6.43s) — Hook: Twilight antique clockshop window glowing with brass clocks all showing 6:55!
   float u = sm(0.f, 6.43f, t);
   sceneMode = 1;
   clockShopStreet(false, false);
   view(mix(V(-1.75f, -0.85f, 1.85f), V(-0.45f, 0.35f, 1.78f), u),
        V(0.0f, 3.25f, 1.78f), 0.74f, 0.48f);

  } else if (t < 11.14f) {
   // BEAT 2 (6.43..11.14s) — Closer sweep across the glowing wall of 5-minutes-slow swinging pendulum clocks!
   float u = sm(6.43f, 11.14f, t);
   sceneMode = 1;
   clockShopStreet(false, false);
   view(mix(V(1.45f, 0.45f, 1.86f), V(-0.95f, 0.55f, 1.80f), u),
        V(0.0f, 3.22f, 1.76f), 0.80f, 0.44f);

  } else if (t < 16.16f) {
   // BEAT 3 (11.14..16.16s) — WARM LATE AFTERNOON! Boy runs breathlessly down the lane worried about being late!
   float u = sm(11.14f, 16.16f, t);
   sceneMode = 4;
   clockShopStreet(true, false);
   float bx = mixf(-3.15f, -0.55f, u);
   boy(at(bx, 1.25f, 0.08f) * rz(-0.12f), 0.28f, -0.75f, t * 3.6f, -0.15f, false, true);
   view(mix(V(-1.85f, -1.25f, 1.48f), V(-0.25f, -0.95f, 1.44f), u),
        V(bx + 0.35f, 1.35f, 1.18f), 0.74f, 0.48f);

  } else if (t < 23.05f) {
   // BEAT 4 (16.16..23.05s) — Boy halts in front of glowing clockshop window, sees 6:55 ("Still 5 min left!") & exhales smiling!
   float u = sm(16.16f, 23.05f, t);
   sceneMode = 4;
   clockShopStreet(true, false);
   boy(at(-0.85f, 1.65f, 0.08f) * rz(0.95f), mixf(0.22f, -0.04f, sm(18.0f, 20.5f, t)),
       mixf(-0.55f, 0.85f, sm(18.0f, 20.5f, t)), -1.f, -0.22f, false, true);
   view(mix(V(-1.55f, -0.45f, 1.54f), V(-0.35f, -0.25f, 1.56f), u),
        V(-0.15f, 2.85f, 1.58f), 0.76f, 0.46f);

  } else if (t < 29.34f) {
   // BEAT 5 (23.05..29.34s) — EVENING! Boy enters the cozy golden clockmaker's workshop holding brass lantern!
   float u = sm(23.05f, 29.34f, t);
   sceneMode = 2;
   clockShopInterior();
   clockMaker(at(0.35f, 2.08f, 0.05f) * rz(-1.57f), false, false);
   boy(at(-0.95f, mixf(0.45f, 0.95f, u), 0.05f) * rz(0.95f), 0.04f, 0.45f, u < 0.75f ? t * 1.8f : -1.f, -0.15f, true, false);
   view(mix(V(-1.45f, -1.05f, 1.56f), V(-0.35f, -0.75f, 1.52f), u),
        V(0.0f, 1.75f, 1.38f), 0.76f, 0.46f);

  } else if (t < 35.64f) {
   // BEAT 6 (29.34..35.64s) — WARM TWIST REVEAL! Kindly white-haired Clockmaker lifts his brass loupe & smiles gently!
   float u = sm(29.34f, 35.64f, t);
   sceneMode = 2;
   clockShopInterior();
   clockMaker(at(0.15f, 2.08f, 0.05f) * rz(-1.57f), true, false);
   view(mix(V(-0.75f, 0.05f, 1.54f), V(0.35f, 0.10f, 1.50f), u),
        V(0.15f, 1.88f, 1.38f), 0.84f, 0.42f);

  } else if (t < 41.83f) {
   // BEAT 7 (35.64..41.83s) — Clockmaker warmly turns a golden clock hand back 5 minutes on the workbench while Boy beams!
   float u = sm(35.64f, 41.83f, t);
   sceneMode = 2;
   clockShopInterior();
   clockMaker(at(0.48f, 2.08f, 0.05f) * rz(-1.85f), true, true);
   boy(at(-0.78f, 0.85f, 0.05f) * rz(-0.65f), 0.04f, 0.95f, -1.f, -0.18f, false, false);
   brassClock({0.0f, 1.48f, 1.18f}, 0.85f, mixf(0.f, 0.52f, sm(36.8f, 39.8f, t)), false);
   view(mix(V(-1.15f, -0.55f, 1.54f), V(0.25f, -0.45f, 1.48f), u),
        V(-0.08f, 1.55f, 1.30f), 0.76f, 0.44f);

  } else if (t < 47.61f) {
   // BEAT 8 (41.83..47.61s) — Mesmerizing golden clockwork macro: Interlocking glowing brass gears turning softly in amber light!
   float u = sm(41.83f, 47.61f, t);
   sceneMode = 2;
   clockShopInterior();
   brassGear({0.0f, 1.35f, 1.45f}, 0.55f, 0.48f, 12);
   brassGear({0.78f, 1.38f, 1.82f}, 0.36f, -0.72f, 10);
   brassGear({-0.72f, 1.38f, 1.12f}, 0.38f, -0.68f, 10);
   brassGear({0.58f, 1.42f, 0.95f}, 0.28f, 0.90f, 8);
   lightB = V(0.0f, 0.95f, 1.55f); strB = 1.65f;
   view(mix(V(-0.65f, -0.15f, 1.52f), V(0.45f, 0.05f, 1.44f), u),
        V(0.0f, 1.38f, 1.42f), 0.84f, 0.44f);

  } else if (t < 53.87f) {
   // BEAT 9 (47.61..53.87s) — Peaceful night cobblestone lane: Boy strolls calmly with lantern beaming warmly up at starry sky!
   float u = sm(47.61f, 53.87f, t);
   sceneMode = 2;
   clockShopStreet(false, true);
   float bx = mixf(-0.35f, 1.15f, u);
   boy(at(bx, 1.35f, 0.08f) * rz(-0.75f), -0.06f, 1.0f, t * 1.1f, -0.25f, true, false);
   view(mix(V(-1.15f, -0.85f, 1.46f), V(0.35f, -0.75f, 1.44f), u),
        V(bx, 1.45f, 1.24f), 0.78f, 0.46f);

  } else {
   // BEAT 10 (53.87..61.750s) — Warm pull-back: Glowing antique clockshop & Boy strolling peacefully through the starry lantern-lit lane!
   float u = sm(53.87f, 61.750f, t);
   sceneMode = 2;
   clockShopStreet(false, true);
   boy(at(mixf(1.15f, 2.05f, u), 1.35f, 0.08f) * rz(-0.85f), -0.04f, 1.0f, t * 1.0f, -0.22f, true, false);
   view(mix(V(-0.55f, -1.15f, 1.58f), V(-2.05f, -2.55f, 2.05f), u),
        mix(V(0.35f, 2.35f, 1.52f), V(0.45f, 2.65f, 1.65f), u), 0.72f, 0.54f);
  }
 }
};

int main(int c, char** v) {
#ifdef _WIN32
 _setmode(_fileno(stdout), _O_BINARY);
#endif
 int w = c > 1 ? atoi(v[1]) : 540, h = w * 16 / 9;
 bool a = c > 2 && v[2][0] == 'a';
 int N = 1482; // 61.750s @ 24fps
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
 P.render(w, h, c > 2 ? atof(v[2]) : 32.0f);
 for (int i = 0; i < w * h; i++) {
  img[i * 3] = clamp(int(P.out[i].x), 0, 255);
  img[i * 3 + 1] = clamp(int(P.out[i].y), 0, 255);
  img[i * 3 + 2] = clamp(int(P.out[i].z), 0, 255);
 }
 printf("P6\n%d %d\n255\n", w, h);
 fwrite(img.data(), 1, w * h * 3, stdout);
}
