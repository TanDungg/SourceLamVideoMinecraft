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

 // 1 = moody rainy indigo night, 2 = warm cozy amber night reveal, 4 = warm nostalgic golden afternoon flashback!
 int sceneMode = 1;
 V lightA = {0, 0, -50.f}; float strA = 0.f;
 V lightB = {0, 0, -50.f}; float strB = 0.f;

 mt19937 gen{20269};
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
   V base = mix(V(252, 202, 138), V(124, 174, 224), sat(r.z * 1.85f));
   float glow = powf(sat(r.dot(V(.25f, .65f, .38f).unit())), 5.f);
   return base + V(54, 38, 14) * glow;
  }
  V base = (sceneMode == 2)
   ? mix(V(78, 86, 128), V(16, 26, 62), sat(r.z * 2.2f))
   : mix(V(48, 66, 108), V(10, 18, 46), sat(r.z * 2.3f));
  if (r.z > .08f) {
   float st = tile(r.x * 46.f / max(.1f, r.z), r.y * 46.f / max(.1f, r.z));
   if (st > 0.968f) base = base + V(124, 140, 180) * ((st - 0.968f) * 18.f);
  }
  return base;
 }

 V lit(const Face& f, V p, V r, float z, float ao = 1) {
  float a = f.n.dot(sun);
  float b = a > 0 ? a * shadow(p, a) : 0;
  float top = f.n.z, side = f.n.x;
  V amb = (sceneMode == 4)
   ? (V(.92f, .88f, .82f) + V(.10f, .09f, .07f) * top + V(.05f, .04f, .02f) * side)
   : (V(.74f, .80f, .96f) + V(.10f, .11f, .13f) * top + V(.05f, .04f, .04f) * side);
  V c = f.c * (amb * ao + (sceneMode == 4 ? V(.58f, .48f, .34f) : V(.32f, .29f, .28f)) * b);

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
   V lv = lp - p; float ld = lv.len();
   float fall = 1.f - sm(0.08f, rad, ld); fall *= fall;
   float ndl = max(0.28f, f.n.dot(lv * (1.f / max(.01f, ld))));
   c = c + V(126, 78, 24) * (fall * ndl * lstr);
  };
  addPt(lightA, strA, 3.0f);
  addPt(lightB, strB, 4.2f);

  if (sceneMode == 1) {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 1.00f : 0.74f;
   c = c * V(.64f, .75f, .96f) * chBoost + V(6, 12, 26);
  } else if (sceneMode == 2) {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 1.08f : 0.85f;
   c = c * V(.88f, .86f, .92f) * chBoost + V(12, 11, 16);
  } else if (sceneMode == 4) {
   c = c * V(1.08f, 1.01f, .90f) + V(10, 6, 0);
  }

  float fogRate = (sceneMode == 1) ? 0.032f : (sceneMode == 4 ? 0.014f : 0.020f);
  float haze = 1.f - expf(-max(0.f, z - 3.6f) * fogRate);
  V fogCol = (sceneMode == 4) ? V(246, 206, 154) : (sceneMode == 2 ? V(74, 82, 118) : V(56, 74, 116));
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
   c = c + bloom * 0.54f;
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

 // === RAIN STREAKS (skipping dry zone directly underneath open umbrella!) ===
 void rainDrops(bool heavy, bool underUmbrellaDry, V umbCenter) {
  M I;
  int count = heavy ? 110 : 72;
  for (int k = 0; k < count; k++) {
   float rxp = tile(k * 3.7f, 1.3f) * 4.4f;
   float ryp = 0.2f + (tile(k * 5.1f, 2.7f) + 1.f) * 2.8f;
   float spd = heavy ? 6.8f : 5.0f;
   float rz0 = 4.6f - fmodf(t * spd + k * 0.43f, 4.6f);
   if (underUmbrellaDry && rz0 < 2.05f) {
    float dx = rxp - umbCenter.x, dy = ryp - umbCenter.y;
    if (dx * dx + dy * dy < 0.92f * 0.92f) continue;
   }
   box(I, {rxp, ryp, rz0}, {.014f, .014f, heavy ? .26f : .18f}, 0x9ec4ec, 2);
  }
 }

 // === HERO PROP 1: EUROPEAN SLATTED WOOD & CAST-IRON PARK BENCH ===
 void parkBench(V p) {
  M bm = at(p.x, p.y, p.z);
  int woodA = 0x744c2e, woodB = 0x865936, iron = 0x242834;
  mat = 0;
  // Two ornate cast-iron side leg/armrest frames
  for (int s : {-1, 1}) {
   float sx = s * 0.84f;
   box(bm, {sx, -.26f, .24f}, {.08f, .08f, .48f}, iron);
   box(bm, {sx, .26f, .46f}, {.08f, .08f, .92f}, iron);
   box(bm, {sx, 0.f, .45f}, {.08f, .60f, .08f}, iron);
   box(bm, {sx, -.02f, .68f}, {.09f, .52f, .07f}, iron); // armrest
   box(bm, {sx, -.26f, .56f}, {.07f, .07f, .24f}, iron);
  }
  mat = 1;
  // Seat slats (z_top = 0.50m)
  for (int k = 0; k < 4; k++)
   box(bm, {0, -.24f + k * .155f, .48f}, {1.88f, .12f, .055f}, (k % 2 ? woodA : woodB));
  // Backrest slats with slight gaps so puppy/rope can peek behind!
  for (int k = 0; k < 3; k++)
   box(bm, {0, .27f + k * .025f, .66f + k * .16f}, {1.88f, .05f, .115f}, (k % 2 ? woodB : woodA));
  mat = 0;
 }

 // === HERO PROP 2: CRIMSON-RED AUTOMATIC UMBRELLA MOUNTED BEHIND BENCH + TAUT ROPE ===
 void redUmbrella(V benchPos, float openAmt, float ropePull, bool glowUnder) {
  // Mounted on bracket clamped to center-back of bench (x=0, y=benchPos.y+0.34)
  V poleBase = benchPos + V(0.f, 0.34f, 0.50f);
  M um = at(poleBase.x, poleBase.y, poleBase.z) * rx(0.16f); // leans warmly forward over the bench seat!
  mat = 0;
  // Clamp bracket & vertical brass pole + J-handle
  box(um, {0, 0, .06f}, {.14f, .14f, .14f}, 0x262834);
  box(um, {0, 0, .82f}, {.048f, .048f, 1.56f}, 0xc89a40);
  // Curved wooden J-handle below bracket
  box(um, {0, 0, -.12f}, {.06f, .06f, .18f}, 0x623b20);
  box(um, {0, -.07f, -.20f}, {.06f, .16f, .055f}, 0x623b20);
  // Sliding brass runner latch controlled by rope!
  float latchZ = mixf(0.84f, 1.30f, openAmt);
  box(um, {0, 0, latchZ}, {.095f, .095f, .095f}, 0xe6b848);

  // Cream nylon cord tying the latch down behind the bench to the puppy!
  V latchWorld = um(V(0, .06f, latchZ));
  V puppyMouth = benchPos + V(0.08f, 0.72f, 0.36f - ropePull * 0.04f);
  beam(M(), latchWorld, benchPos + V(0.08f, 0.46f, 0.62f), .022f, .022f, 0xf2e4c4);
  beam(M(), benchPos + V(0.08f, 0.46f, 0.62f), puppyMouth, .022f, .022f, 0xf2e4c4);

  // Crimson-red umbrella canopy (folds tightly when openAmt=0, springs into big lush red dome when openAmt=1!)
  V topTip(0, 0, 1.62f);
  box(um, topTip + V(0, 0, .07f), {.04f, .04f, .16f}, 0xc89a40);
  int redA = 0xd6242c, redB = 0xb81a22, redHi = 0xea363c;
  if (openAmt < 0.08f) {
   // Folded crimson umbrella sleeve
   box(um, {0, 0, 1.15f}, {.16f, .16f, .88f}, redA);
   box(um, {0, 0, 1.05f}, {.18f, .18f, .06f}, 0xf0c250);
  } else {
   float R = mixf(0.16f, 1.12f, openAmt);
   float drop = mixf(0.75f, 0.34f, openAmt);
   // 8 radially arrayed voxel crimson canopy wedges + gleaming gold rib tips!
   for (int k = 0; k < 8; k++) {
    float ang = k * (tau / 8.f);
    M wm = um * at(0, 0, 1.56f) * rz(ang);
    float tilt = atan2f(drop, R);
    M rib = wm * ry(tilt);
    box(rib, {R * .48f, 0, 0}, {R * .98f, R * .74f, .065f}, (k % 2 ? redA : redB));
    // Inner glowing rim highlight
    if (glowUnder) box(rib, {R * .44f, 0, -.04f}, {R * .75f, R * .48f, .035f}, 0xff7a52, 1);
    // Scalloped outer overhang + brass rib tip
    box(rib, {R * .96f, 0, -.05f}, {.12f, R * .78f, .09f}, redHi);
    box(rib, {R * 1.02f, 0, -.08f}, {.05f, .05f, .05f}, 0xe6b848);
   }
   // Top red crown cap
   box(um, {0, 0, 1.59f}, {.34f, .34f, .08f}, redHi);
   if (glowUnder) {
    lightB = um(V(0, -.06f, 1.24f));
    strB = 1.15f * openAmt;
   }
  }
 }

 void streetLamp(float x, float y, float h, bool litL) {
  M I; mat = 0;
  box(I, {x, y, h * .5f}, {.095f, .095f, h}, 0x222634);
  box(I, {x, y, .18f}, {.22f, .22f, .36f}, 0x1b1e2c);
  box(I, {x, y, h}, {.24f, .24f, .07f}, 0x1f2330);
  box(I, {x, y, h + .17f}, {.19f, .19f, .27f}, litL ? 0xffcf6e : 0x627084, litL ? 1 : 0);
  for (int i : {-1, 1}) for (int j : {-1, 1}) box(I, {x + i * .10f, y + j * .10f, h + .17f}, {.024f, .024f, .28f}, 0x1f2330);
  box(I, {x, y, h + .34f}, {.32f, .32f, .075f}, 0x252938);
 }

 // === SETTING: RAINY EUROPEAN COBBLESTONE PARK CORNER (Night / Warm Golden Afternoon Flashback) ===
 void rainyParkStreet(bool sunnyFlashback) {
  M I; mat = 0;
  for (int i = -14; i <= 14; i++) for (int j = -4; j <= 5; j++) {
   int c = sunnyFlashback ? pick({0x8e8478, 0x9a9084, 0x82786e}) : pick({0x3c465c, 0x46526a, 0x343d52});
   box(I, {i * 0.64f + (j % 2 ? 0.30f : 0.f), j * 0.54f, -.045f}, {0.61f, 0.51f, 0.09f}, c);
  }
  // Rain puddles reflecting amber light on wet cobblestones!
  if (!sunnyFlashback) {
   box(I, {-1.15f, 0.55f, .005f}, {1.05f, .62f, .012f}, 0x566c8c);
   box(I, {1.25f, 0.95f, .005f}, {.92f, .52f, .012f}, 0x62789a);
  }
  for (int si : {-1, 1}) {
   for (int i = -13; i <= 13; i++)
    box(I, {i * 1.0f, si * 3.85f, .04f}, {0.98f, 2.2f, .08f}, sunnyFlashback ? 0xa2988c : 0x525c72);
   for (int lx : {-5, 5, -10, 10}) streetLamp(float(lx), si * 2.85f, 1.92f, !sunnyFlashback);
   for (int j = -3; j <= 3; j++) {
    float hx = j * 3.85f, hy = si * 6.05f;
    M hm = at(hx, hy, 0.08f) * rz(si > 0 ? 0.f : pi);
    int wall = sunnyFlashback ? pick({0xd2be9e, 0xc8b496}) : pick({0x7e7678, 0x706a72, 0x867a74});
    int roof = sunnyFlashback ? 0x7a483c : pick({0x343e54, 0x443646});
    box(hm, {0, 0, 1.80f}, {3.55f, 3.0f, 3.6f}, wall);
    for (int k = 0; k < 7; k++) {
     box(hm, {0, 0, 3.60f + k * .22f}, {3.65f - k * .46f, 3.05f, .23f}, wall);
     for (int s : {-1, 1}) box(hm, {s * (1.85f - .24f * k), 0, 3.57f + k * .22f}, {.38f, 3.35f, .26f}, roof);
    }
    for (float wx : {-1.12f, 0.f, 1.12f}) for (float wz : {.98f, 2.58f}) {
     box(hm, {wx, -1.56f, wz}, {.76f, .14f, .92f}, 0x3a2c2a);
     if (wx == 0.f && wz < 1.5f) { box(hm, {0, -1.57f, .70f}, {.82f, .14f, 1.40f}, 0x4a3026); continue; }
     bool litW = !sunnyFlashback && ((j + int(wz)) % 2 == 0);
     box(hm, {wx, -1.64f, wz}, {.60f, .06f, .76f}, litW ? 0xffbf58 : (sunnyFlashback ? 0x6a8ab0 : 0x263244), litW ? 1 : 0);
    }
   }
  }
  // Cozy corner leafy park trees flanking the park bench area (far enough left/right so camera is ALWAYS clean!)
  for (float tx : {-3.4f, 3.4f}) {
   mat = 1; box(I, {tx, 3.25f, 1.15f}, {.34f, .34f, 2.30f}, 0x5c3c26);
   mat = 0;
   int lfA = sunnyFlashback ? 0x4a8238 : 0x244c34, lfB = sunnyFlashback ? 0x649e44 : 0x2f6040;
   box(I, {tx, 3.25f, 2.55f}, {1.65f, 1.65f, 1.25f}, lfA);
   box(I, {tx, 3.25f, 3.25f}, {1.15f, 1.15f, .85f}, lfB);
  }
 }

 // === CHARACTER 2: ADORABLE MICRO-VOXEL GOLDEN STRAY PUPPY ===
 void goldenPuppy(M m, float wagSpeed, float walk, bool holdRope, bool wet, bool happy) {
  mat = 3;
  float cy = walk >= 0 ? walk * tau : 0.f;
  float bob = walk >= 0 ? 0.02f * fabsf(cosf(cy)) : 0.f;
  int furA = wet ? 0xc28636 : 0xe4aa4e;
  int furB = wet ? 0xd29642 : 0xf2bf66;
  int earC = wet ? 0x8e5820 : 0xaa6c28;
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };

  M body = m * at(0, 0, 0.22f + bob);
  // Plump cute golden body + creamy chest tuft + red collar with gold tag!
  B(body, 0, 0, 0, .42f, .24f, .22f, furA);
  B(body, .15f, 0, -.01f, .16f, .21f, .19f, furB);
  B(body, .19f, 0, .06f, .12f, .24f, .055f, 0xc82a2e); // cute worn red collar!
  B(body, .24f, 0, .01f, .04f, .06f, .06f, 0xffd048); // tiny brass collar tag!

  // Four cute paws (animated when trotting!)
  for (int ix : {-1, 1}) for (int iy : {-1, 1}) {
   float lx = ix * .14f, ly = iy * .085f;
   float step = walk >= 0 ? .06f * sinf(cy + (ix * iy > 0 ? 0 : pi)) : 0.f;
   B(body, lx + step, ly, -.14f, .095f, .085f, .18f, furA);
   B(body, lx + step + .02f, ly, -.21f, .115f, .09f, .055f, furB);
  }

  // Super expressive wagging golden tail!
  M tail = body * at(-.22f, 0, .08f) * rz(0.55f * sinf(t * wagSpeed)) * ry(-0.65f);
  B(tail, -.08f, 0, .06f, .20f, .075f, .075f, furB);
  B(tail, -.16f, 0, .12f, .10f, .065f, .065f, 0xfff0c8);

  // Cute round Pixar voxel puppy head facing +X!
  M head = body * at(.22f, 0, .19f) * ry(holdRope ? -0.18f : (happy ? -0.12f : 0.04f)) * rz(0.08f * sinf(t * 2.8f));
  B(head, 0, 0, 0, .27f, .28f, .26f, furB);
  B(head, .15f, 0, -.045f, .11f, .15f, .11f, 0xf8d490); // muzzle
  B(head, .21f, 0, -.015f, .045f, .068f, .048f, 0x1c181c); // glossy black button nose!
  // Cute happy tongue or mouth holding rope!
  if (happy && !holdRope) B(head, .18f, 0, -.10f, .045f, .055f, .055f, 0xf27084);
  if (holdRope) B(head, .19f, 0, -.085f, .04f, .14f, .04f, 0xf2e4c4);

  // Big glossy Pixar puppy eyes & floppy velvet ears!
  mat = 2;
  for (int s : {-1, 1}) {
   float ey = s * .085f;
   B(head, .136f, ey, .025f, .02f, .072f, .076f, 0xfffaf2);
   B(head, .144f, ey, .022f, .024f, .054f, .064f, 0x1c1416);
   B(head, .154f, ey - .012f, .040f, .014f, .022f, .022f, 0xffffff); // sparkling catchlight!
   // Adorable floppy ears!
   M ear = head * at(-.02f, s * .155f, .04f) * rx(s * (happy ? 0.35f : 0.16f));
   B(ear, 0, s * .02f, -.08f, .12f, .065f, .20f, earC);
  }
  mat = 0;
 }

 // === CHARACTER 1: SIGNATURE MICRO-VOXEL BOY (Can stand/walk, sit on bench, or hug puppy!) ===
 void boy(M m, float pose, float feeling, float walk, float lookYaw, bool holdLantern, bool sit = false, bool hugRight = false) {
  mat = 2;
  float cycle = walk * tau, bob = (walk < 0 || sit) ? 0.f : .024f * abs(cosf(cycle));
  M h = m * at(0, 0, sit ? 0.44f : (.58f + bob));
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
   bool isHug = hugRight && (s == 1);
   float a = isHug ? -0.78f : (isL ? -0.36f : (walk >= 0 ? .55f * cosf(cycle) * s : -.18f));
   M upper = side * ry(a) * rx(isHug ? -0.35f : .14f * s);
   B(upper, 0, 0, -.085f, .128f, .128f, .215f, hdA);
   M fore = upper * at(0, 0, -.17f) * ry(isHug ? -0.45f : (isL ? -0.40f : -.22f));
   B(fore, 0, 0, -.075f, .122f, .126f, .155f, hdA);
   B(fore, 0, 0, -.148f, .130f, .132f, .036f, hdDk);
   B(fore, 0, 0, -.200f, .098f, .102f, .095f, 0xf8b684);
   if (isL) lanternProp(fore({.04f, 0, -.23f}), atan2f(m.x.y, m.x.x), 0.90f);

   if (sit) {
    // Seated thighs forward (+X) and calves hanging comfortably down!
    V knee(.28f, s * .10f, .01f), ankle(.30f, s * .10f, -.32f);
    beam(h, {0, s * .10f, 0}, knee, .142f, .142f, 0x283854);
    beam(h, knee, ankle, .118f, .118f, 0x23314a);
    M foot = h * at(.30f, s * .10f, -.39f);
    B(foot, .022f, 0, .058f, .21f, .125f, .078f, 0xb83834);
    B(foot, .022f, 0, .016f, .225f, .135f, .032f, 0xf4f0e8);
   } else {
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

 // === CHARACTER 3: KINDLY ELDERLY GRANDPA (Flashback Beat 7!) ===
 void oldGrandpa(M m) {
  mat = 2;
  M h = m * at(0, 0, 0.50f);
  M torso = h * ry(0.08f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  int coat = 0x6b4e38, vest = 0x8a6446;
  B(h, 0, 0, 0, .28f, .40f, .18f, 0x3c3430);
  B(torso, 0, 0, .26f, .30f, .44f, .48f, coat);
  B(torso, .02f, 0, .26f, .31f, .40f, .42f, vest);
  B(torso, .02f, 0, .48f, .28f, .36f, .10f, 0xb83834); // cozy crimson scarf!
  for (int s : {-1, 1}) {
   M arm = torso * at(0, s * .27f, .40f) * ry(s == 1 ? -0.58f : -0.30f);
   B(arm, 0, 0, -.16f, .14f, .14f, .34f, coat);
   B(arm, 0, 0, -.36f, .105f, .105f, .105f, 0xf2b890);
   V knee(.30f, s * .12f, 0.f), ankle(.32f, s * .12f, -.38f);
   beam(h, {0, s * .12f, 0}, knee, .16f, .16f, 0x3c3430);
   beam(h, knee, ankle, .14f, .14f, 0x342c28);
   B(h * at(.32f, s * .12f, -.44f), .03f, 0, .06f, .24f, .14f, .10f, 0x2c2220);
  }
  M face = torso * at(.02f, 0, .74f) * rz(-0.22f);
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
  // Warm brown wool flat cap!
  B(face, 0, 0, .21f, .44f, .46f, .12f, 0x563c28);
  B(face, .16f, 0, .17f, .22f, .38f, .04f, 0x422e1e);
  mat = 0;
 }

 // === 10-BEAT MASTER STORYBOARD FOR EP009 (0.00s -> 61.167s, 1468 frames) ===
 void scene() {
  gen.seed(20269);
  const V benchPos(0.0f, 2.05f, 0.08f);

  if (t < 6.34f) {
   // BEAT 1 (0.00..6.34s) — Hook: Crimson umbrella mounted behind wet park bench magically pops open in rain!
   float u = sm(0.f, 6.34f, t);
   float op = sm(1.2f, 2.4f, t);
   sceneMode = 1;
   rainyParkStreet(false);
   parkBench(benchPos);
   redUmbrella(benchPos, op, op, true);
   rainDrops(false, op > 0.5f, benchPos + V(0, 0.1f, 0));
   // Subtle hint of little puppy tucked right behind the bench!
   goldenPuppy(at(0.0f, 2.66f, 0.08f) * rz(-1.57f), 6.f, -1.f, true, true, false);
   view(mix(V(-1.75f, -1.45f, 1.56f), V(-0.92f, -0.45f, 1.38f), u),
        mix(V(0.0f, 2.05f, 1.24f), V(0.0f, 2.05f, 1.32f), u), 0.74f, 0.50f);

  } else if (t < 11.25f) {
   // BEAT 2 (6.34..11.25s) — Rumor of invisible hand behind bench! Atmospheric 3/4 view showing glowing umbrella & taut rope!
   float u = sm(6.34f, 11.25f, t);
   sceneMode = 1;
   rainyParkStreet(false);
   parkBench(benchPos);
   redUmbrella(benchPos, 1.0f, 1.0f, true);
   rainDrops(false, true, benchPos + V(0, 0.1f, 0));
   goldenPuppy(at(0.0f, 2.66f, 0.08f) * rz(-1.57f), 5.f, -1.f, true, true, false);
   view(mix(V(1.85f, -0.85f, 1.50f), V(1.25f, 0.05f, 1.34f), u),
        V(0.0f, 2.15f, 1.18f), 0.76f, 0.48f);

  } else if (t < 16.96f) {
   // BEAT 3 (11.25..16.96s) — Sudden downpour! Boy runs to bench and sits down shivering while umbrella is closed!
   float u = sm(11.25f, 16.96f, t);
   bool seated = t >= 14.2f;
   float runU = sm(11.4f, 14.1f, t);
   sceneMode = 1;
   rainyParkStreet(false);
   parkBench(benchPos);
   redUmbrella(benchPos, 0.0f, 0.0f, false);
   rainDrops(true, false, benchPos);
   goldenPuppy(at(0.0f, 2.66f, 0.08f) * rz(-1.57f), 6.f, -1.f, false, true, false);
   if (!seated) {
    float bx = mixf(-2.35f, -0.25f, runU);
    float by = mixf(0.95f, 1.48f, runU);
    boy(at(bx, by, 0.08f) * rz(-0.22f), 0.16f, -0.45f, t * 2.8f, 0.15f, true, false, false);
   } else {
    boy(at(-0.18f, 1.96f, 0.10f) * rz(-1.57f), 0.10f, -0.55f, -1.f, 0.0f, true, true, false);
   }
   view(mix(V(-1.75f, -0.85f, 1.48f), V(-1.05f, -0.35f, 1.38f), u),
        V(-0.15f, 1.95f, 1.18f), 0.76f, 0.48f);

  } else if (t < 22.93f) {
   // BEAT 4 (16.96..22.93s) — CLICK! Crimson umbrella pops wide open right over Boy! Boy gasps looking up!
   float u = sm(16.96f, 22.93f, t);
   float op = sm(17.7f, 18.6f, t);
   sceneMode = 1;
   rainyParkStreet(false);
   parkBench(benchPos);
   redUmbrella(benchPos, op, op, true);
   rainDrops(true, op > 0.5f, benchPos + V(0, 0.1f, 0));
   goldenPuppy(at(0.0f, 2.66f, 0.08f) * rz(-1.57f), 9.f, -1.f, true, true, false);
   boy(at(-0.18f, 1.96f, 0.10f) * rz(-1.57f), mixf(0.10f, -0.28f, sm(18.0f, 19.2f, t)), -0.35f, -1.f, 0.12f, true, true, false);
   view(mix(V(-1.15f, -0.45f, 1.38f), V(-0.65f, -0.15f, 1.44f), u),
        mix(V(-0.10f, 1.98f, 1.24f), V(-0.05f, 2.02f, 1.44f), u), 0.74f, 0.48f);

  } else if (t < 28.16f) {
   // BEAT 5 (22.93..28.16s) — Boy steps off bench to right edge, leaning forward holding lantern to peek behind bench!
   float u = sm(22.93f, 28.16f, t);
   sceneMode = 1;
   rainyParkStreet(false);
   parkBench(benchPos);
   redUmbrella(benchPos, 1.0f, 1.0f, true);
   rainDrops(false, true, benchPos + V(0, 0.1f, 0));
   goldenPuppy(at(0.08f, 2.74f, 0.08f) * rz(1.42f), 9.f, -1.f, true, true, false);
   boy(at(mixf(-0.98f, -1.06f, u), mixf(1.68f, 2.15f, u), 0.08f) * rz(0.45f), 0.32f, -0.45f, u < 0.7f ? t * 1.5f : -1.f, -0.15f, true, false, false);
   view(mix(V(1.65f, 0.75f, 1.42f), V(1.25f, 1.75f, 1.12f), u),
        mix(V(-0.15f, 2.10f, 1.05f), V(0.0f, 2.55f, 0.65f), u), 0.78f, 0.46f);

  } else if (t < 35.00f) {
   // BEAT 6 (28.16..35.00s) — WARM TWIST REVEAL! Adorable wet golden puppy behind bench holding rope tight in mouth!
   float u = sm(28.16f, 35.00f, t);
   sceneMode = 2;
   rainyParkStreet(false);
   parkBench(benchPos);
   redUmbrella(benchPos, 1.0f, 1.0f, true);
   rainDrops(false, true, benchPos + V(0, 0.1f, 0));
   // Puppy facing +Y camera cleanly so its adorable face, big eyes & rope in mouth are 100% hero!
   goldenPuppy(at(0.08f, 2.76f, 0.08f) * rz(1.48f), 14.f, -1.f, true, true, true);
   // Boy standing beside end of bench leaning down beaming 3/4 toward puppy & camera!
   boy(at(-0.92f, 2.68f, 0.08f) * rz(0.55f), 0.30f, 0.90f, -1.f, -0.15f, true, false, false);
   lightB = V(0.15f, 2.85f, 0.95f); strB = 1.45f;
   view(mix(V(0.65f, 4.25f, 1.02f), V(0.15f, 3.82f, 0.88f), u),
        V(-0.14f, 2.70f, 0.56f), 0.82f, 0.44f);

  } else if (t < 41.11f) {
   // BEAT 7 (35.00..41.11s) — WARM GOLDEN AFTERNOON FLASHBACK! Grandpa on bench teaching puppy to pull rope & open red umbrella!
   float u = sm(35.00f, 41.11f, t);
   float op = sm(36.8f, 38.0f, t);
   sceneMode = 4;
   rainyParkStreet(true);
   parkBench(benchPos);
   redUmbrella(benchPos, op, op, false);
   oldGrandpa(at(-0.34f, 1.98f, 0.08f) * rz(-1.57f));
   goldenPuppy(at(0.45f, 2.02f, 0.58f) * rz(-1.85f), 14.f, -1.f, op > 0.2f, false, true);
   view(mix(V(-1.45f, -0.75f, 1.50f), V(-0.45f, -0.35f, 1.44f), u),
        V(0.05f, 2.05f, 1.24f), 0.76f, 0.46f);

  } else if (t < 47.68f) {
   // BEAT 8 (41.11..47.68s) — Poignant rainy night: Bench empty, loyal golden puppy trots dutifully through rain behind the bench!
   float u = sm(41.11f, 47.68f, t);
   float trot = sm(41.6f, 45.8f, t);
   sceneMode = 2;
   rainyParkStreet(false);
   parkBench(benchPos);
   redUmbrella(benchPos, sm(46.0f, 47.2f, t), sm(45.8f, 47.0f, t), true);
   rainDrops(false, t > 46.5f, benchPos + V(0, 0.1f, 0));
   float px = mixf(2.25f, 0.12f, trot);
   float py = mixf(1.85f, 2.62f, trot);
   goldenPuppy(at(px, py, 0.08f) * rz(trot < 0.96f ? 2.85f : -1.57f), 8.f, trot < 0.96f ? t * 2.8f : -1.f, trot >= 0.96f, true, false);
   lightB = V(0.0f, 2.05f, 1.35f); strB = 1.25f;
   view(mix(V(1.75f, -0.85f, 1.42f), V(0.95f, -0.35f, 1.30f), u),
        V(0.25f, 2.15f, 0.88f), 0.76f, 0.48f);

  } else if (t < 53.72f) {
   // BEAT 9 (47.68..53.72s) — HEARTMELTING CLOSE-UP! Boy & golden puppy snuggled together on bench under glowing red umbrella!
   float u = sm(47.68f, 53.72f, t);
   sceneMode = 2;
   rainyParkStreet(false);
   parkBench(benchPos);
   redUmbrella(benchPos, 1.0f, 0.8f, true);
   rainDrops(false, true, benchPos + V(0, 0.1f, 0));
   // Boy seated left-center beaming & hugging right arm around golden puppy seated right beside him!
   boy(at(-0.34f, 1.98f, 0.10f) * rz(-1.42f), 0.04f, 1.0f, -1.f, -0.18f, false, true, true);
   goldenPuppy(at(0.26f, 1.98f, 0.58f) * rz(-1.75f), 18.f, -1.f, false, false, true);
   // Cozy brass lantern resting right on the left side of bench seat!
   lanternProp(V(-0.78f, 1.96f, 0.82f), 0.25f, 1.25f);
   view(mix(V(-0.85f, 0.15f, 1.28f), V(0.35f, 0.08f, 1.24f), u),
        V(-0.04f, 1.98f, 1.06f), 0.82f, 0.44f);

  } else {
   // BEAT 10 (53.72..61.167s) — Healing pull-back: Warm sanctuary under the glowing crimson umbrella in gentle night rain!
   float u = sm(53.72f, 61.167f, t);
   sceneMode = 2;
   rainyParkStreet(false);
   parkBench(benchPos);
   redUmbrella(benchPos, 1.0f, 0.8f, true);
   rainDrops(false, true, benchPos + V(0, 0.1f, 0));
   boy(at(-0.34f, 1.98f, 0.10f) * rz(-1.42f), 0.03f, 1.0f, -1.f, -0.15f, false, true, true);
   goldenPuppy(at(0.26f, 1.98f, 0.58f) * rz(-1.75f), 16.f, -1.f, false, false, true);
   lanternProp(V(-0.78f, 1.96f, 0.82f), 0.25f, 1.30f);
   view(mix(V(-0.75f, -0.45f, 1.38f), V(-1.85f, -2.05f, 1.82f), u),
        mix(V(0.0f, 2.00f, 1.15f), V(0.0f, 2.05f, 1.28f), u), 0.72f, 0.54f);
  }
 }
};

int main(int c, char** v) {
#ifdef _WIN32
 _setmode(_fileno(stdout), _O_BINARY);
#endif
 int w = c > 1 ? atoi(v[1]) : 540, h = w * 16 / 9;
 bool a = c > 2 && v[2][0] == 'a';
 int N = 1468; // 61.167s @ 24fps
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
 P.render(w, h, c > 2 ? atof(v[2]) : 31.0f);
 for (int i = 0; i < w * h; i++) {
  img[i * 3] = clamp(int(P.out[i].x), 0, 255);
  img[i * 3 + 1] = clamp(int(P.out[i].y), 0, 255);
  img[i * 3 + 2] = clamp(int(P.out[i].z), 0, 255);
 }
 printf("P6\n%d %d\n255\n", w, h);
 fwrite(img.data(), 1, w * h * 3, stdout);
}
