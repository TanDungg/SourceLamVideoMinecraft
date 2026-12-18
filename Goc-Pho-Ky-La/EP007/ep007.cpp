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

 // 1 = indigo mystery night, 2 = warm healing cyan-gold night, 4 = nostalgic golden sunset flashback!
 int sceneMode = 1;
 V lightA = {0, 0, -50.f}; float strA = 0.f; // Boy's warm golden lantern
 V lightCyan = {0, 0, -50.f}; float strCyan = 0.f; // Signature Electric Cyan Streetlamp Spotlight!

 mt19937 gen{20267};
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
   V base = mix(V(246, 178, 122), V(98, 134, 196), sat(r.z * 1.9f));
   float glow = powf(sat(r.dot(V(.2f, .6f, .35f).unit())), 6.f);
   return base + V(60, 40, 16) * glow;
  }
  V base = (sceneMode == 2)
   ? mix(V(80, 96, 142), V(18, 30, 68), sat(r.z * 2.2f))
   : mix(V(56, 74, 118), V(12, 20, 52), sat(r.z * 2.3f));
  if (r.z > .08f) {
   float st = tile(r.x * 46.f / max(.1f, r.z), r.y * 46.f / max(.1f, r.z));
   if (st > 0.966f) base = base + V(132, 148, 188) * ((st - 0.966f) * 20.f);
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
  V c = f.c * (amb * ao + (sceneMode == 4 ? V(.55f, .42f, .26f) : V(.32f, .29f, .28f)) * b);

  if (f.flag == 1) {
   float elev = sat(.5f + (p.z - f.center.z) / (.01f + 2 * (f.du * fabsf(f.U.z) + f.dv * fabsf(f.Vv.z))));
   return f.c * V(1.26f, 1.24f + (1 - elev) * .12f, 1.22f + (1 - elev) * .20f);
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

  // Warm amber lantern light (lightA) + Luminous CYAN-BLUE Streetlamp Spotlight (lightCyan)!
  if (strA > 0.01f) {
   V lv = lightA - p; float ld = lv.len();
   float fall = 1.f - sm(0.08f, 2.8f, ld); fall *= fall;
   float ndl = max(0.28f, f.n.dot(lv * (1.f / max(.01f, ld))));
   c = c + V(122, 76, 22) * (fall * ndl * strA);
  }
  if (strCyan > 0.01f) {
   V lv = lightCyan - p; float ld = lv.len();
   float fall = 1.f - sm(0.15f, 4.6f, ld); fall *= fall;
   float ndl = max(0.26f, f.n.dot(lv * (1.f / max(.01f, ld))));
   c = c + V(26, 136, 168) * (fall * ndl * strCyan);
   // Vivid glowing cyan spotlight pool right on the cobblestones underneath the blue lamp!
   if (p.z < 0.06f) {
    float dx = p.x - lightCyan.x, dy = p.y - lightCyan.y;
    float rpool = sqrtf(dx * dx + dy * dy);
    float pool = 1.f - sm(0.35f, 1.95f, rpool);
    c = c + V(36, 152, 182) * (pool * pool * strCyan * 0.95f);
   }
  }

  if (sceneMode == 1) {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 0.98f : 0.74f;
   c = c * V(.66f, .76f, .96f) * chBoost + V(6, 12, 26);
  } else if (sceneMode == 2) {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 1.06f : 0.84f;
   c = c * V(.82f, .88f, .96f) * chBoost + V(8, 12, 22);
  } else if (sceneMode == 4) {
   c = c * V(1.06f, .97f, .86f) + V(10, 6, 0);
  }

  float fogRate = (sceneMode == 1) ? 0.032f : (sceneMode == 4 ? 0.018f : 0.022f);
  float haze = 1.f - expf(-max(0.f, z - 3.6f) * fogRate);
  V fogCol = (sceneMode == 4) ? V(232, 182, 134) : (sceneMode == 2 ? V(74, 96, 136) : V(62, 80, 122));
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
  lightCyan = {0, 0, -50.f}; strCyan = 0.f;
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

 // Standard warm yellow streetlamp along the town road (contrasting our solitary Cyan Lamp!)
 void yellowLamp(float x, float y, float h) {
  M I; mat = 0;
  box(I, {x, y, h * .5f}, {.095f, .095f, h}, 0x222634);
  box(I, {x, y, .18f}, {.22f, .22f, .36f}, 0x1b1e2c);
  box(I, {x, y, h}, {.24f, .24f, .07f}, 0x1f2330);
  box(I, {x, y, h + .17f}, {.19f, .19f, .27f}, 0xffcc62, 1);
  box(I, {x, y, h + .17f}, {.10f, .10f, .16f}, 0xfff5c4, 1);
  for (int i : {-1, 1}) for (int j : {-1, 1}) box(I, {x + i * .10f, y + j * .10f, h + .17f}, {.024f, .024f, .28f}, 0x1f2330);
  box(I, {x, y, h + .34f}, {.32f, .32f, .075f}, 0x252938);
 }

 // === HERO PROP: THE SOLITARY ELECTRIC CYAN STREETLAMP + HIDDEN BRASS CRYSTAL PRISM LENS + FLOATING CYAN MOTES! ===
 void heroCyanLamp(V p, float cyanStr, bool showPrismDetail, bool showWallBeam) {
  M lm = at(p.x, p.y, p.z);
  int ironA = 0x24303e, ironB = 0x324254;
  mat = 0;
  // Ornate stepped cast-iron pedestal base + tall fluted post (h = 2.45m)
  box(lm, {0, 0, .14f}, {.42f, .42f, .28f}, ironA);
  box(lm, {0, 0, .42f}, {.30f, .30f, .32f}, ironB);
  box(lm, {0, 0, 1.38f}, {.14f, .14f, 1.92f}, ironA);
  box(lm, {0, 0, 2.08f}, {.56f, .08f, .07f}, ironB); // antique cross-bar!
  // Grand antique lantern housing (z = 2.38..3.02)
  box(lm, {0, 0, 2.36f}, {.38f, .38f, .10f}, ironB);
  for (int ix : {-1, 1}) for (int iy : {-1, 1})
   box(lm, {ix * .20f, iy * .20f, 2.66f}, {.04f, .04f, .54f}, ironA);
  box(lm, {0, 0, 2.96f}, {.48f, .48f, .10f}, ironB);
  box(lm, {0, 0, 3.08f}, {.30f, .30f, .12f}, ironA);
  box(lm, {0, 0, 3.20f}, {.10f, .10f, .14f}, ironB); // finial tip!

  // Radiant luminous CYAN-BLUE lantern core!
  if (cyanStr > 0.05f) {
   box(lm, {0, 0, 2.66f}, {.32f, .32f, .46f}, 0x4ae8ff, 1);
   box(lm, {0, 0, 2.66f}, {.18f, .18f, .32f}, 0xd6fcff, 1);
   lightCyan = p + V(0, 0, 2.55f);
   strCyan = cyanStr;
   // Drifting magical cyan light motes orbiting the lamp & spotlight!
   for (int k = 0; k < 20; k++) {
    float ang = k * 0.72f + t * 0.9f;
    float r = 0.35f + 0.85f * ((k * 5) % 7) / 6.f;
    float mz = 0.25f + fmodf(k * 0.43f + t * 0.22f, 2.85f);
    float sz = 0.028f + 0.014f * (k % 3);
    box(at(p.x + cosf(ang) * r, p.y + sinf(ang) * r, mz) * rz(t + k), {}, {sz, sz, sz}, (k % 3 == 0 ? 0xffffff : 0x62f2ff), 1);
   }
  } else {
   box(lm, {0, 0, 2.66f}, {.28f, .28f, .42f}, 0x5c7288);
  }

  // HIDDEN BRASS CRYSTAL PRISM LENS protruding cleanly on +Y face pointing toward stone wall (crystal-clear in Beat 5!)
  if (showPrismDetail) {
   M pr = lm * at(0.f, .27f, 2.54f) * rx(-0.32f);
   box(pr, {0, 0, 0}, {.24f, .18f, .24f}, 0xc28428); // bold vintage brass projector housing!
   box(pr, {0, .09f, 0}, {.18f, .05f, .18f}, 0x8ef8ff, 1); // glowing etched cyan crystal glass slide!
   box(pr, {0, .115f, 0}, {.09f, .03f, .09f}, 0xffe066, 1); // glowing golden heart slide emblem!
  }

  // Luminous diagonal cyan-gold projection beam rays shining from lamp lens onto the stone courtyard wall!
  if (showWallBeam) {
   for (int k = 0; k < 10; k++) {
    float u = (k + 0.5f) / 10.f;
    V bp = mix(p + V(0, 0.25f, 2.52f), V(0.0f, 3.65f, 1.55f), u);
    float s = 0.04f + 0.08f * u;
    box(at(bp.x, bp.y, bp.z) * rz(t + k), {}, {s, s, s * 0.7f}, (k % 2 ? 0x8ef8ff : 0xffe490), 1);
   }
  }
 }

 // === GLOWING PROJECTED HEALING MESSAGE & RADIANT HEART ON THE OLD STONE WALL (y = 3.70, facing -Y!) ===
 void projectedWallMessage(V center, float vis) {
  if (vis <= 0.05f) return;
  M wm = at(center.x, center.y, center.z);
  // Soft glowing luminous rectangular frame projected onto the warm stone wall!
  box(wm, {0, 0, .58f}, {1.68f * vis, .03f, .05f}, 0x76f2ff, 1);
  box(wm, {0, 0, -.58f}, {1.68f * vis, .03f, .05f}, 0x76f2ff, 1);
  for (int s : {-1, 1}) box(wm, {s * .84f * vis, 0, 0}, {.05f, .03f, 1.20f * vis}, 0x76f2ff, 1);

  // Radiant Pixel-Voxel Glowing Heart emblem in upper center of projection!
  float hs = 0.085f * vis;
  const int hx[] = {-2,-1,1,2, -3,-2,-1,0,1,2,3, -2,-1,0,1,2, -1,0,1, 0};
  const int hz[] = { 2, 2,2,2,  1, 1, 1,1,1,1,1,  0, 0,0,0,0, -1,-1,-1,-2};
  for (int i = 0; i < 20; i++)
   box(wm, {hx[i] * hs, -.02f, .24f + hz[i] * hs}, {hs * .92f, .04f, hs * .92f}, 0xffd868, 1);

  // Crisp glowing handwritten-style light bars beneath the heart symbolizing the comforting note!
  for (int row = 0; row < 3; row++) {
   float rw = (row == 0 ? 1.22f : (row == 1 ? 1.06f : 0.74f)) * vis;
   box(wm, {0, -.02f, -.14f - row * .15f}, {rw, .035f, .055f}, (row == 2 ? 0xffe486 : 0xc6fcff), 1);
  }
 }

 // === SETTING: EUROPEAN COBBLESTONE STREET + STONE MESSAGE WALL + WARM YELLOW LAMPS ===
 void streetWorld(bool warmSunset) {
  M I; mat = 0;
  for (int i = -14; i <= 14; i++) {
   for (int j = -4; j <= 4; j++) {
    float cx = i * 0.64f + (j % 2 ? 0.30f : 0.f), cy = j * 0.54f;
    int c = warmSunset ? pick({0x7e766e, 0x8a8278}) : pick({0x444d62, 0x4e586e, 0x3c4456});
    box(I, {cx, cy, -.045f}, {0.61f, 0.51f, 0.09f}, c);
   }
  }
  for (int si : {-1, 1}) {
   for (int i = -13; i <= 13; i++)
    box(I, {i * 1.0f, si * 3.45f, .04f}, {0.98f, 2.2f, .08f}, warmSunset ? 0x928a80 : 0x60687a);
   // Row of warm YELLOW streetlamps down the street (keeping hero x = -2.5..+2.5 exclusively for the Cyan Lamp!)
   for (int lx : {-9, -5, 5, 9}) yellowLamp(float(lx), si * 2.48f, 1.92f);
   for (int j = -3; j <= 3; j++) {
    if (si == 1 && j == 0) continue; // Center-north is the clean Stone Courtyard Wall where the cyan message projects!
    float hx = j * 3.85f, hy = si * 5.65f;
    M hm = at(hx, hy, 0.08f) * rz(si > 0 ? 0.f : pi);
    int wall = warmSunset ? 0xc2b09a : pick({0x8a7e78, 0x7c7474});
    int roof = warmSunset ? 0x74463e : pick({0x384258, 0x483844});
    box(hm, {0, 0, 1.80f}, {3.55f, 3.0f, 3.6f}, wall);
    for (int k = 0; k < 7; k++) {
     box(hm, {0, 0, 3.60f + k * .22f}, {3.65f - k * .46f, 3.05f, .23f}, wall);
     for (int s : {-1, 1}) box(hm, {s * (1.85f - .24f * k), 0, 3.57f + k * .22f}, {.38f, 3.35f, .26f}, roof);
    }
    for (float wx : {-1.12f, 0.f, 1.12f}) for (float wz : {.98f, 2.58f}) {
     box(hm, {wx, -1.56f, wz}, {.76f, .14f, .92f}, 0x3a2c2a);
     if (wx == 0.f && wz < 1.5f) { box(hm, {0, -1.57f, .70f}, {.82f, .14f, 1.40f}, 0x4a3026); continue; }
     bool litWin = !warmSunset && ((j + int(wz)) % 2 == 0);
     box(hm, {wx, -1.64f, wz}, {.60f, .06f, .76f}, litWin ? 0xffbf58 : 0x34425c, litWin ? 1 : 0);
    }
   }
  }
  // Clean Textured Stone Courtyard Wall right behind the Cyan Streetlamp (y = 3.85) + cozy wooden bench!
  box(I, {0.f, 3.95f, 1.45f}, {3.75f, .38f, 2.90f}, warmSunset ? 0x9c9288 : 0x5c6476);
  box(I, {0.f, 3.95f, 2.94f}, {3.90f, .48f, .14f}, warmSunset ? 0x867d74 : 0x485062);
  mat = 1;
  box(I, {1.15f, 3.30f, .44f}, {1.25f, .42f, .08f}, 0x6c422c);
  box(I, {1.15f, 3.48f, .76f}, {1.25f, .08f, .38f}, 0x5c3624);
  for (int s : {-1, 1}) box(I, {1.15f + s * .52f, 3.30f, .22f}, {.10f, .36f, .44f}, 0x262a34);
  mat = 0;

  // Towering Gothic Clock Tower in upper-left sky!
  M ct = at(-3.8f, 12.0f, 0.f) * rz(pi * 0.5f);
  box(ct, {0, 0, 4.6f}, {3.2f, 3.2f, 9.2f}, warmSunset ? 0x8e867e : 0x525c74);
  box(ct, {0, 0, 9.6f}, {3.5f, 3.5f, 1.0f}, warmSunset ? 0x766e68 : 0x424b62);
  for (int k = 0; k < 6; k++) box(ct, {0, 0, 10.2f + k * .48f}, {3.0f - k * .46f, 3.0f - k * .46f, .50f}, 0x2e374e);
  box(ct, {-1.64f, 0, 8.2f}, {.10f, 1.72f, 1.72f}, 0xffe6a0, 1);
  M dial = ct * at(-1.72f, 0.f, 8.2f);
  box(dial, {0, 0, 0.36f}, {.07f, .10f, 0.72f}, 0x1e1a28);
  box(dial * rx(-1.05f), {0, 0, 0.25f}, {.07f, .10f, 0.50f}, 0x1e1a28);
 }

 // === SIGNATURE MICRO-VOXEL BOY (With optional shiny teardrop on cheek & sit option!) ===
 void boy(M m, float pose, float feeling, float walk, float lookYaw, bool holdLantern, bool tearDrop = false, bool sit = false) {
  mat = 2;
  float cycle = walk * tau, bob = walk < 0 ? 0.f : .024f * abs(cosf(cycle));
  M h = m * at(0, 0, sit ? 0.34f : (.58f + bob));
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
   float a = isL ? -0.36f : (walk >= 0 ? .55f * cosf(cycle) * s : -.15f);
   M upper = side * ry(a) * rx(.14f * s);
   B(upper, 0, 0, -.085f, .128f, .128f, .215f, hdA);
   M fore = upper * at(0, 0, -.17f) * ry(isL ? -0.40f : -.22f);
   B(fore, 0, 0, -.075f, .122f, .126f, .155f, hdA);
   B(fore, 0, 0, -.148f, .130f, .132f, .036f, hdDk);
   B(fore, 0, 0, -.200f, .098f, .102f, .095f, 0xf8b684);
   if (isL) lanternProp(fore({.04f, 0, -.23f}), atan2f(m.x.y, m.x.x), 0.90f);
   if (sit) {
    beam(h, {0, s * .10f, 0}, {.28f, s * .10f, .02f}, .14f, .14f, 0x283854);
    beam(h, {.28f, s * .10f, .02f}, {.28f, s * .10f, -.28f}, .12f, .12f, 0x23314a);
    B(h * at(.30f, s * .10f, -.30f), .02f, 0, .03f, .20f, .12f, .08f, 0xb83834);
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
  if (tearDrop) {
   // Glistening shiny healing teardrop on cheek!
   box(face, {.226f, -.112f, -.086f}, {.022f, .028f, .046f}, 0x8ef4ff, 1);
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

 // === CHARACTER 2: EMOTIONAL VILLAGER CRYING UNDER BLUE LAMP (Beat 2) ===
 void weepingCitizen(M m, bool wipeTears) {
  mat = 2;
  M h = m * at(0, 0, .74f);
  M torso = h * ry(wipeTears ? 0.14f : 0.f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  B(h, 0, 0, 0, .26f, .36f, .16f, 0x2c3242);
  B(torso, 0, 0, .24f, .28f, .40f, .48f, 0x62444a);
  B(torso, .02f, 0, .44f, .25f, .34f, .10f, 0xd8c4a0);
  for (int s : {-1, 1}) {
   float a = wipeTears ? -1.35f : -0.18f;
   M arm = torso * at(0, s * .25f, .38f) * ry(a) * rx(wipeTears ? -0.25f * s : 0.f);
   B(arm, 0, 0, -.16f, .13f, .13f, .34f, 0x62444a);
   B(arm, 0, 0, -.36f, .095f, .095f, .095f, 0xf2ba8e);
   beam(h, {0, s * .11f, 0}, {0, s * .11f, -.64f}, .14f, .14f, 0x2c3242);
   B(m * at(0, s * .11f, 0), .03f, 0, .05f, .22f, .13f, .09f, 0x322624);
  }
  M face = torso * at(.02f, 0, .68f);
  B(face, 0, 0, 0, .38f, .40f, .38f, 0xf4bc90);
  for (int s : {-1, 1}) {
   B(face, .198f, s * .096f, -.01f, .016f, .08f, .08f, 0xfff8f0);
   B(face, .204f, s * .096f, -.01f, .018f, .052f, .068f, 0x20181c);
   if (wipeTears) box(face, {.212f, s * .096f, -.072f}, {.020f, .026f, .048f}, 0x8ef4ff, 1);
  }
  mat = 3;
  B(face, -.04f, 0, .17f, .42f, .44f, .15f, 0x4a3428);
  B(face, -.16f, 0, 0, .14f, .42f, .28f, 0x4a3428);
  mat = 0;
 }

 // === CHARACTER 3: KINDLY OLD LAMPLIGHTER (Golden Sunset Flashback Beats 7 & 8 — tweed vest, flat cap, warm smile, wooden ladder!) ===
 void oldLamplighter(M m, float armUp, bool holdPrism) {
  mat = 2;
  M h = m * at(0, 0, 0.78f);
  M torso = h * ry(0.08f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  int vest = 0x6e543c, shirt = 0xe8dfd0, pants = 0x383e4c;
  B(h, 0, 0, 0, .28f, .40f, .18f, pants);
  B(torso, 0, 0, .26f, .29f, .42f, .46f, shirt);
  B(torso, .02f, 0, .24f, .31f, .40f, .38f, vest);
  B(torso, .01f, 0, .06f, .33f, .44f, .08f, 0x4e3220);
  for (int s : {-1, 1}) {
   M arm = torso * at(0, s * .26f, .42f) * ry(-0.45f - armUp * 1.15f);
   B(arm, 0, 0, -.16f, .135f, .135f, .32f, shirt);
   B(arm, 0, 0, -.36f, .10f, .10f, .10f, 0xf2ba8e);
   if (holdPrism && s == 1) box(arm, {0, 0, -.44f}, {.14f, .14f, .14f}, 0x6ef2ff, 1);
   beam(h, {0, s * .12f, 0}, {0, s * .12f, -.68f}, .16f, .16f, pants);
   B(m * at(0, s * .12f, 0), .03f, 0, .06f, .24f, .14f, .10f, 0x463024);
  }
  M face = torso * at(.02f, 0, .72f);
  B(face, 0, 0, 0, .40f, .42f, .40f, 0xf4bc92);
  for (int s : {-1, 1}) {
   float y = s * .10f;
   B(face, .212f, s * .142f, -.075f, .018f, .072f, .032f, 0xf69882);
   B(face, .214f, y, -.008f, .016f, .080f, .080f, 0xfff8f2);
   B(face, .222f, y, -.010f, .020f, .052f, .070f, 0x2a1e1e);
   B(face, .232f, y - .012f, .008f, .011f, .022f, .022f, 0xffffff);
   B(face, .220f, y, .064f, .026f, .084f, .024f, 0xe4e8f0);
  }
  mat = 3;
  B(face, .216f, 0, -.092f, .034f, .18f, .036f, 0xe6eaf2);
  B(face, -.16f, 0, .02f, .15f, .44f, .28f, 0xdce0ea);
  mat = 2;
  B(face, .220f, 0, -.134f, .020f, .082f, .020f, 0x9c4044);
  B(face, 0, 0, .21f, .44f, .46f, .13f, 0x5c4638);
  B(face, .18f, 0, .155f, .22f, .42f, .045f, 0x46342a);
  mat = 0;
 }

 void woodenLadder(V basePos) {
  M lm = at(basePos.x, basePos.y, basePos.z) * ry(0.24f);
  mat = 1;
  for (int s : {-1, 1}) box(lm, {0, s * .24f, 1.35f}, {.08f, .08f, 2.70f}, 0x865634);
  for (int r = 0; r < 7; r++) box(lm, {0, 0, .30f + r * .36f}, {.06f, .46f, .06f}, 0x9a6640);
  mat = 0;
 }

 // === 10-BEAT MASTER STORYBOARD FOR EP007 (0.00s -> 62.042s, 1489 frames) ===
 void scene() {
  gen.seed(20267);
  const V lampPos(0.0f, 1.65f, 0.08f);
  const V wallCenter(0.0f, 3.74f, 1.62f);

  if (t < 6.05f) {
   // BEAT 1 (L01: 0.00..6.05s) — Hook: Whole street has yellow lamps EXCEPT ONE electric CYAN streetlamp!
   float u = sm(0.f, 6.05f, t);
   sceneMode = 1;
   streetWorld(false);
   heroCyanLamp(lampPos, 1.45f, true, false);
   view(mix(V(-2.25f, -2.35f, 1.72f), V(-1.15f, -1.15f, 1.62f), u),
        mix(V(0.0f, 1.85f, 1.78f), V(0.0f, 1.65f, 1.92f), u), 0.72f, 0.50f);

  } else if (t < 12.40f) {
   // BEAT 2 (L02: 6.05..12.40s) — Rumor: Anyone standing under the blue lamp for 5 seconds bursts into tears!
   float u = sm(6.05f, 12.40f, t);
   sceneMode = 1;
   streetWorld(false);
   heroCyanLamp(lampPos, 1.48f, true, true);
   projectedWallMessage(wallCenter, 0.35f);
   weepingCitizen(at(-0.78f, 1.45f, 0.08f) * rz(-1.05f), t >= 8.2f);
   view(mix(V(-1.75f, -1.35f, 1.48f), V(-1.15f, -0.65f, 1.42f), u),
        V(-0.45f, 1.55f, 1.28f), 0.76f, 0.48f);

  } else if (t < 19.05f) {
   // BEAT 3 (L03: 12.40..19.05s) — Boy marches skeptically right into the cyan spotlight circle (1s... 2s... 3s...)
   float u = sm(12.40f, 19.05f, t);
   float walkIn = sm(12.6f, 15.6f, t);
   sceneMode = 1;
   streetWorld(false);
   heroCyanLamp(lampPos, 1.50f, true, false);
   float bx = mixf(-2.85f, -0.85f, walkIn);
   float by = mixf(0.45f, 1.38f, walkIn);
   boy(at(bx, by, 0.08f) * rz(mixf(0.30f, -0.95f, sm(15.2f, 16.5f, t))),
       -0.08f, -0.35f, walkIn < 0.98f ? t * 2.1f : -1.f, 0.15f, true, false, false);
   view(mix(V(-2.15f, -1.75f, 1.52f), V(-1.45f, -0.85f, 1.42f), u),
        mix(V(-1.05f, 1.15f, 1.22f), V(-0.45f, 1.55f, 1.36f), u), 0.74f, 0.50f);

  } else if (t < 25.55f) {
   // BEAT 4 (L04: 19.05..25.55s) — Wind stills! Brilliant cyan-gold beam shines onto the old stone wall revealing glowing shape!
   float u = sm(19.05f, 25.55f, t);
   float beamVis = sm(20.6f, 22.8f, t);
   sceneMode = 1;
   streetWorld(false);
   heroCyanLamp(lampPos, 1.65f, true, beamVis > 0.1f);
   projectedWallMessage(wallCenter, beamVis);
   boy(at(-0.95f, 1.35f, 0.08f) * rz(0.75f), -0.10f, -0.55f, -1.f, -0.25f, true, false, false);
   view(mix(V(-1.75f, -0.95f, 1.48f), V(-0.85f, -0.15f, 1.52f), u),
        mix(V(-0.25f, 2.25f, 1.65f), V(0.0f, 3.65f, 1.62f), u), 0.74f, 0.46f);

  } else if (t < 31.80f) {
   // BEAT 5 (L05: 25.55..31.80s) — TWIST CLOSE-UP! Camera orbits around to +Y side showing the hidden brass prism projector lens!
   float u = sm(25.55f, 31.80f, t);
   sceneMode = 2;
   streetWorld(false);
   heroCyanLamp(lampPos, 1.58f, true, true);
   projectedWallMessage(wallCenter, 1.0f);
   boy(at(-0.95f, 1.35f, 0.08f) * rz(0.65f), -0.18f, 0.55f, -1.f, 0.f, true, false, false);
   view(mix(V(0.85f, 1.95f, 2.60f), V(0.55f, 2.55f, 2.58f), u),
        V(0.0f, 1.88f, 2.54f), 0.84f, 0.42f);

  } else if (t < 37.30f) {
   // BEAT 6 (L06: 31.80..37.30s) — Healing message glows cleanly on the stone wall (camera offset right so lamp post NEVER crosses heart!)
   float u = sm(31.80f, 37.30f, t);
   sceneMode = 2;
   streetWorld(false);
   heroCyanLamp(lampPos, 1.60f, true, true);
   projectedWallMessage(wallCenter, 1.0f);
   boy(at(-1.05f, 1.75f, 0.08f) * rz(-0.55f), -0.06f, 0.85f, -1.f, 0.35f, true, true, false);
   view(mix(V(-0.95f, 0.25f, 1.56f), V(-0.65f, 0.72f, 1.58f), u),
        V(-0.18f, 3.65f, 1.60f), 0.78f, 0.44f);

  } else if (t < 43.55f) {
   // BEAT 7 (L07: 37.30..43.55s) — GOLDEN SUNSET FLASHBACK! Kindly old lamplighter on wooden ladder fitting the cyan crystal prism!
   float u = sm(37.30f, 43.55f, t);
   sceneMode = 4;
   streetWorld(true);
   heroCyanLamp(lampPos, 0.45f + 0.55f * u, true, false);
   woodenLadder(V(-0.58f, 1.65f, 0.08f));
   oldLamplighter(at(-0.68f, 1.55f, 0.88f) * rz(-0.55f), 0.85f, true);
   view(mix(V(0.85f, -0.55f, 2.25f), V(0.45f, -0.15f, 2.35f), u),
        V(-0.35f, 1.65f, 2.15f), 0.76f, 0.50f);

  } else if (t < 49.50f) {
   // BEAT 8 (L08: 43.55..49.50s) — Flashback twilight: Old lamplighter stands peacefully admiring his gentle cyan sanctuary!
   float u = sm(43.55f, 49.50f, t);
   sceneMode = 2;
   streetWorld(false);
   heroCyanLamp(lampPos, 1.58f, true, true);
   projectedWallMessage(wallCenter, 1.0f);
   oldLamplighter(at(-0.88f, 1.48f, 0.08f) * rz(-0.85f), 0.15f, false);
   view(mix(V(-1.75f, -0.95f, 1.52f), V(-1.25f, -0.55f, 1.56f), u),
        V(-0.25f, 2.25f, 1.48f), 0.74f, 0.48f);

  } else if (t < 54.20f) {
   // BEAT 9 (L09: 49.50..54.20s) — Intimate emotional close-up: Boy with one shiny teardrop breaking into a relieved, peaceful smile!
   float u = sm(49.50f, 54.20f, t);
   sceneMode = 2;
   streetWorld(false);
   heroCyanLamp(lampPos, 1.60f, true, true);
   projectedWallMessage(wallCenter, 1.0f);
   boy(at(-0.82f, 1.42f, 0.08f) * rz(-1.12f), 0.02f, 1.0f, -1.f, -0.15f, true, true, false);
   view(mix(V(-0.35f, 0.05f, 1.38f), V(-0.55f, 0.18f, 1.36f), u),
        V(-0.80f, 1.42f, 1.24f), 0.84f, 0.44f);

  } else {
   // BEAT 10 (L10: 54.20..62.042s) — Peaceful healing ending: Boy sits warmly on the bench beside the cyan lamp & glowing heart!
   float u = sm(54.20f, 62.042f, t);
   sceneMode = 2;
   streetWorld(false);
   heroCyanLamp(lampPos, 1.62f, true, true);
   projectedWallMessage(wallCenter, 1.0f);
   boy(at(1.12f, 3.15f, 0.44f) * rz(-1.62f), 0.04f, 1.0f, -1.f, -0.10f, true, false, true);
   view(mix(V(-1.05f, -0.85f, 1.56f), V(-2.35f, -2.55f, 2.02f), u),
        mix(V(0.25f, 2.45f, 1.48f), V(0.05f, 2.25f, 1.68f), u), 0.70f, 0.54f);
  }
 }
};

int main(int c, char** v) {
#ifdef _WIN32
 _setmode(_fileno(stdout), _O_BINARY);
#endif
 int w = c > 1 ? atoi(v[1]) : 540, h = w * 16 / 9;
 bool a = c > 2 && v[2][0] == 'a';
 int N = 1489; // 62.042s @ 24fps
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
 P.render(w, h, c > 2 ? atof(v[2]) : 34.5f);
 for (int i = 0; i < w * h; i++) {
  img[i * 3] = clamp(int(P.out[i].x), 0, 255);
  img[i * 3 + 1] = clamp(int(P.out[i].y), 0, 255);
  img[i * 3 + 2] = clamp(int(P.out[i].z), 0, 255);
 }
 printf("P6\n%d %d\n255\n", w, h);
 fwrite(img.data(), 1, w * h * 3, stdout);
}
