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

 // 1 = indigo mystery night, 2 = warm golden reveal / cozy desk room, 4 = bright golden morning sunrise!
 int sceneMode = 1;
 V lightA = {0, 0, -50.f}; float strA = 0.f;
 V lightB = {0, 0, -50.f}; float strB = 0.f;

 mt19937 gen{20268};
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
  if (sceneMode == 4) {
   // Bright warm golden morning sunrise!
   V base = mix(V(252, 206, 146), V(116, 174, 232), sat(r.z * 1.85f));
   float glow = powf(sat(r.dot(V(.25f, .65f, .38f).unit())), 5.f);
   return base + V(58, 42, 16) * glow;
  }
  V base = (sceneMode == 2)
   ? mix(V(84, 92, 138), V(18, 28, 66), sat(r.z * 2.2f))
   : mix(V(56, 74, 118), V(12, 20, 52), sat(r.z * 2.3f));
  if (r.z > .08f) {
   float st = tile(r.x * 46.f / max(.1f, r.z), r.y * 46.f / max(.1f, r.z));
   if (st > 0.966f) base = base + V(132, 146, 184) * ((st - 0.966f) * 20.f);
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
   c = c + V(124, 78, 22) * (fall * ndl * lstr);
  };
  addPt(lightA, strA, 3.0f);
  addPt(lightB, strB, 4.0f);

  if (sceneMode == 1) {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 0.98f : 0.74f;
   c = c * V(.66f, .76f, .96f) * chBoost + V(6, 12, 26);
  } else if (sceneMode == 2) {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 1.06f : 0.84f;
   c = c * V(.86f, .86f, .94f) * chBoost + V(10, 11, 18);
  } else if (sceneMode == 4) {
   c = c * V(1.06f, 1.01f, .92f) + V(8, 5, 0);
  }

  float fogRate = (sceneMode == 1) ? 0.030f : (sceneMode == 4 ? 0.014f : 0.020f);
  float haze = 1.f - expf(-max(0.f, z - 3.6f) * fogRate);
  V fogCol = (sceneMode == 4) ? V(246, 206, 158) : (sceneMode == 2 ? V(78, 86, 124) : V(62, 80, 122));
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

 // Crisp white envelope with bright crimson red wax seal!
 void envelopeProp(M m, bool glowing = true, float sc = 1.f) {
  box(m, {0, 0, 0}, {.26f * sc, .025f * sc, .18f * sc}, glowing ? 0xfff6e2 : 0xf2ece0, glowing ? 1 : 0);
  box(m, {0, -.018f * sc, 0}, {.055f * sc, .02f * sc, .055f * sc}, 0xd22a2a, glowing ? 1 : 0); // red wax seal!
 }

 // === HERO PROP: ANTIQUE ROYAL-BLUE PILLAR POSTBOX WITH IVY VINES, BRASS PADLOCK, GLOWING SLOT & SWIRLING LETTERS! ===
 void pillarPostbox(V p, float doorOpen, bool slotGlow, bool swirlLetters, bool lettersInside) {
  M pm = at(p.x, p.y, p.z);
  int blA = 0x24527a, blB = 0x326a98, blDk = 0x1a3c5c, ivy = 0x2b5c34;
  mat = 0;
  // Stepped cylindrical-voxel royal-blue iron pillar (h = 1.88m)
  box(pm, {0, 0, .14f}, {.82f, .82f, .28f}, blDk);
  box(pm, {0, 0, .92f}, {.68f, .68f, 1.32f}, blA);
  box(pm, {0, 0, .92f}, {.74f, .52f, 1.30f}, blB);
  box(pm, {0, 0, .92f}, {.52f, .74f, 1.30f}, blB);
  // Domed antique crown cap + top finial
  box(pm, {0, 0, 1.64f}, {.84f, .84f, .14f}, blDk);
  box(pm, {0, 0, 1.78f}, {.68f, .68f, .14f}, blA);
  box(pm, {0, 0, 1.90f}, {.42f, .42f, .10f}, blB);
  box(pm, {0, 0, 2.00f}, {.14f, .14f, .14f}, blDk);

  // Glowing golden mail slot facing -Y (z = 1.42)!
  box(pm, {0, -.375f, 1.42f}, {.42f, .05f, .14f}, blDk);
  box(pm, {0, -.388f, 1.42f}, {.34f, .04f, .075f}, slotGlow ? 0xffe486 : 0x161c26, slotGlow ? 1 : 0);
  if (slotGlow) { lightB = p + V(0, -.48f, 1.42f); strB = 1.15f; }

  // Collection door hinged on RIGHT (+0.26, -0.36) with antique BRASS PADLOCK & stack of letters visible inside!
  if (lettersInside) {
   box(pm, {0, -.20f, .78f}, {.44f, .32f, .64f}, 0x122234); // dark interior recess
   for (int k = 0; k < 4; k++)
    envelopeProp(pm * at((k - 1.5f) * .06f, -.26f, .58f + k * .06f) * rx(1.25f) * rz(k * 0.25f), true, 0.85f);
  }
  M dr = pm * at(.26f, -.38f, .80f) * rz(doorOpen * 1.95f);
  box(dr, {-.26f, 0, 0}, {.52f, .06f, .68f}, blB);
  box(dr, {-.26f, -.035f, .10f}, {.34f, .03f, .34f}, 0xdce4ee); // weathered collection timetable plaque
  if (doorOpen < 0.2f) {
   box(dr, {-.46f, -.05f, -.08f}, {.11f, .06f, .13f}, 0xd8a238); // heavy vintage brass padlock!
  }

  // Trailing green ivy vines hugging the 30-year-old postbox!
  for (int k = 0; k < 8; k++) {
   float ang = k * 0.85f;
   box(pm, {cosf(ang) * .39f, sinf(ang) * .39f, .32f + k * .19f}, {.12f, .12f, .12f}, (k % 2 ? ivy : 0x3b7644));
  }

  // Magical swirling wax-sealed white envelopes orbiting into the glowing mail slot!
  if (swirlLetters) {
   for (int k = 0; k < 5; k++) {
    float ph = fmodf(t * 0.48f + k * 0.20f, 1.f);
    float rad = 1.25f * (1.f - ph);
    float ang = -2.4f + ph * 2.2f + k * 0.65f;
    V lp = p + V(cosf(ang) * rad - 0.35f, -.45f - sinf(ph * pi) * 0.35f, 1.15f + 0.55f * sinf(ph * pi));
    envelopeProp(at(lp.x, lp.y, lp.z) * rz(ang + t) * ry(0.35f * sinf(t * 3.f + k)), true, 0.85f);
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

 // === SETTING 1: ABANDONED BRICK POST OFFICE CORNER (Night / Morning Sunrise) ===
 void postOfficeStreet(bool morningSun) {
  M I; mat = 0;
  for (int i = -14; i <= 14; i++) for (int j = -4; j <= 4; j++) {
   int c = morningSun ? pick({0x8a8278, 0x948c82, 0x7e766e}) : pick({0x444d62, 0x4e586e, 0x3c4456});
   box(I, {i * 0.64f + (j % 2 ? 0.30f : 0.f), j * 0.54f, -.045f}, {0.61f, 0.51f, 0.09f}, c);
  }
  for (int si : {-1, 1}) {
   for (int i = -13; i <= 13; i++)
    box(I, {i * 1.0f, si * 3.45f, .04f}, {0.98f, 2.2f, .08f}, morningSun ? 0x9e968c : 0x60687a);
   for (int lx : {-5, 5, -10, 10}) streetLamp(float(lx), si * 2.48f, 1.92f, !morningSun);
   for (int j = -3; j <= 3; j++) {
    float hx = j * 3.85f, hy = si * 5.65f;
    M hm = at(hx, hy, 0.08f) * rz(si > 0 ? 0.f : pi);
    bool isPO = (si == 1 && j == 0);
    int wall = isPO ? (morningSun ? 0x9c5a4c : 0x6e443e) : (morningSun ? 0xc8b6a0 : pick({0x8a7e78, 0x7c7474}));
    int roof = morningSun ? 0x74463e : pick({0x384258, 0x483844});
    box(hm, {0, 0, 1.80f}, {3.55f, 3.0f, 3.6f}, wall);
    for (int k = 0; k < 7; k++) {
     box(hm, {0, 0, 3.60f + k * .22f}, {3.65f - k * .46f, 3.05f, .23f}, wall);
     for (int s : {-1, 1}) box(hm, {s * (1.85f - .24f * k), 0, 3.57f + k * .22f}, {.38f, 3.35f, .26f}, roof);
    }
    for (float wx : {-1.12f, 0.f, 1.12f}) for (float wz : {.98f, 2.58f}) {
     box(hm, {wx, -1.56f, wz}, {.76f, .14f, .92f}, 0x3a2c2a);
     if (wx == 0.f && wz < 1.5f) { box(hm, {0, -1.57f, .70f}, {.82f, .14f, 1.40f}, 0x4a3026); continue; }
     bool litW = !morningSun && !isPO && ((j + int(wz)) % 2 == 0);
     box(hm, {wx, -1.64f, wz}, {.60f, .06f, .76f}, litW ? 0xffbf58 : (morningSun ? 0x6888ac : 0x263244), litW ? 1 : 0);
    }
    // Lush ivy draping the abandoned brick Post Office facade!
    if (isPO) {
     for (int k = 0; k < 14; k++)
      box(hm, {-1.55f + (k % 5) * 0.78f, -1.56f, 0.6f + (k / 5) * 1.1f}, {.42f, .12f, .46f}, (k % 2 ? 0x2c5c34 : 0x3c7644));
    }
   }
  }
  // Cute corner bush for Boy hiding spot (x = -2.25, y = 2.05)
  for (int k = 0; k < 5; k++) box(I, {-2.25f + (k - 2) * .22f, 2.05f + (k % 2 ? .15f : -.12f), .42f + (k % 2) * .18f}, {.48f, .48f, .52f}, (k % 2 ? 0x265430 : 0x346a3e));
 }

 // === SETTING 2: COZY TIMBER WRITING DESK ROOM (Beat 7 — SOLID CEILING + WALLS, ZERO SKY LEAKS!) ===
 void postmanDeskRoom() {
  M I; mat = 1;
  box(I, {0, 0, -.05f}, {7.0f, 7.0f, .10f}, 0x68422a); // floor
  box(I, {0, 0, 3.25f}, {7.0f, 7.0f, .15f}, 0x5c3a24); // SOLID ceiling!
  box(I, {0, 2.85f, 1.60f}, {7.0f, .20f, 3.30f}, 0x7c5438); // warm back wall
  for (int sx : {-1, 1}) box(I, {sx * 2.85f, 0, 1.60f}, {.20f, 7.0f, 3.30f}, 0x6e4a32); // side walls
  // Warm Wooden Writing Desk (x = 0, y = 1.45, z_top = 0.84)
  box(I, {0, 1.45f, .80f}, {1.95f, .92f, .08f}, 0x865432);
  for (int sx : {-1, 1}) for (int sy : {-1, 1}) box(I, {sx * .86f, 1.45f + sy * .36f, .40f}, {.10f, .10f, .80f}, 0x623b22);
  // Warm Glowing Brass Desk Lamp on right side of desk!
  mat = 0;
  box(I, {.66f, 1.42f, .88f}, {.22f, .22f, .08f}, 0x38322c);
  box(I, {.66f, 1.42f, 1.12f}, {.06f, .06f, .42f}, 0xc8983c);
  box(I, {.66f, 1.42f, 1.34f}, {.34f, .34f, .22f}, 0x2c6e54); // classic green banker lamp shade!
  box(I, {.66f, 1.42f, 1.24f}, {.22f, .22f, .12f}, 0xffe490, 1);
  lightB = V(.55f, 1.35f, 1.25f); strB = 1.65f;
  // Stack of white envelopes & handmade red-wax-sealed cards spread on desk!
  for (int k = 0; k < 5; k++)
   envelopeProp(at(-.52f + k * .22f, 1.35f + (k % 2) * .12f, .86f + k * .01f) * rx(1.57f) * rz((k - 2) * 0.25f), true, 0.90f);
  box(I, {.34f, 1.28f, .88f}, {.08f, .08f, .10f}, 0x242632); // inkwell!
 }

 // === SETTING 3: BOY'S SUNLIT MORNING FRONT PORCH (Beat 8 & 9!) ===
 void morningPorch(float doorOpen) {
  postOfficeStreet(true);
  M hp = at(0.f, 3.65f, 0.08f);
  mat = 0;
  box(hp, {-1.22f, 0.f, 1.85f}, {1.42f, 2.4f, 3.70f}, 0xd2c0a8);
  box(hp, {1.22f, 0.f, 1.85f}, {1.42f, 2.4f, 3.70f}, 0xd2c0a8);
  box(hp, {0.f, 0.f, 2.88f}, {1.15f, 2.4f, 1.65f}, 0xd2c0a8);
  box(hp, {0.f, 0.95f, 1.25f}, {1.80f, 0.20f, 2.50f}, 0x5c4636);
  box(hp, {0.f, -1.55f, 0.14f}, {1.80f, .92f, 0.28f}, 0xa49e96); // sunny stone doorstep (z_top = 0.36)
  mat = 1;
  M dm = hp * at(-0.50f, -1.16f, 0.28f) * rz(doorOpen * 1.15f);
  box(dm, {0.50f, 0.f, 0.90f}, {1.00f, .10f, 1.80f}, 0x7c4c2e);
  box(dm, {0.86f, -.07f, 0.86f}, {.08f, .09f, .08f}, 0xe6b648);
  mat = 0;
 }

 // === CHARACTER 1: SIGNATURE MICRO-VOXEL BOY (Optional glowing letter or opened golden reply card!) ===
 void boy(M m, float pose, float feeling, float walk, float lookYaw, bool holdLantern, bool holdLetter = false, bool holdOpenCard = false) {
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
   bool isMail = (holdLetter || holdOpenCard) && (s == 1);
   float a = isMail ? -1.05f : (isL ? -0.36f : (walk >= 0 ? .55f * cosf(cycle) * s : -.15f));
   M upper = side * ry(a) * rx(.14f * s);
   B(upper, 0, 0, -.085f, .128f, .128f, .215f, hdA);
   M fore = upper * at(0, 0, -.17f) * ry(isMail ? -0.45f : (isL ? -0.40f : -.22f));
   B(fore, 0, 0, -.075f, .122f, .126f, .155f, hdA);
   B(fore, 0, 0, -.148f, .130f, .132f, .036f, hdDk);
   B(fore, 0, 0, -.200f, .098f, .102f, .095f, 0xf8b684);
   if (isL) lanternProp(fore({.04f, 0, -.23f}), atan2f(m.x.y, m.x.x), 0.90f);
   if (holdLetter && s == 1) envelopeProp(fore * at(.04f, 0, -.26f) * ry(0.4f), true, 1.0f);
   if (holdOpenCard && s == 1) {
    M cd = fore * at(.06f, -.04f, -.26f) * ry(0.55f);
    box(cd, {0, 0, 0}, {.03f, .32f, .22f}, 0xfff8e6, 1);
    box(cd, {-.02f, 0, .03f}, {.02f, .18f, .03f}, 0xe68838, 1);
    box(cd, {-.02f, 0, -.04f}, {.02f, .14f, .03f}, 0xd23838, 1);
   }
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

 // === CHARACTER 2: KINDLY RETIRED OLD POSTMAN (Royal-blue postman cap + gold badge, leather mail satchel, snowy beard!) ===
 void oldPostman(M m, float walk, float armReach, bool holdKey, bool holdLetter, bool sit = false, bool writing = false) {
  mat = 2;
  float cy = walk * tau, bob = walk >= 0 ? .020f * abs(cosf(cy)) : 0.f;
  M h = m * at(0, 0, sit ? 0.72f : (0.78f + bob));
  M torso = h * ry(writing ? 0.25f : 0.08f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  int coat = 0x24466c, coatB = 0x305886, bag = 0x7c4824;
  B(h, 0, 0, 0, .28f, .40f, .18f, 0x1e2c44);
  B(torso, 0, 0, .26f, .30f, .44f, .48f, coat);
  B(torso, .02f, 0, .26f, .31f, .40f, .42f, coatB);
  for (float bz : {.16f, .28f, .40f}) B(torso, .16f, 0, bz, .03f, .04f, .04f, 0xf2c248); // shiny gold uniform buttons!
  // Iconic brown leather postman satchel slung neatly at side with white letters peeking out!
  if (!sit) {
   B(torso, .04f, -.28f, .02f, .26f, .14f, .30f, bag);
   B(torso, .04f, -.29f, .14f, .27f, .16f, .10f, 0x94582e);
   envelopeProp(torso * at(.04f, -.28f, .22f) * rz(0.2f), true, 0.72f);
  }
  for (int s : {-1, 1}) {
   float a = writing ? (-0.85f + 0.12f * sinf(t * 7.f) * s) : (armReach > 0.1f && s == 1 ? (-0.35f - armReach * 0.95f) : (walk >= 0 ? .45f * cosf(cy) * s : -.20f));
   M arm = torso * at(0, s * .27f, .42f) * ry(a);
   B(arm, 0, 0, -.16f, .14f, .14f, .34f, coatB);
   B(arm, 0, 0, -.36f, .105f, .105f, .105f, 0x5c4238); // warm knit wool mittens!
   if (holdKey && s == 1) box(arm, {.05f, 0, -.42f}, {.14f, .03f, .05f}, 0xffcc48, 1);
   if (holdLetter && s == 1) envelopeProp(arm * at(.06f, 0, -.44f) * ry(0.5f), true, 0.95f);
   if (writing && s == 1) box(arm, {.06f, -.04f, -.42f}, {.18f, .025f, .025f}, 0xdca43c); // brass fountain pen!
   if (!sit) {
    float ph = walk >= 0 ? fmod(cy + (s == 1 ? pi : 0), tau) : 0.f;
    float fx = walk >= 0 ? (ph < pi ? -.16f * cosf(ph) : .16f - .32f * (ph - pi) / pi) : 0.f;
    beam(h, {0, s * .12f, 0}, {fx, s * .12f, .10f - .78f - bob}, .16f, .16f, 0x1e2c44);
    B(m * at(fx, s * .12f, 0), .03f, 0, .06f, .24f, .14f, .10f, 0x2c2220);
   }
  }
  M face = torso * at(.02f, 0, .74f) * ry(writing ? 0.15f : 0.f);
  B(face, 0, 0, 0, .40f, .42f, .40f, 0xf4bc92);
  for (int s : {-1, 1}) {
   float y = s * .10f;
   B(face, .212f, s * .142f, -.075f, .018f, .072f, .032f, 0xf69882);
   B(face, .214f, y, -.008f, .016f, .080f, .080f, 0xfff8f2);
   B(face, .222f, y, -.010f, .020f, .052f, .070f, 0x2a1e1e);
   B(face, .232f, y - .012f, .008f, .011f, .022f, .022f, 0xffffff);
   B(face, .220f, y, .064f, .026f, .084f, .024f, 0xe8ecf4);
   // Brass spectacles!
   B(face, .236f, y, -.008f, .014f, .105f, .015f, 0xc89a3c);
   B(face, .236f, y, -.054f, .014f, .105f, .015f, 0xc89a3c);
  }
  mat = 3;
  B(face, .216f, 0, -.092f, .034f, .18f, .036f, 0xe8ecf4);
  B(face, .18f, 0, -.20f, .12f, .28f, .12f, 0xdce0ea); // snowy beard!
  B(face, -.16f, 0, .02f, .15f, .44f, .28f, 0xdce0ea);
  mat = 2;
  B(face, .222f, 0, -.134f, .020f, .082f, .020f, 0xa24046);
  // Iconic Royal-Blue Postman Peaked Cap with Shiny Gold Wing Badge!
  B(face, 0, 0, .22f, .46f, .48f, .14f, 0x1b3456);
  B(face, .18f, 0, .165f, .24f, .40f, .045f, 0x101824);
  box(face, {.236f, 0, .235f}, {.03f, .12f, .065f}, 0xffcc48, 1);
  mat = 0;
 }

 // === 10-BEAT MASTER STORYBOARD FOR EP008 (0.00s -> 64.167s, 1540 frames) ===
 void scene() {
  gen.seed(20268);
  const V boxPos(0.0f, 2.05f, 0.08f);

  if (t < 7.25f) {
   // BEAT 1 (L01: 0.00..7.25s) — Hook: Ivy-draped antique royal-blue POSTBOX with swirling glowing envelopes!
   float u = sm(0.f, 7.25f, t);
   sceneMode = 1;
   postOfficeStreet(false);
   pillarPostbox(boxPos, 0.f, true, true, false);
   view(mix(V(-1.75f, -1.45f, 1.56f), V(-0.85f, -0.35f, 1.38f), u),
        mix(V(0.0f, 2.05f, 1.25f), V(0.0f, 2.05f, 1.35f), u), 0.74f, 0.50f);

  } else if (t < 14.10f) {
   // BEAT 2 (L02: 7.25..14.10s) — Abandoned brick post office behind the mysterious glowing postbox!
   float u = sm(7.25f, 14.10f, t);
   sceneMode = 1;
   postOfficeStreet(false);
   pillarPostbox(boxPos, 0.f, true, true, false);
   view(mix(V(1.95f, -1.75f, 1.65f), V(1.15f, -1.05f, 1.55f), u),
        V(0.0f, 2.55f, 1.45f), 0.72f, 0.54f);

  } else if (t < 20.35f) {
   // BEAT 3 (L03: 14.10..20.35s) — Boy drops his glowing letter into the mail slot, then hides behind corner bush!
   float u = sm(14.10f, 20.35f, t);
   bool dropped = t >= 17.2f;
   float hideU = sm(17.6f, 20.1f, t);
   sceneMode = 1;
   postOfficeStreet(false);
   pillarPostbox(boxPos, 0.f, true, false, false);
   float bx = mixf(-0.78f, -1.95f, hideU);
   float by = mixf(1.55f, 1.65f, hideU);
   boy(at(bx, by, 0.08f) * rz(mixf(-0.55f, -0.35f, hideU)),
       0.06f, -0.25f, (t > 17.6f && t < 20.0f) ? t * 2.0f : -1.f, 0.25f, true, !dropped, false);
   view(mix(V(-1.55f, -0.65f, 1.48f), V(-1.15f, -0.85f, 1.44f), u),
        V(-0.35f, 1.95f, 1.28f), 0.76f, 0.48f);

  } else if (t < 27.00f) {
   // BEAT 4 (L04: 20.35..27.00s) — Midnight! Figure with leather satchel walks up & unlocks postbox with gleaming brass key!
   float u = sm(20.35f, 27.00f, t);
   float walkIn = sm(21.0f, 24.8f, t);
   float dOpen = sm(25.4f, 26.8f, t);
   sceneMode = 1;
   postOfficeStreet(false);
   pillarPostbox(boxPos, dOpen, true, false, true);
   float px = mixf(3.2f, 0.85f, walkIn);
   float py = mixf(1.25f, 1.48f, walkIn);
   oldPostman(at(px, py, 0.08f) * rz(-2.45f), walkIn < 0.96f ? t * 1.6f : -1.f, sm(24.6f, 25.6f, t), true, false);
   boy(at(-1.85f, 1.55f, 0.08f) * rz(-0.45f), 0.14f, -0.65f, -1.f, 0.25f, true);
   view(mix(V(-0.85f, -1.15f, 1.48f), V(-0.35f, -0.55f, 1.38f), u),
        V(0.35f, 1.85f, 1.18f), 0.76f, 0.48f);

  } else if (t < 33.45f) {
   // BEAT 5 (L05: 27.00..33.45s) — WARM TWIST REVEAL! Kindly Retired Old Postman lifts Boy's white envelope from open postbox!
   float u = sm(27.00f, 33.45f, t);
   sceneMode = 2;
   postOfficeStreet(false);
   pillarPostbox(boxPos, 0.95f, true, false, true);
   oldPostman(at(0.75f, 1.48f, 0.08f) * rz(-2.15f), -1.f, 0.72f, false, true);
   lightB = V(0.35f, 1.45f, 1.55f); strB = 1.45f;
   view(mix(V(-0.75f, -0.25f, 1.44f), V(-0.25f, 0.05f, 1.42f), u),
        V(0.45f, 1.68f, 1.24f), 0.80f, 0.44f);

  } else if (t < 38.80f) {
   // BEAT 6 (L06: 33.45..38.80s) — Boy peeking softly breaks into a touched smile watching Postman carefully collect letters!
   float u = sm(33.45f, 38.80f, t);
   sceneMode = 2;
   postOfficeStreet(false);
   pillarPostbox(boxPos, 0.85f, true, false, true);
   oldPostman(at(0.78f, 1.48f, 0.08f) * rz(-2.25f), -1.f, 0.55f, false, true);
   boy(at(-1.45f, 1.32f, 0.08f) * rz(-0.75f), 0.06f, 0.88f, -1.f, 0.20f, true);
   lightB = V(0.15f, 1.65f, 1.50f); strB = 1.35f;
   view(mix(V(-1.75f, -0.75f, 1.42f), V(-1.25f, -0.45f, 1.40f), u),
        V(-0.35f, 1.58f, 1.22f), 0.76f, 0.46f);

  } else if (t < 44.85f) {
   // BEAT 7 (L07: 38.80..44.85s) — COZY WARM WRITING DESK! Retired Postman lovingly writing handmade reply cards under warm lamp!
   float u = sm(38.80f, 44.85f, t);
   sceneMode = 2;
   postmanDeskRoom();
   oldPostman(at(0.0f, 2.08f, 0.05f) * rz(-1.57f), -1.f, 0.f, false, false, true, true);
   view(mix(V(-0.95f, 0.05f, 1.48f), V(0.45f, 0.15f, 1.44f), u),
        V(0.05f, 1.65f, 1.15f), 0.78f, 0.44f);

  } else if (t < 50.60f) {
   // BEAT 8 (L08: 44.85..50.60s) — GOLDEN MORNING SUNRISE! Boy opens front door & finds white red-wax-sealed reply letter on step!
   float u = sm(44.85f, 50.60f, t);
   float dOpen = sm(45.2f, 46.8f, t);
   sceneMode = 4;
   morningPorch(dOpen);
   envelopeProp(at(0.05f, 1.98f, 0.40f) * rx(1.57f) * rz(0.25f), true, 1.25f);
   boy(at(0.05f, 2.75f - 0.35f * sm(46.5f, 49.0f, t), 0.36f) * rz(-1.57f), 0.18f, 0.85f, -1.f, 0.f, false);
   view(mix(V(-1.15f, -0.15f, 1.38f), V(-0.55f, 0.35f, 1.12f), u),
        mix(V(0.05f, 2.35f, 1.12f), V(0.05f, 2.02f, 0.65f), u), 0.76f, 0.46f);

  } else if (t < 56.10f) {
   // BEAT 9 (L09: 50.60..56.10s) — Radiant morning close-up: Boy beams holding the opened warm reply card!
   float u = sm(50.60f, 56.10f, t);
   sceneMode = 4;
   morningPorch(0.95f);
   boy(at(0.0f, 2.05f, 0.36f) * rz(-1.35f), 0.04f, 1.0f, -1.f, -0.18f, false, false, true);
   view(mix(V(-0.65f, 0.55f, 1.56f), V(0.35f, 0.52f, 1.54f), u),
        V(0.0f, 2.05f, 1.46f), 0.84f, 0.44f);

  } else {
   // BEAT 10 (L10: 56.10..64.167s) — Sunny golden morning street ending: Boy smiling beside royal-blue postbox, Postman tipping cap!
   float u = sm(56.10f, 64.167f, t);
   sceneMode = 4;
   postOfficeStreet(true);
   pillarPostbox(boxPos, 0.f, false, false, false);
   boy(at(-0.92f, 1.48f, 0.08f) * rz(-1.25f), 0.02f, 1.0f, -1.f, -0.15f, false, false, true);
   oldPostman(at(1.35f, 1.65f, 0.08f) * rz(-1.85f), -1.f, 0.65f, false, false);
   view(mix(V(-0.95f, -0.85f, 1.52f), V(-2.15f, -2.35f, 1.92f), u),
        mix(V(0.05f, 1.75f, 1.32f), V(0.15f, 1.95f, 1.45f), u), 0.72f, 0.54f);
  }
 }
};

int main(int c, char** v) {
#ifdef _WIN32
 _setmode(_fileno(stdout), _O_BINARY);
#endif
 int w = c > 1 ? atoi(v[1]) : 540, h = w * 16 / 9;
 bool a = c > 2 && v[2][0] == 'a';
 int N = 1540; // 64.167s @ 24fps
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
 P.render(w, h, c > 2 ? atof(v[2]) : 30.5f);
 for (int i = 0; i < w * h; i++) {
  img[i * 3] = clamp(int(P.out[i].x), 0, 255);
  img[i * 3 + 1] = clamp(int(P.out[i].y), 0, 255);
  img[i * 3 + 2] = clamp(int(P.out[i].z), 0, 255);
 }
 printf("P6\n%d %d\n255\n", w, h);
 fwrite(img.data(), 1, w * h * 3, stdout);
}
