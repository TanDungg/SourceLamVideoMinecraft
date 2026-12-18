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

 int sceneMode = 1; // 1 = twilight dusk cobblestone lane, 2 = warm golden bookshop glow
 V lightA = {0, 0, -50.f}; float strA = 0.f;
 V lightB = {0, 0, -50.f}; float strB = 0.f;

 mt19937 gen{20275};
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
   ? mix(V(78, 86, 126), V(16, 26, 62), sat(r.z * 2.2f))
   : mix(V(50, 68, 112), V(12, 20, 50), sat(r.z * 2.3f));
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
  } else {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 1.08f : 0.88f;
   c = c * V(.90f, .86f, .90f) * chBoost + V(14, 11, 14);
  }

  float fogRate = (sceneMode == 1) ? 0.025f : 0.016f;
  float haze = 1.f - expf(-max(0.f, z - 4.0f) * fogRate);
  V fogCol = (sceneMode == 2) ? V(74, 80, 116) : V(54, 72, 114);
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

 // === HERO PROP: GLOWING GLASS COIN JAR FULL OF SPARKLING GOLD COINS & GREEN BILLS ===
 void coinJar(V p, float sc = 1.f, bool sparkle = true) {
  M jm = at(p.x, p.y, p.z);
  mat = 0;
  // Glass rim & wooden lid base
  box(jm, {0, 0, .03f * sc}, {.32f * sc, .32f * sc, .05f * sc}, 0xc8e4f0);
  // Glass corner pillars framing glowing heap of gold coins inside!
  for (int ix : {-1, 1}) for (int iy : {-1, 1})
   box(jm, {ix * .145f * sc, iy * .145f * sc, .22f * sc}, {.035f * sc, .035f * sc, .36f * sc}, 0xd8f0fc, 1);
  // Glowing stacked golden coins inside jar!
  box(jm, {0, 0, .14f * sc}, {.24f * sc, .24f * sc, .20f * sc}, 0xffca48, 1);
  box(jm, {.04f * sc, -.04f * sc, .26f * sc}, {.14f * sc, .14f * sc, .08f * sc}, 0xffe478, 1);
  // Crisp folded green kindness bills tucked inside!
  box(jm, {-.06f * sc, .02f * sc, .28f * sc}, {.08f * sc, .12f * sc, .14f * sc}, 0x56c86e, 1);
  box(jm, {0, 0, .41f * sc}, {.26f * sc, .26f * sc, .06f * sc}, 0xc8e4f0); // open jar neck rim!
  if (sparkle) {
   for (int k = 0; k < 4; k++) {
    float ph = fmodf(t * 0.65f + k * 0.25f, 1.f);
    box(jm, {cosf(k * 1.7f + t) * .16f * sc, sinf(k * 1.7f + t) * .16f * sc, (.32f + ph * .35f) * sc},
        {.045f * sc, .045f * sc, .045f * sc}, 0xfff0a0, 1);
   }
  }
 }

 // === COLORFUL ROW OF VINTAGE HARDCOVER BOOKS ===
 void bookRow(V p, float width, int count) {
  int cols[6] = {0xc23836, 0x2c6878, 0xd89c36, 0x3c7648, 0x7a4468, 0x9c5634};
  float bw = width / max(1, count);
  for (int k = 0; k < count; k++) {
   float bh = 0.24f + ((k * 7) % 3) * 0.045f;
   box(M(), {p.x - width * .5f + (k + .5f) * bw, p.y, p.z + bh * .5f}, {bw * .86f, .18f, bh}, cols[(k + int(p.z * 5)) % 6]);
  }
 }

 void streetLamp(float x, float y, float h) {
  M I; mat = 0;
  box(I, {x, y, h * .5f}, {.095f, .095f, h}, 0x222634);
  box(I, {x, y, .18f}, {.22f, .22f, .36f}, 0x1b1e2c);
  box(I, {x, y, h}, {.24f, .24f, .07f}, 0x1f2330);
  box(I, {x, y, h + .17f}, {.19f, .19f, .27f}, 0xffcf6e, 1);
  for (int i : {-1, 1}) for (int j : {-1, 1}) box(I, {x + i * .10f, y + j * .10f, h + .17f}, {.024f, .024f, .28f}, 0x1f2330);
  box(I, {x, y, h + .34f}, {.32f, .32f, .075f}, 0x252938);
 }

 // === SETTING 1: DUSK COBBLESTONE LANE + WARM GLOWING VINTAGE BOOKSHOP STOREFRONT ===
 void bookshopStreet() {
  M I; mat = 0;
  for (int i = -14; i <= 14; i++) for (int j = -4; j <= 4; j++) {
   int c = pick({0x424a60, 0x4c566e, 0x3a4256});
   box(I, {i * 0.64f + (j % 2 ? 0.30f : 0.f), j * 0.54f, -.045f}, {0.61f, 0.51f, 0.09f}, c);
  }
  for (int si : {-1, 1}) {
   for (int i = -13; i <= 13; i++) box(I, {i * 1.0f, si * 3.45f, .04f}, {0.98f, 2.2f, .08f}, 0x5c6478);
   for (int lx : {-5, 5, -10, 10}) streetLamp(float(lx), si * 2.48f, 1.92f);
  }

  // HERO VINTAGE WOODEN BOOKSHOP STOREFRONT (x = 0, y = 4.65)!
  M bm = at(0.f, 4.65f, 0.08f);
  mat = 1;
  box(bm, {0, 0, 1.95f}, {4.2f, 3.0f, 3.9f}, 0x623b24);
  for (int k = 0; k < 7; k++) {
   box(bm, {0, 0, 3.90f + k * .22f}, {4.2f - k * .56f, 2.98f, .23f}, 0x623b24); // SOLID gable!
   for (int s : {-1, 1}) box(bm, {s * (2.15f - .28f * k), 0, 3.90f + k * .22f}, {.42f, 3.35f, .26f}, 0x364256);
  }
  // Glowing bay display window (backdrop at y_world = 3.12, colorful books & glowing coin jar cleanly IN FRONT at y_world = 2.98!)
  box(bm, {-.25f, -1.52f, 1.55f}, {2.45f, .08f, 1.72f}, 0x3a2214);
  box(bm, {-.25f, -1.57f, 1.55f}, {2.18f, .06f, 1.48f}, 0x865632);
  box(bm, {-.25f, -1.66f, .86f}, {2.24f, .28f, .08f}, 0x4c2e1c); // display window ledge
  box(bm, {-.25f, -1.66f, 1.52f}, {2.14f, .22f, .06f}, 0x5c3822); // upper display book shelf
  // Warm golden doorway on right (x = 1.48)
  box(bm, {1.48f, -1.55f, 1.05f}, {.86f, .12f, 1.98f}, 0xffcc64, 1);
  // Hanging golden coin-heart plaque above window!
  box(bm, {-.25f, -1.66f, 2.68f}, {2.55f, .16f, .44f}, 0x342014);
  mat = 0;
  box(bm, {-.25f, -1.76f, 2.68f}, {2.15f, .05f, .24f}, 0xffd258, 1);
  // Twinkling fairy lights across window top + colorful stacked books + glowing coin jar!
  for (int k = -4; k <= 4; k++) box(bm, {-.25f + k * .24f, -1.72f, 2.24f}, {.06f, .06f, .06f}, 0xffe488, 1);
  bookRow({-.25f, 2.98f, 1.62f}, 2.02f, 14);
  bookRow({-.88f, 2.98f, .96f}, 0.72f, 5);
  bookRow({.42f, 2.98f, .96f}, 0.72f, 5);
  coinJar({-.22f, 2.98f, .98f}, 1.15f, true);
  lightB = V(-.20f, 2.75f, 1.55f); strB = 1.50f;

  for (float hx : {-4.4f, 4.4f}) {
   M hm = at(hx, 4.95f, 0.08f);
   box(hm, {0, 0, 1.75f}, {3.6f, 3.0f, 3.5f}, 0x767074);
   for (int k = 0; k < 6; k++) for (int s : {-1, 1}) box(hm, {s * (1.85f - .26f * k), 0, 3.50f + k * .22f}, {.40f, 3.3f, .26f}, 0x3a4258);
   for (float wx : {-.95f, .95f}) box(hm, {wx, -1.56f, 1.75f}, {.62f, .08f, .78f}, 0xffbe58, 1);
  }
 }

 // === SETTING 2: COZY GOLDEN BOOKSHOP INTERIOR (SOLID CEILING + FLOOR-TO-CEILING BOOKSHELVES!) ===
 void bookshopInterior() {
  M I; mat = 1;
  box(I, {0, 0, -.05f}, {7.0f, 7.0f, .10f}, 0x644028);
  box(I, {0, 0, 3.35f}, {7.0f, 7.0f, .18f}, 0x4e301e); // SOLID ceiling!
  box(I, {0, 2.85f, 1.65f}, {7.0f, .22f, 3.40f}, 0x724b32);
  for (int sx : {-1, 1}) box(I, {sx * 2.85f, 0, 1.65f}, {.22f, 7.0f, 3.40f}, 0x66422c);
  // Towering back bookshelves brimming with colorful vintage books!
  for (float bz : {.65f, 1.25f, 1.85f, 2.45f}) {
   box(I, {0, 2.62f, bz}, {4.6f, .36f, .07f}, 0x4e2e1a);
   bookRow({0, 2.58f, bz + .04f}, 4.2f, 26);
  }
  // Wooden checkout counter (x = 0, y = 1.45, z_top = 0.86)
  box(I, {0, 1.45f, .82f}, {2.35f, .96f, .08f}, 0x865634);
  box(I, {0, 1.45f, .40f}, {2.22f, .86f, .80f}, 0x643e26);
  // Warm golden ceiling lamp!
  mat = 0;
  box(I, {0, 1.45f, 2.68f}, {.46f, .46f, .26f}, 0xffe48c, 1);
  lightB = V(0.f, 1.45f, 2.15f); strB = 1.70f;
 }

 // === CHARACTER 1: SIGNATURE MICRO-VOXEL BOY (Hold single coin OR hug bright red storybook!) ===
 void boy(M m, float pose, float feeling, float walk, float lookYaw, bool holdLantern, bool holdCoin = false, bool hugBook = false) {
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

  if (hugBook) {
   // Bright crimson-red hardcover storybook hugged proudly against Boy's chest!
   box(torso, {.19f, 0, .20f}, {.08f, .28f, .34f}, 0xc82c32);
   box(torso, {.235f, 0, .24f}, {.02f, .16f, .06f}, 0xffd258, 1); // gold title band!
  }

  for (int s : {-1, 1}) {
   M side = torso * at(0, s * .225f, .325f);
   bool isL = holdLantern && (s == -1);
   bool isC = holdCoin && (s == 1);
   float a = hugBook ? -0.68f : (isC ? -1.05f : (isL ? -0.36f : (walk >= 0 ? .55f * cosf(cycle) * s : -.18f)));
   M upper = side * ry(a) * rx(hugBook ? -s * 0.28f : .14f * s);
   B(upper, 0, 0, -.085f, .128f, .128f, .215f, hdA);
   M fore = upper * at(0, 0, -.17f) * ry(hugBook ? -0.55f : (isC ? -0.45f : (isL ? -0.40f : -.22f)));
   B(fore, 0, 0, -.075f, .122f, .126f, .155f, hdA);
   B(fore, 0, 0, -.148f, .130f, .132f, .036f, hdDk);
   B(fore, 0, 0, -.200f, .098f, .102f, .095f, 0xf8b684);
   if (isL) lanternProp(fore({.04f, 0, -.23f}), atan2f(m.x.y, m.x.x), 0.90f);
   if (isC) box(fore, {.05f, 0, -.24f}, {.04f, .11f, .11f}, 0xffd648, 1); // single gleaming gold coin!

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

 // === CHARACTER 2: KINDLY BESPECTACLED BOOKSHOP AUNT ===
 void bookshopAunt(M m, bool dropCoin, bool handBook) {
  mat = 2;
  M h = m * at(0, 0, 0.74f);
  M torso = h * ry(0.06f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  int card = 0xd69648, dress = 0x386a66;
  B(h, 0, 0, -.12f, .34f, .46f, .52f, dress); // cozy skirt
  B(torso, 0, 0, .26f, .29f, .42f, .46f, card); // warm knitted cardigan!
  B(torso, .15f, 0, .24f, .04f, .26f, .42f, 0xf6eed8); // cream blouse front
  for (int s : {-1, 1}) {
   bool isR = (s == 1);
   float a = (isR && dropCoin) ? -1.15f : ((!isR && handBook) ? -0.95f : -.24f);
   M arm = torso * at(0, s * .26f, .40f) * ry(a);
   B(arm, 0, 0, -.16f, .13f, .13f, .32f, card);
   B(arm, 0, 0, -.34f, .098f, .098f, .098f, 0xf8c298);
   if (isR && dropCoin) box(arm, {.05f, 0, -.38f}, {.04f, .10f, .10f}, 0xffd648, 1);
   if (!isR && handBook) box(arm, {.06f, 0, -.38f}, {.08f, .24f, .30f}, 0xc82c32);
  }
  M face = torso * at(.02f, 0, .72f);
  B(face, 0, 0, 0, .38f, .40f, .38f, 0xf8c49a);
  for (int s : {-1, 1}) {
   float y = s * .096f;
   B(face, .202f, s * .140f, -.075f, .018f, .072f, .032f, 0xfc9488);
   B(face, .204f, y, -.008f, .016f, .080f, .080f, 0xfff8f2);
   B(face, .212f, y, -.010f, .020f, .052f, .070f, 0x2a1e1e);
   B(face, .222f, y - .012f, .008f, .011f, .022f, .022f, 0xffffff);
   // Warm round brass reading spectacles!
   B(face, .228f, y, -.008f, .014f, .102f, .015f, 0xc89a3c);
   B(face, .228f, y, -.054f, .014f, .102f, .015f, 0xc89a3c);
  }
  B(face, .212f, 0, -.124f, .020f, .086f, .022f, 0xb8464c); // warm radiant smile!
  mat = 3;
  B(face, -.04f, 0, .18f, .42f, .46f, .15f, 0x5c3624); // warm chestnut hair
  B(face, -.16f, 0, .02f, .14f, .44f, .32f, 0x5c3624);
  B(face, -.16f, 0, .26f, .22f, .22f, .20f, 0x4c2c1c); // neat hair bun!
  mat = 0;
 }

 // === CHARACTER 3: GENEROUS BUSINESSMAN CUSTOMER (Beat 8) ===
 void generousMan(M m, bool dropBill) {
  mat = 2;
  M h = m * at(0, 0, 0.78f);
  M torso = h * ry(0.06f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  B(h, 0, 0, 0, .28f, .40f, .18f, 0x262c38);
  B(torso, 0, 0, .26f, .30f, .44f, .48f, 0x323b4a); // neat charcoal overcoat
  B(torso, .155f, 0, .28f, .03f, .08f, .34f, 0xa8343a); // warm red necktie
  for (int s : {-1, 1}) {
   float a = (dropBill && s == 1) ? -1.15f : -.22f;
   M arm = torso * at(0, s * .27f, .42f) * ry(a);
   B(arm, 0, 0, -.16f, .14f, .14f, .34f, 0x323b4a);
   B(arm, 0, 0, -.36f, .105f, .105f, .105f, 0xf2ba92);
   if (dropBill && s == 1) box(arm, {.05f, 0, -.40f}, {.04f, .18f, .11f}, 0x56d470, 1); // glowing crisp green bill!
   if (s == -1) box(arm, {.05f, 0, -.38f}, {.06f, .20f, .26f}, 0x32687c); // slim blue book
   beam(h, {0, s * .12f, 0}, {0, s * .12f, -.66f}, .16f, .16f, 0x262c38);
   B(m * at(0, s * .12f, 0), .03f, 0, .06f, .24f, .14f, .10f, 0x221c1a);
  }
  M face = torso * at(.02f, 0, .74f);
  B(face, 0, 0, 0, .40f, .42f, .40f, 0xf4bc92);
  for (int s : {-1, 1}) {
   float y = s * .10f;
   B(face, .212f, y, -.008f, .016f, .078f, .078f, 0xfff8f2);
   B(face, .220f, y, -.010f, .020f, .052f, .068f, 0x241818);
  }
  B(face, .218f, 0, -.126f, .020f, .082f, .020f, 0xa24246);
  mat = 3;
  B(face, -.04f, 0, .20f, .44f, .46f, .14f, 0x2a2428);
  mat = 0;
 }

 // === 10-BEAT MASTER STORYBOARD FOR EP015 (0.00s -> 63.417s, 1522 frames) ===
 void scene() {
  gen.seed(20275);

  if (t < 7.00f) {
   // BEAT 1 (0.00..7.00s) — Hook: Dusk cobblestone lane, glowing antique bookshop window with colorful books & sparkling coin jar!
   float u = sm(0.f, 7.00f, t);
   sceneMode = 1;
   bookshopStreet();
   view(mix(V(-1.75f, -0.85f, 1.75f), V(-0.45f, 0.35f, 1.56f), u),
        V(-0.20f, 3.05f, 1.52f), 0.74f, 0.48f);

  } else if (t < 12.31f) {
   // BEAT 2 (7.00..12.31s) — Skeptical town passerby glancing at the glowing "Pay What You Can" bookshop window!
   float u = sm(7.00f, 12.31f, t);
   sceneMode = 1;
   bookshopStreet();
   generousMan(at(mixf(-2.45f, 1.85f, u), 1.35f, 0.08f) * rz(-0.25f), false);
   view(mix(V(1.25f, -0.85f, 1.62f), V(-0.65f, -0.55f, 1.56f), u),
        V(-0.20f, 2.85f, 1.48f), 0.74f, 0.48f);

  } else if (t < 18.77f) {
   // BEAT 3 (12.31..18.77s) — Boy holds up ONE gleaming gold coin outside the warm glowing bookshop window!
   float u = sm(12.31f, 18.77f, t);
   sceneMode = 1;
   bookshopStreet();
   boy(at(-0.95f, 1.55f, 0.08f) * rz(-0.75f), 0.06f, -0.25f, -1.f, -0.20f, true, true, false);
   view(mix(V(-1.75f, -0.45f, 1.48f), V(-0.45f, -0.25f, 1.44f), u),
        V(-0.45f, 2.45f, 1.32f), 0.76f, 0.46f);

  } else if (t < 25.20f) {
   // BEAT 4 (18.77..25.20s) — INSIDE COZY BOOKSHOP! Boy hugs crimson storybook & shyly holds out 1 gold coin at counter!
   float u = sm(18.77f, 25.20f, t);
   sceneMode = 2;
   bookshopInterior();
   coinJar({0.0f, 1.35f, 0.86f}, 1.05f, true);
   bookshopAunt(at(0.45f, 2.08f, 0.05f) * rz(-1.75f), false, false);
   boy(at(-0.72f, 0.75f, 0.05f) * rz(0.95f), 0.06f, -0.10f, -1.f, -0.15f, false, true, true);
   view(mix(V(-1.45f, -0.95f, 1.54f), V(-0.55f, -0.65f, 1.48f), u),
        V(-0.05f, 1.55f, 1.24f), 0.76f, 0.46f);

  } else if (t < 31.79f) {
   // BEAT 5 (25.20..31.79s) — WARM TWIST REVEAL! Kindly Bookshop Aunt smiles brightly dropping Boy's coin into the glowing glass jar!
   float u = sm(25.20f, 31.79f, t);
   sceneMode = 2;
   bookshopInterior();
   coinJar({-0.38f, 1.35f, 0.86f}, 1.10f, true);
   bookshopAunt(at(0.32f, 2.08f, 0.05f) * rz(-1.68f), true, true);
   view(mix(V(-0.75f, -0.15f, 1.52f), V(0.35f, -0.05f, 1.48f), u),
        V(0.02f, 1.68f, 1.28f), 0.80f, 0.44f);

  } else if (t < 36.67f) {
   // BEAT 6 (31.79..36.67s) — Radiant macro close-up of the sparkling glass coin jar brimming with golden coins & green kindness bills!
   float u = sm(31.79f, 36.67f, t);
   sceneMode = 2;
   bookshopInterior();
   coinJar({0.0f, 1.35f, 0.86f}, 1.35f, true);
   bookshopAunt(at(0.32f, 2.12f, 0.05f) * rz(-1.65f), false, false);
   lightB = V(0.f, 1.15f, 1.35f); strB = 1.65f;
   view(mix(V(-0.55f, 0.15f, 1.32f), V(0.45f, 0.20f, 1.28f), u),
        V(0.0f, 1.38f, 1.16f), 0.88f, 0.40f);

  } else if (t < 42.93f) {
   // BEAT 7 (36.67..42.93s) — Boy beams proudly hugging his crimson book beside the counter as Bookshop Aunt smiles warmly!
   float u = sm(36.67f, 42.93f, t);
   sceneMode = 2;
   bookshopInterior();
   coinJar({0.05f, 1.35f, 0.86f}, 1.10f, true);
   bookshopAunt(at(0.55f, 2.08f, 0.05f) * rz(-1.85f), false, false);
   boy(at(-0.75f, 0.85f, 0.05f) * rz(-0.75f), 0.02f, 1.0f, -1.f, -0.15f, false, false, true);
   view(mix(V(-1.15f, -0.55f, 1.48f), V(0.25f, -0.45f, 1.44f), u),
        V(-0.08f, 1.50f, 1.24f), 0.76f, 0.44f);

  } else if (t < 49.27f) {
   // BEAT 8 (42.93..49.27s) — Generous Businessman customer picks a slim blue book & smiling drops a crisp green bill into the sparkling jar!
   float u = sm(42.93f, 49.27f, t);
   sceneMode = 2;
   bookshopInterior();
   coinJar({0.0f, 1.35f, 0.86f}, 1.15f, true);
   bookshopAunt(at(0.62f, 2.08f, 0.05f) * rz(-1.95f), false, false);
   generousMan(at(-0.55f, 0.72f, 0.05f) * rz(0.85f), true);
   view(mix(V(1.15f, -0.65f, 1.54f), V(0.45f, -0.45f, 1.48f), u),
        V(-0.05f, 1.45f, 1.24f), 0.76f, 0.46f);

  } else if (t < 55.43f) {
   // BEAT 9 (49.27..55.43s) — Boy steps out onto starry cobblestone lane hugging his crimson book proudly with the biggest smile!
   float u = sm(49.27f, 55.43f, t);
   sceneMode = 2;
   bookshopStreet();
   boy(at(mixf(0.95f, -0.35f, u), 1.45f, 0.08f) * rz(-1.35f), 0.02f, 1.0f, t * 1.3f, -0.18f, false, false, true);
   view(mix(V(0.45f, -0.45f, 1.44f), V(-0.95f, -0.35f, 1.42f), u),
        V(mixf(0.65f, -0.35f, u), 1.55f, 1.22f), 0.80f, 0.44f);

  } else {
   // BEAT 10 (55.43..63.417s) — Healing pull-back: Boy walking joyfully past the glowing vintage bookshop & sparkling coin jar!
   float u = sm(55.43f, 63.417f, t);
   sceneMode = 2;
   bookshopStreet();
   boy(at(mixf(-0.35f, -1.65f, u), 1.35f, 0.08f) * rz(-1.25f), 0.02f, 1.0f, t * 1.1f, -0.15f, false, false, true);
   view(mix(V(-0.55f, -1.05f, 1.58f), V(-2.05f, -2.45f, 2.05f), u),
        mix(V(-0.25f, 2.35f, 1.46f), V(-0.15f, 2.65f, 1.58f), u), 0.72f, 0.54f);
  }
 }
};

int main(int c, char** v) {
#ifdef _WIN32
 _setmode(_fileno(stdout), _O_BINARY);
#endif
 int w = c > 1 ? atoi(v[1]) : 540, h = w * 16 / 9;
 bool a = c > 2 && v[2][0] == 'a';
 int N = 1522; // 63.417s @ 24fps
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
 P.render(w, h, c > 2 ? atof(v[2]) : 28.0f);
 for (int i = 0; i < w * h; i++) {
  img[i * 3] = clamp(int(P.out[i].x), 0, 255);
  img[i * 3 + 1] = clamp(int(P.out[i].y), 0, 255);
  img[i * 3 + 2] = clamp(int(P.out[i].z), 0, 255);
 }
 printf("P6\n%d %d\n255\n", w, h);
 fwrite(img.data(), 1, w * h * 3, stdout);
}
