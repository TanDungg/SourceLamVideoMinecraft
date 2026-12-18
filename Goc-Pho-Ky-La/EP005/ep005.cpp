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

 // 1 = eerie misty blue midnight street, 2 = cozy warm amber reveal (inside & outside!)
 int sceneMode = 1;
 V lightA = {0, 0, -50.f}; float strA = 0.f; // Boy's brass lantern
 V lightB = {0, 0, -50.f}; float strB = 0.f; // Bus warm interior dome light!

 mt19937 gen{20265};
 int pick(initializer_list<int> a) { return *(a.begin() + gen() % a.size()); }
 int mat = 0;

 void box(M m, V p, V d, int c, int flag = 0, float k = 1) {
  boxes.push_back({m * M(p), d * .5f, col(c) * k, flag, mat});
 }
 void beam(M b, V p, V q, float w, float h, int c) {
  V a = (q - p).unit(), n = (abs(a.z) > .96f ? X : Z).cross(a).unit();
  box(b * M((p + q) * .5f, a, n, a.cross(n)), {}, V((q - p).len() + .006f, w, h), c);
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
   ? mix(V(88, 96, 140), V(18, 28, 66), sat(r.z * 2.2f))
   : mix(V(58, 76, 118), V(12, 22, 54), sat(r.z * 2.3f));
  if (r.z > .08f) {
   float st = tile(r.x * 46.f / max(.1f, r.z), r.y * 46.f / max(.1f, r.z));
   if (st > 0.966f) base = base + V(132, 144, 182) * ((st - 0.966f) * 20.f);
  }
  return base;
 }

 V lit(const Face& f, V p, V r, float z, float ao = 1) {
  float a = f.n.dot(sun);
  float b = a > 0 ? a * shadow(p, a) : 0;
  float top = f.n.z, side = f.n.x;
  V amb = V(.76f, .82f, .96f) + V(.10f, .11f, .13f) * top + V(.05f, .04f, .04f) * side;
  V c = f.c * (amb * ao + V(.32f, .29f, .28f) * b);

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

  auto addPt = [&](V lp, float lstr, float rad) {
   if (lstr <= 0.01f) return;
   V lv = lp - p;
   float ld = lv.len();
   float fall = 1.f - sm(0.08f, rad, ld);
   fall *= fall;
   float ndl = max(0.28f, f.n.dot(lv * (1.f / max(.01f, ld))));
   c = c + V(124, 78, 24) * (fall * ndl * lstr);
  };
  addPt(lightA, strA, 3.0f);
  addPt(lightB, strB, 4.4f);

  if (sceneMode == 1) {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 0.98f : 0.76f;
   c = c * V(.68f, .78f, .98f) * chBoost + V(6, 12, 26);
  } else {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 1.06f : 0.84f;
   c = c * V(.84f, .86f, .94f) * chBoost + V(10, 11, 20);
  }
  if (p.z < .03f && f.mat == 0) {
   float sheen = powf(sat(0.55f + 0.45f * cosf(p.x * 1.35f)), 3.2f);
   c = c + (sceneMode == 2 ? V(54, 36, 16) : V(38, 42, 62)) * sheen;
  }

  float fogRate = (sceneMode == 1) ? 0.032f : 0.022f;
  float haze = 1.f - expf(-max(0.f, z - 3.6f) * fogRate);
  V fogCol = (sceneMode == 2) ? V(82, 90, 128) : V(66, 84, 124);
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
  faces.reserve(98000); boxes.reserve(25000);
  lightA = {0, 0, -50.f}; strA = 0.f;
  lightB = {0, 0, -50.f}; strB = 0.f;
  scene();
  draw(2);
  draw(0);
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

  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
   int i = y * W + x; V c = row[i]; float d = pix[i].d;
   float a = sat((fabsf(1 - focus * d) - .30f) * 1.02f) * ap * W * .0016f;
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
   float fx = (x + .5f) / 8.f - .5f, fy = (y + .5f) / 8.f - .5f;
   int x0 = clamp(int(floorf(fx)), 0, bw - 1), x1 = min(bw - 1, x0 + 1);
   int y0 = clamp(int(floorf(fy)), 0, bh - 1), y1 = min(bh - 1, y0 + 1);
   float tx = sat(fx - x0), ty = sat(fy - y0);
   V b0 = mix(glowA[y0 * bw + x0], glowA[y0 * bw + x1], tx);
   V b1 = mix(glowA[y1 * bw + x0], glowA[y1 * bw + x1], tx);
   V bloom = mix(b0, b1, ty);
   c = c + bloom * 0.54f;

   float U = (x - W * .5f) / W, v = (y - H * .5f) / H;
   c = c * (1 - .22f * (U * U + v * v));
   float warmGlow = (sceneMode == 2 ? 0.16f : 0.f) * sat(.95f - v * 1.3f - U * U * 2.0f);
   c = c * V(1 + warmGlow * .20f, 1 + warmGlow * .10f, 1 - warmGlow * .10f) + V(18, 9, 2) * warmGlow;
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
  for (int ix : {-1, 1}) for (int iy : {-1, 1})
   box(lm, {ix * .062f, iy * .062f, -.022f}, {.020f, .020f, .135f}, 0x26222c);
  box(lm, {0, 0, -.022f}, {.102f, .102f, .118f}, 0xffc852, 1);
  box(lm, {0, 0, -.026f}, {.055f, .055f, .072f}, 0xfff5be, 1);
  lightA = {pos.x, pos.y, pos.z - 0.16f}; strA = glowStr;
 }

 void streetLamp(float x, float y, float h) {
  M I; mat = 0;
  box(I, {x, y, h * .5f}, {.095f, .095f, h}, 0x222634);
  box(I, {x, y, .18f}, {.22f, .22f, .36f}, 0x1b1e2c);
  box(I, {x, y, h}, {.24f, .24f, .07f}, 0x1f2330);
  box(I, {x, y, h + .17f}, {.19f, .19f, .27f}, 0xffcf6e, 1);
  box(I, {x, y, h + .17f}, {.10f, .10f, .16f}, 0xfff5c4, 1);
  for (int i : {-1, 1}) for (int j : {-1, 1})
   box(I, {x + i * .10f, y + j * .10f, h + .17f}, {.024f, .024f, .28f}, 0x1f2330);
  box(I, {x, y, h + .34f}, {.32f, .32f, .075f}, 0x252938);
 }

 // === CLASSIC GREEN BUS STOP SIGN + WOODEN BENCH (Matches EP005 Thumbnail!) ===
 void busStopSign(V p) {
  M bs = at(p.x, p.y, p.z);
  mat = 0;
  box(bs, {0, 0, .14f}, {.30f, .30f, .28f}, 0x224c48);
  box(bs, {0, 0, 1.15f}, {.09f, .09f, 2.02f}, 0x2a5c56);
  // Circular-styled vintage green-cream sign plaque at z = 2.25
  box(bs, {0, 0, 2.28f}, {.56f, .08f, .56f}, 0x24524c);
  box(bs, {0, -.045f, 2.28f}, {.44f, .03f, .44f}, 0xf2ebd8, 1);
  // Mini turquoise bus icon inside plaque
  box(bs, {0, -.068f, 2.28f}, {.26f, .02f, .14f}, 0x285a54);
  for (int s : {-1, 1}) box(bs, {s * .08f, -.068f, 2.20f}, {.05f, .02f, .05f}, 0x1e3634);
  // Wooden waiting bench beside pole
  mat = 1;
  box(bs, {-1.15f, .25f, .46f}, {1.25f, .42f, .08f}, 0x6c422c);
  box(bs, {-1.15f, .44f, .78f}, {1.25f, .08f, .38f}, 0x5c3624);
  for (int s : {-1, 1}) box(bs, {-1.15f + s * .52f, .25f, .23f}, {.10f, .36f, .46f}, 0x262a34);
  mat = 0;
 }

 // === HERO VEHICLE: RETRO TURQUOISE-CREAM MIDNIGHT BUS ("00") WITH OPEN WINDSHIELD, FOLDING DOORS, WHEEL SWIRL & INTERIOR ===
 // Bus center at (bx, by, 0.0), facing +X (front bumper at +2.60, rear at -2.50, doorway on right y = -1.04 facing camera!)
 void retroBus(V pos, float doorOpen, float wheelTurn, float wheelSpin, float eerieSwirl, bool showTinyDriver, float driverSmile, float driverTurn, bool showSideRightWall = true) {
  float vib = 0.006f * sinf(t * 28.f);
  M bm = at(pos.x, pos.y, pos.z + vib);
  int turqA = 0x2e8582, turqB = 0x3ba09c, turqDk = 0x1e5c5a;
  int creamA = 0xede6d2, creamB = 0xd8d0ba, chrome = 0xc8ccd6;
  mat = 0;

  // Floor chassis (z = 0.44..0.56) & front/rear chrome bumpers
  box(bm, {0.f, 0.f, .50f}, {5.10f, 2.08f, .14f}, 0x2e323c);
  box(bm, {2.64f, 0.f, .54f}, {.16f, 2.16f, .16f}, chrome);
  box(bm, {-2.60f, 0.f, .54f}, {.16f, 2.16f, .16f}, chrome);

  // 4 Smooth Octagonal-Voxel Retro Bus Wheels (looks 100% ROUND at every spin angle!)
  for (float wx : {-1.55f, 1.55f}) for (int sy : {-1, 1}) {
   M wm = bm * at(wx, sy * 0.96f, 0.38f) * ry(wheelSpin);
   box(wm, {0, 0, 0}, {.64f, .24f, .64f}, 0x1a1c22);
   box(wm * ry(pi * 0.25f), {0, 0, 0}, {.64f, .23f, .64f}, 0x1a1c22); // octagonal round tire!
   box(wm, {0, sy * .12f, 0}, {.38f, .05f, .38f}, 0x9aa4a0);
   box(wm * ry(pi * 0.25f), {0, sy * .12f, 0}, {.38f, .04f, .38f}, 0x9aa4a0);
   box(wm, {0, sy * .15f, 0}, {.18f, .04f, .18f}, chrome);
   box(wm, {0, sy * .14f, 0}, {.34f, .04f, .06f}, 0x264c4a);
  }

  // Lower turquoise body skirts (z = 0.56..1.38)
  box(bm, {2.52f, 0.f, .96f}, {.14f, 2.06f, .84f}, turqA);  // Front nose panel!
  box(bm, {2.58f, 0.f, 1.02f}, {.06f, 1.48f, .16f}, chrome); // Retro V-trim grille bar
  for (int sy : {-1, 1}) {
   box(bm, {2.60f, sy * .68f, .88f}, {.08f, .28f, .28f}, 0xfff0b2, 1); // Bright glowing round-voxel headlights!
   box(bm, {2.62f, sy * .68f, .88f}, {.06f, .16f, .16f}, 0xffffff, 1);
  }
  box(bm, {-2.52f, 0.f, 1.48f}, {.14f, 2.06f, 1.88f}, turqDk); // Rear solid back wall
  box(bm, {0.f, 1.01f, .96f}, {5.04f, .10f, .84f}, turqA);     // Left lower body (+Y)
  if (showSideRightWall) {
   // Right lower body (-Y) with WIDE OPEN ENTRY DOORWAY cutout at x = +1.35..+2.35!
   box(bm, {-.58f, -1.01f, .96f}, {3.86f, .10f, .84f}, turqB);
   box(bm, {2.46f, -1.01f, .96f}, {.22f, .10f, .84f}, turqB);
   // Illuminated entry steps!
   box(bm, {1.85f, -.92f, .34f}, {.92f, .32f, .08f}, 0x62666e);
   box(bm, {1.85f, -.72f, .46f}, {.92f, .30f, .08f}, 0x72767e);
  }

  // Upper Cream Window Pillars (open transparent glass cutouts so interior & empty seat shine cleanly!)
  for (float px : {-2.48f, -1.42f, -0.36f, 0.70f, 1.36f, 2.48f}) {
   box(bm, {px, 1.01f, 1.88f}, {.13f, .10f, 1.02f}, creamA);
   if (showSideRightWall) box(bm, {px, -1.01f, 1.88f}, {.13f, .10f, 1.02f}, creamA);
  }
  // Thin front center windshield pillar (matches Thumbnail's split retro windshield!)
  box(bm, {2.52f, 0.f, 1.88f}, {.10f, .09f, 1.00f}, creamB);
  box(bm, {2.52f, 0.f, 1.38f}, {.14f, 2.08f, .08f}, creamA); // dash windowsill

  // SOLID WARM CREAM STEPPED RETRO BUS ROOF (z = 2.38..2.68) — guarantees NO sky leaks inside cabin!
  box(bm, {0.f, 0.f, 2.42f}, {5.16f, 2.12f, .14f}, creamA);
  box(bm, {0.f, 0.f, 2.55f}, {4.92f, 1.88f, .14f}, creamB);
  box(bm, {0.f, 0.f, 2.66f}, {4.55f, 1.48f, .10f}, creamA);

  // Iconic glowing "00" front destination sign above windshield!
  box(bm, {2.55f, 0.f, 2.46f}, {.12f, 1.04f, .24f}, 0x262830);
  box(bm, {2.61f, 0.f, 2.46f}, {.04f, .88f, .16f}, 0xfff0c2, 1);
  // Crisp pixel "00" digits on glowing sign
  for (float dy : {-.14f, .14f}) {
   box(bm, {2.635f, dy, 2.51f}, {.02f, .11f, .024f}, 0x242022);
   box(bm, {2.635f, dy, 2.41f}, {.02f, .11f, .024f}, 0x242022);
   for (int s : {-1, 1}) box(bm, {2.635f, dy + s * .045f, 2.46f}, {.02f, .024f, .11f}, 0x242022);
  }

  // Interior Warm Ceiling Bulbs (sets lightB!)
  for (float lx : {-1.1f, 0.6f, 1.85f})
   box(bm, {lx, 0.f, 2.32f}, {.26f, .26f, .07f}, 0xffe084, 1);
  lightB = bm({1.55f, 0.f, 2.12f});
  strB = 1.38f;

  // Animated Folding Front Entry Doors (x = 1.38..2.34, y = -1.03)
  if (showSideRightWall) {
   M d1 = bm * at(1.38f, -1.03f, 0.56f) * rz(-doorOpen * 1.55f);
   box(d1, {.22f, 0, .42f}, {.44f, .07f, .84f}, turqA);
   box(d1, {.05f, 0, 1.30f}, {.08f, .07f, .96f}, creamA);
   box(d1, {.40f, 0, 1.30f}, {.08f, .07f, .96f}, creamA);
   box(d1, {.22f, 0, 1.74f}, {.44f, .07f, .09f}, creamA);

   M d2 = bm * at(2.36f, -1.03f, 0.56f) * rz(doorOpen * 1.55f);
   box(d2, {-.22f, 0, .42f}, {.44f, .07f, .84f}, turqA);
   box(d2, {-.05f, 0, 1.30f}, {.08f, .07f, .96f}, creamA);
   box(d2, {-.40f, 0, 1.30f}, {.08f, .07f, .96f}, creamA);
   box(d2, {-.22f, 0, 1.74f}, {.44f, .07f, .09f}, creamA);
  }

  // === INTERIOR PASSENGER SEATS (Warm vintage leather-brown & cream piping!) ===
  mat = 1;
  for (float sx : {-1.85f, -0.85f, 0.15f}) {
   for (int sy : {-1, 1}) {
    box(bm, {sx, sy * .62f, .78f}, {.52f, .64f, .16f}, 0x8e4c2e); // seat cushion
    box(bm, {sx - .22f, sy * .62f, 1.12f}, {.14f, .64f, .58f}, 0x7c4026); // backrest
   }
  }

  // === DRIVER'S COCKPIT (x = 1.75..2.45, y = +0.44): DASHBOARD, TALL STEERING WHEEL, EMPTY-LOOKING SEAT + CUSHION STACK! ===
  mat = 0;
  box(bm, {2.32f, .44f, 1.16f}, {.34f, .88f, .38f}, 0x323844); // dashboard
  box(bm, {2.18f, .44f, 1.24f}, {.08f, .44f, .14f}, 0xffe49c, 1); // glowing speedometer gauges!
  // Driver seat frame (low vintage backrest so tiny driver + 3 colorful cushions are NEVER blocked!)
  box(bm, {1.62f, .44f, .74f}, {.46f, .50f, .14f}, 0x6e3a24);
  box(bm, {1.40f, .44f, .94f}, {.10f, .48f, .34f}, 0x62321e);

  // Stack of 3 cozy colorful cushions on the driver seat (the secret of the tiny retired bus driver!)
  if (showTinyDriver) {
   box(bm, {1.66f, .44f, .85f}, {.42f, .46f, .11f}, 0xb83834); // crimson cushion
   box(bm, {1.66f, .44f, .96f}, {.40f, .44f, .11f}, 0xe6a838); // mustard-gold cushion
   box(bm, {1.66f, .44f, 1.06f}, {.38f, .42f, .10f}, 0x2c7a78); // teal plaid cushion
  }

  // Tilted Steering Column & Large Retro Steering Wheel (turning smoothly!)
  beam(bm, {2.30f, .44f, .78f}, {2.02f, .44f, 1.38f}, .07f, .07f, 0x242832);
  M sw = bm * at(2.00f, .44f, 1.40f) * ry(-0.48f) * rx(wheelTurn);
  for (int k = 0; k < 12; k++) {
   float ang = k * (tau / 12.f);
   box(sw * rx(ang), {0, cosf(0.f) * 0.f, .24f}, {.045f, .13f, .048f}, 0x1e2028);
  }
  box(sw, {0, 0, 0}, {.05f, .46f, .05f}, 0x2b303c);
  box(sw, {0, 0, 0}, {.05f, .05f, .46f}, 0x2b303c);
  box(sw, {0, 0, 0}, {.07f, .11f, .11f}, 0xdca846); // brass horn button!

  // Eerie golden magic swirl around the "driverless" steering wheel during mystery beats!
  if (eerieSwirl > 0.05f) {
   for (int k = 0; k < 14; k++) {
    float ang = k * (tau / 14.f) + t * 3.8f;
    float rsw = 0.28f + 0.04f * sinf(t * 6.f + k);
    V sp = sw({0.03f, cosf(ang) * rsw, sinf(ang) * rsw});
    box(at(sp.x, sp.y, sp.z) * rz(t + k), {}, {.038f * eerieSwirl, .038f * eerieSwirl, .038f * eerieSwirl}, (k % 2 ? 0xfff2a8 : 0xffbe3b), 1);
   }
  }

  // === CHARACTER 2: SUPER CUTE TINY RETIRED GRANDPA BUS DRIVER (Sitting low on his 3 cushions below the wheel rim!) ===
  if (showTinyDriver) {
   M dm = bm * at(1.66f, 0.44f, 1.10f) * rz(driverTurn);
   mat = 2;
   auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
   // Petite hunched torso (intentionally short & adorable so standing outside he hides below the wheel rim!)
   int uniA = 0x244268, uniB = 0x305482, shirt = 0xece8dc;
   B(dm, 0, 0, .14f, .22f, .32f, .28f, uniA);
   B(dm, .03f, 0, .16f, .21f, .24f, .24f, shirt);
   B(dm, .04f, 0, .14f, .22f, .28f, .22f, uniB); // uniform vest
   B(dm, .13f, 0, .25f, .03f, .09f, .045f, 0xb83834); // cute red bowtie!
   B(dm, .13f, -.08f, .19f, .03f, .06f, .05f, 0xf2c248); // shiny gold driver badge!
   // Little reaching arms holding wheel / waving!
   for (int s : {-1, 1}) {
    M arm = dm * at(.04f, s * .18f, .22f) * ry(-1.15f);
    B(arm, 0, 0, -.12f, .095f, .095f, .24f, shirt);
    B(arm, 0, 0, -.25f, .085f, .085f, .085f, 0xf4bc92);
   }
   // Adorable warm smiling Micro-Voxel grandpa head (z_top ≈ 1.72 — right behind the wheel!)
   M face = dm * at(.04f, 0, .42f) * ry(0.08f + 0.03f * sinf(t * 2.5f));
   B(face, 0, 0, 0, .32f, .34f, .32f, 0xf6c096);
   B(face, .175f, 0, -.035f, .044f, .040f, .040f, 0xeba074);
   for (int s : {-1, 1}) {
    float y = s * .082f;
    B(face, .168f, s * .115f, -.062f, .016f, .060f, .028f, 0xf69882);
    B(face, .170f, y, -.005f, .014f, .066f, .064f, 0xfff8f2);
    B(face, .176f, y, -.006f, .018f, .044f, .056f, 0x2a1e1e);
    B(face, .185f, y - .010f, .008f, .010f, .018f, .020f, 0xffffff);
    B(face, .176f, y, .050f, .022f, .072f, .022f, 0xe8ecf4); // snowy eyebrows
    // Round brass spectacles!
    B(face, .186f, y, -.006f, .012f, .088f, .014f, 0xd8a83c);
    B(face, .186f, y, -.044f, .012f, .088f, .014f, 0xd8a83c);
   }
   mat = 3;
   B(face, .174f, 0, -.072f, .030f, .155f, .032f, 0xeef2f8); // bushy snowy mustache!
   B(face, -.13f, 0, .01f, .12f, .36f, .22f, 0xe0e4ee);
   mat = 2;
   B(face, .176f, 0, -.108f, .018f, .076f, .020f, 0xa44248); // huge warm grandfather smile!
   for (int s : {-1, 1}) B(face, .178f, s * .042f, -.096f * (0.8f + 0.2f * driverSmile), .016f, .020f, .016f, 0xa44248);
   // Iconic Navy Vintage Bus Driver Cap with shiny gold cap badge!
   B(face, 0.f, 0, .175f, .38f, .40f, .11f, 0x1b304e);
   B(face, .15f, 0, .125f, .20f, .34f, .038f, 0x101824); // glossy black visor!
   box(face, {.195f, 0, .185f}, {.025f, .085f, .055f}, 0xffcc48, 1); // gold cap badge!
   mat = 0;
  }
 }

 // === SETTING: MISTY MIDNIGHT COBBLESTONE STREET + 12:00 CLOCK TOWER ===
 void midnightStreet(float scrollX, bool cozyLit) {
  M I; mat = 0;
  float sx = fmodf(scrollX, 3.85f);
  for (int i = -16; i <= 18; i++) {
   for (int j = -4; j <= 4; j++) {
    float cx = i * 0.64f - fmodf(scrollX, 1.28f) + (j % 2 ? 0.30f : 0.f);
    float cy = j * 0.54f;
    int c = pick({0x444d62, 0x4e586e, 0x3c4456, 0x555f76});
    box(I, {cx, cy, -.045f}, {0.61f, 0.51f, 0.09f}, c);
   }
  }
  for (int si : {-1, 1}) {
   for (int i = -15; i <= 15; i++) {
    float px = i * 1.0f - fmodf(scrollX, 5.0f);
    box(I, {px, si * 3.45f, .04f}, {0.98f, 2.2f, .08f}, pick({0x626a7c, 0x6c7588}));
    if (i == -5 || i == 5 || i == 10 || i == -10)
     streetLamp(px, si * 3.15f, 1.92f);
   }
   for (int j = -4; j <= 4; j++) {
    float hx = j * 3.85f - sx, hy = si * 5.65f;
    M hm = at(hx, hy, 0.08f) * rz(si > 0 ? 0.f : pi);
    int wall = pick({0x8a7e78, 0x7c7474, 0x847a75});
    int roof = pick({0x384258, 0x483844, 0x323c52});
    int trim = 0x3a2c2a;
    box(hm, {0, 0, 1.80f}, {3.55f, 3.0f, 3.6f}, wall);
    for (int k = 0; k < 7; k++) {
     box(hm, {0, 0, 3.60f + k * .22f}, {3.65f - k * .46f, 3.05f, .23f}, wall);
     for (int s : {-1, 1}) box(hm, {s * (1.85f - .24f * k), 0, 3.57f + k * .22f}, {.38f, 3.35f, .26f}, roof);
    }
    for (float bx : {-1.72f, -.58f, .58f, 1.72f}) box(hm, {bx, -1.52f, 1.80f}, {.11f, .12f, 3.6f}, trim);
    for (float bz : {.22f, 1.80f, 3.46f}) box(hm, {0, -1.52f, bz}, {3.6f, .13f, .11f}, trim);
    for (float wx : {-1.12f, 0.f, 1.12f}) for (float wz : {.98f, 2.58f}) {
     box(hm, {wx, -1.56f, wz}, {.76f, .14f, .92f}, trim);
     if (wx == 0.f && wz < 1.5f) {
      box(hm, {0, -1.57f, .70f}, {.82f, .14f, 1.40f}, 0x4a3026);
      continue;
     }
     bool litWin = cozyLit || ((j + int(wz)) % 3 == 0);
     box(hm, {wx, -1.64f, wz}, {.60f, .06f, .76f}, litWin ? 0xffbf58 : 0x262e42, litWin ? 1 : 0);
    }
   }
  }
  // Towering Gothic 12:00 Midnight Clock Tower rising cleanly above houses!
  {
   M ct = at(-1.6f, 11.4f, 0.f) * rz(pi * 0.5f);
   box(ct, {0, 0, 5.2f}, {3.2f, 3.2f, 10.4f}, 0x525c74);
   box(ct, {0, 0, 10.8f}, {3.5f, 3.5f, 1.0f}, 0x424b62);
   for (int k = 0; k < 6; k++)
    box(ct, {0, 0, 11.4f + k * .48f}, {3.0f - k * .46f, 3.0f - k * .46f, .50f}, 0x2e374e);
   box(ct, {-1.64f, 0, 9.4f}, {.10f, 1.78f, 1.78f}, 0xffe6a0, 1);
   box(ct, {-1.68f, 0, 10.30f}, {.08f, 1.92f, .10f}, 0x2a2434);
   box(ct, {-1.68f, 0, 8.50f}, {.08f, 1.92f, .10f}, 0x2a2434);
   for (int s : {-1, 1}) box(ct, {-1.68f, s * .92f, 9.4f}, {.08f, .10f, 1.92f}, 0x2a2434);
   M dial = ct * at(-1.72f, 0.f, 9.4f);
   // BOTH hands straight up at 12:00 midnight!
   box(dial, {0, 0, 0.38f}, {.07f, .10f, 0.76f}, 0x1e1a28);
   box(dial, {-.02f, 0, 0}, {.08f, .16f, .16f}, 0x1e1a28);
  }
 }

 // === SIGNATURE MICRO-VOXEL BOY (Dark teal hoodie, mustard scarf, red sneakers, brass lantern!) ===
 void boy(M m, float pose, float feeling, float armLift, float walk, float lookYaw, bool holdLantern, bool sit = false) {
  mat = 2;
  float cycle = walk * tau;
  float bob = walk < 0 ? 0.f : .024f * abs(cosf(cycle));
  M h = m * at(0, 0, sit ? 0.34f : (.58f + bob));
  M torso = h * ry(pose * .38f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };

  int hdA = 0x1e6f6e, hdB = 0x248280, hdDk = 0x155252;
  int scA = 0xf0b238, scB = 0xd99626;
  B(h, 0, 0, 0, .24f, .33f, .16f, 0x26344d);
  B(torso, 0, 0, .21f, .25f, .36f, .37f, hdA);
  B(torso, 0, 0, .23f, .262f, .34f, .31f, hdB);
  B(torso, 0, 0, .05f, .27f, .38f, .075f, hdDk);
  B(torso, .130f, 0, .23f, .020f, .055f, .32f, 0x3b3532);
  B(torso, -.095f, 0, .38f, .18f, .43f, .14f, hdDk);
  B(torso, .02f, 0, .41f, .245f, .31f, .085f, scA);
  B(torso, .03f, 0, .455f, .215f, .27f, .060f, scB);
  B(torso, .04f, .03f, .38f, .255f, .16f, .065f, 0xffc64d);
  B(torso, .01f, 0, .495f, .165f, .165f, .095f, 0xf2b484);

  for (int s : {-1, 1}) {
   M side = torso * at(0, s * .225f, .325f);
   bool isLanternArm = holdLantern && (s == -1);
   float a = isLanternArm ? -0.36f : (walk >= 0 ? .55f * cosf(cycle) * s : (-.15f - armLift * 1.10f));
   M upper = side * ry(a) * rx(.14f * s);
   B(upper, 0, 0, -.085f, .128f, .128f, .215f, hdA);
   M fore = upper * at(0, 0, -.17f) * ry(isLanternArm ? -0.40f : (-.22f - armLift * .45f));
   B(fore, 0, 0, -.075f, .122f, .126f, .155f, hdA);
   B(fore, 0, 0, -.148f, .130f, .132f, .036f, hdDk);
   B(fore, 0, 0, -.200f, .098f, .102f, .095f, 0xf8b684);
   if (isLanternArm) lanternProp(fore({.04f, 0, -.23f}), atan2f(m.x.y, m.x.x), 0.90f);

   if (sit) {
    V knee(.28f, s * .10f, .02f);
    V ankle(.28f, s * .10f, -.28f);
    beam(h, {0, s * .10f, 0}, knee, .14f, .14f, 0x283854);
    beam(h, knee, ankle, .12f, .12f, 0x23314a);
    B(h * at(.30f, s * .10f, -.30f), .02f, 0, .03f, .20f, .12f, .08f, 0xb83834);
   } else {
    float ph = walk >= 0 ? fmod(cycle + (s == 1 ? pi : 0), tau) : 0.f;
    float fz = walk >= 0 ? .075f * max(0.f, sinf(ph)) : 0.f;
    float fx = walk >= 0 ? (ph < pi ? -.17f * cosf(ph) : .17f - .34f * (ph - pi) / pi) : 0.f;
    V ankle(fx, s * .098f, .11f + fz - .58f - bob);
    V knee = ankle * .5f + V(.032f + fz, .03f * s, .01f);
    beam(h, {0, s * .098f, 0}, knee, .142f, .142f, 0x283854);
    beam(h, knee, ankle, .118f, .118f, 0x23314a);
    M foot = m * at(fx, s * .098f, fz);
    B(foot, .022f, 0, .058f, .21f, .125f, .078f, 0xb83834);
    B(foot, .022f, 0, .016f, .225f, .135f, .032f, 0xf4f0e8);
   }
  }

  M face = torso * at(.015f, 0, .685f) * ry(pose * .42f + .018f * sinf(t * 2.8f)) * rz(lookYaw + .022f * sinf(t * 2.3f));
  B(face, 0, 0, .01f, .39f, .42f, .40f, 0xffc394);
  B(face, .01f, 0, -.01f, .43f, .38f, .34f, 0xffc698);
  B(face, 0, 0, -.02f, .36f, .46f, .34f, 0xfdb98a);
  B(face, .04f, 0, -.185f, .31f, .34f, .075f, 0xf8b482);
  B(face, .225f, 0, -.058f, .048f, .044f, .044f, 0xf4a678);
  for (int s : {-1, 1}) {
   B(face, .01f, s * .238f, -.045f, .078f, .052f, .095f, 0xf4a87a);
   B(face, .212f, s * .148f, -.092f, .018f, .078f, .034f, 0xfc9880);
   float y = s * .104f;
   float wide = feeling < -0.5f ? 0.016f : 0.f;
   B(face, .216f, y, -.016f, .016f, .092f + wide, .096f + wide, 0xfff8f0);
   B(face, .224f, y - s * .006f, -.018f, .020f, .060f, .082f, 0x24161a);
   B(face, .236f, y - .016f, .006f, .012f, .024f, .026f, 0xffffff);
   B(face, .220f, y, .036f + wide * 0.5f, .024f, .098f, .016f, 0x24161a);
   box(face * at(.222f, y, .074f) * rx(.24f * min(0.f, feeling) * s), {}, {.024f, .076f, .022f}, 0x2a222c);
  }
  if (feeling < -0.45f) {
   B(face, .212f, 0, -.136f, .022f, .062f, .044f, 0x5c242c);
  } else {
   B(face, .214f, 0, -.136f, .018f, .068f, .015f, 0x7c343c);
   for (int s : {-1, 1}) B(face, .216f, s * .040f, -.130f + feeling * .016f, .016f, .020f, .016f, 0x7c343c);
  }
  mat = 3;
  int h1 = 0x1d202e, h2 = 0x272b3d, h3 = 0x32374c;
  B(face, -.045f, 0, .185f, .44f, .49f, .16f, h1);
  B(face, -.030f, 0, .265f, .36f, .42f, .095f, h2);
  B(face, -.185f, 0, -.01f, .13f, .47f, .33f, h1);
  const float bangLen[9] = {.11f, .15f, .09f, .16f, .21f, .14f, .11f, .16f, .10f};
  for (int i = 0; i < 9; i++) {
   float yy = (i - 4) * .054f, le = bangLen[i];
   B(face, .185f + (i == 4 ? .025f : 0.f), yy, .215f - le * .42f, .095f, .056f, le, (i % 3 == 0 ? h3 : (i % 2 ? h2 : h1)));
  }
  for (int s : {-1, 1}) {
   B(face, .04f, s * .245f, .09f, .16f, .065f, .19f, h2);
   B(face, -.07f, s * .255f, .02f, .18f, .062f, .24f, h1);
  }
  mat = 0;
 }

 void citizen(M m, float walk, int coatCol, int hairCol) {
  mat = 2;
  float cy = walk * tau;
  float bob = walk >= 0 ? .024f * abs(cosf(cy)) : 0.f;
  M h = m * at(0, 0, .74f + bob);
  M torso = h * ry(0.14f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  B(h, 0, 0, 0, .26f, .36f, .16f, 0x262c3d);
  B(torso, 0, 0, .24f, .28f, .40f, .48f, coatCol);
  for (int s : {-1, 1}) {
   M arm = torso * at(0, s * .25f, .38f) * ry(.65f * cosf(cy) * s);
   B(arm, 0, 0, -.16f, .13f, .13f, .34f, coatCol);
   float ph = fmod(cy + (s == 1 ? pi : 0), tau);
   float fx = ph < pi ? -.19f * cosf(ph) : .19f - .38f * (ph - pi) / pi;
   beam(h, {0, s * .11f, 0}, {fx, s * .11f, .10f - .74f - bob}, .14f, .14f, 0x262c3d);
  }
  M face = torso * at(.02f, 0, .68f);
  B(face, 0, 0, 0, .38f, .40f, .38f, 0xf4bc90);
  for (int s : {-1, 1}) {
   B(face, .195f, s * .096f, -.01f, .016f, .08f, .08f, 0xfff8f0);
   B(face, .202f, s * .096f, -.01f, .018f, .052f, .068f, 0x20181c);
  }
  B(face, .198f, 0, -.12f, .02f, .055f, .036f, 0x5c262c);
  mat = 3;
  B(face, -.04f, 0, .17f, .42f, .44f, .15f, hairCol);
  mat = 0;
 }

 // === 10-BEAT MASTER STORYBOARD FOR EP005 (0.00s -> 62.458s, 1499 frames) ===
 void scene() {
  gen.seed(20265);

  if (t < 6.85f) {
   // BEAT 1 (L01: 0.00..6.85s) — Hook: Vintage "00" bus glides up to stop at 12:00 -> front windshield shows EMPTY driver's seat!
   float u = sm(0.f, 6.85f, t);
   float arrive = sm(0.f, 2.3f, t);
   sceneMode = 1;
   midnightStreet(0.f, false);
   busStopSign(V(2.55f, -2.55f, 0.08f));
   float bx = mixf(-4.5f, 0.0f, arrive);
   retroBus(V(bx, 0.25f, 0.f), 0.f, 0.35f * sinf(t * 2.2f), bx * 2.5f, sm(2.5f, 4.0f, t), false, 0.f, 0.f, true);
   view(mix(V(5.2f, -3.2f, 1.72f), V(4.45f, -1.85f, 1.56f), u),
        mix(V(1.2f, 0.35f, 1.50f), V(1.95f, 0.38f, 1.48f), u), 0.72f, 0.50f);

  } else if (t < 11.90f) {
   // BEAT 2 (L02: 6.85..11.90s) — Townspeople terrified of the "ghost bus" flee past the stop!
   float u = sm(6.85f, 11.90f, t);
   sceneMode = 1;
   midnightStreet(0.f, false);
   busStopSign(V(2.55f, -2.55f, 0.08f));
   retroBus(V(0.0f, 0.25f, 0.f), 0.f, 0.45f * sinf(t * 2.6f), 0.f, 0.85f, false, 0.f, 0.f, true);
   float cx = mixf(2.2f, -3.5f, u);
   citizen(at(cx, -2.25f, 0.08f) * rz(pi), t * 2.3f, 0x3b4860, 0x2c221e);
   view(mix(V(4.6f, -3.4f, 1.65f), V(3.8f, -3.0f, 1.55f), u),
        mix(V(1.2f, -0.4f, 1.45f), V(0.8f, -0.2f, 1.40f), u), 0.70f, 0.55f);

  } else if (t < 19.70f) {
   // BEAT 3 (L03: 11.90..19.70s) — Cold freezing night! Tired Boy reaches bus stop -> folding bus door opens warmly!
   float u = sm(11.90f, 19.70f, t);
   float walkIn = sm(12.2f, 15.8f, t);
   float dOpen = sm(16.2f, 17.5f, t);
   sceneMode = 1;
   midnightStreet(0.f, false);
   busStopSign(V(2.65f, -2.55f, 0.08f));
   retroBus(V(0.0f, 0.25f, 0.f), dOpen, 0.35f * sinf(t * 2.4f), 0.f, 0.75f, false, 0.f, 0.f, true);
   float px = mixf(4.6f, 1.95f, walkIn);
   float py = mixf(-2.55f, -1.78f, walkIn);
   float pyaw = mixf(2.95f, 1.45f, sm(15.6f, 16.8f, t));
   float pw = walkIn < 0.98f ? t * 2.0f : -1.f;
   boy(at(px, py, 0.08f) * rz(pyaw), 0.08f, -0.42f, 0.f, pw, -0.25f, true, false);
   view(mix(V(4.5f, -3.5f, 1.58f), V(3.75f, -2.65f, 1.48f), u),
        mix(V(2.1f, -0.8f, 1.25f), V(1.85f, -0.15f, 1.32f), u), 0.72f, 0.50f);

  } else if (t < 26.10f) {
   // BEAT 4 (L04: 19.70..26.10s) — Boy boards cabin & stares shocked at EMPTY driver seat as wheel turns on its own!
   float u = sm(19.70f, 26.10f, t);
   sceneMode = 1;
   midnightStreet(0.f, false);
   retroBus(V(0.0f, 0.25f, 0.f), 0.92f, 0.95f * sinf(t * 3.2f), 0.f, 1.0f, false, 0.f, 0.f, true);
   // Boy stands at (1.15, -0.35) facing +X/+Y toward wheel; camera from front-right corner sees BOTH his shocked face AND empty wheel!
   boy(at(1.15f, -0.32f, 0.58f) * rz(0.35f), 0.08f, -0.95f, 0.22f, -1.f, 0.22f, true, false);
   view(mix(V(2.38f, -0.74f, 1.56f), V(2.22f, -0.68f, 1.50f), u),
        V(1.52f, 0.12f, 1.34f), 0.72f, 0.45f);

  } else if (t < 30.65f) {
   // BEAT 5 (L05: 26.10..30.65s) — Doors slam shut! Bus rolls swiftly forward through misty night street (clean lamp clearance!)
   float u = sm(26.10f, 30.65f, t);
   float dClose = 1.f - sm(26.15f, 26.9f, t);
   float scroll = max(0.f, t - 26.8f) * 3.4f;
   sceneMode = 1;
   midnightStreet(scroll, false);
   retroBus(V(0.0f, 0.25f, 0.f), dClose, 0.45f * sinf(t * 2.8f), scroll * 2.5f, 0.85f, false, 0.f, 0.f, true);
   boy(at(1.15f, -0.25f, 0.58f) * rz(0.55f), -0.05f, -0.88f, 0.20f, -1.f, -0.20f, true, false);
   view(mix(V(4.65f, -2.55f, 1.62f), V(4.15f, -2.25f, 1.54f), u),
        V(1.15f, 0.25f, 1.42f), 0.72f, 0.52f);

  } else if (t < 36.45f) {
   // BEAT 6 (L06: 30.65..36.45s) — Heart pounding! Boy creeps up aisle & leans forward to peek behind wheel!
   float u = sm(30.65f, 36.45f, t);
   float scroll = (t - 26.8f) * 3.0f;
   sceneMode = 1;
   midnightStreet(scroll, false);
   retroBus(V(0.0f, 0.25f, 0.f), 0.f, 0.35f * sinf(t * 2.5f), scroll * 2.5f, 0.45f, true, 0.5f, 0.0f, true);
   float creep = sm(31.0f, 35.4f, t);
   boy(at(mixf(0.95f, 1.38f, creep), -0.32f, 0.58f) * rz(0.68f), 0.30f * creep, -0.85f, 0.15f, creep < 0.95f ? t * 1.4f : -1.f, -0.12f, true, false);
   view(mix(V(2.38f, -0.72f, 1.56f), V(2.30f, -0.62f, 1.50f), u),
        V(1.38f, -0.18f, 1.38f), 0.78f, 0.45f);

  } else if (t < 42.85f) {
   // BEAT 7 (L07: 36.45..42.85s) — HEARTWARMING TWIST! Tiny smiling grandpa driver on 3 colorful cushions + smiling Boy!
   float u = sm(36.45f, 42.85f, t);
   float scroll = (t - 26.8f) * 2.5f;
   sceneMode = 2;
   midnightStreet(scroll, true);
   // Tiny driver turns warmly toward Boy & front-right camera (-0.85 rad = full glowing smiling face + 3 cushions clearly visible!)
   retroBus(V(0.0f, 0.25f, 0.f), 0.f, 0.25f * sinf(t * 2.0f), scroll * 2.5f, 0.0f, true, 1.0f, -0.85f, true);
   boy(at(1.05f, -0.45f, 0.58f) * rz(0.55f), 0.16f, 0.98f, 0.08f, -1.f, -0.15f, true, false);
   view(mix(V(2.36f, -0.76f, 1.52f), V(2.26f, -0.62f, 1.46f), u),
        V(1.48f, 0.16f, 1.34f), 0.72f, 0.42f);

  } else if (t < 47.70f) {
   // BEAT 8 (L08: 42.85..47.70s) — Visual reveal from outside windshield: tiny driver sits so low only his cap peeks behind wheel!
   float u = sm(42.85f, 47.70f, t);
   float scroll = (t - 26.8f) * 2.2f;
   sceneMode = 2;
   midnightStreet(scroll, true);
   retroBus(V(0.0f, 0.25f, 0.f), 0.f, 0.22f * sinf(t * 2.2f), scroll * 2.5f, 0.0f, true, 1.0f, 0.0f, true);
   boy(at(0.18f, -0.58f, 0.58f) * rz(0.25f), 0.04f, 0.92f, 0.f, -1.f, -0.20f, true, true);
   view(mix(V(4.25f, -1.55f, 1.56f), V(3.95f, -0.85f, 1.78f), u),
        V(1.78f, 0.42f, 1.48f), 0.80f, 0.48f);

  } else if (t < 54.05f) {
   // BEAT 9 (L09: 47.70..54.05s) — Cozy heartwarming ride: Grandpa driver smiling warmly chatting as Boy sits comfortably behind!
   float u = sm(47.70f, 54.05f, t);
   float scroll = (t - 26.8f) * 2.0f;
   sceneMode = 2;
   midnightStreet(scroll, true);
   retroBus(V(0.0f, 0.25f, 0.f), 0.f, 0.18f * sinf(t * 2.0f), scroll * 2.5f, 0.0f, true, 1.0f, -0.95f, true);
   boy(at(0.22f, -0.55f, 0.62f) * rz(0.28f), 0.04f, 1.0f, 0.f, -1.f, 0.18f, true, true);
   view(mix(V(2.38f, -0.75f, 1.54f), V(2.20f, -0.62f, 1.50f), u),
        mix(V(1.38f, 0.22f, 1.36f), V(1.10f, 0.05f, 1.34f), u), 0.70f, 0.46f);

  } else {
   // BEAT 10 (L10: 54.05..62.458s) — Bus stops gently at Boy's home! Boy steps cleanly onto cobblestones waving to Grandpa Driver!
   float u = sm(54.05f, 62.458f, t);
   float dOpen = sm(55.0f, 56.2f, t);
   float stepOut = sm(56.2f, 59.2f, t);
   sceneMode = 2;
   midnightStreet(0.f, true);
   retroBus(V(0.0f, 0.25f, 0.f), dOpen, 0.f, 0.f, 0.0f, true, 1.0f, -1.25f, true);
   float px = mixf(1.85f, 1.35f, stepOut);
   float py = mixf(-1.25f, -2.10f, stepOut);
   float pyaw = mixf(-1.35f, -0.45f, sm(58.8f, 60.2f, t));
   float pw = (t > 56.2f && t < 59.0f) ? t * 1.9f : -1.f;
   float wave = sm(59.2f, 60.4f, t) * (0.75f + 0.25f * sinf(t * 7.f));
   boy(at(px, py, 0.08f) * rz(pyaw), 0.04f, 1.0f, wave, pw, -0.22f, true, false);
   view(mix(V(4.25f, -3.25f, 1.55f), V(5.15f, -4.15f, 1.88f), u),
        mix(V(1.35f, -0.85f, 1.32f), V(1.05f, -0.35f, 1.48f), u), 0.72f, 0.56f);
  }
 }
};

int main(int c, char** v) {
#ifdef _WIN32
 _setmode(_fileno(stdout), _O_BINARY);
#endif
 int w = c > 1 ? atoi(v[1]) : 540, h = w * 16 / 9;
 bool a = c > 2 && v[2][0] == 'a';
 int N = 1499; // 62.458s @ 24fps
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
 P.render(w, h, c > 2 ? atof(v[2]) : 39.5f);
 for (int i = 0; i < w * h; i++) {
  img[i * 3] = clamp(int(P.out[i].x), 0, 255);
  img[i * 3 + 1] = clamp(int(P.out[i].y), 0, 255);
  img[i * 3 + 2] = clamp(int(P.out[i].z), 0, 255);
 }
 printf("P6\n%d %d\n255\n", w, h);
 fwrite(img.data(), 1, w * h * 3, stdout);
}
