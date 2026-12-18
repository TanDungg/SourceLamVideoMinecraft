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
V sun = V(-.45f, -.38f, .78f).unit();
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
 int sceneMode = 1;
 V lightA = {0, 0, -50.f}; float strA = 0.f;
 V lightB = {0, 0, -50.f}; float strB = 0.f;
 mt19937 gen{20280};
 int pick(initializer_list<int> a) { return *(a.begin() + gen() % a.size()); }
 int mat = 0;

 void box(M m, V p, V d, int c, int flag = 0, float k = 1) { boxes.push_back({m * M(p), d * .5f, col(c) * k, flag, mat}); }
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
   if (pass == 2 && (abs(cv.x) > 10.f + rad || abs(cv.y) > 10.f + rad)) continue;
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
   ? mix(V(80, 92, 134), V(18, 28, 66), sat(r.z * 2.2f))
   : mix(V(52, 70, 114), V(14, 22, 52), sat(r.z * 2.3f));
  if (r.z > .08f) {
   float st = tile(r.x * 46.f / max(.1f, r.z), r.y * 46.f / max(.1f, r.z));
   if (st > 0.964f) base = base + V(150, 166, 206) * ((st - 0.964f) * 20.f);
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
   return f.c * V(1.24f, 1.20f + (1 - elev) * .10f, 1.18f + (1 - elev) * .18f);
  }
  if (f.flag == 2 || f.flag == 7) return f.c;
  if (z < 18) {
   float fres = 1 - sat(fabsf(f.n.dot(r))); float edge = fres * fres * fres;
   V d = p - f.center; float u = d.dot(f.U), v = d.dot(f.Vv);
   float du = f.du - fabsf(u), dv = f.dv - fabsf(v); float fw = z / cam.f;
   float bev = min(f.mat == 0 ? .007f : .004f, .23f * min(f.du, f.dv));
   float el = 1 - sm(bev * .16f, bev + fw * .7f, min(du, dv));
   V en = (du < dv ? f.U * (u > 0 ? 1 : -1) : f.Vv * (v > 0 ? 1 : -1));
   float light = en.dot(sun); float amount = el * sat(bev / max(1e-5f, fw));
   float gx = (u + f.du), gy = (v + f.dv); float amp = 0;
   if (f.mat == 0) amp = .046f * tile(gx * 16, gy * 16);
   else if (f.mat == 1) amp = .062f * tile(gx * 58, gy * 7);
   else if (f.mat == 2 || f.mat == 4) amp = .024f * tile(gx * 64, gy * 64);
   else if (f.mat == 3) amp = .070f * tile(gx * 56, gy * 24);
   float up = sat(.5f + .5f * (u * f.U.z / (f.du + .00001f) + v * f.Vv.z / (f.dv + .00001f)));
   c = c * (1 + amp * (1 - sm(.009f, .034f, fw)) + .10f * (up - .5f) + amount * (.072f * light - .025f));
   c = c + V(30, 30, 38) * (edge * (.25f + b) + amount * (.32f + max(0.f, light) * .85f));
  }
  auto addPt = [&](V lp, float lstr, float rad) {
   if (lstr <= 0.01f) return;
   V lv = lp - p; float ld = lv.len();
   float fall = 1.f - sm(0.08f, rad, ld); fall *= fall;
   float ndl = max(0.38f, f.n.dot(lv * (1.f / max(.01f, ld))));
   c = c + V(142, 102, 42) * (fall * ndl * lstr);
  };
  addPt(lightA, strA, 4.4f);
  addPt(lightB, strB, 5.2f);
  V tint = (sceneMode == 2) ? V(.98f, .93f, .90f) : V(.82f, .86f, .98f);
  c = c * tint + V(10, 12, 20);
  float haze = 1 - expf(-max(0.f, z - 5.6f) * .020f);
  return mix(c, (sceneMode == 2 ? V(72, 68, 86) : V(54, 68, 104)), haze);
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
   c = c + bloom * 0.62f;
   float U = (x - W * .5f) / W, v = (y - H * .5f) / H;
   c = c * (1 - .20f * (U * U + v * v));
   for (int l = 0; l < 3; l++) { float& q = (&c.x)[l]; if (q > 228) q = 228 + (q - 228) * 28.f / (28.f + q - 228); }
   out[i] = c;
  }
 }

 void lanternProp(V pos, float yaw, float glowStr) {
  M lm = at(pos.x, pos.y, pos.z - 0.14f) * rz(yaw + 0.08f * sinf(t * 3.2f));
  mat = 0;
  box(lm, {0, 0, .068f}, {.115f, .115f, .028f}, 0x322b36);
  box(lm, {0, 0, -.092f}, {.150f, .150f, .030f}, 0x2a2430);
  for (int ix : {-1, 1}) for (int iy : {-1, 1}) box(lm, {ix * .062f, iy * .062f, -.022f}, {.020f, .020f, .135f}, 0x26222c);
  box(lm, {0, 0, -.022f}, {.102f, .102f, .118f}, 0xffc852, 1);
  box(lm, {0, 0, -.026f}, {.055f, .055f, .072f}, 0xfff5be, 1);
  lightA = {pos.x, pos.y, pos.z - 0.16f}; strA = glowStr;
 }

 // === HERO PROP: GLOWING HAND-FOLDED PASTEL ORIGAMI PAPER FLOWER ===
 void origamiFlower(V p, int cPetal, float sc = 1.f) {
  M fm = at(p.x, p.y, p.z) * rz(0.15f * sinf(t * 2.f + p.x * 3.f));
  box(fm, {0, 0, 0}, {.22f * sc, .22f * sc, .10f * sc}, cPetal, 1);
  box(fm, {.11f * sc, 0, .06f * sc}, {.12f * sc, .10f * sc, .14f * sc}, cPetal, 1);
  box(fm, {-.11f * sc, 0, .06f * sc}, {.12f * sc, .10f * sc, .14f * sc}, cPetal, 1);
  box(fm, {0, .11f * sc, .06f * sc}, {.10f * sc, .12f * sc, .14f * sc}, cPetal, 1);
  box(fm, {0, -.11f * sc, .06f * sc}, {.10f * sc, .12f * sc, .14f * sc}, cPetal, 1);
  box(fm, {0, 0, .05f * sc}, {.08f * sc, .08f * sc, .08f * sc}, 0xfff4b0, 1); // glowing golden center!
 }

 // === WOODEN STEPLADDER ===
 void stepLadder(V p) {
  M lm = at(p.x, p.y, p.z);
  mat = 1;
  for (int sx : {-1, 1}) {
   beam(lm, {sx * .24f, -.28f, 0}, {sx * .24f, 0, 1.08f}, .06f, .06f, 0x7c4e2e);
   beam(lm, {sx * .24f, .28f, 0}, {sx * .24f, 0, 1.08f}, .06f, .06f, 0x6b4226);
  }
  for (int k = 1; k <= 3; k++) box(lm, {0, -.28f + k * .08f, k * .32f}, {.52f, .14f, .05f}, 0x8e5c38);
  mat = 0;
 }

 // === SIGNATURE NARRATOR BOY ===
 void boy(M m, float pose, float feeling, float walk, float lookYaw, bool holdLantern, bool holdFlower = false) {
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
  B(torso, -.095f, 0, .38f, .18f, .43f, .14f, hdDk);
  B(torso, .02f, 0, .41f, .245f, .31f, .085f, 0xf0b238);
  B(torso, .03f, 0, .455f, .215f, .27f, .060f, 0xd99626);
  B(torso, .04f, .03f, .38f, .255f, .16f, .065f, 0xffc64d);
  B(torso, .01f, 0, .495f, .165f, .165f, .095f, 0xf2b484);
  for (int s : {-1, 1}) {
   M side = torso * at(0, s * .225f, .325f);
   bool isL = holdLantern && (s == -1);
   bool isF = holdFlower && (s == 1);
   float a = isF ? -2.05f : (isL ? -0.36f : (walk >= 0 ? .55f * cosf(cycle) * s : -.18f));
   M upper = side * ry(a) * rx(.14f * s);
   B(upper, 0, 0, -.085f, .128f, .128f, .215f, hdA);
   M fore = upper * at(0, 0, -.17f) * ry(isF ? -0.25f : (isL ? -0.40f : -.22f));
   B(fore, 0, 0, -.075f, .122f, .126f, .155f, hdA);
   B(fore, 0, 0, -.148f, .130f, .132f, .036f, hdDk);
   B(fore, 0, 0, -.200f, .098f, .102f, .095f, 0xf8b684);
   if (isL) lanternProp(fore({.04f, 0, -.23f}), atan2f(m.x.y, m.x.x), 0.95f);
   if (isF) origamiFlower(fore({.05f, 0, -.26f}), 0xffd84c, 1.15f);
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

 // === CHARACTER 2: ELDERLY ORIGAMI TEACHER CARRYING FLOWER BASKET ===
 void origamiTeacher(M m, bool holdBasket) {
  mat = 2;
  M h = m * at(0, 0, .70f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  B(h, 0, 0, -.28f, .32f, .44f, .54f, 0x423a4c);
  B(h, 0, 0, .24f, .32f, .46f, .50f, 0x8c3648); // warm burgundy wool coat!
  B(h, .02f, 0, .46f, .28f, .38f, .10f, 0xf2d272); // golden knit scarf!
  for (int s : {-1, 1}) {
   M arm = h * at(0, s * .26f, .36f) * ry(holdBasket ? -0.95f : -0.35f);
   B(arm, 0, 0, -.15f, .13f, .13f, .30f, 0x8c3648);
   B(arm, 0, 0, -.32f, .10f, .10f, .10f, 0xf6c298);
  }
  if (holdBasket) {
   mat = 1; box(h, {.32f, 0, .14f}, {.32f, .46f, .22f}, 0xa87640); // woven flower basket!
   origamiFlower(h({.34f, -.12f, .28f}), 0xff8cb4, 0.72f);
   origamiFlower(h({.34f, .02f, .30f}), 0xffd84c, 0.72f);
   origamiFlower(h({.34f, .14f, .28f}), 0x66ccff, 0.72f);
  }
  M face = h * at(.02f, 0, .70f);
  B(face, 0, 0, 0, .38f, .40f, .38f, 0xf6c298);
  B(face, .206f, 0, -.11f, .02f, .12f, .025f, 0xa8424a);
  for (int s : {-1, 1}) {
   B(face, .202f, s * .10f, 0, .016f, .080f, .078f, 0xfff8f2);
   B(face, .210f, s * .10f, 0, .020f, .052f, .064f, 0x261c22);
   B(face, .220f, s * .10f, -.004f, .014f, .098f, .015f, 0xd4a43c);
  }
  mat = 3;
  B(face, -.04f, 0, .18f, .42f, .46f, .14f, 0xe8ecf4);
  B(face, -.16f, 0, .24f, .22f, .22f, .20f, 0xf0f4fa);
  mat = 0;
 }

 // === CHARACTER 3: NEIGHBORHOOD SCHOOLKID TYING PAPER FLOWERS ===
 void schoolKid(M m, int coatCol, bool reachUp, int flowerCol) {
  mat = 2;
  M h = m * at(0, 0, .52f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  B(h, 0, 0, -.24f, .22f, .30f, .44f, 0x2c3648);
  B(h, 0, 0, .18f, .26f, .38f, .42f, coatCol);
  for (int s : {-1, 1}) {
   M arm = h * at(0, s * .22f, .30f) * ry(reachUp ? -2.05f : -0.45f);
   B(arm, 0, 0, -.13f, .11f, .11f, .26f, coatCol);
   B(arm, 0, 0, -.28f, .09f, .09f, .09f, 0xffc69a);
   if (reachUp && s == 1) origamiFlower(arm({.05f, 0, -.32f}), flowerCol, 0.85f);
  }
  M face = h * at(.015f, 0, .58f);
  B(face, 0, 0, 0, .36f, .38f, .36f, 0xffc69a);
  for (int s : {-1, 1}) {
   B(face, .192f, s * .09f, 0, .016f, .078f, .078f, 0xfff8f2);
   B(face, .200f, s * .09f, 0, .020f, .050f, .066f, 0x24161a);
  }
  B(face, .194f, 0, -.11f, .018f, .08f, .02f, 0x983c44);
  // Warm winter pom-pom beanie!
  B(face, -.02f, 0, .18f, .40f, .42f, .16f, coatCol);
  B(face, -.02f, 0, .30f, .14f, .14f, .12f, 0xfff6e8);
  mat = 0;
 }

 void streetLamp(float x, float y, float h) {
  M I; mat = 0;
  box(I, {x, y, h * .5f}, {.095f, .095f, h}, 0x222634);
  box(I, {x, y, h + .17f}, {.19f, .19f, .27f}, 0xffcf6e, 1);
  box(I, {x, y, h + .34f}, {.32f, .32f, .075f}, 0x252938);
 }

 // === SETTING: FROSTY WINTER VILLAGE SQUARE + GRAND GNARLED OAK TREE BLOOMING WITH ORIGAMI FLOWERS ===
 void winterSquare(int flowerCount) {
  M I; mat = 0;
  // Snow-dusted cobblestone winter square!
  for (int i = -12; i <= 12; i++) for (int j = -4; j <= 8; j++) {
   bool isSnow = ((i * 5 + j * 7) % 3 == 0) || j >= 5;
   int c = isSnow ? pick({0xc6d4e6, 0xd8e4f2}) : pick({0x465066, 0x525c72});
   box(I, {i * .74f, j * .70f, -.045f}, {.72f, .68f, .09f}, c);
  }
  // Stone circular planter bed around the ancient oak tree (x = 0.25, y = 3.25)!
  box(I, {0.25f, 3.25f, .10f}, {2.55f, 2.35f, .24f}, 0x7c8492);
  box(I, {0.25f, 3.25f, .22f}, {2.25f, 2.05f, .08f}, 0xdce8f6); // snowy planter base!

  // GRAND GNARLED OLD BARE WINTER OAK TREE (x = 0.25, y = 3.25)!
  mat = 1;
  V root(0.25f, 3.25f, 0.24f);
  box(I, root + V(0, 0, 1.05f), {.74f, .74f, 2.15f}, 0x4e3626);
  box(I, root + V(.10f, -.06f, .45f), {.95f, .88f, .75f}, 0x463022);
  // 8 Outstretched Gnarled Bare Winter Branches!
  V bTips[8] = {
   {-1.65f, 2.85f, 2.95f}, {-1.15f, 2.75f, 4.15f}, {-.35f, 3.10f, 4.75f}, {.45f, 2.95f, 4.85f},
   {1.35f, 2.85f, 4.35f}, {2.05f, 2.95f, 3.35f}, {-1.85f, 3.65f, 3.65f}, {1.85f, 3.55f, 2.55f}
  };
  V fork = root + V(0, 0, 2.05f);
  for (int k = 0; k < 8; k++) {
   beam(I, fork, bTips[k], .20f, .20f, 0x563c2a);
   V mid = mix(fork, bTips[k], 0.58f);
   beam(I, mid, mid + V((k % 2 ? .45f : -.45f), -.25f, .55f), .12f, .12f, 0x624632);
  }

  // UP TO 24 RADIANT HAND-FOLDED PASTEL ORIGAMI PAPER FLOWERS TIED TO THE BARE BRANCHES!
  const int fCols[5] = {0xff8cb4, 0xffd84c, 0x66ccff, 0xc88cff, 0xff9a70};
  mat = 0;
  for (int k = 0; k < min(24, flowerCount); k++) {
   int bi = k % 8;
   float frac = 0.42f + (k / 8) * 0.28f;
   V fp = mix(fork, bTips[bi], frac) + V(0.18f * sinf(k * 2.1f), -0.22f, 0.22f * cosf(k * 1.7f));
   origamiFlower(fp, fCols[k % 5], 1.15f);
  }
  if (flowerCount > 4) { lightB = V(0.25f, 2.65f, 3.15f); strB = 0.85f + 0.95f * min(1.f, flowerCount / 24.f); }

  // Warm streetlamps & snow-capped European cottages framing the winter square!
  streetLamp(-3.2f, 2.25f, 2.05f);
  streetLamp(3.6f, 2.25f, 2.05f);
  for (float hx : {-4.8f, 0.2f, 5.2f}) {
   M hm = at(hx, 8.2f, 0.08f);
   box(hm, {0, 0, 1.85f}, {4.0f, 3.0f, 3.7f}, 0x76747e);
   for (int k = 0; k < 6; k++) for (int s : {-1, 1}) box(hm, {s * (2.05f - .28f * k), 0, 3.70f + k * .22f}, {.42f, 3.3f, .28f}, 0xdce6f4); // snowy roofs!
   for (float wx : {-1.05f, 1.05f}) box(hm, {wx, -1.56f, 1.75f}, {.66f, .08f, .82f}, 0xffcc64, 1);
  }
  // Falling soft winter snowflakes!
  for (int k = 0; k < 24; k++) {
   float sx = -3.8f + fmodf(k * 1.43f + t * 0.16f, 7.6f);
   float sy = -0.5f + (k % 5) * 1.4f;
   float sz = fmodf(5.5f - t * 0.42f + k * 0.72f, 5.2f);
   if (sz < 0.1f) sz += 5.2f;
   box(M(), {sx + 0.12f * sinf(t * 2.f + k), sy, sz}, {.06f, .06f, .06f}, 0xf2f8ff, 1);
  }
 }

 // === 10-BEAT MASTER STORYBOARD FOR EP020 (0.00s -> 67.250s, 1614 frames) ===
 void scene() {
  gen.seed(20280);

  if (t < 6.66f) {
   // BEAT 1 (0.00..6.66s): Cold winter village square — giant bare leafless old oak tree standing lonely!
   float u = sm(0.f, 6.66f, t);
   sceneMode = 1;
   winterSquare(0);
   view(mix(V(-1.75f, -1.35f, 1.75f), V(-0.35f, -0.55f, 1.85f), u),
        V(0.25f, 3.25f, 2.45f), 0.72f, 0.52f);

  } else if (t < 13.55f) {
   // BEAT 2 (6.66..13.55s): MARVEL! Flash-forward glimpse of the bare winter oak magically bursting with 24 radiant pastel flowers!
   float u = sm(6.66f, 13.55f, t);
   sceneMode = 2;
   winterSquare(24);
   view(mix(V(1.65f, -0.65f, 2.05f), V(-1.25f, -0.45f, 2.25f), u),
        V(0.25f, 3.25f, 3.15f), 0.74f, 0.48f);

  } else if (t < 19.81f) {
   // BEAT 3 (13.55..19.81s): Midnight watch! Boy holding his glowing brass lantern waits curiously in the frosty square!
   float u = sm(13.55f, 19.81f, t);
   sceneMode = 1;
   winterSquare(0);
   boy(at(-1.85f, 1.35f, 0.05f) * rz(-0.45f), 0.06f, 0.10f, -1.f, 0.20f, true, false);
   view(mix(V(-2.45f, -0.75f, 1.48f), V(-1.25f, -0.55f, 1.44f), u),
        V(-0.65f, 2.45f, 1.45f), 0.76f, 0.48f);

  } else if (t < 26.74f) {
   // BEAT 4 (19.81..26.74s): Midnight giggles! Bundled little kids & elderly teacher tiptoe into the square toward the bare oak tree!
   float u = sm(19.81f, 26.74f, t);
   sceneMode = 1;
   winterSquare(0);
   origamiTeacher(at(mixf(3.8f, 1.45f, u), 2.15f, 0.05f) * rz(-2.45f), true);
   schoolKid(at(mixf(3.2f, 0.55f, u), 1.85f, 0.05f) * rz(2.85f), 0xd83a44, false, 0xff8cb4);
   schoolKid(at(mixf(4.2f, 1.85f, u), 1.55f, 0.05f) * rz(2.65f), 0x4298dc, false, 0x66ccff);
   view(mix(V(-1.15f, -1.05f, 1.56f), V(0.55f, -0.85f, 1.48f), u),
        V(0.85f, 2.35f, 1.35f), 0.76f, 0.48f);

  } else if (t < 33.68f) {
   // BEAT 5 (26.74..33.68s): PLOT TWIST REVEAL! Boy raises his lantern — revealing the smiling elderly teacher & kids with baskets of glowing origami flowers!
   float u = sm(26.74f, 33.68f, t);
   sceneMode = 2;
   winterSquare(8);
   stepLadder({-0.65f, 2.05f, 0.05f});
   origamiTeacher(at(1.35f, 1.95f, 0.05f) * rz(-1.95f), true);
   schoolKid(at(-0.65f, 1.92f, 0.64f) * rz(1.55f), 0xd83a44, true, 0xff8cb4);
   schoolKid(at(0.55f, 1.75f, 0.05f) * rz(-1.35f), 0x4298dc, true, 0x66ccff);
   boy(at(-1.65f, 1.25f, 0.05f) * rz(-0.65f), 0.02f, 0.95f, -1.f, 0.15f, true, false);
   view(mix(V(-1.35f, -0.95f, 1.54f), V(0.35f, -0.85f, 1.52f), u),
        V(0.15f, 2.25f, 1.48f), 0.74f, 0.46f);

  } else if (t < 39.33f) {
   // BEAT 6 (33.68..39.33s): Close-up — kids on the stepladder gently tying glowing pink, golden & blue origami flowers onto bare oak twigs!
   float u = sm(33.68f, 39.33f, t);
   sceneMode = 2;
   winterSquare(8 + int(u * 10));
   stepLadder({-0.65f, 2.05f, 0.05f});
   schoolKid(at(-0.65f, 1.92f, 0.64f) * rz(1.35f), 0xd83a44, true, 0xffd84c);
   origamiTeacher(at(1.15f, 1.95f, 0.05f) * rz(-2.15f), true);
   view(mix(V(-1.25f, -0.25f, 1.85f), V(0.35f, -0.15f, 2.05f), u),
        V(-0.25f, 2.55f, 2.25f), 0.80f, 0.44f);

  } else if (t < 46.80f) {
   // BEAT 7 (39.33..46.80s): Elderly teacher smiling softly beside the blooming tree explaining why the kids never let the old shade tree feel lonely!
   float u = sm(39.33f, 46.80f, t);
   sceneMode = 2;
   winterSquare(20);
   stepLadder({-0.65f, 2.05f, 0.05f});
   origamiTeacher(at(1.25f, 1.85f, 0.05f) * rz(-1.85f), true);
   schoolKid(at(0.35f, 1.75f, 0.05f) * rz(-1.45f), 0x4298dc, true, 0x66ccff);
   boy(at(-1.25f, 1.35f, 0.05f) * rz(-0.75f), 0.02f, 1.0f, -1.f, 0.f, true, false);
   view(mix(V(0.85f, -0.85f, 1.52f), V(-0.65f, -0.85f, 1.54f), u),
        V(0.25f, 2.25f, 1.65f), 0.76f, 0.46f);

  } else if (t < 52.58f) {
   // BEAT 8 (46.80..52.58s): Boy joins in joyfully! Holding up a bright golden origami flower beside the stepladder & kids!
   float u = sm(46.80f, 52.58f, t);
   sceneMode = 2;
   winterSquare(24);
   stepLadder({-0.35f, 2.05f, 0.05f});
   schoolKid(at(-0.35f, 1.92f, 0.64f) * rz(-1.55f), 0xd83a44, true, 0xff8cb4);
   origamiTeacher(at(1.45f, 1.85f, 0.05f) * rz(-1.85f), true);
   boy(at(-1.25f, 1.45f, 0.05f) * rz(-1.05f), -0.06f, 1.0f, -1.f, 0.f, true, true);
   view(mix(V(-1.35f, -0.65f, 1.54f), V(-0.25f, -0.75f, 1.65f), u),
        V(0.05f, 2.45f, 1.85f), 0.76f, 0.46f);

  } else if (t < 58.48f) {
   // BEAT 9 (52.58..58.48s): COVER-MATCHED BLOOMING WONDER! Boy beams holding up golden origami flower & brass lantern beneath the 24 glowing blossoms!
   float u = sm(52.58f, 58.48f, t);
   sceneMode = 2;
   winterSquare(24);
   origamiTeacher(at(1.75f, 2.15f, 0.05f) * rz(-1.95f), true);
   schoolKid(at(1.05f, 2.05f, 0.05f) * rz(-1.65f), 0x4298dc, true, 0x66ccff);
   boy(at(-1.05f, 1.35f, 0.05f) * rz(-1.15f), -0.08f, 1.0f, -1.f, -0.10f, true, true);
   view(mix(V(-0.85f, -0.85f, 1.52f), V(-0.15f, -1.15f, 1.65f), u),
        V(0.05f, 2.65f, 2.15f), 0.74f, 0.48f);

  } else {
   // BEAT 10 (58.48..67.250s): Sweeping magical winter square pull-back glowing like a spring garden under falling snow!
   float u = sm(58.48f, 67.250f, t);
   sceneMode = 2;
   winterSquare(24);
   origamiTeacher(at(1.75f, 2.15f, 0.05f) * rz(-1.95f), true);
   schoolKid(at(1.05f, 2.05f, 0.05f) * rz(-1.65f), 0x4298dc, true, 0x66ccff);
   boy(at(-1.05f, 1.35f, 0.05f) * rz(-1.15f), -0.08f, 1.0f, -1.f, -0.10f, true, true);
   view(mix(V(-0.15f, -1.15f, 1.65f), V(-0.35f, -3.55f, 2.45f), u),
        mix(V(0.05f, 2.65f, 2.15f), V(0.25f, 3.25f, 2.75f), u), 0.70f, 0.56f);
  }
 }
};

int main(int c, char** v) {
#ifdef _WIN32
 _setmode(_fileno(stdout), _O_BINARY);
#endif
 int w = c > 1 ? atoi(v[1]) : 540, h = w * 16 / 9;
 bool a = c > 2 && v[2][0] == 'a';
 int N = 1614; // 67.250s @ 24fps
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
 P.render(w, h, c > 2 ? atof(v[2]) : 55.0f);
 for (int i = 0; i < w * h; i++) {
  img[i * 3] = clamp(int(P.out[i].x), 0, 255);
  img[i * 3 + 1] = clamp(int(P.out[i].y), 0, 255);
  img[i * 3 + 2] = clamp(int(P.out[i].z), 0, 255);
 }
 printf("P6\n%d %d\n255\n", w, h);
 fwrite(img.data(), 1, w * h * 3, stdout);
}
