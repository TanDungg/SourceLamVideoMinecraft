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

 // 1 = chilly snowy Christmas-Eve midnight mystery, 2 = radiant warm golden Christmas charity reveal!
 int sceneMode = 1;
 V lightA = {0, 0, -50.f}; float strA = 0.f; // Boy's lantern
 V lightB = {0, 0, -50.f}; float strB = 0.f; // Bakery / warm loaf / holiday glow!

 mt19937 gen{20266};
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
   ? mix(V(88, 98, 144), V(18, 30, 70), sat(r.z * 2.2f))
   : mix(V(60, 78, 124), V(12, 22, 56), sat(r.z * 2.3f));
  if (r.z > .08f) {
   float st = tile(r.x * 46.f / max(.1f, r.z), r.y * 46.f / max(.1f, r.z));
   if (st > 0.964f) base = base + V(138, 152, 192) * ((st - 0.964f) * 20.f);
  }
  return base;
 }

 V lit(const Face& f, V p, V r, float z, float ao = 1) {
  float a = f.n.dot(sun);
  float b = a > 0 ? a * shadow(p, a) : 0;
  float top = f.n.z, side = f.n.x;
  V amb = V(.78f, .84f, .98f) + V(.10f, .11f, .13f) * top + V(.05f, .04f, .04f) * side;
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
   if (f.mat == 0) amp = .048f * tile(gx * 18, gy * 18) + .024f * tile(gx * 9, gy * 9);
   else if (f.mat == 1) amp = .060f * tile(gx * 56, gy * 7) + .024f * tile(gx * 80, gy * 18);
   else if (f.mat == 2) amp = .022f * tile(gx * 68, gy * 68) + .014f * tile(gx * 32, gy * 32);
   else if (f.mat == 3) amp = .072f * tile(gx * 58, gy * 24);
   float up = sat(.5f + .5f * (u * f.U.z / (f.du + .00001f) + v * f.Vv.z / (f.dv + .00001f)));
   c = c * (1 + amp * (1 - sm(.009f, .034f, fw)) + .10f * (up - .5f) + amount * (.075f * light - .025f));
   c = c + V(28, 28, 34) * (edge * (.25f + b) + amount * (.32f + max(0.f, light) * .85f));
  }

  auto addPt = [&](V lp, float lstr, float rad) {
   if (lstr <= 0.01f) return;
   V lv = lp - p;
   float ld = lv.len();
   float fall = 1.f - sm(0.08f, rad, ld);
   fall *= fall;
   float ndl = max(0.28f, f.n.dot(lv * (1.f / max(.01f, ld))));
   c = c + V(126, 78, 22) * (fall * ndl * lstr);
  };
  addPt(lightA, strA, 3.0f);
  addPt(lightB, strB, 4.5f);

  if (sceneMode == 1) {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 0.98f : 0.78f;
   c = c * V(.70f, .80f, .99f) * chBoost + V(6, 12, 26);
  } else {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 1.06f : 0.86f;
   c = c * V(.86f, .88f, .96f) * chBoost + V(10, 11, 20);
  }

  float fogRate = (sceneMode == 1) ? 0.028f : 0.020f;
  float haze = 1.f - expf(-max(0.f, z - 3.8f) * fogRate);
  V fogCol = (sceneMode == 2) ? V(86, 94, 134) : V(70, 88, 130);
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

 // Soft falling 3D Christmas snow!
 void snowFall(float intensity) {
  int cnt = int(95 * intensity);
  for (int k = 0; k < cnt; k++) {
   float sx = tile(k * 1.91f, 4.2f) * 5.2f + 0.28f * sinf(t * 1.1f + k);
   float sy = -1.8f + (tile(k * 3.13f, 8.7f) * 0.5f + 0.5f) * 6.5f;
   float sz = 4.6f - fmodf(t * (0.95f + (k % 4) * 0.22f) + k * 0.67f, 4.5f);
   float s = 0.026f + 0.016f * (k % 3);
   box(at(sx, sy, sz) * rz(t + k), {}, {s, s, s}, (k % 3 == 0 ? 0xffffff : 0xdce8ff), 1);
  }
 }

 // Steaming warm golden artisan bread loaf prop!
 void warmLoaf(M m, bool steam = true) {
  mat = 2;
  box(m, {0, 0, .06f}, {.30f, .17f, .11f}, 0xd68432);
  box(m, {0, 0, .11f}, {.26f, .14f, .05f}, 0xf0a648);
  for (float lx : {-.07f, 0.f, .07f}) box(m, {lx, 0, .135f}, {.025f, .11f, .02f}, 0xffe096);
  if (steam) {
   for (int k = 0; k < 4; k++) {
    float ph = fmodf(t * 0.65f + k * 0.25f, 1.f);
    float sz = 0.028f * (1.f - ph * 0.5f);
    V sp = m({(k - 1.5f) * .05f + 0.02f * sinf(t * 3.f + k), 0, .16f + ph * 0.34f});
    box(at(sp.x, sp.y, sp.z) * rz(t + k), {}, {sz, sz, sz}, 0xffe8a4, 1);
   }
  }
  mat = 0;
 }

 // Big woven wicker basket overflowing with warm glowing golden loaves!
 void breadBasket(M m) {
  mat = 1;
  box(m, {0, 0, .12f}, {.46f, .34f, .24f}, 0x9c6838);
  box(m, {0, 0, .23f}, {.49f, .37f, .06f}, 0xb47c46);
  // Warm checkered linen cloth rim
  box(m, {0, 0, .26f}, {.42f, .30f, .04f}, 0xf2e8d4);
  warmLoaf(m * at(-.10f, .02f, .27f) * rz(0.25f), true);
  warmLoaf(m * at(.10f, -.03f, .28f) * rz(-0.22f), true);
  warmLoaf(m * at(0.f, .04f, .35f) * rz(0.10f), true);
  mat = 0;
 }

 // Decorated snowy town Christmas tree with glowing golden star & fairy lights!
 void christmasTree(V p) {
  M tm = at(p.x, p.y, p.z);
  mat = 1;
  box(tm, {0, 0, .35f}, {.34f, .34f, .70f}, 0x5c3824);
  mat = 0;
  for (int tier = 0; tier < 5; tier++) {
   float w = 1.65f - tier * 0.28f;
   float tz = 0.85f + tier * 0.52f;
   box(tm, {0, 0, tz}, {w, w, 0.48f}, (tier % 2 ? 0x1d5438 : 0x246644));
   box(tm, {0, 0, tz + .24f}, {w * 0.88f, w * 0.88f, 0.10f}, 0xeef4ff); // snow dusted!
   // Twinkling ornaments & fairy bulbs around each tier!
   for (int k = 0; k < 4; k++) {
    float ang = k * (pi * 0.5f) + tier * 0.55f;
    int bc = ((k + tier) % 3 == 0) ? 0xff4c48 : (((k + tier) % 3 == 1) ? 0xffd252 : 0x74e8ff);
    box(tm, {cosf(ang) * (w * 0.52f), sinf(ang) * (w * 0.52f), tz}, {.10f, .10f, .10f}, bc, 1);
   }
  }
  // Radiant golden Christmas star topper!
  box(tm, {0, 0, 3.45f}, {.26f, .08f, .26f}, 0xffe478, 1);
  box(tm, {0, 0, 3.45f}, {.08f, .26f, .26f}, 0xfff8c8, 1);
 }

 // Glowing string of warm Christmas fairy lights!
 void fairyString(V a, V b, int bulbs = 10) {
  for (int i = 0; i <= bulbs; i++) {
   float p = i / float(bulbs);
   V pt = mix(a, b, p) - V(0, 0, 0.42f * sinf(p * pi));
   float sz = 0.065f + 0.015f * sinf(t * 5.f + i);
   box(at(pt.x, pt.y, pt.z), {}, {sz, sz, sz}, (i % 3 == 0 ? 0xffbe48 : 0xffe896), 1);
  }
 }

 // === HERO BUILDING: HONEY-WOOD OLD BAKERY WITH BIG DISPLAY WINDOW, STEAMING LOAVES, IRON PADLOCK & RED "CLOSED" SIGN! ===
 void oldBakery(V basePos, bool bakeryLit, float sideDoorOpen) {
  M bm = at(basePos.x, basePos.y, basePos.z);
  int wdA = 0x7c4a2e, wdB = 0x945c3c, wdDk = 0x4e2d1c, roofC = 0x5c3638;
  mat = 1;

  // Back wall, side walls, solid interior ceiling & warm floor (interior x in -1.75..1.75, y in -0.8..1.2)
  box(bm, {0, 1.05f, 1.50f}, {3.70f, .18f, 3.00f}, wdDk); // back wall
  box(bm, {-1.82f, 0.15f, 1.50f}, {.18f, 1.95f, 3.00f}, wdA); // left wall
  box(bm, {1.82f, 0.65f, 1.50f}, {.18f, 0.95f, 3.00f}, wdA); // right wall rear half (front half has side alley door!)
  box(bm, {1.82f, -.30f, 2.52f}, {.18f, 1.00f, 0.96f}, wdA); // above side door
  box(bm, {0, 0.15f, 0.06f}, {3.65f, 1.90f, 0.12f}, 0x5d4434); // interior floor
  box(bm, {0, 0.15f, 2.95f}, {3.75f, 2.05f, 0.16f}, wdDk);     // solid ceiling!

  // Front storefront frame (y = -0.80): HUGE open display window on LEFT (x = -1.60..+0.35), Closed Door on RIGHT (x = +0.52..+1.56)!
  box(bm, {-.62f, -.80f, 0.42f}, {2.15f, .16f, 0.84f}, wdA); // lower wainscoting under display window
  box(bm, {0.f, -.80f, 2.66f}, {3.76f, .20f, 0.68f}, wdB);   // top wooden sign fascia
  box(bm, {-1.74f, -.80f, 1.50f}, {.22f, .22f, 3.00f}, wdB); // left pillar
  box(bm, {.44f, -.80f, 1.50f}, {.18f, .22f, 3.00f}, wdB);   // center mullion pillar
  box(bm, {1.70f, -.80f, 1.50f}, {.24f, .22f, 3.00f}, wdB);  // right pillar
  // Snow-dusted roof awning + warm pitched roof with snow blanket + cozy smoking brick chimney!
  box(bm, {0.f, -1.08f, 2.86f}, {3.95f, .65f, 0.16f}, wdDk);
  box(bm, {0.f, -1.08f, 2.98f}, {3.90f, .62f, 0.10f}, 0xeef4ff); // snow on awning!
  for (int k = 0; k < 6; k++) {
   box(bm, {0, 0.15f, 3.12f + k * .24f}, {3.90f - k * .48f, 2.20f, .25f}, roofC);
   box(bm, {0, 0.15f, 3.25f + k * .24f}, {3.82f - k * .48f, 2.15f, .09f}, 0xeef4ff);
  }
  box(bm, {-1.15f, 0.45f, 4.35f}, {.48f, .48f, 1.05f}, 0x7a3b34); // brick chimney
  // Cozy warm chimney smoke puffs when bakery is lit
  if (bakeryLit) {
   for (int k = 0; k < 4; k++) {
    float ph = fmodf(t * 0.45f + k * 0.25f, 1.f);
    float s = 0.20f + ph * 0.22f;
    box(bm, {-1.15f + ph * 0.45f, 0.45f, 4.95f + ph * 1.15f}, {s, s, s}, 0xdce4f4);
   }
  }
  // Twinkling fairy lights across bakery eaves!
  fairyString(bm({-1.85f, -1.25f, 2.80f}), bm({1.85f, -1.25f, 2.80f}), 11);

  // CLOSED WOODEN FRONT DOOR (x = +1.04, y = -0.78) WITH BIG IRON PADLOCK + RED "CLOSED" PLAQUE!
  box(bm, {1.04f, -.78f, 0.62f}, {1.02f, .10f, 1.24f}, 0x623722); // lower solid wood door
  box(bm, {1.04f, -.78f, 2.26f}, {1.02f, .10f, 0.20f}, 0x623722); // top rail
  for (int s : {-1, 1}) box(bm, {1.04f + s * .46f, -.78f, 1.72f}, {.10f, .10f, 1.00f}, 0x623722); // clear upper door window!
  // Bold RED wooden CLOSED sign hanging cleanly on door (matches Thumbnail!)
  box(bm, {1.04f, -.85f, 0.96f}, {.58f, .05f, .24f}, 0xc82828, 1);
  for (int k = 0; k < 5; k++) box(bm, {0.84f + k * .10f, -.885f, 0.96f}, {.05f, .02f, .11f}, 0xfff4e0, 1);
  // Heavy iron padlock on left edge of front door!
  box(bm, {0.62f, -.86f, 1.18f}, {.14f, .08f, .16f}, 0x2c323e);
  box(bm, {0.62f, -.86f, 1.30f}, {.09f, .05f, .10f}, 0x464e5e);

  // SIDE ALLEY WOODEN DOOR (x = +1.82, y = -0.30, swings open outward when Grandma sneaks out at midnight!)
  {
   M sd = bm * at(1.82f, 0.14f, 0.12f) * rz(sideDoorOpen * 1.65f);
   box(sd, {0, -.44f, 0.98f}, {.09f, .88f, 1.96f}, 0x5c3420);
   box(sd, {.06f, -.74f, 0.94f}, {.06f, .06f, .08f}, 0xdca846);
  }

  // === INTERIOR BAKERY SHELVES PACKED WITH GOLDEN LOAVES (Clearly visible through big display window!) ===
  for (float sz : {1.05f, 1.55f, 2.02f}) {
   box(bm, {-.62f, -.38f, sz}, {1.88f, .44f, .06f}, 0x865030);
   for (float lx : {-1.25f, -0.78f, -0.32f, 0.10f})
    warmLoaf(bm * at(lx, -.38f, sz + .03f) * rz((lx > 0 ? 0.18f : -0.15f)), bakeryLit);
  }

  // Interior Warm Hanging Bakery Lamps (sets lightB when lit!)
  for (float lx : {-.62f, 0.95f}) {
   box(bm, {lx, -.12f, 2.66f}, {.26f, .26f, .10f}, 0x3b2c24);
   box(bm, {lx, -.12f, 2.56f}, {.18f, .18f, .14f}, bakeryLit ? 0xffe084 : 0x3a4254, bakeryLit ? 1 : 0);
  }
  if (bakeryLit) {
   lightB = bm({0.0f, -.25f, 2.15f});
   strB = 1.55f;
  }
  mat = 0;
 }

 // === SETTING: SNOWY CHRISTMAS-EVE COBBLESTONE STREET ===
 void snowyStreet(bool holidayWarm) {
  M I; mat = 0;
  for (int i = -16; i <= 16; i++) {
   for (int j = -4; j <= 4; j++) {
    float cx = i * 0.64f + (j % 2 ? 0.30f : 0.f);
    float cy = j * 0.54f;
    // Snow-dusted cobblestones (lighter snowy patches along edges!)
    bool snowPatch = (abs(j) >= 3) || ((abs(i * 3 + j * 5) % 5) == 0);
    int c = snowPatch ? pick({0xd8e2f4, 0xe4ecfc}) : pick({0x4c566e, 0x58627a, 0x444e64});
    box(I, {cx, cy, -.045f}, {0.61f, 0.51f, 0.09f}, c);
   }
  }
  for (int si : {-1, 1}) {
   for (int i = -15; i <= 15; i++) {
    box(I, {i * 1.0f, si * 3.45f, .05f}, {0.98f, 2.2f, .10f}, pick({0xdde6f8, 0xe8effc})); // snowy sidewalk!
   }
   for (int j = -4; j <= 4; j++) {
    if (si == 1 && (j == 0 || j == 1)) continue; // Hero Bakery + side alley corridor!
    float hx = j * 3.85f, hy = si * 5.65f;
    M hm = at(hx, hy, 0.08f) * rz(si > 0 ? 0.f : pi);
    int wall = pick({0x968a84, 0x887e7c, 0x90847e});
    int roof = pick({0x424a62, 0x523e4a});
    int trim = 0x3e2f2c;
    box(hm, {0, 0, 1.80f}, {3.55f, 3.0f, 3.6f}, wall);
    for (int k = 0; k < 7; k++) {
     box(hm, {0, 0, 3.60f + k * .22f}, {3.65f - k * .46f, 3.05f, .23f}, wall);
     for (int s : {-1, 1}) {
      box(hm, {s * (1.85f - .24f * k), 0, 3.57f + k * .22f}, {.38f, 3.35f, .26f}, roof);
      box(hm, {s * (1.85f - .24f * k), 0, 3.72f + k * .22f}, {.36f, 3.30f, .09f}, 0xeef4ff); // snow roof!
     }
    }
    for (float bx : {-1.72f, -.58f, .58f, 1.72f}) box(hm, {bx, -1.52f, 1.80f}, {.11f, .12f, 3.6f}, trim);
    for (float bz : {.22f, 1.80f, 3.46f}) box(hm, {0, -1.52f, bz}, {3.6f, .13f, .11f}, trim);
    for (float wx : {-1.12f, 0.f, 1.12f}) for (float wz : {.98f, 2.58f}) {
     box(hm, {wx, -1.56f, wz}, {.76f, .14f, .92f}, trim);
     if (wx == 0.f && wz < 1.5f) {
      box(hm, {0, -1.57f, .70f}, {.82f, .14f, 1.40f}, 0x4a3026);
      continue;
     }
     bool litWin = holidayWarm || ((j + int(wz)) % 2 == 0);
     box(hm, {wx, -1.64f, wz}, {.60f, .06f, .76f}, litWin ? 0xffc662 : 0x262e42, litWin ? 1 : 0);
    }
   }
  }
  // Festive Christmas Tree on left corner & overhead golden Christmas fairy lights!
  christmasTree(V(-4.1f, 2.95f, 0.08f));
  fairyString(V(-4.2f, 1.2f, 3.4f), V(3.8f, 1.2f, 3.4f), 14);
 }

 // === SNOWY DOORSTEP ALCOVE FOR THE HEARTWARMING TWIST (Beats 6-8) ===
 void snowyAlcove(V p) {
  M am = at(p.x, p.y, p.z);
  mat = 0;
  box(am, {0, .85f, 1.75f}, {4.2f, .30f, 3.5f}, 0x767a8a); // brick/stone wall
  box(am, {0, .45f, 0.14f}, {2.6f, .88f, 0.28f}, 0x868c9c); // stone doorstep
  box(am, {0, .45f, 0.29f}, {2.5f, .80f, 0.05f}, 0xe4ecfc); // dusted snow
  box(am, {0, .65f, 1.15f}, {1.25f, .14f, 1.85f}, 0x4a3428); // weathered wooden door behind sleepers
  fairyString(am({-2.0f, -.10f, 2.85f}), am({2.0f, -.10f, 2.85f}), 10);
 }

 // === CHARACTER 1: SIGNATURE MICRO-VOXEL BOY ===
 void boy(M m, float pose, float feeling, float walk, float lookYaw, bool holdLantern) {
  mat = 2;
  float cycle = walk * tau;
  float bob = walk < 0 ? 0.f : .024f * abs(cosf(cycle));
  M h = m * at(0, 0, .58f + bob);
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
   float a = isLanternArm ? -0.36f : (walk >= 0 ? .55f * cosf(cycle) * s : -.15f);
   M upper = side * ry(a) * rx(.14f * s);
   B(upper, 0, 0, -.085f, .128f, .128f, .215f, hdA);
   M fore = upper * at(0, 0, -.17f) * ry(isLanternArm ? -0.40f : -.22f);
   B(fore, 0, 0, -.075f, .122f, .126f, .155f, hdA);
   B(fore, 0, 0, -.148f, .130f, .132f, .036f, hdDk);
   B(fore, 0, 0, -.200f, .098f, .102f, .095f, 0xf8b684);
   if (isLanternArm) lanternProp(fore({.04f, 0, -.23f}), atan2f(m.x.y, m.x.x), 0.95f);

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
   B(face, .216f, y, -.016f, .016f, .092f, .096f, 0xfff8f0);
   B(face, .224f, y - s * .006f, -.018f, .020f, .060f, .082f, 0x24161a);
   B(face, .236f, y - .016f, .006f, .012f, .024f, .026f, 0xffffff);
   B(face, .220f, y, .036f, .024f, .098f, .016f, 0x24161a);
   box(face * at(.222f, y, .074f) * rx(.22f * min(0.f, feeling) * s), {}, {.024f, .076f, .022f}, 0x2a222c);
  }
  B(face, .214f, 0, -.136f, .018f, .068f, .015f, 0x7c343c);
  for (int s : {-1, 1}) B(face, .216f, s * .040f, -.130f + feeling * .016f, .016f, .020f, .016f, 0x7c343c);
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

 // === CHARACTER 2: KINDLY SILVER-HAIRED GRANDMA BAKER (White apron, burgundy shawl, silver hair bun — Exact EP006 Thumbnail!) ===
 void grandmaBaker(M m, float walk, float bend, float headShake, bool holdBasket, bool tuckReach = false) {
  mat = 2;
  float cy = walk * tau;
  float bob = walk >= 0 ? .020f * abs(cosf(cy)) : 0.f;
  M h = m * at(0, 0, 0.72f + bob - bend * 0.24f);
  M torso = h * ry(bend * 0.45f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };

  int shawl = 0x8c2e38, shawlB = 0xa23c46, apron = 0xf4f0e8, skirt = 0x4e3838;
  // Long warm skirt + white baker apron front
  B(h, 0, 0, -.26f, .38f, .46f, .52f, skirt);
  B(h, .14f, 0, -.22f, .14f, .34f, .44f, apron);
  B(torso, 0, 0, .24f, .28f, .40f, .44f, shawl);
  B(torso, .04f, 0, .24f, .24f, .34f, .38f, apron); // crisp white baker apron bib!
  B(torso, -.02f, 0, .38f, .34f, .48f, .16f, shawlB); // cozy knitted burgundy shawl around shoulders!
  B(torso, .01f, 0, .48f, .16f, .16f, .09f, 0xf4bc96);

  for (int s : {-1, 1}) {
   float a = holdBasket ? -0.82f : (tuckReach ? -0.95f : (walk >= 0 ? .42f * cosf(cy) * s : -.22f));
   M upper = torso * at(0, s * .25f, .36f) * ry(a) * rx(.12f * s);
   B(upper, 0, 0, -.11f, .13f, .13f, .24f, shawl);
   M fore = upper * at(0, 0, -.20f) * ry(holdBasket ? -0.65f : (tuckReach ? -0.45f : -.25f));
   B(fore, 0, 0, -.09f, .12f, .12f, .18f, shawlB);
   B(fore, 0, 0, -.20f, .095f, .095f, .095f, 0xf6c29a);
  }
  if (holdBasket) {
   breadBasket(torso * at(.38f, 0.f, .12f));
  }
  for (int s : {-1, 1}) {
   float ph = walk >= 0 ? fmod(cy + (s == 1 ? pi : 0), tau) : 0.f;
   float fx = walk >= 0 ? (ph < pi ? -.14f * cosf(ph) : .14f - .28f * (ph - pi) / pi) : 0.f;
   B(m * at(fx, s * .11f, 0.f), .03f, 0, .05f, .22f, .12f, .09f, 0x3e2c26);
  }

  M face = torso * at(.02f, 0, .68f) * ry(bend * .22f) * rz(headShake);
  B(face, 0, 0, 0, .38f, .40f, .38f, 0xf8c49c);
  B(face, .205f, 0, -.04f, .046f, .042f, .042f, 0xeba47e);
  for (int s : {-1, 1}) {
   float y = s * .096f;
   B(face, .195f, s * .136f, -.072f, .016f, .070f, .032f, 0xf69888); // warm rosy grandma cheeks!
   B(face, .198f, y, -.006f, .015f, .078f, .078f, 0xfff8f2);
   B(face, .205f, y, -.008f, .018f, .050f, .068f, 0x2c2020);
   B(face, .216f, y - .012f, .008f, .010f, .020f, .022f, 0xffffff);
   B(face, .202f, y, .062f, .022f, .076f, .020f, 0xd8dce6);
  }
  B(face, .204f, 0, -.120f, .018f, .076f, .018f, 0xa8484e); // gentle warm smile!
  for (int s : {-1, 1}) B(face, .206f, s * .042f, -.108f, .016f, .020f, .016f, 0xa8484e);
  // Fluffy Silver-White Hair with classic Grandma Bun at back!
  mat = 3;
  B(face, -.02f, 0, .18f, .42f, .45f, .15f, 0xe4e8f2);
  B(face, -.16f, 0, .02f, .15f, .44f, .30f, 0xd8dce8);
  B(face, -.26f, 0, .14f, .16f, .18f, .16f, 0xe8ecf6); // cute silver hair bun!
  for (int s : {-1, 1}) B(face, .04f, s * .22f, .06f, .20f, .07f, .18f, 0xe4e8f2);
  mat = 0;
 }

 // === CHARACTER 3 & 4: SLEEPING HOMELESS OLD MAN & LITTLE MATCH-BOY ON SNOWY DOORSTEP (Wake up smiling with warm bread!) ===
 void doorstepSleeper(M m, bool isChild, bool awake, bool hasWarmScarf, bool holdLoaf) {
  float sc = isChild ? 0.72f : 1.0f;
  mat = 2;
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w * sc, d * sc, s * sc}, c); };
  int coat = isChild ? 0x525a6c : 0x48423e;
  int blanket = isChild ? 0x6c5e56 : 0x564e48;
  // Sitting huddled on doorstep wrapped in patched winter blanket
  B(m, 0, 0, .18f * sc, .44f, .46f, .36f, blanket);
  B(m, .02f, 0, .44f * sc, .32f, .42f, .42f, coat);
  if (hasWarmScarf) {
   // Cozy crimson-and-gold wool scarf tucked warmly by Grandma!
   B(m, .05f, 0, .62f * sc, .34f, .44f, .12f, 0xc83232);
   B(m, .16f, .10f, .48f * sc, .10f, .10f, .24f, 0xf0b842);
  }
  if (holdLoaf) {
   warmLoaf(m * at(.30f * sc, 0, .42f * sc) * rz(0.15f), true);
  }
  M face = m * at(.04f * sc, 0, .82f * sc) * ry(awake ? 0.f : 0.25f);
  B(face, 0, 0, 0, .38f, .40f, .38f, 0xf2bc94);
  for (int s : {-1, 1}) {
   float y = s * .096f * sc;
   if (awake) {
    B(face, .198f * sc, y, -.005f * sc, .016f, .082f, .082f, 0xfff8f2);
    B(face, .206f * sc, y, -.007f * sc, .018f, .052f, .070f, 0x261a1a);
    B(face, .216f * sc, y - .01f * sc, .008f * sc, .010f, .020f, .022f, 0xffffff);
   } else {
    // Peaceful closed sleeping eyes
    B(face, .202f * sc, y, -.012f * sc, .018f, .076f, .018f, 0x2c2024);
   }
  }
  if (awake) {
   B(face, .204f * sc, 0, -.118f * sc, .018f, .084f, .024f, 0xa84448); // radiant joyful smile!
  } else {
   B(face, .202f * sc, 0, -.118f * sc, .016f, .048f, .014f, 0x7c4044);
  }
  mat = 3;
  int hc = isChild ? 0x5c3e2c : 0xc8ccd6;
  B(face, -.02f * sc, 0, .18f * sc, .42f, .44f, .16f, hc);
  if (!isChild) B(face, .18f * sc, 0, -.12f * sc, .10f, .28f, .16f, 0xd0d4de); // elder beard
  mat = 0;
 }

 // === 10-BEAT MASTER STORYBOARD FOR EP006 (0.00s -> 61.292s, 1471 frames) ===
 void scene() {
  gen.seed(20266);
  const V bakPos(0.25f, 3.10f, 0.08f);

  if (t < 6.65f) {
   // BEAT 1 (L01: 0.00..6.65s) — Hook: Snowy Christmas-Eve street + warm glowing Old Bakery + Grandma clearly visible inside door window!
   float u = sm(0.f, 6.65f, t);
   sceneMode = 1;
   snowyStreet(false);
   oldBakery(bakPos, true, 0.f);
   grandmaBaker(at(1.28f, 2.58f, 0.30f) * rz(-1.57f), -1.f, 0.f, 0.f, true, false);
   snowFall(0.95f);
   view(mix(V(-1.85f, -1.55f, 1.70f), V(-0.35f, -0.45f, 1.50f), u),
        mix(V(0.18f, 2.55f, 1.65f), V(0.38f, 2.52f, 1.50f), u), 0.72f, 0.52f);

  } else if (t < 12.60f) {
   // BEAT 2 (L02: 6.65..12.60s) — Customer tries to buy bread, Grandma gently shakes her head no (both clearly visible, no back blocking!)
   float u = sm(6.65f, 12.60f, t);
   float shake = sinf(t * 7.5f) * 0.30f * sm(8.2f, 9.0f, t) * (1.f - sm(11.0f, 12.0f, t));
   sceneMode = 1;
   snowyStreet(false);
   oldBakery(bakPos, true, 0.f);
   grandmaBaker(at(1.28f, 2.56f, 0.30f) * rz(-1.57f), -1.f, 0.f, shake, false, false);
   float leave = sm(10.2f, 12.5f, t);
   boy(at(mixf(0.42f, -0.95f, leave), mixf(1.42f, 0.75f, leave), 0.08f) * rz(mixf(0.45f, -2.35f, leave)),
       0.06f, -0.45f, leave > 0.02f ? t * 1.9f : -1.f, -0.25f, true);
   snowFall(0.90f);
   view(mix(V(1.75f, -0.45f, 1.54f), V(1.35f, -0.25f, 1.50f), u),
        V(0.88f, 2.20f, 1.44f), 0.76f, 0.48f);

  } else if (t < 18.50f) {
   // BEAT 3 (L03: 12.60..18.50s) — Christmas Eve snow! Boy peeks curiously beside the glowing bakery window as Grandma packs basket!
   float u = sm(12.60f, 18.50f, t);
   sceneMode = 1;
   snowyStreet(false);
   oldBakery(bakPos, true, 0.f);
   grandmaBaker(at(1.28f, 2.58f, 0.30f) * rz(-1.57f), -1.f, 0.08f, 0.f, true, false);
   boy(at(-1.42f, 1.38f, 0.08f) * rz(-0.78f), 0.12f, -0.25f, -1.f, 0.25f, true);
   snowFall(1.10f);
   view(mix(V(-2.25f, -1.25f, 1.54f), V(-1.45f, -0.65f, 1.44f), u),
        mix(V(-0.15f, 2.25f, 1.48f), V(0.10f, 2.35f, 1.44f), u), 0.74f, 0.50f);

  } else if (t < 25.10f) {
   // BEAT 4 (L04: 18.50..25.10s) — Midnight lights SNAP OFF! Side alley door opens, Grandma slips out carrying huge basket!
   float u = sm(18.50f, 25.10f, t);
   bool litOn = t < 19.05f;
   float dOpen = sm(21.2f, 22.6f, t);
   float stepOut = sm(21.8f, 24.9f, t);
   sceneMode = 1;
   snowyStreet(false);
   oldBakery(bakPos, litOn, dOpen);
   float gx = mixf(1.85f, 3.10f, stepOut);
   float gy = mixf(2.75f, 1.85f, stepOut);
   grandmaBaker(at(gx, gy, 0.08f) * rz(-0.65f), stepOut > 0.02f ? t * 1.6f : -1.f, 0.08f, 0.f, true, false);
   boy(at(-0.85f, 1.15f, 0.08f) * rz(-0.45f), 0.12f, -0.65f, -1.f, 0.35f, true);
   snowFall(1.05f);
   view(mix(V(0.55f, -1.15f, 1.56f), V(2.15f, -0.95f, 1.52f), u),
        mix(V(1.25f, 2.35f, 1.38f), V(2.25f, 2.10f, 1.32f), u), 0.74f, 0.50f);

  } else if (t < 29.55f) {
   // BEAT 5 (L05: 25.10..29.55s) — Boy follows Grandma's fresh footprints softly through the snowy midnight lane!
   float u = sm(25.10f, 29.55f, t);
   sceneMode = 1;
   snowyStreet(false);
   oldBakery(bakPos, false, 0.3f);
   float gx = mixf(1.2f, 3.2f, u);
   grandmaBaker(at(gx, 0.85f, 0.08f) * rz(-0.25f), t * 1.6f, 0.08f, 0.f, true, false);
   float bx = mixf(-1.2f, 0.8f, u);
   boy(at(bx, 0.65f, 0.08f) * rz(-0.20f), 0.14f, -0.55f, t * 1.6f, -0.15f, true);
   // Visible snowy footprints trailing behind Grandma!
   for (int k = 0; k < 8; k++)
    box(at(-0.6f + k * 0.45f, 0.78f + (k % 2 ? 0.14f : -0.14f), 0.02f), {}, {.20f, .12f, .02f}, 0x8ea2c4);
   snowFall(1.10f);
   view(mix(V(0.45f, -2.35f, 1.48f), V(2.25f, -2.15f, 1.46f), u),
        mix(V(0.25f, 0.75f, 1.10f), V(1.95f, 0.80f, 1.12f), u), 0.74f, 0.50f);

  } else if (t < 36.45f) {
   // BEAT 6 (L06: 29.55..36.45s) — HEARTWARMING CHRISTMAS-EVE TWIST! Grandma kneels beside BOTH sleepers placing steaming golden loaves!
   float u = sm(29.55f, 36.45f, t);
   bool loavesDown = t >= 32.0f;
   sceneMode = 2;
   snowyStreet(true);
   snowyAlcove(V(0.0f, 2.25f, 0.08f));
   doorstepSleeper(at(-0.62f, 2.55f, 0.36f) * rz(-1.45f), false, false, false, false);
   doorstepSleeper(at(0.22f, 2.55f, 0.36f) * rz(-1.62f), true, false, false, false);
   grandmaBaker(at(0.88f, 1.85f, 0.08f) * rz(-2.35f), -1.f, 0.60f * sm(30.2f, 32.2f, t), 0.f, !loavesDown, loavesDown);
   if (loavesDown) {
    warmLoaf(at(-0.42f, 2.18f, 0.38f) * rz(0.15f), true);
    warmLoaf(at(0.26f, 2.18f, 0.38f) * rz(-0.18f), true);
    lightB = V(0.0f, 2.10f, 1.25f); strB = 1.45f;
   } else {
    lightB = V(0.0f, 2.10f, 1.55f); strB = 1.05f;
   }
   snowFall(0.75f);
   view(mix(V(-1.35f, -0.55f, 1.48f), V(-0.75f, -0.15f, 1.34f), u),
        V(0.05f, 2.25f, 0.90f), 0.74f, 0.45f);

  } else if (t < 42.20f) {
   // BEAT 7 (L07: 36.45..42.20s) — Grandma gently tucks cozy crimson-gold scarf over Little Match-Boy & smiles warmly before leaving!
   float u = sm(36.45f, 42.20f, t);
   bool tucked = t >= 38.2f;
   sceneMode = 2;
   snowyStreet(true);
   snowyAlcove(V(0.0f, 2.25f, 0.08f));
   doorstepSleeper(at(-0.62f, 2.55f, 0.36f) * rz(-1.45f), false, false, false, false);
   doorstepSleeper(at(0.22f, 2.55f, 0.36f) * rz(-1.62f), true, false, tucked, false);
   warmLoaf(at(-0.42f, 2.18f, 0.38f) * rz(0.15f), true);
   warmLoaf(at(0.26f, 2.18f, 0.38f) * rz(-0.18f), true);
   float leave = sm(39.6f, 42.0f, t);
   grandmaBaker(at(mixf(0.84f, 1.65f, leave), mixf(1.85f, 1.45f, leave), 0.08f) * rz(mixf(-2.35f, -0.55f, leave)),
                leave > 0.02f ? t * 1.4f : -1.f, 0.55f * (1.f - leave), 0.f, false, !tucked);
   lightB = V(0.15f, 2.05f, 1.35f); strB = 1.50f;
   snowFall(0.70f);
   view(mix(V(-0.95f, -0.10f, 1.38f), V(-0.55f, -0.25f, 1.38f), u),
        V(0.25f, 2.20f, 0.94f), 0.78f, 0.45f);

  } else if (t < 48.15f) {
   // BEAT 8 (L08: 42.20..48.15s) — Homeless elder & Match-Boy wake up with huge radiant smiles holding the steaming golden loaves!
   float u = sm(42.20f, 48.15f, t);
   sceneMode = 2;
   snowyStreet(true);
   snowyAlcove(V(0.0f, 2.25f, 0.08f));
   doorstepSleeper(at(-0.52f, 2.52f, 0.36f) * rz(-1.45f), false, true, false, true);
   doorstepSleeper(at(0.46f, 2.52f, 0.36f) * rz(-1.68f), true, true, true, true);
   lightB = V(0.0f, 2.05f, 1.25f); strB = 1.60f;
   snowFall(0.70f);
   view(mix(V(-0.85f, 0.15f, 1.24f), V(0.55f, 0.10f, 1.28f), u),
        V(0.0f, 2.38f, 0.92f), 0.82f, 0.44f);

  } else if (t < 52.95f) {
   // BEAT 9 (L09: 48.15..52.95s) — Boy deeply moved under twinkling Christmas fairy lights watching Grandma walk peacefully away!
   float u = sm(48.15f, 52.95f, t);
   sceneMode = 2;
   snowyStreet(true);
   oldBakery(bakPos, true, 0.f);
   grandmaBaker(at(mixf(1.85f, 3.65f, u), 1.35f, 0.08f) * rz(-0.25f), t * 1.4f, 0.05f, 0.f, false, false);
   boy(at(-0.85f, 0.45f, 0.08f) * rz(-1.05f), 0.04f, 0.98f, -1.f, -0.25f, true);
   snowFall(0.75f);
   view(mix(V(-0.25f, -1.15f, 1.38f), V(-0.55f, -1.05f, 1.40f), u),
        V(-0.72f, 0.45f, 1.22f), 0.82f, 0.46f);

  } else {
   // BEAT 10 (L10: 52.95..61.292s) — Magical snowy Christmas-Eve wide snow-globe ending & CTA!
   float u = sm(52.95f, 61.292f, t);
   sceneMode = 2;
   snowyStreet(true);
   oldBakery(bakPos, true, 0.f);
   boy(at(-1.25f, 0.75f, 0.08f) * rz(-1.25f), 0.04f, 1.0f, -1.f, -0.20f, true);
   snowFall(0.85f);
   view(mix(V(-1.45f, -1.35f, 1.56f), V(-2.55f, -2.85f, 2.08f), u),
        mix(V(-0.35f, 1.95f, 1.52f), V(-0.65f, 2.25f, 1.75f), u), 0.70f, 0.56f);
  }
 }
};

int main(int c, char** v) {
#ifdef _WIN32
 _setmode(_fileno(stdout), _O_BINARY);
#endif
 int w = c > 1 ? atoi(v[1]) : 540, h = w * 16 / 9;
 bool a = c > 2 && v[2][0] == 'a';
 int N = 1471; // 61.292s @ 24fps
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
 P.render(w, h, c > 2 ? atof(v[2]) : 33.5f);
 for (int i = 0; i < w * h; i++) {
  img[i * 3] = clamp(int(P.out[i].x), 0, 255);
  img[i * 3 + 1] = clamp(int(P.out[i].y), 0, 255);
  img[i * 3 + 2] = clamp(int(P.out[i].z), 0, 255);
 }
 printf("P6\n%d %d\n255\n", w, h);
 fwrite(img.data(), 1, w * h * 3, stdout);
}
