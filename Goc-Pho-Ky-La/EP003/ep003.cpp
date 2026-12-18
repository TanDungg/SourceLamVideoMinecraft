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

 // 0=dusk curfew street, 1=misty 9PM dark street, 2=warm guardian reveal street, 3=cozy dim indoor hall
 int sceneMode = 0;
 V lightA = {0, 0, -50.f}; float strA = 0.f; // Boy's lantern
 V lightB = {0, 0, -50.f}; float strB = 0.f; // Watchman's hidden golden lantern / starlight!

 mt19937 gen{20263};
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
 void view(V c, V l, float f, float aperture = 0.80f, float dist = 0) {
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
  V base = (sceneMode == 0)
   ? mix(V(112, 100, 146), V(26, 34, 72), sat(r.z * 2.2f))
   : (sceneMode == 2
      ? mix(V(88, 92, 134), V(20, 28, 66), sat(r.z * 2.3f))
      : mix(V(62, 76, 118), V(14, 22, 54), sat(r.z * 2.3f)));
  if (r.z > .08f) {
   float st = tile(r.x * 46.f / max(.1f, r.z), r.y * 46.f / max(.1f, r.z));
   if (st > 0.968f) base = base + V(125, 136, 172) * ((st - 0.968f) * 20.f);
  }
  return base;
 }

 V lit(const Face& f, V p, V r, float z, float ao = 1) {
  float a = f.n.dot(sun);
  float b = (sceneMode == 3) ? max(0.f, a) * 0.20f : (a > 0 ? a * shadow(p, a) : 0);
  float top = f.n.z, side = f.n.x;
  V amb = V(.74f, .80f, .96f) + V(.10f, .11f, .13f) * top + V(.05f, .04f, .04f) * side;
  V c = f.c * (amb * ao + V(.34f, .30f, .28f) * b);

  if (f.flag == 1) {
   float elev = sat(.5f + (p.z - f.center.z) / (.01f + 2 * (f.du * fabsf(f.U.z) + f.dv * fabsf(f.Vv.z))));
   return f.c * V(1.28f, 1.22f + (1 - elev) * .12f, 1.18f + (1 - elev) * .25f);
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

  // Dual local warm golden lantern point lights!
  auto addPt = [&](V lp, float lstr, float rad) {
   if (lstr <= 0.01f) return;
   V lv = lp - p;
   float ld = lv.len();
   float fall = 1.f - sm(0.08f, rad, ld);
   fall *= fall;
   float ndl = max(0.22f, f.n.dot(lv * (1.f / max(.01f, ld))));
   c = c + V(115, 68, 18) * (fall * ndl * lstr);
  };
  addPt(lightA, strA, 2.7f);
  addPt(lightB, strB, 3.3f);

  if (sceneMode == 0) {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 1.02f : 0.82f;
   c = c * V(.76f, .80f, .98f) * chBoost + V(7, 10, 22);
  } else if (sceneMode == 1) {
   // Eerie misty blue-indigo night after 9:00 PM curfew!
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 0.92f : 0.70f;
   c = c * V(.62f, .72f, .96f) * chBoost + V(6, 12, 26);
   if (p.z < .03f && f.mat == 0) {
    float sheen = powf(sat(0.5f + 0.5f * cosf(p.x * 1.25f + 0.2f * sinf(p.y * 16.f))), 4.f);
    c = c + V(32, 34, 48) * sheen;
   }
  } else if (sceneMode == 2) {
   // Warm lantern-lit night reveal!
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 1.06f : 0.80f;
   c = c * V(.78f, .82f, .95f) * chBoost + V(8, 10, 20);
   if (p.z < .03f && f.mat == 0) {
    float sheen = powf(sat(0.55f + 0.45f * cosf(p.x * 1.3f)), 3.2f);
    c = c + V(48, 30, 12) * sheen;
   }
  } else if (sceneMode == 3) {
   c = c * V(.58f, .64f, .82f) + V(6, 9, 18);
  }

  // Atmospheric misty town fog (thicker after 9:00 PM!)
  float fogRate = (sceneMode == 1) ? 0.042f : (sceneMode == 3 ? 0.f : 0.026f);
  float haze = 1.f - expf(-max(0.f, z - 2.8f) * fogRate);
  V fogCol = (sceneMode == 1) ? V(72, 88, 128) : (sceneMode == 2 ? V(78, 86, 124) : V(96, 104, 142));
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
  faces.reserve(95000); boxes.reserve(24000);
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
   float a = sat((fabsf(1 - focus * d) - .28f) * 1.05f) * ap * W * .0018f;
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
   c = c * (1 - .24f * (U * U + v * v));
   float warmEnd = sm(40.0f, 46.0f, t) * (.06f + .18f * sat(.9f - v * 1.5f - U * U * 2.5f));
   c = c * V(1 + warmEnd * .24f, 1 + warmEnd * .10f, 1 - warmEnd * .12f) + V(22, 11, 2) * warmEnd;
   for (int l = 0; l < 3; l++) { float& q = (&c.x)[l]; if (q > 228) q = 228 + (q - 228) * 28.f / (28.f + q - 228); }
   out[i] = c;
  }
 }

 // === PROPS: LANTERN, BACKPACK (Matches EP003 Thumbnail!), STAR CHARM, FOG WISPS ===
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

 // Colorful voxel school backpack (teal body, golden top flap, orange pocket, red straps — matches Thumbnail!)
 void schoolBackpack(M m) {
  mat = 2;
  box(m, {0, 0, .18f}, {.22f, .30f, .34f}, 0x368c94); // teal main body
  box(m, {0, 0, .34f}, {.23f, .29f, .09f}, 0xe8a83c); // warm golden top flap
  box(m, {.115f, 0, .12f}, {.06f, .22f, .15f}, 0xe06842); // coral-orange front pocket
  box(m, {.125f, 0, .25f}, {.04f, .06f, .07f}, 0xd8c488); // buckle clasp
  box(m, {0, 0, .41f}, {.05f, .12f, .05f}, 0xb84038); // top carry handle
  for (int s : {-1, 1}) {
   box(m, {-.115f, s * .10f, .18f}, {.035f, .055f, .28f}, 0xc8463e); // red shoulder straps
   box(m, {0, s * .165f, .12f}, {.12f, .04f, .12f}, 0x266c74); // side water pocket
  }
  mat = 0;
 }

 // Radiant tiny golden star charm left on porch step by Watchman!
 void starCharm(V p, float sc = 1.0f) {
  if (sc <= 0.01f) return;
  M m = at(p.x, p.y, p.z + 0.015f * sinf(t * 3.5f)) * rz(t * 0.9f);
  float s = 0.055f * sc;
  box(m, {0, 0, 0}, {s * 2.2f, s * 0.7f, s * 0.7f}, 0xffe478, 1);
  box(m, {0, 0, 0}, {s * 0.7f, s * 2.2f, s * 0.7f}, 0xffe478, 1);
  box(m, {0, 0, 0}, {s * 0.7f, s * 0.7f, s * 2.2f}, 0xfff8c8, 1);
 }

 void mistWisps(float strength = 1.0f) {
  if (strength <= 0.05f) return;
  // Subtle drifting twilight dust & cool mist specks hovering gently above wet cobblestones (no blocky stripes!)
  int cnt = int(38 * strength);
  for (int k = 0; k < cnt; k++) {
   float mx = fmodf(-5.5f + k * 0.65f + t * (0.20f + 0.06f * (k % 3)) + 40.f, 16.f) - 6.f;
   float my = -2.2f + ((k * 7) % 13) * 0.36f;
   float mz = 0.14f + 0.22f * ((k * 5) % 9) / 8.f + 0.05f * sinf(t * 1.8f + k);
   float sz = 0.022f + 0.016f * (k % 3);
   box(at(mx, my, mz) * rz(t + k), {}, {sz, sz, sz}, (k % 4 == 0 ? 0x9cb4df : 0x6278a8), 1);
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

 // === SETTING: CURFEW COBBLESTONE STREET + HERO PORCH + ANIMATED 9:00 CLOCK TOWER ===
 // clockMin: 58.0 -> 60.0 (9:00 exact!), shutterClose: 0=open..1=slammed shut, doorOpen: 0=closed..1=ajar
 void curfewStreet(float clockMin, float shutterClose, bool windowsLit, float doorOpen, bool showHeroPorch = true) {
  M I; mat = 0;
  for (int i = -18; i <= 20; i++) {
   for (int j = -4; j <= 4; j++) {
    float cx = i * 0.64f + (j % 2 ? 0.30f : 0.f);
    float cy = j * 0.54f;
    float dz = 0.004f * tile(i * 3.f, j * 5.f);
    int c = pick({0x4c5468, 0x565f74, 0x434b5d, 0x5d667c});
    box(I, {cx, cy, -.045f + dz}, {0.61f, 0.51f, 0.09f}, c);
   }
  }
  for (int si : {-1, 1}) {
   for (int i = -16; i <= 16; i++) {
    int curb = pick({0x6c7384, 0x767e90, 0x646b7c});
    box(I, {i * 1.0f, si * 3.45f, .04f}, {0.98f, 2.2f, .08f}, curb);
    if (i % 5 == 0 && !(showHeroPorch && si == 1 && i == 0))
     streetLamp(i * 1.0f, si * 2.48f, 1.88f, (i % 10 == 0) || windowsLit);
   }
   for (int j = -4; j <= 4; j++) {
    if (showHeroPorch && si == 1 && j == 0) continue; // replaced by detailed Hero House & Porch!
    float hx = j * 3.85f, hy = si * 5.65f;
    M hm = at(hx, hy, 0.08f) * rz(si > 0 ? 0.f : pi);
    int wall = pick({0x8d827c, 0x7e7674, 0x877d78, 0x797274});
    int roof = pick({0x3c455c, 0x4c3a44, 0x353f54});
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
     box(hm, {wx, -1.64f, wz}, {.60f, .06f, .76f}, litWin ? 0xffbf58 : 0x2c3448, litWin ? 1 : 0);
     // Animated wooden shutters swinging shut before 9:00 PM curfew!
     float ang = (1.f - shutterClose) * 1.45f;
     for (int s : {-1, 1}) {
      M shM = hm * at(wx + s * .34f, -1.66f, wz) * rz(-s * ang);
      box(shM, {-s * .16f, -.02f, 0}, {.31f, .05f, .80f}, 0x4c342a);
     }
    }
   }
  }

  // === HERO HOUSE & STONE PORCH STEPS WITH ANIMATED WOODEN DOOR (x = 0, y = 3.2..5.5) ===
  if (showHeroPorch) {
   M hp = at(0.f, 3.95f, 0.08f);
   mat = 0;
   // Left & right facade walls around doorway opening (x = -0.52..0.52, z = 0.25..2.05)
   box(hp, {-1.22f, 0.f, 1.85f}, {1.42f, 2.4f, 3.70f}, 0x8f827c);
   box(hp, {1.22f, 0.f, 1.85f}, {1.42f, 2.4f, 3.70f}, 0x8f827c);
   box(hp, {0.f, 0.f, 2.88f}, {1.15f, 2.4f, 1.65f}, 0x8f827c);
   // Dark cozy entryway alcove behind door!
   box(hp, {0.f, 0.95f, 1.25f}, {1.80f, 0.20f, 2.50f}, 0x3b2c2c);
   box(hp, {0.f, 0.20f, 0.14f}, {1.50f, 1.60f, 0.28f}, 0x6c422c);
   // Timber trim + steep gable roof
   for (float bx : {-1.88f, -0.55f, 0.55f, 1.88f}) box(hp, {bx, -1.22f, 1.85f}, {.11f, .12f, 3.70f}, 0x3a2824);
   for (int k = 0; k < 6; k++) {
    box(hp, {0, 0, 3.72f + k * .22f}, {3.85f - k * .52f, 2.55f, .24f}, 0x8f827c);
    for (int s : {-1, 1}) box(hp, {s * (1.96f - .26f * k), 0, 3.68f + k * .22f}, {.40f, 2.85f, .26f}, 0x3c455c);
   }
   // Porch overhang roof & rustic stone porch steps (wider posts at +/-0.92 so Watchman NEVER clips a post!)
   box(hp, {0.f, -1.62f, 2.28f}, {2.05f, .92f, .14f}, 0x3f475c);
   for (int s : {-1, 1}) box(hp, {s * 0.92f, -1.96f, 1.25f}, {.10f, .10f, 2.05f}, 0x4c3226);
   box(hp, {0.f, -1.55f, 0.14f}, {1.72f, .86f, 0.28f}, 0x767d8e); // upper stone step (z_top = 0.36)
   box(hp, {0.f, -2.05f, 0.06f}, {1.84f, .52f, 0.14f}, 0x6b7282); // lower stone step (z_top = 0.21)
   // Upper window above porch
   box(hp, {0.f, -1.26f, 2.90f}, {.82f, .12f, .88f}, 0x3a2824);
   box(hp, {0.f, -1.30f, 2.90f}, {.66f, .05f, .72f}, windowsLit ? 0xffc668 : 0x263046, windowsLit ? 1 : 0);

   // Carved Wooden Front Door hinged on LEFT (-0.50, -1.16) swinging INWARD!
   mat = 1;
   M dm = hp * at(-0.50f, -1.16f, 0.28f) * rz(doorOpen * 1.15f);
   box(dm, {0.50f, 0.f, 0.90f}, {1.00f, .10f, 1.80f}, 0x6c4028);
   box(dm, {0.50f, -.03f, 1.32f}, {.68f, .08f, .54f}, 0x57321e);
   box(dm, {0.50f, -.03f, 0.48f}, {.68f, .08f, .58f}, 0x57321e);
   box(dm, {0.86f, -.07f, 0.86f}, {.08f, .09f, .08f}, 0xe6b648); // brass knob
   mat = 0;
  }

  // === ICONIC TOWERING GOTHIC CLOCK TOWER WITH LIVE ANIMATED 8:58 -> 9:00 HANDS! ===
  {
   M ct = at(14.5f, 0.f, 0.f);
   int stone = 0x545d72;
   box(ct, {0, 0, 3.6f}, {3.2f, 3.2f, 7.2f}, stone);
   box(ct, {0, 0, 7.6f}, {3.5f, 3.5f, 1.0f}, 0x424a5e);
   for (int k = 0; k < 6; k++)
    box(ct, {0, 0, 8.2f + k * .48f}, {3.0f - k * .46f, 3.0f - k * .46f, .50f}, 0x2f384e);
   // Glowing amber gothic clock face facing -X down the street with clean outer bezel (no center bar!)
   box(ct, {-1.64f, 0, 6.2f}, {.10f, 1.65f, 1.65f}, 0xffe49c, 1);
   box(ct, {-1.68f, 0, 7.04f}, {.08f, 1.78f, .10f}, 0x2a2434);
   box(ct, {-1.68f, 0, 5.36f}, {.08f, 1.78f, .10f}, 0x2a2434);
   for (int s : {-1, 1}) box(ct, {-1.68f, s * .84f, 6.2f}, {.08f, .10f, 1.78f}, 0x2a2434);
   // 12, 3, 6, 9 tick marks
   box(ct, {-1.70f, 0, 6.90f}, {.06f, .07f, .14f}, 0x2a2434);
   box(ct, {-1.70f, 0, 5.50f}, {.06f, .07f, .14f}, 0x2a2434);
   box(ct, {-1.70f, .70f, 6.2f}, {.06f, .14f, .07f}, 0x2a2434);
   box(ct, {-1.70f, -.70f, 6.2f}, {.06f, .14f, .07f}, 0x2a2434);
   float hrFrac = (clockMin - 60.f) / 60.f;
   float minAng = (60.f - clockMin) * (tau / 60.f);
   M dial = ct * at(-1.72f, 0.f, 6.2f);
   // Hour hand pointing cleanly to 9 o'clock (+Y = left on screen!)
   M hHand = dial * rx(-0.08f * hrFrac);
   box(hHand, {0, 0.25f, 0}, {.07f, 0.50f, .11f}, 0x1e1a28);
   // Minute hand sweeping cleanly up to 12 o'clock (+Z = 9:00 exact!)
   M mHand = dial * rx(-minAng);
   box(mHand, {0, 0, 0.36f}, {.07f, .09f, 0.72f}, 0x1e1a28);
   box(dial, {-.02f, 0, 0}, {.08f, .16f, .16f}, 0x1e1a28);
  }
 }

 // === CHARACTER 1: MICRO-VOXEL BOY (Exact match to Avatar.png & EP003 Thumbnail!) ===
 void boy(M m, float pose, float feeling, float armLift, float walk, float lookYaw, bool holdLantern = false) {
  mat = 2;
  float cycle = walk * tau;
  float bob = walk < 0 ? 0.f : .024f * abs(cosf(cycle));
  M h = m * at(0, 0, .58f + bob);
  M torso = h * ry(pose * .35f);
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
   float a = isLanternArm ? -0.36f : (walk >= 0 ? .55f * cosf(cycle) * s : (-.15f - armLift * 1.15f));
   M upper = side * ry(a) * rx(.14f * s);
   B(upper, 0, 0, -.085f, .128f, .128f, .215f, hdA);
   M fore = upper * at(0, 0, -.17f) * ry(isLanternArm ? -0.40f : (-.22f - armLift * .45f));
   B(fore, 0, 0, -.075f, .122f, .126f, .155f, hdA);
   B(fore, 0, 0, -.148f, .130f, .132f, .036f, hdDk);
   B(fore, 0, 0, -.200f, .098f, .102f, .095f, 0xf8b684);
   if (isLanternArm) {
    V handWorld = fore({.04f, 0, -.23f});
    lanternProp(handWorld, atan2f(m.x.y, m.x.x), 0.95f, false);
   }

   float ph = walk >= 0 ? fmod(cycle + (s == 1 ? pi : 0), tau) : 0.f;
   float fz = walk >= 0 ? .075f * max(0.f, sinf(ph)) : 0.f;
   float fx = walk >= 0 ? (ph < pi ? -.17f * cosf(ph) : .17f - .34f * (ph - pi) / pi) : 0.f;
   V ankle(fx, s * .098f, .11f + fz - .58f - bob);
   V knee = ankle * .5f + V(.032f + fz, .03f * s, .01f);
   beam(h, {0, s * .098f, 0}, knee, .142f, .142f, 0x283854);
   beam(h, knee, ankle, .118f, .118f, 0x23314a);
   M foot = m * at(fx, s * .098f, fz);
   B(foot, .022f, 0, .058f, .21f, .125f, .078f, 0x7a4829);
   B(foot, .022f, 0, .016f, .225f, .135f, .032f, 0xf4f0e8);
  }

  M face = torso * at(.015f, 0, .685f) * ry(pose * .58f + .020f * sinf(t * 2.8f)) * rz(lookYaw + .024f * sinf(t * 2.3f));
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
    float wide = feeling < -0.5f ? 0.015f : 0.f;
    B(face, .216f, y, -.016f, .016f, .092f + wide, .096f + wide, 0xfff8f0);
    B(face, .224f, y - s * .006f, -.018f, .020f, .060f, .082f, 0x24161a);
    B(face, .236f, y - .016f, .006f, .012f, .024f, .026f, 0xffffff);
    B(face, .220f, y, .036f + wide * 0.5f, .024f, .098f, .016f, 0x24161a);
   }
   box(face * at(.222f, y, .074f) * rx(.22f * min(0.f, feeling) * s), {}, {.024f, .076f, .022f}, 0x2a222c);
  }
  if (feeling < -0.45f) {
   B(face, .212f, 0, -.136f, .022f, .062f, .042f, 0x5c242c);
  } else {
   B(face, .214f, 0, -.136f, .018f, .068f, .015f, 0x7c343c);
   for (int s : {-1, 1}) B(face, .216f, s * .040f, -.130f + feeling * .014f, .016f, .020f, .016f, 0x7c343c);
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

 // === CHARACTER 2: MYSTERIOUS HOODED NIGHT WATCHMAN (Transforms from spooky silhouette -> kindly snowy-bearded guardian!) ===
 // hoodReveal: 0.0 = eerie dark void inside hood with glowing amber eyes; 1.0 = warm lantern illuminates kindly old guardian face & snowy beard!
 void watchman(M m, float walk, float bend, float reachL, float reachR, float hoodReveal, bool holdLantern, bool holdBag) {
  mat = 2;
  float cy = walk * tau;
  float bob = walk >= 0 ? .020f * abs(cosf(cy)) : 0.f;
  M h = m * at(0, 0, 0.92f + bob); // tall imposing height!
  M torso = h * ry(bend * 0.55f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };

  int clA = 0x1b2236, clB = 0x252f4a, clDk = 0x131828;

  // Long sweeping stepped midnight cloak skirt (from z=-0.84 up to shoulders!)
  for (int tier = 0; tier < 6; tier++) {
   float tz = -0.78f + tier * 0.165f;
   float sway = (walk >= 0 ? 0.04f * sinf(cy + tier * 0.4f) : 0.f);
   float w = 0.52f - tier * 0.025f;
   float d = 0.64f - tier * 0.028f;
   B(torso, sway, 0, tz, w, d, 0.175f, (tier % 2 ? clA : clB));
   // Cloak vertical pleats
   for (int p : {-2, 0, 2})
    B(torso, sway + w * 0.48f, p * 0.11f, tz, .04f, .06f, 0.17f, clDk);
  }
  // Broad cloaked shoulders & layered shoulder mantle (capelet)
  B(torso, 0, 0, .32f, .40f, .56f, .44f, clA);
  B(torso, -.02f, 0, .44f, .46f, .64f, .24f, clB); // heavy draped mantle!
  B(torso, .04f, 0, .54f, .34f, .44f, .12f, blendHex(clDk, 0xa8643a, hoodReveal)); // warm woolen scarf revealed beneath cloak!
  B(torso, .01f, 0, .60f, .20f, .20f, .10f, blendHex(0x10131e, 0xe8b288, hoodReveal));

  // Long dramatic cloaked sleeves & hands
  for (int s : {-1, 1}) {
   float reach = (s == 1) ? reachL : reachR;
   bool isLant = holdLantern && (s == -1);
   float a = isLant ? -0.68f : (walk >= 0 ? .36f * cosf(cy) * s : (-0.25f - reach * 1.05f));
   M upper = torso * at(0.02f, s * .33f, .46f) * ry(a) * rx(.08f * s);
   B(upper, 0, 0, -.14f, .165f, .175f, .30f, clB);
   M fore = upper * at(0, 0, -.26f) * ry(isLant ? -0.45f : (-0.28f - reach * 0.40f));
   B(fore, 0, 0, -.11f, .18f, .19f, .24f, clA); // wide hanging wizard/watchman sleeve!
   B(fore, 0, 0, -.25f, .105f, .110f, .110f, blendHex(0x6e788e, 0xf2bc90, hoodReveal)); // gentle hand
   if (isLant) {
    V hw = fore({.06f, 0, -.29f});
    lanternProp(hw, atan2f(m.x.y, m.x.x), 0.15f + 1.05f * hoodReveal, true);
   }
  }
  if (holdBag) {
   schoolBackpack(torso * at(.46f, 0.08f, .02f) * rz(-0.2f));
  }

  // Heavy boots barely peeking beneath cloak
  for (int s : {-1, 1}) {
   float ph = walk >= 0 ? fmod(cy + (s == 1 ? pi : 0), tau) : 0.f;
   float fx = walk >= 0 ? (ph < pi ? -.16f * cosf(ph) : .16f - .32f * (ph - pi) / pi) : 0.f;
   B(m * at(fx, s * .14f, 0.f), .04f, 0, .06f, .26f, .14f, .11f, 0x262024);
  }

  // === DEEP MYSTERIOUS HOOD + GLOWING AMBER EYES -> KINDLY SNOWY-BEARDED FACE ON REVEAL! ===
  M head = torso * at(.04f, 0, .84f) * ry(bend * .40f + .02f * sinf(t * 2.1f));
  // Deep layered voxel hood framing the face
  B(head, -.08f, 0, .06f, .54f, .58f, .54f, clA);
  B(head, -.18f, 0, .14f, .44f, .48f, .40f, clB);
  B(head, -.32f, 0, .06f, .24f, .34f, .26f, clDk); // pointed hood tail behind head!
  B(head, .16f, 0, .28f, .22f, .56f, .12f, clB);   // overhanging hood brim!
  for (int s : {-1, 1}) B(head, .12f, s * .27f, .02f, .22f, .09f, .50f, clB); // hood side flaps

  // Inner face transitions smoothly from mysterious dark shadow -> warm grandfatherly skin!
  int faceCol = blendHex(0x0b0e18, 0xf4bc92, hoodReveal);
  B(head, .04f, 0, -.01f, .34f, .38f, .38f, faceCol);

  if (hoodReveal < 0.35f) {
   // Mysterious glowing amber-gold eyes peering out of dark hood (EXACT EP003 Thumbnail!)
   for (int s : {-1, 1}) {
    box(head, {.218f, s * .092f, .02f}, {.032f, .068f, .052f}, 0xffcf5c, 1);
    box(head, {.226f, s * .092f, .02f}, {.020f, .036f, .032f}, 0xfff6c4, 1);
   }
  } else {
   // Kindly Old Night Watchman face revealed by warm lantern glow!
   B(head, .224f, 0, -.045f, .052f, .046f, .048f, 0xeba074); // warm nose
   for (int s : {-1, 1}) {
    float y = s * .096f;
    B(head, .212f, s * .140f, -.075f, .016f, .072f, .032f, 0xf69882); // rosy cheeks!
    // Kind crinkly warm smiling eyes + bushy snowy eyebrows!
    B(head, .216f, y, -.006f, .016f, .080f, .078f, 0xfff8f2);
    B(head, .224f, y, -.008f, .020f, .052f, .070f, 0x2c2020);
    B(head, .236f, y - .012f, .010f, .011f, .020f, .022f, 0xffffff);
    B(head, .224f, y, .062f, .028f, .086f, .028f, 0xe4e8f0); // bushy snowy eyebrows!
   }
   // Warm fluffy snowy-white mustache, clear warm smiling mouth & layered grandfatherly beard!
   mat = 3;
   B(head, .214f, 0, -.092f, .036f, .185f, .036f, 0xe8ecf4); // arched mustache above smile
   for (int s : {-1, 1}) B(head, .206f, s * .108f, -.112f, .036f, .048f, .046f, 0xdce0ea); // mustache tips
   B(head, .178f, 0, -.205f, .12f, .27f, .11f, 0xdce0ea);    // lower snowy beard below smile
   B(head, .158f, 0, -.285f, .10f, .19f, .09f, 0xcfd4e0);
   mat = 2;
   B(head, .222f, 0, -.134f, .020f, .078f, .018f, 0x9c4044); // clearly visible warm smile!
   for (int s : {-1, 1}) B(head, .224f, s * .044f, -.124f, .018f, .022f, .018f, 0x9c4044);
  }
  mat = 0;
 }

 // === CHARACTER 3: MICRO-VOXEL TOWNSFOLK (Hurrying home before 9 PM curfew!) ===
 void citizen(M m, float walk, int coatCol, int hairCol, int style = 0) {
  mat = 2;
  float cy = walk * tau;
  float bob = walk >= 0 ? .024f * abs(cosf(cy)) : 0.f;
  M h = m * at(0, 0, .78f + bob);
  int coatDk = ((int(((coatCol >> 16) & 255) * 0.80f) << 16) | (int(((coatCol >> 8) & 255) * 0.80f) << 8) | int((coatCol & 255) * 0.80f));
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };

  B(h, 0, 0, .02f, .29f, .40f, .14f, coatDk);
  B(h, -.005f, 0, .30f, .235f, .24f, .44f, 0xe8e0d0);
  for (int s : {-1, 1}) {
   B(h, .012f, s * .104f, .18f, .275f, .198f, .27f, coatCol);
   B(h, .012f, s * .128f, .37f, .270f, .150f, .22f, coatCol);
  }
  B(h, -.08f, 0, .28f, .14f, .40f, .48f, coatCol);
  B(h, .02f, 0, .485f, .25f, .32f, .082f, 0xc8a468);
  B(h, .01f, 0, .565f, .16f, .16f, .12f, 0xf2ba90);

  for (int s : {-1, 1}) {
   float a = walk >= 0 ? .58f * cosf(cy) * s : 0.f;
   M upper = h * at(0, s * .255f, .42f) * ry(a) * rx(.10f * s);
   B(upper, 0, 0, -.11f, .126f, .126f, .25f, coatCol);
   M fore = upper * at(0, 0, -.21f) * ry(-.25f);
   B(fore, 0, 0, -.075f, .120f, .122f, .16f, coatCol);
   B(fore, 0, 0, -.228f, .096f, .100f, .098f, 0xf6c096);
   float ph = walk >= 0 ? fmod(cy + (s == 1 ? pi : 0), tau) : 0.f;
   float fz = walk >= 0 ? .07f * max(0.f, sinf(ph)) : 0.f;
   float fx = walk >= 0 ? (ph < pi ? -.20f * cosf(ph) : .20f - .40f * (ph - pi) / pi) : 0.f;
   V ankle(fx, s * .105f, .10f + fz - .78f - bob);
   V knee = ankle * .5f + V(.03f + fz, .02f * s, .01f);
   beam(h, {0, s * .105f, -.05f}, knee, .136f, .136f, 0x30394e);
   beam(h, knee, ankle, .114f, .114f, 0x262f42);
   M foot = m * at(fx, s * .105f, fz);
   B(foot, .024f, 0, .060f, .23f, .13f, .096f, 0x45352e);
  }

  M head = h * at(.015f, 0, .795f);
  B(head, 0, 0, .01f, .39f, .42f, .40f, 0xf6c094);
  B(head, .01f, 0, -.01f, .43f, .38f, .34f, 0xf8c398);
  B(head, .224f, 0, -.055f, .046f, .040f, .042f, 0xeba276);
  for (int s : {-1, 1}) {
   float y = s * .102f;
   B(head, .216f, y, -.016f, .016f, .084f, .086f, 0xfff8f2);
   B(head, .224f, y - s * .005f, -.018f, .020f, .056f, .078f, 0x261c22);
   B(head, .235f, y - .014f, .005f, .011f, .020f, .022f, 0xffffff);
  }
  B(head, .216f, 0, -.134f, .018f, .060f, .014f, 0x7c4048);
  mat = 3;
  B(head, -.045f, 0, .185f, .45f, .50f, .155f, hairCol);
  B(head, -.185f, 0, -.01f, .14f, .48f, .34f, hairCol);
  if (style == 0) {
   mat = 2;
   B(head, 0, 0, .248f, .58f, .58f, .048f, 0x353b4a);
   B(head, 0, 0, .332f, .40f, .40f, .145f, 0x42495c);
  }
  mat = 0;
 }

 void scene() {
  // Exact 10 scenes synced to EP003/timeline.json (59.667s, 1432 frames @ 24fps)
  if (t < 4.40f) {
   // === SCENE 1 (0.00..4.40s): HOOK — Sweeping twilight avenue toward towering Clock Tower ticking 8:58 -> 8:59! ===
   sceneMode = 0;
   float cMin = 58.0f + 0.8f * sm(0.f, 4.4f, t);
   curfewStreet(cMin, 0.20f, true, 0.0f);
   mistWisps(0.5f);
   // Hurrying residents walking fast home toward doors!
   citizen(at(-2.5f + t * 0.72f, 1.35f, 0.f) * rz(0.35f), t * 1.15f, 0x62506e, 0x3b2c26, 0);
   citizen(at(2.8f - t * 0.68f, -1.45f, 0.f) * rz(pi - 0.3f), t * 1.10f, 0x4b6e66, 0x4a3024, 1);
   citizen(at(5.5f - t * 0.60f, 1.55f, 0.f) * rz(pi), t * 1.05f, 0x7c5842, 0x2e2a34, 0);
   view({-5.8f + t * 0.45f, -0.55f, 2.35f + 0.15f * sm(0, 4.4f, t)},
        {14.5f, 0.f, 5.2f}, 1.04f, 0.55f);

  } else if (t < 11.00f) {
   // === SCENE 2 (4.40..11.00s): TOWN LOCKDOWN — Shutters slam shut, lights go dark, eerie silhouette glimpsed far away! ===
   sceneMode = (t < 7.6f) ? 0 : 1;
   float s = t - 4.40f;
   float shut = sm(0.4f, 4.2f, s);
   bool winLit = (t < 7.6f);
   curfewStreet(59.2f, shut, winLit, 0.0f);
   mistWisps(0.8f);
   // Last citizen hurrying indoors before shutters snap shut
   if (s < 3.4f) citizen(at(-1.2f + s * 0.75f, 1.65f + s * 0.45f, 0.f) * rz(0.85f), t * 1.25f, 0x526a78, 0x342a28, 0);
   // Mysterious tall silhouette standing motionless far down the misty avenue!
   if (s > 3.0f) watchman(at(6.5f - (s - 3.0f) * 0.25f, 0.f, 0.f) * rz(pi), (s - 3.0f) * 0.45f, 0.f, 0.f, 0.f, 0.f, false, false);
   view({-4.4f + s * 0.35f, -1.75f + 0.45f * sm(0, 6.6f, s), 1.85f},
        {3.5f, 0.45f, 1.55f}, 1.02f, 0.65f);

  } else if (t < 16.90f) {
   // === SCENE 3 (11.00..16.90s): FORGOTTEN BACKPACK — Lonely colorful backpack sitting on misty stone porch steps! ===
   sceneMode = 1;
   float s = t - 11.00f;
   curfewStreet(59.6f, 1.0f, false, 0.0f);
   mistWisps(1.0f);
   // Hero colorful school backpack sitting all alone on the foggy porch steps!
   schoolBackpack(at(0.45f, 2.02f, 0.22f) * rz(-0.35f));
   float push = sm(0.f, 5.9f, s);
   view({-1.35f + 0.45f * push, 0.15f + 0.45f * push, 1.12f - 0.14f * push},
        {0.42f, 2.02f, 0.48f}, 1.08f + 0.14f * push, 0.80f);

  } else if (t < 22.00f) {
   // === SCENE 4 (16.90..22.00s): 9:00 TOLLS & DOOR AJAR — Clock hits 9:00, Boy nervously cracks wooden door with lantern! ===
   sceneMode = 1;
   float s = t - 16.90f;
   float cMin = (s < 1.6f) ? (59.6f + 0.4f * sm(0.f, 0.6f, s)) : 60.0f;
   float doorAjar = sm(2.1f, 3.8f, s) * 0.58f;
   curfewStreet(cMin, 1.0f, false, doorAjar);
   mistWisps(1.0f);
   schoolBackpack(at(0.55f, 1.98f, 0.22f) * rz(-0.35f));

   if (s < 1.85f) {
    // Dramatic low-angle shot up at glowing Gothic Clock Tower striking exact 9:00!
    view({7.2f, -1.6f, 2.4f}, {14.5f, 0.f, 6.2f}, 1.38f + 0.16f * sm(0.f, 1.85f, s), 0.55f);
   } else {
    // Cut to Hero Porch: Boy peeking nervously out the cracking wooden door holding warm glowing lantern!
    boy(at(-0.08f, 3.05f - 0.25f * sm(2.2f, 4.2f, s), 0.36f) * rz(-pi * 0.52f), 0.06f, -0.68f, 0.f, -1.f, 0.15f, true);
    view({-1.15f + 0.25f * sm(1.85f, 5.1f, s), 0.65f, 1.28f},
         {0.10f, 2.60f, 1.05f}, 1.04f, 0.78f);
   }

  } else if (t < 28.25f) {
   // === SCENE 5 (22.00..28.25s): SHADOW ARRIVES — Heavy footsteps in the fog as tall hooded silhouette stops at porch! ===
   sceneMode = 1;
   float s = t - 22.00f;
   curfewStreet(60.0f, 1.0f, false, 0.58f);
   mistWisps(1.1f);
   schoolBackpack(at(0.55f, 1.98f, 0.22f) * rz(-0.35f));
   boy(at(-0.08f, 2.82f, 0.36f) * rz(-pi * 0.42f), 0.08f, -0.82f, 0.f, -1.f, 0.32f, true);

   float approach = sm(0.f, 5.5f, s);
   float wx = 4.6f - 3.35f * approach;
   float wy = 0.65f + 0.95f * approach;
   watchman(at(wx, wy, 0.f) * rz(pi - 0.32f), s < 5.45f ? s * 0.55f : -1.f, 0.05f, 0.f, 0.f, 0.f, false, false);
   view({-1.35f + 0.25f * approach, -0.35f, 1.32f},
        {wx * 0.65f + 0.15f, wy * 0.65f + 0.65f, 1.28f}, 1.06f, 0.76f);

  } else if (t < 33.90f) {
   // === SCENE 6 (28.25..33.90s): ICONIC THUMBNAIL TENSE REACH — Boy frozen at door left, Hooded figure angled 3/4 showing glowing amber eyes! ===
   sceneMode = 1;
   float s = t - 28.25f;
   curfewStreet(60.0f, 1.0f, false, 0.58f);
   mistWisps(1.1f);
   schoolBackpack(at(0.55f, 1.98f, 0.22f) * rz(-0.35f));

   float bend = sm(0.8f, 4.8f, s);
   float reach = sm(1.6f, 5.2f, s);
   boy(at(-0.22f, 2.76f, 0.36f) * rz(-pi * 0.42f), 0.08f, -0.92f, 0.f, -1.f, 0.26f, true);
   // Watchman angled 3/4 toward BOTH backpack & camera (glowing amber eyes clearly visible!)
   watchman(at(1.18f, 1.56f, 0.f) * rz(-pi * 0.72f), -1.f, 0.36f * bend, 0.55f * reach, 0.30f * reach, 0.f, false, false);

   float zoom = sm(0.f, 5.65f, s);
   view({-0.65f + 0.22f * zoom, -0.78f + 0.35f * zoom, 1.32f},
        {0.44f, 2.22f, 1.12f}, 0.98f + 0.14f * zoom, 0.80f);

  } else if (t < 39.65f) {
   // === SCENE 7 (33.90..39.65s): PLOT TWIST — Gently picks up wet backpack and places it safely inside dry porch! ===
   sceneMode = 2;
   float s = t - 33.90f;
   curfewStreet(60.0f, 1.0f, false, 0.64f);
   mistWisps(0.75f);
   float lift = sm(0.4f, 2.2f, s);
   float place = sm(2.6f, 4.4f, s);
   bool inHand = (s >= 1.2f && s < 3.9f);
   if (s < 1.2f) {
    schoolBackpack(at(0.55f, 1.98f, 0.22f) * rz(-0.35f));
   } else if (s >= 3.9f) {
    schoolBackpack(at(0.32f, 2.52f, 0.36f) * rz(-0.15f));
   }
   boy(at(-0.26f, 2.80f, 0.36f) * rz(-pi * 0.42f), 0.04f, -0.35f + 0.65f * sm(2.0f, 5.0f, s), 0.f, -1.f, 0.24f, true);
   watchman(at(1.12f, 1.62f, 0.f) * rz(-pi * 0.76f), -1.f, 0.40f * (1.f - 0.50f * lift) + 0.22f * place,
            0.48f, 0.48f, 0.20f * sm(2.8f, 5.7f, s), false, inHand);

   view({-0.52f + 0.15f * sm(0, 5.7f, s), -0.55f + 0.25f * sm(0, 5.7f, s), 1.32f},
        {0.42f, 2.28f, 1.12f}, 1.02f, 0.78f);

  } else if (t < 46.50f) {
   // === SCENE 8 (39.65..46.50s): HEARTWARMING GUARDIAN REVEAL — Front 3/4 golden lantern hero shot of Kindly Old Watchman! ===
   sceneMode = 2;
   float s = t - 39.65f;
   float reveal = sm(0.2f, 2.2f, s);
   curfewStreet(60.0f, 1.0f, false, 0.64f);
   mistWisps(0.55f);
   schoolBackpack(at(0.32f, 2.52f, 0.36f) * rz(-0.15f));
   boy(at(-0.32f, 2.80f, 0.36f) * rz(-pi * 0.42f), 0.02f, 0.78f * reveal, 0.f, -1.f, 0.25f, true);
   // Watchman standing cleanly in front of steps (zero post clip!) raising golden lantern beside his warm smiling face!
   watchman(at(1.02f, 1.56f, 0.f) * rz(-pi * 0.62f), -1.f, 0.04f, 0.15f, 0.f, reveal, true, false);

   if (reveal > 0.20f) {
    for (int k = 0; k < 28; k++) {
     float ang = k * 2.4f + s * 0.55f;
     float rr = 0.35f + 0.95f * ((k * 5) % 11) / 10.f;
     float zz = fmodf(0.45f + k * 0.11f + s * 0.22f, 2.4f);
     box(at(1.02f + cosf(ang) * rr, 1.56f + sinf(ang) * rr, zz), {}, {.022f, .022f, .022f}, (k % 2 ? 0xffe485 : 0xffb858), 1);
    }
   }
   float push = sm(0.f, 6.85f, s);
   view({-0.25f + 0.28f * push, -0.25f + 0.32f * push, 1.56f + 0.06f * push},
        {0.96f, 1.56f, 1.62f}, 1.16f + 0.16f * push, 0.84f);

  } else if (t < 52.10f) {
   // === SCENE 9 (46.50..52.10s): KINDLY LATCH & STAR CHARM — Gently closes door, leaves glowing star charm, waves & walks off! ===
   sceneMode = 2;
   float s = t - 46.50f;
   float closeDoor = sm(0.4f, 2.2f, s);
   float doorOpen = 0.64f * (1.f - closeDoor);
   curfewStreet(60.0f, 1.0f, false, doorOpen);
   mistWisps(0.55f);
   if (doorOpen > 0.15f) {
    schoolBackpack(at(0.32f, 2.52f, 0.36f) * rz(-0.15f));
    boy(at(-0.26f, 2.86f, 0.36f) * rz(-pi * 0.42f), 0.02f, 0.92f, 0.15f, -1.f, 0.25f, true);
   }
   float starAppear = sm(2.3f, 3.2f, s);
   starCharm({0.48f, 2.02f, 0.42f}, starAppear);
   float turnWalk = sm(3.4f, 5.6f, s);
   float wx = 1.02f + 0.75f * turnWalk;
   float wy = 1.56f - 0.75f * turnWalk;
   watchman(at(wx, wy, 0.f) * rz(-pi * 0.62f + 1.45f * sm(3.0f, 3.8f, s)), s > 3.4f ? (s - 3.4f) * 0.62f : -1.f,
            0.14f * (1.f - turnWalk), 0.40f * (1.f - closeDoor), 0.f, 1.f, true, false);
   view({-0.65f, -0.75f, 1.42f}, {0.52f, 1.80f, 1.22f}, 1.00f, 0.76f);

  } else {
   // === SCENE 10 (52.10..59.67s): ENDING CTA — Kindly watchman walks down misty avenue protecting the sleeping town! ===
   sceneMode = 2;
   float s = t - 52.10f;
   curfewStreet(60.0f, 1.0f, false, 0.0f);
   mistWisps(0.65f);
   starCharm({0.48f, 2.02f, 0.42f}, 1.0f);
   // Boy standing warmly by closed porch door holding his backpack & lantern, smiling as watchman walks away!
   boy(at(-0.25f, 2.08f, 0.22f) * rz(-0.25f), 0.02f, 0.95f, 0.22f, -1.f, -0.15f, true);
   schoolBackpack(at(-0.62f, 2.12f, 0.22f) * rz(0.2f));
   float wx = 1.6f + s * 0.62f;
   watchman(at(wx, 0.15f, 0.f) * rz(0.0f), s * 0.68f, 0.04f, 0.f, 0.f, 1.f, true, false);
   // Floating warm stars in the peaceful twilight sky
   for (int k = 0; k < 24; k++) {
    float ang = k * 2.4f + s * 0.4f;
    float rr = 0.6f + 2.0f * ((k * 7) % 11) / 10.f;
    float zz = fmodf(0.5f + k * 0.15f + s * 0.20f, 3.2f);
    box(at(wx * 0.5f + cosf(ang) * rr, 0.5f + sinf(ang) * rr, zz), {}, {.024f, .024f, .024f}, 0xffe485, 1);
   }
   float pull = sm(0.f, 7.5f, s);
   view({-2.25f - 0.55f * pull, -0.65f - 0.35f * pull, 1.52f + 0.32f * pull},
        {2.8f + 1.4f * pull, 0.55f, 1.65f + 0.35f * pull}, 1.02f, 0.64f);
  }
 }
};

