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
inline int blendHex(int h1, int h2, float p) {
 p = sat(p);
 int r = int(((h1 >> 16) & 255) * (1 - p) + ((h2 >> 16) & 255) * p + .5f);
 int g = int(((h1 >> 8) & 255) * (1 - p) + ((h2 >> 8) & 255) * p + .5f);
 int b = int((h1 & 255) * (1 - p) + (h2 & 255) * p + .5f);
 return (clamp(r, 0, 255) << 16) | (clamp(g, 0, 255) << 8) | clamp(b, 0, 255);
}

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

 // 1 = eerie rainy midnight street, 2 = warm golden-lit rainy night reveal, 4 = sunny golden-hour 20-years-ago flashback
 int sceneMode = 1;
 V lightA = {0, 0, -50.f}; float strA = 0.f; // Boy's brass lantern
 V lightB = {0, 0, -50.f}; float strB = 0.f; // Red telephone booth warm interior bulb!

 mt19937 gen{20264};
 float rd(float a = 0, float b = 1) { return a + (b - a) * (gen() / 4294967296.f); }
 int pick(initializer_list<int> a) { return *(a.begin() + gen() % a.size()); }
 int mat = 0;

 void box(M m, V p, V d, int c, int flag = 0, float k = 1) {
  boxes.push_back({m * M(p), d * .5f, col(c) * k, flag, mat});
 }
 void beam(M b, V p, V q, float w, float h, int c) {
  V a = (q - p).unit(), n = (abs(a.z) > .96f ? X : Z).cross(a).unit();
  box(b * M((p + q) * .5f, a, n, a.cross(n)), {}, V((q - p).len() + .006f, w, h), c);
 }
 void view(V c, V l, float f, float aperture = 0.72f, float dist = 0) {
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
   // Warm nostalgic golden-hour flashback sky (20 years ago!)
   V base = mix(V(248, 184, 122), V(116, 152, 206), sat(r.z * 1.9f));
   float glow = powf(sat(r.dot(V(.3f, .6f, .35f).unit())), 6.f);
   return base + V(62, 42, 16) * glow;
  }
  V base = (sceneMode == 2)
   ? mix(V(84, 92, 138), V(18, 28, 66), sat(r.z * 2.2f))
   : mix(V(56, 72, 114), V(12, 20, 52), sat(r.z * 2.3f));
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
  V amb = (sceneMode == 4)
   ? (V(.88f, .82f, .76f) + V(.10f, .09f, .07f) * top + V(.06f, .04f, .02f) * side)
   : (V(.74f, .80f, .96f) + V(.10f, .11f, .13f) * top + V(.05f, .04f, .04f) * side);
  V sunC = (sceneMode == 4) ? V(.58f, .44f, .28f) : V(.34f, .30f, .28f);
  V c = f.c * (amb * ao + sunC * b);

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
   if (f.mat == 0) amp = .056f * tile(gx * 18, gy * 18) + .028f * tile(gx * 9, gy * 9);
   else if (f.mat == 1) amp = .062f * tile(gx * 56, gy * 7) + .024f * tile(gx * 80, gy * 18);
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
   float ndl = max(0.26f, f.n.dot(lv * (1.f / max(.01f, ld))));
   c = c + V(122, 74, 22) * (fall * ndl * lstr);
  };
  addPt(lightA, strA, 2.8f);
  addPt(lightB, strB, 3.6f);

  if (sceneMode == 1) {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 0.96f : 0.72f;
   c = c * V(.64f, .74f, .96f) * chBoost + V(6, 12, 26);
   if (p.z < .03f && f.mat == 0) {
    float sheen = powf(sat(0.5f + 0.5f * cosf(p.x * 1.4f + 0.25f * sinf(p.y * 14.f))), 3.5f);
    c = c + V(44, 48, 66) * sheen;
   }
  } else if (sceneMode == 2) {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 1.06f : 0.80f;
   c = c * V(.82f, .84f, .94f) * chBoost + V(10, 11, 20);
   if (p.z < .03f && f.mat == 0) {
    float sheen = powf(sat(0.55f + 0.45f * cosf(p.x * 1.3f)), 3.0f);
    c = c + V(58, 38, 16) * sheen;
   }
  } else if (sceneMode == 4) {
   // Golden afternoon nostalgic warmth!
   c = c * V(1.06f, .98f, .86f) + V(10, 6, 0);
  }

  float fogRate = (sceneMode == 1) ? 0.036f : (sceneMode == 4 ? 0.018f : 0.024f);
  float haze = 1.f - expf(-max(0.f, z - 3.0f) * fogRate);
  V fogCol = (sceneMode == 4) ? V(232, 182, 134) : (sceneMode == 2 ? V(78, 86, 126) : V(66, 82, 122));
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
   float warmGlow = (sceneMode == 2 ? 0.16f : (sceneMode == 4 ? 0.22f : 0.f)) * sat(.95f - v * 1.3f - U * U * 2.0f);
   c = c * V(1 + warmGlow * .20f, 1 + warmGlow * .10f, 1 - warmGlow * .10f) + V(18, 9, 2) * warmGlow;
   for (int l = 0; l < 3; l++) { float& q = (&c.x)[l]; if (q > 228) q = 228 + (q - 228) * 28.f / (28.f + q - 228); }
   out[i] = c;
  }
 }

 // === PROPS: LANTERN, RAIN STREAKS, VOICE SPARKLES, STREETLAMP ===
 void lanternProp(V pos, float yaw, float glowStr, bool isSlotB = false) {
  M lm = at(pos.x, pos.y, pos.z - 0.14f) * rz(yaw + 0.08f * sinf(t * 3.2f));
  mat = 0;
  box(lm, {0, 0, .135f}, {.09f, .02f, .022f}, 0x26222c);
  for (int s : {-1, 1}) box(lm, {s * .045f, 0, .105f}, {.02f, .02f, .065f}, 0x26222c);
  box(lm, {0, 0, .068f}, {.115f, .115f, .028f}, 0x322b36);
  box(lm, {0, 0, .048f}, {.155f, .155f, .026f}, 0x2a2430);
  box(lm, {0, 0, -.092f}, {.150f, .150f, .030f}, 0x2a2430);
  for (int ix : {-1, 1}) for (int iy : {-1, 1})
   box(lm, {ix * .062f, iy * .062f, -.022f}, {.020f, .020f, .135f}, 0x26222c);
  if (glowStr > 0.05f) {
   box(lm, {0, 0, -.022f}, {.102f, .102f, .118f}, 0xffc852, 1);
   box(lm, {0, 0, -.026f}, {.055f, .055f, .072f}, 0xfff5be, 1);
  } else {
   box(lm, {0, 0, -.022f}, {.100f, .100f, .115f}, 0x485266);
  }
  if (isSlotB) { lightB = {pos.x, pos.y, pos.z - 0.16f}; strB = glowStr; }
  else { lightA = {pos.x, pos.y, pos.z - 0.16f}; strA = glowStr; }
 }

 void rainDrops(float intensity) {
  if (intensity <= 0.05f) return;
  int cnt = int(95 * intensity);
  for (int k = 0; k < cnt; k++) {
   float seed1 = tile(k * 1.73f, 3.1f);
   float seed2 = tile(k * 2.91f, 7.4f);
   float rxPos = seed1 * 4.8f;
   float ryPos = -1.2f + (seed2 * 0.5f + 0.5f) * 5.2f;
   // Skip inside the dry phone booth footprint (x in -0.66..0.66, y in 1.42..2.70)
   if (fabsf(rxPos) < 0.72f && ryPos > 1.38f && ryPos < 2.76f) continue;
   float speed = 5.4f + (k % 5) * 0.65f;
   float rzPos = 4.6f - fmodf(t * speed + k * 0.73f, 4.5f);
   float sx = rxPos - (4.6f - rzPos) * 0.09f;
   box(at(sx, ryPos, rzPos) * ry(0.11f), {}, {0.012f, 0.012f, 0.24f}, (k % 3 == 0 ? 0xaec8f2 : 0x7e9bc8), 1);
  }
 }

 void warmSparkles(V center, float strength) {
  if (strength <= 0.05f) return;
  for (int k = 0; k < 12; k++) {
   float ang = k * 0.92f + t * 1.35f;
   float rad = 0.36f + 0.26f * ((k * 3) % 5) / 4.f;
   float dz = fmodf(t * 0.35f + k * 0.19f, 0.72f) - 0.12f;
   V sp = center + V(cosf(ang) * rad, sinf(ang) * rad * 0.45f, dz);
   float sz = (0.022f + 0.012f * (k % 3)) * strength;
   box(at(sp.x, sp.y, sp.z) * rz(t * 2.f + k), {}, {sz, sz, sz}, (k % 2 ? 0xffe47c : 0xffbe52), 1);
  }
 }

 void streetLamp(float x, float y, float h, bool litLamp) {
  M I; mat = 0;
  box(I, {x, y, h * .5f}, {.095f, .095f, h}, 0x222634);
  box(I, {x, y, .18f}, {.22f, .22f, .36f}, 0x1b1e2c);
  box(I, {x, y, h}, {.24f, .24f, .07f}, 0x1f2330);
  box(I, {x, y, h + .17f}, {.19f, .19f, .27f}, litLamp ? 0xffcf6e : 0x525d76, litLamp ? 1 : 0);
  if (litLamp) box(I, {x, y, h + .17f}, {.10f, .10f, .16f}, 0xfff5c4, 1);
  for (int i : {-1, 1}) for (int j : {-1, 1})
   box(I, {x + i * .10f, y + j * .10f, h + .17f}, {.024f, .024f, .28f}, 0x1f2330);
  box(I, {x, y, h + .34f}, {.32f, .32f, .075f}, 0x252938);
 }

 // === HERO PROP: ICONIC RED VINTAGE TELEPHONE BOOTH WITH CUT CORD, RINGING PHONE, SECRET CASSETTE BOX & SOLAR PANEL! ===
 // doorOpen: 0=closed..1=wide open outward left
 // ringLevel: 0=silent..1=vibrating & pulsing golden soundwave rings!
 // handsetOnCradle: true=resting on phone, false=held in Boy/Electrician hand
 // panelOpen: 0=secret lower iron box shut..1=swung open showing spinning cassette recorder!
 // boothGlow: intensity of warm amber interior ceiling bulb (sets lightB!)
 void redPhoneBooth(V basePos, float doorOpen, float ringLevel, bool handsetOnCradle, float panelOpen, float boothGlow, bool showWireCut = true) {
  M bm = at(basePos.x, basePos.y, basePos.z);
  int redA = 0xb82424, redB = 0xd2302e, redDk = 0x7e181a;
  int woodBack = 0x7c3626, woodShelf = 0x5c2e20;
  mat = 0;

  // Stone base plinth (1.38 x 1.38 x 0.10)
  box(bm, {0, 0, .05f}, {1.42f, 1.42f, .10f}, 0x3b404e);
  box(bm, {0, 0, .11f}, {1.26f, 1.26f, .04f}, 0x5d5852); // interior floor

  // 4 sturdy red corner pillars (h = 2.28m, z = 0.12..2.40)
  for (int ix : {-1, 1}) for (int iy : {-1, 1}) {
   box(bm, {ix * .58f, iy * .58f, 1.26f}, {.14f, .14f, 2.28f}, redA);
   box(bm, {ix * .60f, iy * .60f, 1.26f}, {.10f, .10f, 2.24f}, redB);
  }

  // Solid warm-wood back interior wall (+Y = +0.58) so camera looking from -Y sees the phone, cut wire & secret box cleanly!
  mat = 1;
  box(bm, {0, .59f, 1.26f}, {1.16f, .10f, 2.26f}, redDk); // exterior red back
  box(bm, {0, .53f, 1.26f}, {1.06f, .04f, 2.18f}, woodBack); // warm interior timber panel
  mat = 0;

  // Left & Right side walls with classic open British red window mullions (transparent openings so light floods through!)
  for (int sx : {-1, 1}) {
   box(bm, {sx * .59f, 0, .36f}, {.08f, 1.12f, .48f}, redA); // lower red kickplate
   box(bm, {sx * .59f, 0, 2.18f}, {.09f, 1.14f, .14f}, redA); // top rail
   for (float my : {-.22f, .22f}) box(bm, {sx * .59f, my, 1.36f}, {.045f, .045f, 1.56f}, redB);
   for (float mz : {.85f, 1.22f, 1.59f, 1.92f}) box(bm, {sx * .59f, 0, mz}, {.045f, 1.08f, .045f}, redB);
  }

  // Iconic warm glowing "TELEPHONE" transom lightboxes on front, left & right + curved stepped red dome roof!
  box(bm, {0, -.59f, 2.24f}, {1.16f, .12f, .28f}, redA);
  box(bm, {0, -.64f, 2.24f}, {.92f, .04f, .18f}, 0xffebba, 1); // front glowing header strip!
  for (int k = 0; k < 7; k++) box(bm, {-.34f + k * .112f, -.665f, 2.24f}, {.052f, .016f, .10f}, 0x5c1818); // crisp stylized red lettering bars
  for (int sx : {-1, 1}) {
   box(bm, {sx * .59f, 0, 2.24f}, {.12f, 1.16f, .28f}, redA);
   box(bm, {sx * .64f, 0, 2.24f}, {.04f, .88f, .18f}, 0xffebba, 1);
  }

  // Classic curved red voxel dome roof (z = 2.40..2.74)
  box(bm, {0, 0, 2.44f}, {1.38f, 1.38f, .12f}, redDk);
  box(bm, {0, 0, 2.55f}, {1.24f, 1.24f, .12f}, redA);
  box(bm, {0, 0, 2.65f}, {.96f, .96f, .10f}, redB);
  box(bm, {0, 0, 2.73f}, {.62f, .62f, .07f}, redA);

  // TINY ROOFTOP SOLAR PANEL (tilted clearly toward front -Y camera so viewers spot it immediately in B7b!)
  {
   M sp = bm * at(.06f, -.08f, 2.84f) * rx(0.42f);
   box(sp, {0, 0, -.03f}, {.76f, .56f, .045f}, 0x9aa6b8); // crisp silver aluminum frame
   box(sp, {0, 0, 0.f}, {.68f, .48f, .032f}, 0x1b4c96);   // vivid deep cobalt solar cells!
   for (float gx : {-.22f, 0.f, .22f}) box(sp, {gx, 0, .020f}, {.018f, .48f, .012f}, 0xa8d8ff, 1);
   for (float gy : {-.13f, .13f}) box(sp, {0, gy, .020f}, {.68f, .018f, .012f}, 0xa8d8ff, 1);
   // Bright yellow power wire running neatly from solar panel down the inner right corner pillar to the hidden cassette box!
   beam(bm, {.44f, .46f, 2.74f}, {.46f, .46f, 0.72f}, .028f, .028f, 0xffcc48);
  }

  // Warm interior ceiling bulb casting cozy amber light inside booth!
  box(bm, {0, .05f, 2.34f}, {.22f, .22f, .06f}, 0x342828);
  box(bm, {0, .05f, 2.26f}, {.16f, .16f, .12f}, boothGlow > 0.1f ? 0xffe084 : 0x5c6476, boothGlow > 0.1f ? 1 : 0);
  lightB = bm({0, .05f, 2.08f});
  strB = boothGlow;

  // Animated Front Hinged Red Glass Door (hinged on LEFT x = -0.58, y = -0.58, swings OUTWARD left!)
  {
   M dm = bm * at(-.58f, -.58f, 0.12f) * rz(-doorOpen * 2.05f);
   box(dm, {.56f, 0, .24f}, {1.06f, .07f, .48f}, redA);   // lower door kickplate
   box(dm, {.56f, 0, 1.98f}, {1.06f, .07f, .10f}, redA);  // top rail
   box(dm, {.05f, 0, 1.00f}, {.08f, .07f, 1.98f}, redB);  // hinge stile
   box(dm, {1.07f, 0, 1.00f}, {.08f, .07f, 1.98f}, redB); // handle stile
   for (float dx : {.40f, .74f}) box(dm, {dx, 0, 1.22f}, {.04f, .04f, 1.46f}, redB);
   for (float dz : {.78f, 1.12f, 1.46f, 1.76f}) box(dm, {.56f, 0, dz}, {1.02f, .04f, .04f}, redB);
   box(dm, {1.00f, -.05f, 1.02f}, {.05f, .07f, .16f}, 0xdca846); // brass pull handle
  }

  // Interior wooden shelf under phone
  mat = 1;
  box(bm, {.05f, .36f, 1.12f}, {.92f, .30f, .06f}, woodShelf);
  mat = 0;

  // === VINTAGE BLACK ROTARY TELEPHONE (bold & prominent on back wall at x = +0.08, y = +0.42, z = 1.52!) ===
  float jx = ringLevel > 0.05f ? sinf(t * 78.f) * 0.018f * ringLevel : 0.f;
  float jz = ringLevel > 0.05f ? cosf(t * 92.f) * 0.014f * ringLevel : 0.f;
  M pm = bm * at(.08f + jx, .41f, 1.52f + jz);
  int bakA = 0x1a1c24, bakB = 0x2b303d, chrome = 0xc8ccd6;
  box(pm, {0, 0, 0}, {.40f, .20f, .36f}, bakA);
  box(pm, {0, -.045f, -.02f}, {.35f, .18f, .29f}, bakB);
  // Circular cream-silver rotary dial plate!
  box(pm, {0, -.136f, -.03f}, {.23f, .028f, .23f}, 0xf2ece0);
  box(pm, {0, -.150f, -.03f}, {.13f, .024f, .13f}, bakB);
  for (int k = 0; k < 8; k++) {
   float ang = k * (tau / 8.f);
   box(pm, {cosf(ang) * .082f, -.152f, -.03f + sinf(ang) * .082f}, {.028f, .026f, .028f}, 0x14161e);
  }
  // Twin brass bell domes + cradle forks on top
  for (int sx : {-1, 1}) {
   box(pm, {sx * .115f, -.02f, .195f}, {.088f, .088f, .064f}, 0xdfa83e);
   box(pm, {sx * .108f, -.03f, .230f}, {.034f, .044f, .068f}, chrome);
  }
  // Vintage Bakelite Handset (resting on cradle when handsetOnCradle == true)
  if (handsetOnCradle) {
   float hop = ringLevel > 0.05f ? fabsf(sinf(t * 56.f)) * 0.032f * ringLevel : 0.f;
   M hm = pm * at(0, -.04f, .26f + hop) * ry(ringLevel * 0.10f * sinf(t * 48.f));
   box(hm, {0, 0, 0}, {.44f, .072f, .068f}, bakA);
   for (int sx : {-1, 1}) box(hm, {sx * .22f, -.028f, -.028f}, {.11f, .11f, .11f}, bakB);
  }
  // Coiled handset cord hanging neatly on left side of phone
  for (int k = 0; k < 7; k++) {
   float ang = k * 0.48f;
   box(pm, {-.22f - 0.032f * sinf(ang), -.04f, .16f - k * .054f}, {.042f, .042f, .038f}, 0x161820);
  }

  // === DRAMATIC GOLDEN RING SOUNDWAVE ARCS WHEN PHONE RINGS! ===
  if (ringLevel > 0.05f) {
   for (int sx : {-1, 1}) {
    for (int ring = 0; ring < 3; ring++) {
     float ph = fmodf(t * 3.8f + ring * 0.33f, 1.f);
     float rad = 0.28f + ph * 0.34f;
     float vis = (1.f - ph) * ringLevel;
     if (vis < 0.12f) continue;
     for (int seg = -2; seg <= 2; seg++) {
      float a = seg * 0.32f;
      V wp = pm({sx * cosf(a) * rad, -.10f, .08f + sinf(a) * rad});
      box(at(wp.x, wp.y, wp.z) * ry(sx * a), {}, {.042f * vis + .018f, .036f, .082f * vis + .026f}, (ring == 0 ? 0xfff2a8 : 0xffbe3b), 1);
     }
    }
   }
  }

  // === UNMISTAKABLE SEVERED BLACK TELEPHONE CABLE WITH FRAYED COPPER TIPS! (Prominently centered below phone!) ===
  if (showWireCut) {
   // Upper dangling half snapped at z = 0.84
   beam(bm, {-.08f, .39f, 1.34f}, {-.12f, .37f, 0.84f}, .046f, .046f, 0x14161e);
   for (int s : {-1, 0, 1})
    box(bm, {-.12f + s * .026f, .37f, 0.80f}, {.018f, .018f, .072f}, 0xff9d3b, 1); // glowing frayed copper wires!
   // Clear 0.28m AIR GAP so viewer IMMEDIATELY sees the wire is cut in half!
   // Lower dead cable stub curving up from floor to z = 0.50
   beam(bm, {-.11f, .37f, 0.14f}, {-.10f, .37f, 0.50f}, .046f, .046f, 0x14161e);
   for (int s : {-1, 0, 1})
    box(bm, {-.10f + s * .026f, .37f, 0.54f}, {.018f, .018f, .072f}, 0xff9d3b, 1); // matching frayed copper tips!
  }

  // === SECRET METAL MAINTENANCE BOX UNDER SHELF (x = +0.26, y = +0.43, z = 0.72) HIDING THE SOLAR CASSETTE RECORDER! ===
  {
   M bx = bm * at(.25f, .43f, .72f);
   // Outer metal box casing
   box(bx, {0, .06f, 0}, {.44f, .18f, .36f}, 0x383e4a);
   box(bx, {0, -.01f, .17f}, {.44f, .24f, .04f}, 0x454c5a);
   box(bx, {0, -.01f, -.17f}, {.44f, .24f, .04f}, 0x454c5a);
   for (int sx : {-1, 1}) box(bx, {sx * .20f, -.01f, 0}, {.04f, .24f, .36f}, 0x454c5a);
   // Yellow wire entering right side of box from rooftop solar panel!
   beam(bm, {.46f, .46f, .72f}, {.38f, .43f, .72f}, .024f, .024f, 0xf2be42);

   // INSIDE THE BOX: Vintage Solar Cassette Voice Recorder with TWO VISIBLY SPINNING REELS + WARM GLOWING LED!
   box(bx, {0, .01f, -.01f}, {.34f, .14f, .24f}, 0x2f5f68); // vintage retro teal-slate cassette deck
   box(bx, {0, -.062f, .02f}, {.26f, .025f, .12f}, 0xeadcc2); // cassette window frame
   for (int sx : {-1, 1}) {
    M reel = bx * at(sx * .072f, -.078f, .02f) * ry(t * 4.5f); // actively spinning reels!
    box(reel, {0, 0, 0}, {.076f, .024f, .076f}, 0x222026);
    box(reel, {0, -.010f, 0}, {.056f, .016f, .018f}, 0xf2e6d0);
    box(reel, {0, -.010f, 0}, {.018f, .016f, .056f}, 0xf2e6d0);
   }
   // Warm glowing playback indicator LED + brass play button!
   box(bx, {.12f, -.072f, -.075f}, {.036f, .024f, .036f}, 0xffb838, 1);
   box(bx, {-.06f, -.072f, -.075f}, {.14f, .024f, .034f}, 0xc8ccd6);

   // Hinged front iron cover panel swinging open to the RIGHT (panelOpen = 0..1)
   M lid = bx * at(.21f, -.13f, 0) * rz(panelOpen * 2.05f);
   box(lid, {-.21f, 0, 0}, {.44f, .035f, .36f}, 0x4c5464);
   box(lid, {-.36f, -.025f, 0}, {.04f, .03f, .10f}, 0xd6a642); // brass latch
  }
 }

 // === SETTING: RAINY EUROPEAN STREET CORNER + 11:00 CLOCK TOWER ===
 void streetCorner(bool windowsLit, bool sunnyFlashback) {
  M I; mat = 0;
  // Wet cobblestone street
  for (int i = -16; i <= 18; i++) {
   for (int j = -4; j <= 4; j++) {
    float cx = i * 0.64f + (j % 2 ? 0.30f : 0.f);
    float cy = j * 0.54f;
    float dz = 0.004f * tile(i * 3.f, j * 5.f);
    int c = sunnyFlashback
     ? pick({0x7e766e, 0x8a8278, 0x746d66, 0x928a7f})
     : pick({0x444d62, 0x4e586e, 0x3c4456, 0x555f76});
    box(I, {cx, cy, -.045f + dz}, {0.61f, 0.51f, 0.09f}, c);
   }
  }
  // Stone sidewalks + European half-timbered town houses
  for (int si : {-1, 1}) {
   for (int i = -15; i <= 15; i++) {
    int curb = sunnyFlashback ? pick({0x968e84, 0x9f968b}) : pick({0x626a7c, 0x6c7588});
    box(I, {i * 1.0f, si * 3.45f, .04f}, {0.98f, 2.2f, .08f}, curb);
    // Keep hero corridor x = -3..+3 completely clear of streetlamps!
    if (i == -5 || i == 5 || i == -10 || i == 10)
     streetLamp(i * 1.0f, si * 2.46f, 1.92f, !sunnyFlashback);
   }
   for (int j = -4; j <= 4; j++) {
    float hx = j * 3.85f, hy = si * 5.65f;
    M hm = at(hx, hy, 0.08f) * rz(si > 0 ? 0.f : pi);
    int wall = sunnyFlashback
     ? pick({0xc6b49e, 0xbeac96, 0xb8a690})
     : pick({0x8a7e78, 0x7c7474, 0x847a75, 0x767074});
    int roof = sunnyFlashback
     ? pick({0x7c463c, 0x624e58, 0x52485c})
     : pick({0x384258, 0x483844, 0x323c52});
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
      box(hm, {.26f, -1.66f, .70f}, {.08f, .08f, .08f}, 0xd6aa48);
      continue;
     }
     bool litWin = windowsLit && ((j + int(wz)) % 2 == 0);
     box(hm, {wx, -1.64f, wz}, {.60f, .06f, .76f}, litWin ? 0xffbf58 : (sunnyFlashback ? 0x5c7292 : 0x262e42), litWin ? 1 : 0);
     for (int s : {-1, 1})
      box(hm, {wx + s * .46f, -1.64f, wz}, {.24f, .05f, .80f}, 0x3a4d66); // blue-slate shutters
    }
   }
  }

  // === GOTHIC TOWN CLOCK TOWER POINTING CLEANLY TO 11:00 PM! (Soaring cleanly ABOVE roofs in upper-left sky!) ===
  {
   M ct = at(-3.6f, 12.2f, 0.f) * rz(pi * 0.5f);
   int stone = sunnyFlashback ? 0x8e867e : 0x525c74;
   box(ct, {0, 0, 4.6f}, {3.2f, 3.2f, 9.2f}, stone);
   box(ct, {0, 0, 9.6f}, {3.5f, 3.5f, 1.0f}, sunnyFlashback ? 0x766e68 : 0x424b62);
   for (int k = 0; k < 6; k++)
    box(ct, {0, 0, 10.2f + k * .48f}, {3.0f - k * .46f, 3.0f - k * .46f, .50f}, sunnyFlashback ? 0x524c58 : 0x2e374e);
   box(ct, {-1.64f, 0, 8.2f}, {.10f, 1.72f, 1.72f}, 0xffe6a0, 1);
   box(ct, {-1.68f, 0, 9.08f}, {.08f, 1.86f, .10f}, 0x2a2434);
   box(ct, {-1.68f, 0, 7.32f}, {.08f, 1.86f, .10f}, 0x2a2434);
   for (int s : {-1, 1}) box(ct, {-1.68f, s * .88f, 8.2f}, {.08f, .10f, 1.86f}, 0x2a2434);
   M dial = ct * at(-1.72f, 0.f, 8.2f);
   box(dial, {0, 0, 0.38f}, {.07f, .09f, 0.76f}, 0x1e1a28); // 12 o'clock minute hand
   M hHand = dial * rx(0.52f);
   box(hHand, {0, 0, 0.26f}, {.07f, .11f, 0.52f}, 0x1e1a28); // 11 o'clock hour hand
   box(dial, {-.02f, 0, 0}, {.08f, .16f, .16f}, 0x1e1a28);
  }
 }

 // === CHARACTER 1: SIGNATURE MICRO-VOXEL BOY (Dark teal hoodie, mustard scarf, brass lantern, optional handset at ear!) ===
 void boy(M m, float pose, float feeling, float armLift, float walk, float lookYaw, bool holdLantern, bool holdHandset = false, float crouch = 0.f) {
  mat = 2;
  float cycle = walk * tau;
  float bob = walk < 0 ? 0.f : .024f * abs(cosf(cycle));
  M h = m * at(0, 0, .58f + bob - crouch * 0.26f);
  M torso = h * ry(pose * .38f + crouch * .28f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };

  int hdA = 0x1e6f6e, hdB = 0x248280, hdDk = 0x155252;
  int scA = 0xf0b238, scB = 0xd99626;
  B(h, 0, 0, 0, .24f, .33f, .16f, 0x26344d);
  B(torso, 0, 0, .21f, .25f, .36f, .37f, hdA);
  B(torso, 0, 0, .23f, .262f, .34f, .31f, hdB);
  B(torso, 0, 0, .05f, .27f, .38f, .075f, hdDk);
  for (int s : {-1, 1}) {
   B(torso, .132f, s * .10f, .125f, .026f, .12f, .11f, hdDk);
   B(torso, .138f, s * .10f, .125f, .016f, .105f, .092f, hdB);
  }
  B(torso, .130f, 0, .23f, .020f, .055f, .32f, 0x3b3532);
  B(torso, -.095f, 0, .38f, .18f, .43f, .14f, hdDk);
  B(torso, -.135f, 0, .41f, .11f, .37f, .11f, hdB);
  for (int s : {-1, 1}) B(torso, -.01f, s * .19f, .40f, .16f, .085f, .11f, hdA);
  B(torso, .02f, 0, .41f, .245f, .31f, .085f, scA);
  B(torso, .03f, 0, .455f, .215f, .27f, .060f, scB);
  B(torso, .04f, .03f, .38f, .255f, .16f, .065f, 0xffc64d);
  B(torso, .01f, 0, .495f, .165f, .165f, .095f, 0xf2b484);
  for (int s : {-1, 1}) B(torso, .142f, s * .082f, .315f, .018f, .018f, .145f, 0xd8cdb4);

  for (int s : {-1, 1}) {
   M side = torso * at(0, s * .225f, .325f);
   bool isLanternArm = holdLantern && (s == -1);
   bool isPhoneArm = holdHandset && (s == 1);
   float a = isPhoneArm ? -1.42f : (isLanternArm ? -0.36f : (walk >= 0 ? .55f * cosf(cycle) * s : (-.15f - armLift * 1.10f)));
   M upper = side * ry(a) * rx(isPhoneArm ? -0.22f : (.14f * s));
   B(upper, 0, 0, -.085f, .128f, .128f, .215f, hdA);
   M fore = upper * at(0, 0, -.17f) * ry(isPhoneArm ? -1.05f : (isLanternArm ? -0.40f : (-.22f - armLift * .45f)));
   B(fore, 0, 0, -.075f, .122f, .126f, .155f, hdA);
   B(fore, 0, 0, -.148f, .130f, .132f, .036f, hdDk);
   B(fore, 0, 0, -.200f, .098f, .102f, .095f, 0xf8b684);
   if (isLanternArm) {
    V handWorld = fore({.04f, 0, -.23f});
    lanternProp(handWorld, atan2f(m.x.y, m.x.x), 0.92f, false);
   }
   if (isPhoneArm) {
    // Classic black bakelite handset held right up beside the boy's ear!
    M ph = fore * at(.03f, -.04f, -.22f) * rx(0.35f) * ry(0.45f);
    box(ph, {0, 0, 0}, {.06f, .06f, .34f}, 0x1c1e26);
    box(ph, {.02f, -.03f, .16f}, {.09f, .09f, .09f}, 0x2b2f3b);
    box(ph, {.02f, -.03f, -.16f}, {.09f, .09f, .09f}, 0x2b2f3b);
   }

   float ph = walk >= 0 ? fmod(cycle + (s == 1 ? pi : 0), tau) : 0.f;
   float fz = walk >= 0 ? .075f * max(0.f, sinf(ph)) : 0.f;
   float fx = walk >= 0 ? (ph < pi ? -.17f * cosf(ph) : .17f - .34f * (ph - pi) / pi) : 0.f;
   V ankle(fx, s * .098f, .11f + fz - (.58f + bob - crouch * 0.26f));
   V knee = ankle * .5f + V(.032f + fz + crouch * 0.14f, .03f * s, .01f);
   beam(h, {0, s * .098f, 0}, knee, .142f, .142f, 0x283854);
   beam(h, knee, ankle, .118f, .118f, 0x23314a);
   M foot = m * at(fx, s * .098f, fz);
   B(foot, .022f, 0, .058f, .21f, .125f, .078f, 0xb83834); // red sneakers matching Thumbnail!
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
   float blink = fabsf(sinf(t * 1.7f + .2f));
   if (blink < .07f && feeling > -0.3f) {
    B(face, .222f, y, -.018f, .022f, .074f, .018f, 0x2a1b24);
   } else {
    float wide = feeling < -0.5f ? 0.016f : 0.f;
    B(face, .216f, y, -.016f, .016f, .092f + wide, .096f + wide, 0xfff8f0);
    B(face, .224f, y - s * .006f, -.018f, .020f, .060f, .082f, 0x24161a);
    B(face, .236f, y - .016f, .006f, .012f, .024f, .026f, 0xffffff);
    B(face, .220f, y, .036f + wide * 0.5f, .024f, .098f, .016f, 0x24161a);
   }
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
  B(face, .04f, -.08f, .325f, .11f, .09f, .085f, h3);
  B(face, -.04f, .09f, .335f, .12f, .10f, .095f, h2);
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

 // === CHARACTER 2: KINDLY OLD ELECTRICIAN (20 years ago flashback — Micro-Voxel blue overalls, toolbelt, spectacles, snowy mustache, warm smile!) ===
 void oldElectrician(M m, float bend, float armWork, bool holdHandset = false) {
  mat = 2;
  M h = m * at(0, 0, 0.80f - bend * 0.16f);
  M torso = h * ry(bend * 0.34f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };

  int shirt = 0xd8cdb8, ovA = 0x2d4e78, ovB = 0x396090, belt = 0x6c4224;
  B(h, 0, 0, 0, .28f, .40f, .18f, ovA);
  B(torso, 0, 0, .26f, .29f, .44f, .48f, shirt);
  B(torso, .02f, 0, .22f, .31f, .42f, .36f, ovB); // blue denim overalls bib!
  for (int s : {-1, 1}) B(torso, .04f, s * .14f, .44f, .29f, .07f, .18f, ovA); // shoulder straps
  B(torso, .01f, 0, .06f, .34f, .46f, .085f, belt); // leather utility toolbelt
  B(torso, .18f, -.12f, .06f, .07f, .10f, .11f, 0x8c5830); // tool pouch
  B(torso, .18f, .11f, .06f, .07f, .09f, .11f, 0xd8a83c);  // yellow screwdriver handle peeking out
  B(torso, .01f, 0, .54f, .18f, .18f, .10f, 0xeeb68c);

  for (int s : {-1, 1}) {
   bool isPhoneArm = holdHandset && (s == 1);
   float a = isPhoneArm ? -1.40f : (-0.42f - armWork * 0.55f + 0.12f * sinf(t * 3.8f + s));
   M upper = torso * at(0, s * .27f, .42f) * ry(a) * rx(isPhoneArm ? -0.18f : (.10f * s));
   B(upper, 0, 0, -.12f, .145f, .145f, .26f, shirt);
   M fore = upper * at(0, 0, -.22f) * ry(isPhoneArm ? -1.05f : (-0.38f - armWork * 0.35f));
   B(fore, 0, 0, -.10f, .135f, .135f, .20f, shirt);
   B(fore, 0, 0, -.22f, .105f, .105f, .10f, 0xf2ba8e);
   if (isPhoneArm) {
    M ph = fore * at(.03f, -.04f, -.24f) * rx(0.32f) * ry(0.45f);
    box(ph, {0, 0, 0}, {.06f, .06f, .34f}, 0x1c1e26);
    box(ph, {.02f, -.03f, .16f}, {.09f, .09f, .09f}, 0x2b2f3b);
    box(ph, {.02f, -.03f, -.16f}, {.09f, .09f, .09f}, 0x2b2f3b);
   }
   V ankle(0, s * .12f, .10f - (0.80f - bend * 0.16f));
   V knee = ankle * .5f + V(.03f + bend * 0.10f, 0, .02f);
   beam(h, {0, s * .12f, 0}, knee, .16f, .16f, ovA);
   beam(h, knee, ankle, .14f, .14f, ovA);
   B(m * at(0, s * .12f, 0), .03f, 0, .06f, .25f, .14f, .11f, 0x523424);
  }

  M face = torso * at(.02f, 0, .74f) * ry(bend * .25f + .02f * sinf(t * 2.2f));
  B(face, 0, 0, 0, .40f, .44f, .41f, 0xf4bc92);
  B(face, .01f, 0, -.01f, .44f, .39f, .35f, 0xf6c096);
  B(face, .225f, 0, -.05f, .052f, .048f, .050f, 0xeba074);
  for (int s : {-1, 1}) {
   float y = s * .102f;
   B(face, .01f, s * .24f, -.04f, .08f, .055f, .10f, 0xeba478);
   B(face, .212f, s * .148f, -.08f, .018f, .076f, .034f, 0xf69882);
   B(face, .216f, y, -.008f, .016f, .082f, .080f, 0xfff8f2);
   B(face, .224f, y, -.010f, .020f, .054f, .072f, 0x2a1e1e);
   B(face, .236f, y - .012f, .008f, .011f, .022f, .024f, 0xffffff);
   B(face, .224f, y, .066f, .028f, .086f, .026f, 0xe4e8f0); // snowy eyebrows
   // Round brass vintage electrician spectacles!
   B(face, .238f, y, -.008f, .014f, .112f, .016f, 0xc89a3c);
   B(face, .238f, y, -.058f, .014f, .112f, .016f, 0xc89a3c);
   B(face, .238f, y - .052f, -.032f, .014f, .016f, .064f, 0xc89a3c);
   B(face, .238f, y + .052f, -.032f, .014f, .016f, .064f, 0xc89a3c);
  }
  B(face, .238f, 0, -.014f, .014f, .055f, .016f, 0xc89a3c); // spectacles bridge
  // Snowy white mustache & warm grandfather smile!
  mat = 3;
  B(face, .218f, 0, -.092f, .036f, .185f, .038f, 0xe6eaf2);
  for (int s : {-1, 1}) B(face, .210f, s * .104f, -.108f, .034f, .048f, .040f, 0xd8dce6);
  // Silver-white side hair under blue vintage work cap
  B(face, -.16f, 0, .02f, .16f, .46f, .28f, 0xdce0ea);
  for (int s : {-1, 1}) B(face, -.02f, s * .235f, .04f, .24f, .07f, .18f, 0xe4e8f0);
  mat = 2;
  B(face, .222f, 0, -.136f, .020f, .082f, .020f, 0x9c4044);
  for (int s : {-1, 1}) B(face, .224f, s * .046f, -.124f, .018f, .022f, .018f, 0x9c4044);
  // Warm brown flat workman cap!
  B(face, -.01f, 0, .21f, .46f, .48f, .14f, 0x5c4638);
  B(face, .18f, 0, .155f, .24f, .44f, .045f, 0x46342a);
  mat = 0;

  // Vintage metal toolbox resting right beside the electrician's boots!
  M tb = m * at(0.18f, -0.48f, 0.f) * rz(0.3f);
  box(tb, {0, 0, .12f}, {.38f, .20f, .22f}, 0x8e342c);
  box(tb, {0, 0, .24f}, {.39f, .21f, .05f}, 0xa44038);
  box(tb, {0, 0, .30f}, {.14f, .04f, .04f}, 0x2a2d36);
 }

 // === CHARACTER 3: MICRO-VOXEL PASSERBY CITIZEN (Frightened at 11:00 PM ringing!) ===
 void citizen(M m, float walk, int coatCol, int hairCol) {
  mat = 2;
  float cy = walk * tau;
  float bob = walk >= 0 ? .024f * abs(cosf(cy)) : 0.f;
  M h = m * at(0, 0, .74f + bob);
  M torso = h * ry(0.14f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  B(h, 0, 0, 0, .26f, .36f, .16f, 0x262c3d);
  B(torso, 0, 0, .24f, .28f, .40f, .48f, coatCol);
  B(torso, .02f, 0, .44f, .25f, .34f, .10f, 0xc8a468);
  for (int s : {-1, 1}) {
   float a = walk >= 0 ? .65f * cosf(cy) * s : -.25f;
   M arm = torso * at(0, s * .25f, .38f) * ry(a);
   B(arm, 0, 0, -.16f, .13f, .13f, .34f, coatCol);
   B(arm, 0, 0, -.36f, .095f, .095f, .095f, 0xf2ba8e);
   float ph = walk >= 0 ? fmod(cy + (s == 1 ? pi : 0), tau) : 0.f;
   float fx = walk >= 0 ? (ph < pi ? -.19f * cosf(ph) : .19f - .38f * (ph - pi) / pi) : 0.f;
   float fz = walk >= 0 ? .08f * max(0.f, sinf(ph)) : 0.f;
   V ankle(fx, s * .11f, .10f + fz - .74f - bob);
   beam(h, {0, s * .11f, 0}, ankle, .14f, .14f, 0x262c3d);
   B(m * at(fx, s * .11f, fz), .03f, 0, .05f, .23f, .13f, .09f, 0x2e2424);
  }
  M face = torso * at(.02f, 0, .68f);
  B(face, 0, 0, 0, .38f, .40f, .38f, 0xf4bc90);
  for (int s : {-1, 1}) {
   B(face, .195f, s * .096f, -.01f, .016f, .08f, .08f, 0xfff8f0);
   B(face, .202f, s * .096f, -.01f, .018f, .052f, .068f, 0x20181c);
  }
  B(face, .198f, 0, -.12f, .02f, .055f, .036f, 0x5c262c); // shocked O-mouth!
  mat = 3;
  B(face, -.04f, 0, .17f, .42f, .44f, .15f, hairCol);
  B(face, -.16f, 0, 0, .14f, .42f, .28f, hairCol);
  mat = 0;
 }

 // === 10-BEAT MASTER STORYBOARD MATCHED TO TIMELINE.JSON (0.00s -> 55.833s) ===
 void scene() {
  gen.seed(20264);
  const V boothPos(0.0f, 2.05f, 0.08f);

  if (t < 4.50f) {
   // BEAT 1 (L01: 0.00..4.50s) — Hook: Iconic glowing RED phone booth with severed dangling wire & 11:00 clock tower!
   float u = sm(0.f, 4.50f, t);
   sceneMode = 1;
   streetCorner(false, false);
   redPhoneBooth(boothPos, 0.88f, 0.0f, true, 0.0f, 1.15f, true);
   rainDrops(0.65f);
   // Camera on RIGHT-FRONT so open red door frames LEFT cleanly and rotary phone + severed wire are 100% unobstructed!
   view(mix(V(1.65f, -1.65f, 1.56f), V(0.52f, -0.05f, 1.18f), u),
        mix(V(-0.22f, 2.05f, 1.48f), V(-0.02f, 2.38f, 1.12f), u), 0.74f, 0.50f);

  } else if (t < 10.15f) {
   // BEAT 2 (L02: 4.50..10.15s) — 11:00 PM: Phone suddenly rings on its own -> startled passerby flees past booth!
   float u = sm(4.50f, 10.15f, t);
   float ring = sm(5.6f, 6.0f, t) * (1.f - 0.12f * sinf(t * 5.f));
   sceneMode = 1;
   streetCorner(false, false);
   redPhoneBooth(boothPos, 0.90f, ring, true, 0.0f, 1.10f + 0.35f * ring, true);
   float runU = sm(6.1f, 9.9f, t);
   float cx = t < 6.0f ? mixf(-1.2f, -0.55f, sm(4.5f, 5.9f, t)) : mixf(-0.55f, -4.4f, runU);
   float cyaw = t < 6.0f ? 0.15f : -2.65f;
   citizen(at(cx, 0.45f, 0.04f) * rz(cyaw), t * 2.2f, 0x3b4860, 0x2c221e);
   rainDrops(0.75f);
   view(mix(V(2.05f, -1.85f, 1.62f), V(1.35f, -1.25f, 1.52f), u),
        mix(V(-0.45f, 2.00f, 1.65f), V(-0.25f, 2.05f, 1.48f), u), 0.70f, 0.55f);

  } else if (t < 15.45f) {
   // BEAT 3 (L03: 10.15..15.45s) — Heavy downpour hits! Boy dashes cleanly in FRONT of open door right into booth!
   float u = sm(10.15f, 15.45f, t);
   float runIn = sm(10.5f, 14.3f, t);
   sceneMode = 1;
   streetCorner(false, false);
   float doorO = mixf(0.75f, 0.96f, sm(12.6f, 14.5f, t));
   redPhoneBooth(boothPos, doorO, 0.0f, true, 0.0f, 1.15f, true);
   // Run along curved path in front of door (y = -0.35 -> +0.70 -> +1.72) so the open red door NEVER hides him!
   float bx = mixf(-2.15f, -0.28f, runIn);
   float by = mixf(-0.45f, 1.72f, runIn * runIn);
   float byaw = mixf(0.10f, -0.76f, sm(13.6f, 15.2f, t));
   float bwalk = runIn < 0.98f ? t * 2.4f : -1.f;
   boy(at(bx, by, 0.08f) * rz(byaw), 0.10f, -0.30f, 0.f, bwalk, -0.28f, true, false);
   rainDrops(1.30f);
   view(mix(V(1.85f, -1.75f, 1.50f), V(1.05f, -0.25f, 1.38f), u),
        mix(V(-0.85f, 0.85f, 1.15f), V(-0.10f, 2.02f, 1.24f), u), 0.74f, 0.55f);

  } else if (t < 20.80f) {
   // BEAT 4 (L04: 15.45..20.80s) — Sees severed cable -> SUDDEN DRAMATIC PHONE RING right beside him! (Thumbnail-grade shot!)
   float u = sm(15.45f, 20.80f, t);
   float ring = sm(17.4f, 17.75f, t);
   sceneMode = 1;
   streetCorner(false, false);
   redPhoneBooth(boothPos, 0.96f, ring, true, 0.0f, 1.12f + 0.42f * ring, true);
   float shock = sm(17.5f, 18.1f, t);
   // Boy stands just inside left side of booth, facing right-front so BOTH his shocked face AND ringing phone + cut wire shine!
   boy(at(-0.34f - shock * 0.05f, 1.70f, 0.10f) * rz(-0.72f),
       -0.12f * shock, mixf(-0.35f, -0.98f, shock), 0.10f + 0.32f * shock, -1.f, 0.18f, true, false);
   rainDrops(1.25f);
   view(mix(V(0.95f, -0.05f, 1.32f), V(0.58f, 0.32f, 1.28f), u),
        mix(V(-0.08f, 2.15f, 1.16f), V(-0.04f, 2.25f, 1.32f), u), 0.78f, 0.45f);

  } else if (t < 25.85f) {
   // BEAT 5 (L05: 20.80..25.85s) — Heart pounding! Boy bravely lifts cold handset up to his ear
   float u = sm(20.80f, 25.85f, t);
   bool picked = t >= 24.45f;
   float ring = picked ? 0.f : (1.f - sm(24.0f, 24.45f, t));
   sceneMode = 1;
   streetCorner(false, false);
   redPhoneBooth(boothPos, 0.96f, ring, !picked, 0.0f, 1.08f, true);
   float lift = sm(21.4f, 24.4f, t);
   boy(at(-0.26f, 1.80f, 0.10f) * rz(-0.62f),
       0.08f, -0.78f, lift * 0.85f, -1.f, -0.18f, true, picked);
   rainDrops(1.15f);
   view(mix(V(0.72f, 0.25f, 1.44f), V(0.52f, 0.46f, 1.42f), u),
        V(-0.18f, 1.85f, 1.32f), 0.84f, 0.45f);

  } else if (t < 32.15f) {
   // BEAT 6 (L06: 25.85..32.15s) — TWIST! Warm voice speaks ("Con có mang áo mưa không?...") -> booth glows golden!
   float u = sm(25.85f, 32.15f, t);
   sceneMode = 2;
   streetCorner(true, false);
   redPhoneBooth(boothPos, 0.96f, 0.0f, false, 0.0f, 1.42f, true);
   float smile = mixf(-0.35f, 0.95f, sm(26.4f, 29.5f, t));
   boy(at(-0.26f, 1.80f, 0.10f) * rz(-0.62f),
       0.06f, smile, 0.f, -1.f, -0.22f, true, true);
   warmSparkles(V(0.05f, 2.02f, 1.56f), sm(26.2f, 27.6f, t));
   rainDrops(0.85f);
   view(mix(V(0.54f, 0.46f, 1.42f), V(0.22f, 0.40f, 1.38f), u),
        V(-0.20f, 1.85f, 1.34f), 0.84f, 0.48f);

  } else if (t < 38.05f) {
   // BEAT 7 (L07: 32.15..38.05s) — Boy crouches & opens iron box -> reveals spinning cassette recorder -> tilts UP to rooftop solar panel!
   float pOpen = sm(32.8f, 34.0f, t);
   float tiltUp = sm(35.6f, 37.6f, t);
   sceneMode = 2;
   streetCorner(true, false);
   redPhoneBooth(boothPos, 0.98f, 0.0f, false, pOpen, 1.35f, true);
   boy(at(-0.40f, 1.66f, 0.10f) * rz(-0.42f),
       0.25f, 0.65f, 0.35f, -1.f, 0.15f, true, false, 0.85f);
   warmSparkles(V(0.24f, 2.42f, 0.80f), pOpen * 0.85f);
   rainDrops(0.65f);
   V eyeLow = mix(V(0.02f, 0.38f, 0.92f), V(0.22f, 0.78f, 0.88f), sm(32.15f, 35.4f, t));
   V eyeUp  = V(1.42f, 0.28f, 3.45f); // elevated angle clearly showing the tilted blue rooftop solar panel + yellow wire!
   V lookLow = V(0.18f, 2.42f, 0.80f);
   V lookUp  = V(0.14f, 2.05f, 2.68f);
   view(mix(eyeLow, eyeUp, tiltUp), mix(lookLow, lookUp, tiltUp), mixf(0.84f, 0.74f, tiltUp), 0.45f);

  } else if (t < 43.20f) {
   // BEAT 8 (L08: 38.05..43.20s) — SUNNY FLASHBACK (20 years ago): Kindly Old Electrician installing cassette recorder!
   float u = sm(38.05f, 43.20f, t);
   sceneMode = 4;
   streetCorner(false, true);
   redPhoneBooth(boothPos, 0.96f, 0.0f, true, 0.95f, 0.45f, false);
   oldElectrician(at(-0.36f, 1.56f, 0.08f) * rz(-0.72f), 0.45f, 0.65f, false);
   warmSparkles(V(0.24f, 2.38f, 0.85f), 0.55f);
   view(mix(V(0.95f, 0.05f, 1.42f), V(0.45f, 0.25f, 1.34f), u),
        V(-0.18f, 1.85f, 1.18f), 0.78f, 0.52f);

  } else if (t < 48.40f) {
   // BEAT 9 (L09: 43.20..48.40s) — FLASHBACK: Old Electrician lovingly records warm message into handset!
   float u = sm(43.20f, 48.40f, t);
   sceneMode = 4;
   streetCorner(false, true);
   redPhoneBooth(boothPos, 0.92f, 0.0f, false, 0.35f, 0.50f, false);
   oldElectrician(at(-0.34f, 1.62f, 0.08f) * rz(-0.78f), 0.05f, 0.f, true);
   warmSparkles(V(0.06f, 1.98f, 1.60f), 0.95f);
   view(mix(V(0.72f, 0.12f, 1.52f), V(1.15f, -0.35f, 1.62f), u),
        V(-0.20f, 1.75f, 1.42f), 0.80f, 0.55f);

  } else {
   // BEAT 10 (L10: 48.40..55.833s) — Heartwarming Ending & CTA: Boy hangs up, steps warmly out facing 3/4 toward camera & glowing booth!
   float u = sm(48.40f, 55.833f, t);
   bool hungUp = t >= 49.20f;
   float walkOut = sm(49.5f, 52.8f, t);
   sceneMode = 2;
   streetCorner(true, false);
   redPhoneBooth(boothPos, mixf(0.96f, 0.82f, walkOut), 0.0f, hungUp, 0.0f, 1.48f, true);
   float bx = mixf(-0.26f, -1.48f, walkOut);
   float by = mixf(1.68f, 0.18f, walkOut);
   float byaw = mixf(-0.75f, -0.52f, sm(52.0f, 53.8f, t));
   float bwalk = (t > 49.5f && t < 52.8f) ? t * 1.9f : -1.f;
   boy(at(bx, by, 0.08f) * rz(byaw), 0.04f, 1.0f, 0.f, bwalk, -0.25f, true, !hungUp);
   warmSparkles(V(0.05f, 2.05f, 1.60f), 0.85f);
   rainDrops(0.45f);
   // Camera on RIGHT-FRONT pulling gently back -> shows smiling boy + glowing red phone booth + 11:00 clock tower in starry night!
   view(mix(V(1.02f, -0.15f, 1.38f), V(2.15f, -2.05f, 1.82f), u),
        mix(V(-0.25f, 1.65f, 1.28f), V(-0.42f, 1.72f, 1.48f), u), 0.72f, 0.56f);
  }
 }
};

int main(int c, char** v) {
#ifdef _WIN32
 _setmode(_fileno(stdout), _O_BINARY);
#endif
 int w = c > 1 ? atoi(v[1]) : 540, h = w * 16 / 9;
 bool a = c > 2 && v[2][0] == 'a';
 int N = 1340; // 55.833s @ 24fps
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
 P.render(w, h, c > 2 ? atof(v[2]) : 18.5f);
 for (int i = 0; i < w * h; i++) {
  img[i * 3] = clamp(int(P.out[i].x), 0, 255);
  img[i * 3 + 1] = clamp(int(P.out[i].y), 0, 255);
  img[i * 3 + 2] = clamp(int(P.out[i].z), 0, 255);
 }
 printf("P6\n%d %d\n255\n", w, h);
 fwrite(img.data(), 1, w * h * 3, stdout);
}
