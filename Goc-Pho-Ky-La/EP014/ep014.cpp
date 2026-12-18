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

 int sceneMode = 1; // 1 = moonlit blue courtyard mystery, 2 = warm golden musical glow!
 V lightA = {0, 0, -50.f}; float strA = 0.f;
 V lightB = {0, 0, -50.f}; float strB = 0.f;

 mt19937 gen{20274};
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
   ? mix(V(72, 82, 126), V(16, 26, 62), sat(r.z * 2.1f))
   : mix(V(48, 68, 114), V(12, 20, 52), sat(r.z * 2.2f));
  if (r.z > .06f) {
   float st = tile(r.x * 46.f / max(.1f, r.z), r.y * 46.f / max(.1f, r.z));
   if (st > 0.962f) base = base + V(146, 160, 204) * ((st - 0.962f) * 20.f);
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
   c = c + V(130, 86, 26) * (fall * ndl * lstr);
  };
  addPt(lightA, strA, 3.0f);
  addPt(lightB, strB, 4.6f);

  if (sceneMode == 1) {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 1.00f : 0.76f;
   c = c * V(.66f, .76f, .96f) * chBoost + V(6, 12, 26);
  } else {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 1.08f : 0.88f;
   c = c * V(.90f, .86f, .92f) * chBoost + V(12, 11, 16);
  }

  float fogRate = (sceneMode == 1) ? 0.025f : 0.016f;
  float haze = 1.f - expf(-max(0.f, z - 4.0f) * fogRate);
  V fogCol = (sceneMode == 2) ? V(72, 78, 116) : V(54, 72, 114);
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

 // === FLOATING SHIMMERING GOLDEN MUSICAL NOTES ===
 void musicNote(V p, float sc = 1.f) {
  M nm = at(p.x, p.y, p.z) * rz(0.25f * sinf(t * 2.5f + p.x));
  box(nm, {0, 0, 0}, {.09f * sc, .04f * sc, .08f * sc}, 0xffdc64, 1);
  box(nm, {.035f * sc, 0, .11f * sc}, {.025f * sc, .03f * sc, .22f * sc}, 0xffe888, 1);
  box(nm, {.085f * sc, 0, .19f * sc}, {.10f * sc, .03f * sc, .045f * sc}, 0xffcc48, 1);
 }

 // === HERO PROP: ANTIQUE OUTDOOR UPRIGHT PIANO + EMPTY STOOL + ANIMATED KEYS + IVY GAZEBO ===
 void uprightPianoAndGazebo(V p, bool playingKeys, bool floatNotes) {
  M pm = at(p.x, p.y, p.z);
  int wA = 0x5c3620, wB = 0x482816, wHi = 0x74462a;
  mat = 1;
  // Upright piano cabinet (width 1.65m, height 1.38m, facing -Y!)
  box(pm, {0, .15f, .68f}, {1.68f, .52f, 1.36f}, wA);
  box(pm, {0, .15f, 1.38f}, {1.76f, .60f, .08f}, wHi); // flat top lid (cat sits here at z = p.z + 1.42!)
  // Side wooden cheeks & keybed shelf (z_keys = 0.80)
  box(pm, {0, -.26f, .74f}, {1.68f, .44f, .10f}, wB);
  for (int s : {-1, 1}) {
   box(pm, {s * .81f, -.24f, .86f}, {.09f, .42f, .24f}, wHi);
   box(pm, {s * .76f, -.40f, .37f}, {.10f, .10f, .74f}, wB); // front support legs
  }
  // Gleaming brass foot pedals!
  mat = 0;
  for (float px : {-.14f, 0.f, .14f}) box(pm, {px, -.14f, .10f}, {.06f, .14f, .04f}, 0xe6b648);
  // 14 animated IVORY white keys + BLACK sharp keys!
  for (int k = 0; k < 14; k++) {
   float kx = -0.65f + k * 0.10f;
   float press = playingKeys && (int(t * 4.5f + k * 3) % 7 == 0) ? -0.028f : 0.f;
   bool glowK = playingKeys && press < -0.01f;
   box(pm, {kx, -.28f, .815f + press}, {.088f, .32f, .05f}, glowK ? 0xffe488 : 0xfaf4e8, glowK ? 1 : 0);
   if (k < 13 && (k % 7 != 2) && (k % 7 != 6))
    box(pm, {kx + .05f, -.20f, .855f}, {.052f, .18f, .045f}, 0x1a1820);
  }
  // Wooden piano stool right in front (y = p.y - 0.82, z_top = 0.50)
  mat = 1;
  box(pm, {0, -.82f, .48f}, {.78f, .38f, .07f}, wHi);
  for (int sx : {-1, 1}) for (int sy : {-1, 1}) box(pm, {sx * .32f, -.82f + sy * .13f, .24f}, {.07f, .07f, .48f}, wB);

  // Ivy-draped open wooden courtyard gazebo framing the piano (posts far apart at x = ±1.65 so ZERO lens obstruction!)
  for (int sx : {-1, 1}) {
   box(pm, {sx * 1.65f, .62f, 1.35f}, {.16f, .16f, 2.70f}, 0x4e3220);
   box(pm, {sx * 1.65f, -.95f, 1.35f}, {.16f, .16f, 2.70f}, 0x4e3220);
  }
  box(pm, {0, -.16f, 2.72f}, {3.65f, 1.95f, .14f}, 0x3e2618); // gazebo beam roof
  for (int k = 0; k < 4; k++) box(pm, {0, -.16f, 2.86f + k * .14f}, {3.75f - k * .65f, 2.05f - k * .28f, .15f}, 0x3a4858);
  // Twinkling warm golden fairy lights draped across gazebo front beam + trailing ivy!
  mat = 0;
  for (int k = -4; k <= 4; k++) {
   float fx = k * 0.36f;
   float fz = 2.58f - 0.14f * (1.f - (fx * fx) / 2.6f);
   box(pm, {fx, -.92f, fz}, {.08f, .08f, .08f}, 0xffdc72, 1);
   if (k % 2 == 0) box(pm, {fx, -.96f, 2.74f}, {.28f, .12f, .22f}, 0x2c6438);
  }
  lightB = p + V(0, -.30f, 1.35f); strB = playingKeys ? 1.45f : 0.95f;

  if (floatNotes) {
   for (int k = 0; k < 9; k++) {
    float ph = fmodf(t * 0.28f + k * 0.111f, 1.f);
    float nx = p.x - 0.55f + (k % 5) * 0.28f + 0.18f * sinf(t * 2.2f + k);
    float ny = p.y - 0.28f + ph * 0.45f;
    float nz = p.z + 1.05f + ph * 2.55f;
    musicNote({nx, ny, nz}, mixf(0.85f, 1.25f, sinf(ph * pi)));
   }
  }
 }

 // === CHARACTER 2: ADORABLE BLACK-AND-WHITE TUXEDO CAT ===
 void tuxedoCat(M m, bool trotKeys, bool purrSit) {
  mat = 3;
  float cy = trotKeys ? t * 7.5f : 0.f;
  float bob = trotKeys ? 0.025f * fabsf(sinf(cy)) : 0.f;
  int blk = 0x1e202c, blkB = 0x2c3040, wht = 0xf6f6fa;
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };

  M body = m * at(0, 0, (purrSit ? 0.17f : 0.19f) + bob) * ry(purrSit ? -0.45f : 0.f);
  B(body, 0, 0, 0, .34f, .20f, .19f, blk);
  B(body, .13f, 0, -.01f, .12f, .17f, .17f, wht); // crisp tuxedo white chest bib!
  // Four cute white-socked paws!
  for (int ix : {-1, 1}) for (int iy : {-1, 1}) {
   float step = trotKeys ? .055f * sinf(cy + (ix * iy > 0 ? 0 : pi)) : 0.f;
   float lift = trotKeys ? .035f * max(0.f, sinf(cy + (ix * iy > 0 ? 0 : pi))) : 0.f;
   B(body, ix * .11f + step, iy * .068f, -.12f + lift, .072f, .072f, .14f, blkB);
   B(body, ix * .11f + step + .01f, iy * .068f, -.18f + lift, .080f, .076f, .055f, wht); // snowy white socks!
  }
  // Expressive upright swaying black tail with white tip!
  M tail = body * at(-.17f, 0, .06f) * rz(0.45f * sinf(t * 4.5f));
  B(tail, -.04f, 0, .14f, .055f, .055f, .26f, blk);
  B(tail, -.06f, 0, .27f, .060f, .060f, .07f, wht);

  // Cute round tuxedo cat head facing +X!
  M head = body * at(.19f, 0, .16f) * ry(purrSit ? 0.35f : 0.08f) * rz(0.10f * sinf(t * 2.6f));
  B(head, 0, 0, 0, .23f, .25f, .22f, blk);
  B(head, .11f, 0, -.045f, .06f, .15f, .095f, wht); // cute white tuxedo muzzle!
  B(head, .145f, 0, -.025f, .032f, .048f, .032f, 0xf48498); // tiny pink nose!
  // Pointy cat ears + big bright golden-emerald eyes!
  mat = 2;
  for (int s : {-1, 1}) {
   B(head, -.01f, s * .095f, .145f, .065f, .065f, .105f, blk);
   B(head, .022f, s * .095f, .140f, .025f, .040f, .065f, 0xf296a8);
   float ey = s * .072f;
   box(head, {.118f, ey, .022f}, {.02f, .066f, .068f}, 0xffe466, 1); // big bright amber-gold glowing cat eyes!
   B(head, .126f, ey, .020f, .022f, .036f, .056f, 0x16141a);
   B(head, .135f, ey - .010f, .035f, .012f, .018f, .018f, 0xffffff);
  }
  mat = 0;
 }

 // === CHARACTER 3: SMILING LITTLE GIRL ON GLOWING 2ND-FLOOR BALCONY ===
 void balconyGirl(M m, bool clapping) {
  mat = 2;
  M h = m * at(0, 0, .48f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  B(h, 0, 0, .20f, .24f, .32f, .36f, 0xf2a0b4); // cozy pastel pink pajamas!
  B(h, .02f, 0, .38f, .24f, .30f, .07f, 0xfff0f4); // white collar
  for (int s : {-1, 1}) {
   float a = clapping ? (-1.25f + 0.25f * sinf(t * 10.f)) : (-2.15f + 0.35f * sinf(t * 6.5f) * (s == 1 ? 1.f : 0.f));
   float rxA = clapping ? (-s * (0.35f + 0.18f * sinf(t * 10.f))) : (.15f * s);
   M arm = h * at(0, s * .20f, .32f) * ry(a) * rx(rxA);
   B(arm, 0, 0, -.12f, .11f, .11f, .24f, 0xf2a0b4);
   B(arm, 0, 0, -.25f, .085f, .085f, .085f, 0xffc69c);
  }
  M face = h * at(.015f, 0, .58f) * ry(0.18f);
  B(face, 0, 0, 0, .36f, .38f, .36f, 0xffc89e);
  for (int s : {-1, 1}) {
   float y = s * .092f;
   B(face, .185f, s * .135f, -.075f, .018f, .072f, .032f, 0xfc9494);
   B(face, .190f, y, -.010f, .016f, .082f, .086f, 0xfff8f2);
   B(face, .198f, y, -.012f, .020f, .054f, .074f, 0x24161a);
   B(face, .208f, y - .012f, .008f, .012f, .022f, .022f, 0xffffff);
  }
  B(face, .194f, 0, -.112f, .020f, .084f, .024f, 0xb8424c); // big joyful smile!
  mat = 3;
  B(face, -.04f, 0, .17f, .40f, .44f, .15f, 0x2c222a);
  B(face, -.16f, 0, 0.f, .14f, .42f, .32f, 0x2c222a);
  for (int s : {-1, 1}) {
   B(face, -.02f, s * .24f, -.02f, .14f, .12f, .22f, 0x2c222a); // cute pigtails!
   B(face, .02f, s * .23f, .08f, .08f, .08f, .06f, 0xff6e88); // pink hair ribbons!
  }
  mat = 0;
 }

 // === SETTING: MOONLIT IVY COURTYARD + GLOWING 2ND-FLOOR BALCONY ===
 void pianoCourtyard(bool girlVisible, bool girlClapping) {
  M I; mat = 0;
  for (int i = -10; i <= 10; i++) for (int j = -4; j <= 5; j++) {
   int c = pick({0x424a60, 0x4c566e, 0x3a4256});
   box(I, {i * 0.64f + (j % 2 ? 0.30f : 0.f), j * 0.54f, -.045f}, {0.61f, 0.51f, 0.09f}, c);
  }
  // Background European Courtyard Building with GLOWING 2ND-FLOOR BALCONY (x = 1.65, y = 4.95, z_floor = 2.85)!
  M bm = at(1.65f, 5.45f, 0.08f);
  box(bm, {0, 0, 2.35f}, {4.4f, 3.0f, 4.7f}, 0x7c7274);
  for (int k = 0; k < 7; k++) {
   box(bm, {0, 0, 4.70f + k * .22f}, {4.4f - k * .60f, 2.98f, .23f}, 0x7c7274); // SOLID gable!
   for (int s : {-1, 1}) box(bm, {s * (2.25f - .30f * k), 0, 4.70f + k * .22f}, {.42f, 3.35f, .26f}, 0x384056);
  }
  // Warm glowing tall French balcony doors behind the little girl (warm amber so girl's face pops crisply!)
  box(bm, {0, -1.52f, 3.65f}, {1.62f, .14f, 1.56f}, 0x4c3022);
  box(bm, {0, -1.58f, 3.65f}, {1.38f, .08f, 1.38f}, 0xd89642, 1);
  // Protruding stone & wrought-iron 2nd-floor balcony terrace (world y = 3.50..3.95, z_floor = 2.85)!
  box(bm, {0, -1.92f, 2.80f}, {2.05f, .96f, .14f}, 0x626878);
  box(bm, {0, -2.35f, 3.25f}, {2.05f, .08f, .08f}, 0x262a36); // top iron rail (z = 3.33, well below girl's shoulders!)
  for (int k = -4; k <= 4; k++) box(bm, {k * .24f, -2.35f, 3.04f}, {.05f, .05f, .42f}, 0x262a36);
  if (girlVisible) {
   balconyGirl(at(1.65f, 3.35f, 2.75f) * rz(-1.75f), girlClapping);
  }

  // Left arched courtyard building for lush European framing
  M lm = at(-3.65f, 4.95f, 0.08f);
  box(lm, {0, 0, 2.15f}, {3.8f, 3.0f, 4.3f}, 0x746c72);
  for (int k = 0; k < 6; k++) {
   box(lm, {0, 0, 4.30f + k * .22f}, {3.8f - k * .56f, 2.98f, .23f}, 0x746c72); // SOLID gable!
   for (int s : {-1, 1}) box(lm, {s * (1.95f - .28f * k), 0, 4.30f + k * .22f}, {.40f, 3.3f, .26f}, 0x3a4258);
  }
  for (float wx : {-.95f, .95f}) box(lm, {wx, -1.56f, 2.45f}, {.62f, .08f, .82f}, 0xffc058, 1);
  // Ivy vines draping stone walls
  for (int k = 0; k < 10; k++) box(lm, {-1.4f + k * .32f, -1.58f, 1.4f + (k % 3) * .85f}, {.34f, .12f, .38f}, 0x2a5a36);
 }

 // === CHARACTER 1: SIGNATURE MICRO-VOXEL BOY (Can stand, walk, or SIT PLAYING PIANO!) ===
 void boy(M m, float pose, float feeling, float walk, float lookYaw, bool holdLantern, bool playPiano = false) {
  mat = 2;
  float cycle = walk * tau, bob = (walk < 0 || playPiano) ? 0.f : .024f * abs(cosf(cycle));
  M h = m * at(0, 0, playPiano ? 0.44f : (.58f + bob));
  M torso = h * ry(playPiano ? 0.14f : pose * .38f);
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
   float a = playPiano ? (-0.75f + 0.14f * sinf(t * 7.5f + s * 1.5f)) : (isL ? -0.36f : (walk >= 0 ? .55f * cosf(cycle) * s : -.18f));
   M upper = side * ry(a) * rx(.14f * s);
   B(upper, 0, 0, -.085f, .128f, .128f, .215f, hdA);
   M fore = upper * at(0, 0, -.17f) * ry(playPiano ? -0.68f : (isL ? -0.40f : -.22f));
   B(fore, 0, 0, -.075f, .122f, .126f, .155f, hdA);
   B(fore, 0, 0, -.148f, .130f, .132f, .036f, hdDk);
   B(fore, 0, 0, -.200f, .098f, .102f, .095f, 0xf8b684);
   if (isL) lanternProp(fore({.04f, 0, -.23f}), atan2f(m.x.y, m.x.x), 0.92f);

   if (playPiano) {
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

 // === 10-BEAT MASTER STORYBOARD FOR EP014 (0.00s -> 63.583s, 1526 frames) ===
 void scene() {
  gen.seed(20274);
  const V pianoPos(-0.25f, 2.35f, 0.08f);

  if (t < 6.58f) {
   // BEAT 1 (0.00..6.58s) — Hook: Moonlit courtyard gazebo, outdoor upright piano glowing & playing floating golden notes!
   float u = sm(0.f, 6.58f, t);
   sceneMode = 1;
   pianoCourtyard(false, false);
   uprightPianoAndGazebo(pianoPos, true, true);
   view(mix(V(-1.75f, -1.25f, 1.65f), V(-0.85f, -0.35f, 1.48f), u),
        V(-0.25f, 2.15f, 1.32f), 0.72f, 0.50f);

  } else if (t < 11.93f) {
   // BEAT 2 (6.58..11.93s) — Spooky empty wooden piano stool while ivory keys magically depress & glow!
   float u = sm(6.58f, 11.93f, t);
   sceneMode = 1;
   pianoCourtyard(false, false);
   uprightPianoAndGazebo(pianoPos, true, true);
   view(mix(V(1.65f, -0.45f, 1.38f), V(0.85f, 0.25f, 1.24f), u),
        V(-0.25f, 1.85f, 0.92f), 0.78f, 0.46f);

  } else if (t < 17.97f) {
   // BEAT 3 (11.93..17.97s) — 10:00 PM! Boy holding brass lantern tiptoes curiously toward the playing outdoor piano!
   float u = sm(11.93f, 17.97f, t);
   sceneMode = 1;
   pianoCourtyard(false, false);
   uprightPianoAndGazebo(pianoPos, true, true);
   float bx = mixf(-2.55f, -1.25f, u);
   boy(at(bx, 1.15f, 0.08f) * rz(0.35f), 0.14f, -0.35f, u < 0.90f ? t * 1.7f : -1.f, -0.15f, true, false);
   view(mix(V(-1.95f, -1.05f, 1.50f), V(-0.95f, -0.45f, 1.44f), u),
        V(-0.65f, 1.85f, 1.15f), 0.76f, 0.48f);

  } else if (t < 23.22f) {
   // BEAT 4 (17.97..23.22s) — Close-up over empty stool: Ivory keys tapping down with subtle hint of tiny white cat paws!
   float u = sm(17.97f, 23.22f, t);
   sceneMode = 1;
   pianoCourtyard(false, false);
   uprightPianoAndGazebo(pianoPos, true, true);
   float cx = pianoPos.x + 0.35f * sinf(t * 1.4f);
   tuxedoCat(at(cx, pianoPos.y - 0.24f, pianoPos.z + 0.85f) * rz(-1.57f), true, false);
   view(mix(V(-1.15f, 0.45f, 1.18f), V(-0.35f, 0.75f, 1.16f), u),
        V(-0.20f, pianoPos.y - 0.24f, 0.96f), 0.82f, 0.44f);

  } else if (t < 29.54f) {
   // BEAT 5 (23.22..29.54s) — WARM TWIST REVEAL! Boy raises lantern & bursts out laughing at the tiny TUXEDO CAT playing the keys!
   float u = sm(23.22f, 29.54f, t);
   sceneMode = 2;
   pianoCourtyard(false, false);
   uprightPianoAndGazebo(pianoPos, true, true);
   float cx = pianoPos.x + 0.28f * sinf(t * 1.8f);
   tuxedoCat(at(cx, pianoPos.y - 0.24f, pianoPos.z + 0.85f) * rz(-1.42f), true, false);
   boy(at(-1.28f, 1.48f, 0.08f) * rz(-0.45f), 0.04f, 1.0f, -1.f, 0.25f, true, false);
   view(mix(V(-0.85f, -0.25f, 1.36f), V(0.35f, -0.10f, 1.30f), u),
        V(-0.55f, pianoPos.y - 0.35f, 1.08f), 0.74f, 0.44f);

  } else if (t < 35.93f) {
   // BEAT 6 (29.54..35.93s) — Giggle from above! Clean unobstructed view right up at the warm glowing 2nd-floor balcony!
   float u = sm(29.54f, 35.93f, t);
   sceneMode = 2;
   pianoCourtyard(true, false);
   uprightPianoAndGazebo(pianoPos, true, true);
   tuxedoCat(at(pianoPos.x + 0.15f, pianoPos.y - 0.24f, pianoPos.z + 0.85f) * rz(-1.57f), true, false);
   lightB = V(1.65f, 2.95f, 3.65f); strB = 1.45f;
   view(mix(V(2.35f, 0.95f, 3.25f), V(1.65f, 1.45f, 3.45f), u),
        V(1.65f, 3.38f, 3.42f), 0.80f, 0.44f);

  } else if (t < 43.27f) {
   // BEAT 7 (35.93..43.27s) — Two-level storytelling shot: Tuxedo cat playing keys below & smiling little girl waving from warm balcony above!
   float u = sm(35.93f, 43.27f, t);
   sceneMode = 2;
   pianoCourtyard(true, false);
   uprightPianoAndGazebo(pianoPos, true, true);
   tuxedoCat(at(pianoPos.x + 0.25f * sinf(t * 2.f), pianoPos.y - 0.24f, pianoPos.z + 0.85f) * rz(-1.45f), true, false);
   boy(at(-1.35f, 1.35f, 0.08f) * rz(0.75f), -0.18f, 0.90f, -1.f, -0.15f, true, false);
   view(mix(V(-0.85f, -1.65f, 1.75f), V(0.55f, -1.35f, 1.95f), u),
        V(0.45f, 2.65f, 2.15f), 0.68f, 0.50f);

  } else if (t < 49.62f) {
   // BEAT 8 (43.27..49.62s) — HEARTWARMING DUET! Boy sits on piano stool playing a real lullaby while Tuxedo Cat sits purring on piano lid!
   float u = sm(43.27f, 49.62f, t);
   sceneMode = 2;
   pianoCourtyard(true, true);
   uprightPianoAndGazebo(pianoPos, true, true);
   boy(at(pianoPos.x, pianoPos.y - 0.82f, 0.10f) * rz(1.57f), 0.06f, 1.0f, -1.f, -0.35f, false, true);
   tuxedoCat(at(pianoPos.x + 0.35f, pianoPos.y + 0.10f, pianoPos.z + 1.44f) * rz(-1.35f), false, true);
   lanternProp(V(pianoPos.x - 0.55f, pianoPos.y + 0.05f, pianoPos.z + 1.70f), 0.2f, 1.25f);
   view(mix(V(1.35f, 0.25f, 1.48f), V(-1.25f, 0.35f, 1.42f), u),
        V(pianoPos.x, pianoPos.y - 0.25f, 1.15f), 0.78f, 0.44f);

  } else if (t < 55.32f) {
   // BEAT 9 (49.62..55.32s) — Joyful applause! Smiling little girl clapping on the glowing balcony surrounded by floating golden notes!
   float u = sm(49.62f, 55.32f, t);
   sceneMode = 2;
   pianoCourtyard(true, true);
   uprightPianoAndGazebo(pianoPos, true, true);
   for (int k = 0; k < 6; k++) {
    float ph = fmodf(t * 0.32f + k * 0.16f, 1.f);
    musicNote({1.25f + (k % 3) * 0.42f, 3.05f, 2.75f + ph * 1.45f}, 1.05f);
   }
   lightB = V(1.65f, 2.95f, 3.65f); strB = 1.45f;
   view(mix(V(2.25f, 1.25f, 3.38f), V(1.55f, 1.45f, 3.46f), u),
        V(1.65f, 3.38f, 3.42f), 0.82f, 0.44f);

  } else {
   // BEAT 10 (55.32..63.583s) — Dreamy moonlit finale pull-back: Boy & Tuxedo Cat serenading the clapping girl on the balcony!
   float u = sm(55.32f, 63.583f, t);
   sceneMode = 2;
   pianoCourtyard(true, true);
   uprightPianoAndGazebo(pianoPos, true, true);
   boy(at(pianoPos.x, pianoPos.y - 0.82f, 0.10f) * rz(1.57f), 0.06f, 1.0f, -1.f, -0.35f, false, true);
   tuxedoCat(at(pianoPos.x + 0.35f, pianoPos.y + 0.10f, pianoPos.z + 1.44f) * rz(-1.35f), false, true);
   lanternProp(V(pianoPos.x - 0.55f, pianoPos.y + 0.05f, pianoPos.z + 1.70f), 0.2f, 1.25f);
   view(mix(V(-0.85f, -0.85f, 1.68f), V(-1.95f, -2.55f, 2.35f), u),
        mix(V(0.15f, 2.15f, 1.65f), V(0.45f, 2.75f, 2.25f), u), 0.68f, 0.54f);
  }
 }
};

int main(int c, char** v) {
#ifdef _WIN32
 _setmode(_fileno(stdout), _O_BINARY);
#endif
 int w = c > 1 ? atoi(v[1]) : 540, h = w * 16 / 9;
 bool a = c > 2 && v[2][0] == 'a';
 int N = 1526; // 63.583s @ 24fps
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
 P.render(w, h, c > 2 ? atof(v[2]) : 26.0f);
 for (int i = 0; i < w * h; i++) {
  img[i * 3] = clamp(int(P.out[i].x), 0, 255);
  img[i * 3 + 1] = clamp(int(P.out[i].y), 0, 255);
  img[i * 3 + 2] = clamp(int(P.out[i].z), 0, 255);
 }
 printf("P6\n%d %d\n255\n", w, h);
 fwrite(img.data(), 1, w * h * 3, stdout);
}
