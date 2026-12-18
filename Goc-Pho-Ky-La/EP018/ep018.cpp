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
 mt19937 gen{20278};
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
   ? mix(V(74, 82, 122), V(16, 24, 58), sat(r.z * 2.2f))
   : mix(V(56, 72, 118), V(12, 20, 52), sat(r.z * 2.2f));
  if (r.z > .08f) {
   float st = tile(r.x * 46.f / max(.1f, r.z), r.y * 46.f / max(.1f, r.z));
   if (st > 0.964f) base = base + V(150, 162, 202) * ((st - 0.964f) * 20.f);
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
   c = c + V(146, 104, 34) * (fall * ndl * lstr);
  };
  addPt(lightA, strA, 4.4f);
  addPt(lightB, strB, 5.8f);
  V tint = (sceneMode == 2) ? V(1.00f, .92f, .84f) : V(.82f, .86f, .98f);
  c = c * tint + V(10, 11, 18);
  float haze = 1 - expf(-max(0.f, z - 6.0f) * .022f);
  return mix(c, (sceneMode == 2 ? V(72, 58, 48) : V(58, 72, 108)), haze);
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

 // === SIGNATURE NARRATOR BOY ===
 void boy(M m, float pose, float feeling, float walk, float lookYaw, bool holdLantern, bool pointUp = false) {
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
   bool isP = pointUp && (s == 1);
   float a = isP ? -2.25f : (isL ? -0.36f : (walk >= 0 ? .55f * cosf(cycle) * s : -.18f));
   M upper = side * ry(a) * rx(.14f * s);
   B(upper, 0, 0, -.085f, .128f, .128f, .215f, hdA);
   M fore = upper * at(0, 0, -.17f) * ry(isP ? -0.15f : (isL ? -0.40f : -.22f));
   B(fore, 0, 0, -.075f, .122f, .126f, .155f, hdA);
   B(fore, 0, 0, -.148f, .130f, .132f, .036f, hdDk);
   B(fore, 0, 0, -.200f, .098f, .102f, .095f, 0xf8b684);
   if (isL) lanternProp(fore({.04f, 0, -.23f}), atan2f(m.x.y, m.x.x), 0.95f);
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

 // === CHARACTER 2: KINDLY RETIRED SAILOR GRANDFATHER IN NAVY CABLE-KNIT SWEATER ===
 void sailorGrandpa(M m, bool pointDown) {
  mat = 2;
  M h = m * at(0, 0, .72f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  B(h, 0, 0, -.32f, .28f, .40f, .64f, 0x383e48);
  B(h, 0, 0, .24f, .32f, .46f, .52f, 0x264472); // cozy navy sailor sweater!
  B(h, .02f, 0, .48f, .28f, .34f, .10f, 0x1e385e);
  for (int s : {-1, 1}) {
   float a = (pointDown && s == -1) ? -1.15f : -0.35f;
   M arm = h * at(0, s * .28f, .36f) * ry(a) * rx(s * .14f);
   B(arm, 0, 0, -.15f, .13f, .13f, .30f, 0x264472);
   B(arm, 0, 0, -.32f, .11f, .11f, .11f, 0xf6be94);
  }
  M face = h * at(.02f, 0, .74f);
  B(face, 0, 0, 0, .38f, .40f, .38f, 0xf6be94);
  B(face, .16f, 0, -.16f, .16f, .34f, .20f, 0xeef2f8); // bushy white captain beard!
  B(face, .20f, 0, -.08f, .06f, .24f, .06f, 0xf6faff);
  for (int s : {-1, 1}) {
   B(face, .20f, s * .10f, .03f, .02f, .08f, .07f, 0xfff8f0);
   B(face, .21f, s * .10f, .03f, .02f, .05f, .06f, 0x221a22);
   B(face, -.04f, s * .21f, .05f, .18f, .06f, .18f, 0xe8ecf4);
  }
  // Classic Navy Sailor Cap with gold anchor trim!
  B(face, -.02f, 0, .20f, .44f, .46f, .14f, 0x1e3256);
  B(face, .18f, 0, .14f, .18f, .40f, .05f, 0x14223a);
  B(face, .20f, 0, .20f, .05f, .12f, .06f, 0xffd24c);
  mat = 0;
 }

 // === SETTING 1: MISTY STARRY INLAND HILLTOP & TALL RED-AND-WHITE LIGHTHOUSE ===
 void inlandHilltop(float beamAng, bool showWalkers, bool blinkFlash) {
  M I; mat = 0;
  // Rolling grassy hilltop & winding cobblestone footpath (NO ocean — pure inland pine hills!)
  for (int i = -12; i <= 12; i++) for (int j = -4; j <= 8; j++) {
   float hillZ = sm(0.5f, 6.0f, float(j)) * 0.65f;
   bool isPath = (abs(i - int(sinf(j * 0.5f) * 1.2f)) <= 1 && j <= 5);
   int c = isPath ? pick({0x6e7482, 0x7c8290}) : pick({0x2a4e36, 0x325a3e, 0x244430});
   box(I, {i * .78f, j * .76f, -.05f + hillZ}, {.77f, .75f, .12f}, c);
  }
  // Distant misty dark-green inland mountain hills & cozy valley cottages with warm windows!
  box(I, {-5.5f, 11.5f, 1.4f}, {10.5f, 3.8f, 3.6f}, 0x243a44);
  box(I, {5.5f, 12.0f, 1.6f}, {10.5f, 3.8f, 4.0f}, 0x1e323c);
  for (V cp : {V(-3.4f, 8.2f, .5f), V(-1.8f, 8.8f, .5f), V(2.9f, 7.6f, .5f)}) {
   box(I, cp + V(0, 0, .45f), {1.15f, .95f, .90f}, 0x5c524c);
   box(I, cp + V(0, 0, 1.05f), {1.35f, 1.15f, .35f}, 0x343e52);
   box(I, cp + V(0, -.50f, .45f), {.32f, .08f, .34f}, 0xffcc58, 1);
  }
  // Dark alpine pine trees framing the inland hilltop!
  for (float tx : {-3.6f, -2.4f, 3.4f, 4.5f}) {
   mat = 1; box(I, {tx, 5.2f, .95f}, {.34f, .34f, 1.9f}, 0x3e2a1e);
   mat = 0;
   box(I, {tx, 5.2f, 2.05f}, {1.65f, 1.65f, 1.1f}, 0x1e4434);
   box(I, {tx, 5.2f, 3.05f}, {1.15f, 1.15f, .95f}, 0x265440);
  }
  // TALL ICONIC RED-AND-WHITE STRIPED INLAND LIGHTHOUSE on hilltop (x = 0.55, y = 5.45, z = 0.55)!
  M lh = at(0.55f, 5.45f, 0.55f);
  for (int k = 0; k < 6; k++) {
   float w = 1.62f - k * 0.12f;
   box(lh, {0, 0, .35f + k * .68f}, {w, w, .68f}, (k % 2 ? 0xd83a36 : 0xf4ece0));
  }
  box(lh, {0, -.84f, .55f}, {.48f, .10f, .92f}, 0x5c3822); // wooden lighthouse door!
  box(lh, {0, -.74f, 1.85f}, {.34f, .10f, .42f}, 0xffd264, 1); // glowing tower window
  box(lh, {0, -.64f, 3.25f}, {.30f, .10f, .38f}, 0xffd264, 1);
  // Black iron gallery deck + radiant glowing glass lantern dome + red conical cap!
  box(lh, {0, 0, 4.46f}, {1.38f, 1.38f, .14f}, 0x242832);
  box(lh, {0, 0, 4.92f}, {.92f, .92f, .78f}, 0xffe47c, 1); // RADIANT LANTERN DOME!
  box(lh, {0, 0, 5.46f}, {1.10f, 1.10f, .36f}, 0xc8322e);
  box(lh, {0, 0, 5.78f}, {.56f, .56f, .30f}, 0xd83a36);
  // SWEEPING LUMINOUS GOLDEN LIGHTHOUSE BEAM slicing across the misty twilight sky!
  V lampCenter = lh({0, 0, 4.92f});
  V dir(cosf(beamAng), sinf(beamAng), -0.14f);
  for (int seg = 1; seg <= 6; seg++) {
   V sp = lampCenter + dir * (seg * 1.15f);
   float sz = 0.28f + seg * 0.14f;
   box(M(), sp, {sz, sz, sz * .75f}, 0xffe896, 1);
  }
  lightB = lampCenter; strB = 1.85f;

  // Villagers & night nurses walking home along the misty trail below with glowing flashlights!
  if (showWalkers) {
   for (int k = 0; k < 2; k++) {
    float wx = -1.65f + k * 0.75f + 0.18f * sinf(t + k);
    float wy = 2.65f + k * 0.55f;
    box(I, {wx, wy, .52f}, {.26f, .24f, .64f}, k == 0 ? 0xd4dde8 : 0x486488);
    box(I, {wx, wy, .98f}, {.26f, .26f, .26f}, 0xf6c298);
    float flSz = blinkFlash ? (0.18f + 0.14f * max(0.f, sinf(t * 7.f))) : 0.12f;
    box(I, {wx + .18f, wy - .15f, .68f}, {flSz, flSz, flSz}, 0xfff4a8, 1); // glowing flashlight wave!
   }
  }
 }

 // === SETTING 2: COZY WARM LIGHTHOUSE LAMP ROOM (SOLID CEILING + ROTATING BRASS FRESNEL LAMP) ===
 void lampRoom(float beamAng) {
  M I; mat = 1;
  box(I, {0, 0, -.05f}, {6.0f, 6.0f, .10f}, 0x624028);
  box(I, {0, 0, 3.25f}, {6.0f, 6.0f, .18f}, 0x363a44); // SOLID iron dome ceiling!
  // Octagonal timber & glass observation walls (leaving night sky visible through rear windows!)
  box(I, {0, 2.55f, .52f}, {5.4f, .24f, 1.05f}, 0x5c3a24); // lower gallery wainscot
  for (float px : {-2.2f, -0.9f, 0.9f, 2.2f}) box(I, {px, 2.55f, 2.05f}, {.18f, .22f, 2.2f}, 0x2a2e38); // window mullions!
  // Gleaming Rotating Copper-Brass Fresnel Lighthouse Lens on Pedestal (x = 0.0, y = 1.45)!
  mat = 0;
  box(I, {0, 1.45f, .52f}, {.72f, .72f, 1.05f}, 0x383e4a); // iron gear pedestal
  M lamp = at(0, 1.45f, 1.55f) * rz(beamAng);
  box(lamp, {0, 0, 0}, {.68f, .68f, .86f}, 0xffe47a, 1); // glowing Fresnel core!
  box(lamp, {0, 0, .48f}, {.82f, .82f, .14f}, 0xd6a034); // brass cap!
  box(lamp, {0, 0, -.48f}, {.82f, .82f, .14f}, 0xd6a034);
  for (int s : {-1, 1}) box(lamp, {s * .38f, 0, 0}, {.10f, .44f, .76f}, 0xfff8cc, 1); // bright lens rings!
  lightB = V(0, 1.25f, 1.65f); strB = 1.85f;
 }

 // === 10-BEAT MASTER STORYBOARD FOR EP018 (0.00s -> 63.208s, 1517 frames) ===
 void scene() {
  gen.seed(20278);
  float beamAng = 2.65f + 0.55f * sinf(t * 0.65f);

  if (t < 5.92f) {
   // BEAT 1 (0.00..5.92s): Inland hilltop lighthouse standing 50km from the sea, surrounded by pine trees & misty valley cottages!
   float u = sm(0.f, 5.92f, t);
   sceneMode = 1;
   inlandHilltop(beamAng, false, false);
   view(mix(V(-1.75f, -1.65f, 1.85f), V(-0.45f, -0.85f, 1.95f), u),
        V(0.35f, 5.25f, 3.15f), 0.72f, 0.54f);

  } else if (t < 12.16f) {
   // BEAT 2 (5.92..12.16s): Close-up on the rotating golden lighthouse beam sweeping across the starry inland twilight sky!
   float u = sm(5.92f, 12.16f, t);
   sceneMode = 1;
   inlandHilltop(2.45f + u * 1.15f, false, false);
   view(mix(V(1.65f, 0.25f, 3.45f), V(-1.25f, 0.35f, 3.85f), u),
        V(0.45f, 5.45f, 4.95f), 0.76f, 0.48f);

  } else if (t < 18.08f) {
   // BEAT 3 (12.16..18.08s): COVER-MATCHED CLIMB! Boy with brass lantern climbs the winding stone path pointing up in awe at the lighthouse!
   float u = sm(12.16f, 18.08f, t);
   sceneMode = 1;
   inlandHilltop(2.75f, false, false);
   boy(at(mixf(-1.25f, -0.45f, u), mixf(0.45f, 1.65f, u), 0.15f) * rz(0.95f), -0.14f, 0.75f, t * 1.2f, 0.15f, true, true);
   view(mix(V(-1.85f, -1.45f, 1.55f), V(-0.85f, -0.65f, 1.65f), u),
        V(0.15f, 4.25f, 2.75f), 0.72f, 0.52f);

  } else if (t < 23.84f) {
   // BEAT 4 (18.08..23.84s): INSIDE LAMP ROOM! Giant rotating golden brass Fresnel lighthouse lens radiating warm golden glow!
   float u = sm(18.08f, 23.84f, t);
   sceneMode = 2;
   lampRoom(t * 0.85f);
   view(mix(V(-1.15f, -0.85f, 1.58f), V(0.75f, -0.75f, 1.52f), u),
        V(0.0f, 1.45f, 1.48f), 0.80f, 0.44f);

  } else if (t < 29.86f) {
   // BEAT 5 (23.84..29.86s): PLOT TWIST REVEAL! Kindly retired Sailor Grandfather in navy knit sweater & cap stands smiling beside the glowing Fresnel lamp!
   float u = sm(23.84f, 29.86f, t);
   sceneMode = 2;
   lampRoom(t * 0.55f);
   sailorGrandpa(at(0.85f, 1.35f, 0.02f) * rz(-2.15f), false);
   boy(at(-1.05f, 0.65f, 0.02f) * rz(0.55f), 0.02f, 0.85f, -1.f, 0.f, false, false);
   view(mix(V(-0.85f, -1.15f, 1.52f), V(0.35f, -0.95f, 1.48f), u),
        V(0.15f, 1.35f, 1.28f), 0.76f, 0.46f);

  } else if (t < 36.47f) {
   // BEAT 6 (29.86..36.47s): DOWN THE MISTY HILL! Villagers & night nurses walk safely home along the dark hillside trail lit by the golden beam!
   float u = sm(29.86f, 36.47f, t);
   sceneMode = 1;
   inlandHilltop(2.95f, true, false);
   view(mix(V(-2.45f, -0.45f, 1.65f), V(-0.65f, -0.25f, 1.48f), u),
        V(-1.15f, 3.25f, 1.15f), 0.78f, 0.48f);

  } else if (t < 43.59f) {
   // BEAT 7 (36.47..43.59s): Warm explanation inside lamp room — Retired Sailor Grandfather gestures gently toward the misty hills smiling!
   float u = sm(36.47f, 43.59f, t);
   sceneMode = 2;
   lampRoom(t * 0.55f);
   sailorGrandpa(at(0.75f, 1.35f, 0.02f) * rz(-1.85f), true);
   boy(at(-0.95f, 0.75f, 0.02f) * rz(0.45f), 0.02f, 1.0f, -1.f, 0.f, false, false);
   view(mix(V(0.95f, -0.85f, 1.48f), V(-0.25f, -0.85f, 1.46f), u),
        V(0.15f, 1.35f, 1.25f), 0.78f, 0.44f);

  } else if (t < 49.03f) {
   // BEAT 8 (43.59..49.03s): THANK YOU FLASH! Down on the misty path, walkers blink their glowing flashlights twice up toward the lighthouse!
   float u = sm(43.59f, 49.03f, t);
   sceneMode = 1;
   inlandHilltop(2.85f, true, true);
   view(mix(V(-1.85f, 0.05f, 1.45f), V(-0.55f, -0.35f, 1.55f), u),
        V(-1.25f, 2.85f, 0.92f), 0.80f, 0.46f);

  } else if (t < 55.03f) {
   // BEAT 9 (49.03..55.03s): Boy & Sailor Grandfather smiling together beside the glowing golden Fresnel lamp!
   float u = sm(49.03f, 55.03f, t);
   sceneMode = 2;
   lampRoom(t * 0.50f);
   sailorGrandpa(at(0.85f, 1.35f, 0.02f) * rz(-1.75f), false);
   boy(at(-0.95f, 0.85f, 0.02f) * rz(-1.15f), 0.02f, 1.0f, -1.f, 0.f, false, false);
   view(mix(V(-0.65f, -1.05f, 1.48f), V(0.45f, -1.05f, 1.46f), u),
        V(0.0f, 1.35f, 1.28f), 0.76f, 0.46f);

  } else {
   // BEAT 10 (55.03..63.208s): Sweeping starry inland hilltop pull-back — red-and-white lighthouse sweeping golden warmth across the misty valley!
   float u = sm(55.03f, 63.208f, t);
   sceneMode = 2;
   inlandHilltop(2.55f + u * 0.65f, true, true);
   boy(at(-0.75f, 1.25f, 0.15f) * rz(-1.15f), -0.10f, 1.0f, -1.f, 0.f, true, true);
   view(mix(V(-0.95f, -1.05f, 1.58f), V(-1.85f, -3.25f, 2.45f), u),
        mix(V(0.15f, 3.85f, 2.55f), V(0.35f, 5.05f, 3.35f), u), 0.70f, 0.56f);
  }
 }
};

int main(int c, char** v) {
#ifdef _WIN32
 _setmode(_fileno(stdout), _O_BINARY);
#endif
 int w = c > 1 ? atoi(v[1]) : 540, h = w * 16 / 9;
 bool a = c > 2 && v[2][0] == 'a';
 int N = 1517; // 63.208s @ 24fps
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