int main(int argc, char** argv) {
#ifdef _WIN32
 _setmode(_fileno(stdout), _O_BINARY);
#endif
 if (argc < 5) return 2;
 int w = atoi(argv[1]), h = w * 16 / 9;
 int f0 = atoi(argv[3]), f1 = atoi(argv[4]);
 int nframes = f1 - f0;
 double start = omp_get_wtime();

 #pragma omp parallel for schedule(dynamic, 1) ordered
 for (int i = 0; i < nframes; i++) {
  Props scene;
  scene.render(w, h, (f0 + i) / 24.f);
  vector<unsigned char> b(w * h * 3);
  for (int k = 0; k < w * h; k++) {
   V v = scene.out[k];
   b[3 * k + 0] = clamp(int(v.x + .5f), 0, 255);
   b[3 * k + 1] = clamp(int(v.y + .5f), 0, 255);
   b[3 * k + 2] = clamp(int(v.z + .5f), 0, 255);
  }
  #pragma omp ordered
  {
   fwrite(b.data(), 1, b.size(), stdout);
   if (i % 96 == 0) cerr << i << "/" << nframes << " " << omp_get_wtime() - start << "s\n";
  }
 }
 cerr << "TOTAL " << omp_get_wtime() - start << " sec\n";
 return 0;
}
