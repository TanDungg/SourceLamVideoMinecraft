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
 mt19937 gen{20276};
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
   : mix(V(48, 66, 110), V(12, 20, 48), sat(r.z * 2.3f));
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
   c = c + V(140, 98, 34) * (fall * ndl * lstr);
  };
  addPt(lightA, strA, 4.2f);
  addPt(lightB, strB, 4.8f);
  V tint = (sceneMode == 2) ? V(1.00f, .92f, .84f) : V(.82f, .86f, .98f);
  c = c * tint + V(10, 11, 18);
  float haze = 1 - expf(-max(0.f, z - 5.2f) * .020f);
  return mix(c, (sceneMode == 2 ? V(72, 58, 48) : V(52, 66, 102)), haze);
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
   c = c * (1 - .21f * (U * U + v * v));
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

 // === HERO PROP: STEAMING WHITE GLASS BOTTLE OF WARM MILK ===
 void milkBottle(V p, float sc = 1.f, bool steam = true) {
  M bm = at(p.x, p.y, p.z);
  mat = 6;
  box(bm, {0, 0, .12f * sc}, {.12f * sc, .12f * sc, .22f * sc}, 0xfffcf2, 1); // warm creamy white milk!
  box(bm, {0, 0, .25f * sc}, {.08f * sc, .08f * sc, .07f * sc}, 0xeef6fc);
  box(bm, {0, 0, .30f * sc}, {.09f * sc, .09f * sc, .04f * sc}, 0xd64a3a); // cute red foil bottle cap!
  if (steam) {
   mat = 0;
   for (int k = 0; k < 4; k++) {
    float ph = fmodf(t * 0.72f + k * 0.25f, 1.f);
    box(bm, {0.04f * sinf(t * 3.f + k * 2.f), 0.03f * cosf(t * 2.f + k), (.34f + ph * .38f) * sc},
        {.06f * sc, .06f * sc, .06f * sc}, 0xf2f6fc, 1);
   }
  }
  mat = 0;
 }

 void streetLamp(float x, float y, float h) {
  M I; mat = 0;
  box(I, {x, y, h * .5f}, {.095f, .095f, h}, 0x222634);
  box(I, {x, y, h + .17f}, {.19f, .19f, .27f}, 0xffcf6e, 1);
  box(I, {x, y, h + .34f}, {.32f, .32f, .075f}, 0x252938);
 }

 // === HERO PROP: RETRO UNPLUGGED TEAL-AND-CREAM VENDING MACHINE ===
 void vendingMachine(V p, bool slotGlow, bool bottleInSlot) {
  M vm = at(p.x, p.y, p.z);
  mat = 0;
  box(vm, {0, 0, .62f}, {1.22f, .86f, 1.24f}, 0x367c7c); // weathered retro teal lower body!
  box(vm, {0, 0, 1.62f}, {1.22f, .86f, .78f}, 0xe4dac0); // retro cream upper top!
  box(vm, {0, -.44f, 1.62f}, {.92f, .06f, .46f}, 0x1c222a); // DARK dead upper screen!
  box(vm, {-.14f, -.44f, 1.05f}, {.56f, .06f, .38f}, 0x222832); // dead coin display
  // Bright Red Round Button on right side of front panel!
  box(vm, {.38f, -.46f, 1.08f}, {.14f, .08f, .14f}, 0xe63834, 1);
  // Bottom Pickup Slot (glows warm golden when Grandma slides a warm milk bottle in!)
  box(vm, {-.12f, -.43f, .44f}, {.62f, .12f, .44f}, slotGlow ? 0xffcc58 : 0x181c22, slotGlow ? 1 : 0);
  box(vm, {-.12f, -.52f, .24f}, {.62f, .22f, .05f}, 0x7a888a); // open metal slot flap
  if (bottleInSlot) milkBottle(p + V(-.12f, -.52f, .26f), 1.05f, true);
  if (slotGlow) { lightB = p + V(-.12f, -.65f, .52f); strB = 1.45f; }
  // UNPLUGGED BLACK POWER CORD dangling cleanly onto the cobblestones on the right side!
  beam(vm, {.62f, -.05f, .62f}, {.96f, -.12f, .16f}, .04f, .04f, 0x1c1e24);
  beam(vm, {.96f, -.12f, .16f}, {1.12f, -.25f, .04f}, .04f, .04f, 0x1c1e24);
  box(vm, {1.16f, -.28f, .05f}, {.12f, .09f, .07f}, 0x22262e); // dangling plug body!
  box(vm, {1.25f, -.26f, .05f}, {.08f, .02f, .02f}, 0xc8ccd4); // metallic plug prongs!
  box(vm, {1.25f, -.30f, .05f}, {.08f, .02f, .02f}, 0xc8ccd4);
 }

 // === SETTING 1: CHILLY DUSK COBBLESTONE CORNER WITH RETRO VENDING MACHINE ===
 void vendingStreet(bool slotGlow, bool bottleInSlot, bool grandmaAtWindow) {
  M I; mat = 0;
  for (int i = -14; i <= 14; i++) for (int j = -4; j <= 4; j++)
   box(I, {i * .64f + (j % 2 ? .30f : 0.f), j * .54f, -.045f}, {.61f, .51f, .09f}, pick({0x424a60, 0x4c566e, 0x3a4256}));
  for (int si : {-1, 1}) {
   for (int i = -13; i <= 13; i++) box(I, {i * 1.0f, si * 3.45f, .04f}, {.98f, 2.2f, .08f}, 0x5c6478);
   for (int lx : {-4, 4, -9, 9}) streetLamp(float(lx), si * 2.48f, 1.92f);
  }
  // Brick Corner Cottage directly behind vending machine (y = 4.65)!
  M bm = at(0.45f, 4.65f, 0.08f);
  box(bm, {0, 0, 1.95f}, {4.4f, 3.0f, 3.9f}, 0x765c52);
  for (int k = 0; k < 7; k++) {
   box(bm, {0, 0, 3.90f + k * .22f}, {4.4f - k * .56f, 2.98f, .23f}, 0x765c52);
   for (int s : {-1, 1}) box(bm, {s * (2.25f - .28f * k), 0, 3.90f + k * .22f}, {.42f, 3.35f, .26f}, 0x364256);
  }
  box(bm, {-1.15f, -1.55f, 1.65f}, {.82f, .10f, .92f}, 0xffcc64, 1); // warm glowing kitchen window!
  if (grandmaAtWindow) {
   box(bm, {-1.15f, -1.60f, 1.55f}, {.34f, .12f, .34f}, 0xf6c49a); // Grandma smiling in window!
   box(bm, {-1.15f, -1.60f, 1.76f}, {.38f, .12f, .12f}, 0xeaeef6);
  }
  vendingMachine({0.65f, 2.75f, 0.08f}, slotGlow, bottleInSlot);
  for (float hx : {-4.4f, 5.2f}) {
   M hm = at(hx, 4.95f, 0.08f);
   box(hm, {0, 0, 1.75f}, {3.6f, 3.0f, 3.5f}, 0x6e6a74);
   for (int k = 0; k < 6; k++) for (int s : {-1, 1}) box(hm, {s * (1.85f - .26f * k), 0, 3.50f + k * .22f}, {.40f, 3.3f, .26f}, 0x3a4258);
   for (float wx : {-.95f, .95f}) box(hm, {wx, -1.56f, 1.75f}, {.62f, .08f, .78f}, 0xffbe58, 1);
  }
 }

 // === SETTING 2: SECRET COZY GRANDMA KITCHEN BEHIND THE VENDING MACHINE ===
 void grandmaKitchen(float slideU) {
  M I; mat = 1;
  box(I, {0, 0, -.05f}, {7.0f, 7.0f, .10f}, 0x6c462c);
  box(I, {0, 0, 3.35f}, {7.0f, 7.0f, .18f}, 0x503220); // SOLID ceiling!
  box(I, {0, 2.85f, 1.65f}, {7.0f, .22f, 3.40f}, 0x86644a);
  for (int sx : {-1, 1}) box(I, {sx * 2.85f, 0, 1.65f}, {.22f, 7.0f, 3.40f}, 0x76543c);
  // Warm wooden kitchen counter & simmering silver milk pot on stove (right)!
  box(I, {1.15f, 1.65f, .44f}, {1.65f, .92f, .88f}, 0x7c5032);
  mat = 0;
  box(I, {1.25f, 1.55f, 1.05f}, {.52f, .52f, .36f}, 0xc8d0d8); // simmering milk pot!
  box(I, {1.25f, 1.55f, 1.24f}, {.42f, .42f, .05f}, 0xfffcf2, 1); // glowing hot milk!
  for (int k = 0; k < 4; k++) {
   float ph = fmodf(t * 0.65f + k * 0.25f, 1.f);
   box(I, {1.25f + .06f * sinf(t * 3 + k), 1.55f, 1.32f + ph * .55f}, {.09f, .09f, .09f}, 0xf2f6fc, 1);
  }
  // SECRET OPEN WOODEN HATCH + SMOOTH WOODEN MILK CHUTE into back of teal vending machine (left)!
  mat = 1;
  box(I, {-1.25f, 1.65f, .88f}, {1.10f, .96f, 1.76f}, 0x367c7c); // back shell of teal vending machine!
  box(I, {-1.25f, 1.15f, .88f}, {.72f, .12f, .78f}, 0x22262e); // open back hatch!
  M chute = at(-0.45f, 1.35f, 0.85f) * ry(-0.34f);
  box(chute, {0, 0, 0}, {1.35f, .36f, .06f}, 0x9c6a3e); // smooth wooden milk chute!
  box(chute, {0, .18f, .06f}, {1.35f, .05f, .14f}, 0x7c502c);
  box(chute, {0, -.18f, .06f}, {1.35f, .05f, .14f}, 0x7c502c);
  // Sliding warm milk bottle gliding smoothly down the wooden chute!
  V botP = mix(V(0.10f, 1.35f, 1.08f), V(-0.95f, 1.35f, 0.68f), slideU);
  milkBottle(botP, 1.10f, true);
  // Warm golden ceiling lamp!
  mat = 0;
  box(I, {0, 1.35f, 2.68f}, {.48f, .48f, .26f}, 0xffe48c, 1);
  lightB = V(0.f, 1.35f, 2.15f); strB = 1.72f;
 }

 // === SIGNATURE GOC PHO KY LA NARRATOR BOY ===
 void boy(M m, float pose, float feeling, float walk, float lookYaw, bool holdLantern, bool holdMilk = false, bool pressBtn = false) {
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
   bool isR = (holdMilk || pressBtn) && (s == 1);
   float a = isR ? (pressBtn ? -1.42f : -1.05f) : (isL ? -0.36f : (walk >= 0 ? .55f * cosf(cycle) * s : -.18f));
   M upper = side * ry(a) * rx(.14f * s);
   B(upper, 0, 0, -.085f, .128f, .128f, .215f, hdA);
   M fore = upper * at(0, 0, -.17f) * ry(isR ? -0.35f : (isL ? -0.40f : -.22f));
   B(fore, 0, 0, -.075f, .122f, .126f, .155f, hdA);
   B(fore, 0, 0, -.148f, .130f, .132f, .036f, hdDk);
   B(fore, 0, 0, -.200f, .098f, .102f, .095f, 0xf8b684);
   if (isL) lanternProp(fore({.04f, 0, -.23f}), atan2f(m.x.y, m.x.x), 0.90f);
   if (holdMilk && s == 1) milkBottle(fore({.05f, 0, -.22f}), 0.92f, true);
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

 // === CHARACTER 2: KINDLY SILVER-HAIRED GRANDMA IN COZY ROSE KNIT SHAWL ===
 void milkGrandma(M m, bool wave) {
  mat = 2;
  M h = m * at(0, 0, .68f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  B(h, 0, 0, -.26f, .34f, .46f, .54f, 0x4e4456);
  B(h, 0, 0, .24f, .32f, .46f, .48f, 0xc8646e); // warm rose-wool grandma shawl!
  B(h, .14f, 0, .10f, .04f, .36f, .60f, 0xf6eedc); // clean kitchen apron!
  for (int s : {-1, 1}) {
   float a = (wave && s == 1) ? (-2.15f + 0.35f * sinf(t * 7.f)) : -0.45f;
   M arm = h * at(0, s * .26f, .36f) * ry(a);
   B(arm, 0, 0, -.15f, .13f, .13f, .30f, 0xc8646e);
   B(arm, 0, 0, -.32f, .10f, .10f, .10f, 0xf8c49a);
  }
  M face = h * at(.02f, 0, .68f);
  B(face, 0, 0, 0, .38f, .40f, .38f, 0xf8c49a);
  B(face, .206f, 0, -.11f, .02f, .12f, .025f, 0xb2444c);
  for (int s : {-1, 1}) {
   float y = s * .096f;
   B(face, .204f, y, 0, .016f, .080f, .078f, 0xfff8f2);
   B(face, .212f, y, 0, .020f, .052f, .064f, 0x281e22);
   B(face, .222f, y, -.004f, .014f, .100f, .016f, 0xd4a43c); // brass grandma glasses!
   B(face, .198f, s * .14f, -.06f, .018f, .07f, .03f, 0xf89688);
  }
  mat = 3;
  B(face, -.04f, 0, .18f, .42f, .46f, .14f, 0xe8ecf4); // silver hair & neat bun!
  B(face, -.16f, 0, .02f, .14f, .44f, .30f, 0xe0e6f0);
  B(face, -.16f, 0, .24f, .22f, .22f, .20f, 0xf0f4fa);
  mat = 0;
 }

 // === 10-BEAT MASTER STORYBOARD FOR EP016 (0.00s -> 62.458s, 1499 frames) ===
 void scene() {
  gen.seed(20276);

  if (t < 6.31f) {
   // BEAT 1 (0.00..6.31s): Chilly dusk corner — retro teal vending machine with dangling unplugged power cord & dark screens!
   float u = sm(0.f, 6.31f, t);
   sceneMode = 1;
   vendingStreet(false, false, false);
   view(mix(V(-1.35f, -0.65f, 1.65f), V(0.35f, 0.35f, 1.38f), u),
        V(0.75f, 2.75f, 1.15f), 0.78f, 0.48f);

  } else if (t < 12.32f) {
   // BEAT 2 (6.31..12.32s): Mystery — bottom pickup slot glows warm gold & a steaming white bottle of hot milk appears!
   float u = sm(6.31f, 12.32f, t);
   sceneMode = 1;
   vendingStreet(true, true, false);
   view(mix(V(1.65f, 0.45f, 1.05f), V(0.45f, 0.95f, 0.88f), u),
        V(0.55f, 2.35f, 0.62f), 0.84f, 0.44f);

  } else if (t < 18.41f) {
   // BEAT 3 (12.32..18.41s): Boy shivering walks up with his brass lantern & presses the bright red round button!
   float u = sm(12.32f, 18.41f, t);
   sceneMode = 1;
   vendingStreet(false, false, false);
   float bx = mixf(-1.65f, 0.25f, sm(12.32f, 16.0f, t));
   boy(at(bx, 1.68f, 0.08f) * rz(1.15f), 0.06f, -0.20f, t < 16.0f ? t * 1.4f : -1.f, 0.f, true, false, t >= 16.0f);
   view(mix(V(-1.35f, -0.45f, 1.45f), V(-0.45f, 0.15f, 1.35f), u),
        V(0.45f, 2.25f, 1.05f), 0.78f, 0.46f);

  } else if (t < 23.84f) {
   // BEAT 4 (18.41..23.84s): CLUNK! Steaming bottle of warm milk rolls into the glowing slot; Boy picks it up amazed!
   float u = sm(18.41f, 23.84f, t);
   bool picked = (t >= 21.4f);
   sceneMode = 1;
   vendingStreet(true, !picked, false);
   boy(at(-0.35f, 1.65f, 0.08f) * rz(-0.75f), 0.04f, 0.85f, -1.f, 0.15f, true, picked, false);
   view(mix(V(-0.75f, 0.05f, 1.25f), V(0.15f, -0.15f, 1.22f), u),
        V(0.25f, 2.15f, 0.92f), 0.80f, 0.46f);

  } else if (t < 29.43f) {
   // BEAT 5 (23.84..29.43s): Curious Boy holds lantern high & peeks around the side of the vending machine past the unplugged cord!
   float u = sm(23.84f, 29.43f, t);
   sceneMode = 1;
   vendingStreet(true, false, false);
   boy(at(mixf(0.15f, 1.55f, u), mixf(1.55f, 2.45f, u), 0.08f) * rz(1.95f), 0.08f, 0.10f, t * 1.1f, 0.20f, true, true, false);
   view(mix(V(2.35f, 0.35f, 1.38f), V(2.75f, 1.45f, 1.32f), u),
        V(0.95f, 2.75f, 0.95f), 0.80f, 0.46f);

  } else if (t < 35.64f) {
   // BEAT 6 (29.43..35.64s): PLOT TWIST REVEAL! Inside the secret cozy kitchen directly behind the vending machine stands smiling silver-haired Grandma!
   float u = sm(29.43f, 35.64f, t);
   sceneMode = 2;
   grandmaKitchen(0.10f);
   milkGrandma(at(0.32f, 1.85f, 0.05f) * rz(-1.65f), true);
   boy(at(-0.45f, 0.55f, 0.05f) * rz(0.85f), 0.02f, 0.95f, -1.f, 0.f, false, true, false);
   view(mix(V(-0.85f, -0.95f, 1.48f), V(0.15f, -0.75f, 1.44f), u),
        V(0.05f, 1.55f, 1.15f), 0.78f, 0.46f);

  } else if (t < 41.72f) {
   // BEAT 7 (35.64..41.72s): Close-up on steaming milk pot & smooth wooden chute sliding a hot milk bottle right into the vending machine!
   float u = sm(35.64f, 41.72f, t);
   sceneMode = 2;
   grandmaKitchen(u);
   milkGrandma(at(0.45f, 1.95f, 0.05f) * rz(-1.85f), true);
   view(mix(V(0.65f, -0.15f, 1.42f), V(-0.35f, -0.05f, 1.35f), u),
        V(-0.25f, 1.45f, 1.02f), 0.84f, 0.42f);

  } else if (t < 48.17f) {
   // BEAT 8 (41.72..48.17s): Heartwarming kitchen conversation — Grandma smiling beside steaming stove explaining why she never lets folks go cold!
   float u = sm(41.72f, 48.17f, t);
   sceneMode = 2;
   grandmaKitchen(0.95f);
   milkGrandma(at(0.45f, 1.88f, 0.05f) * rz(-1.95f), false);
   boy(at(-0.55f, 0.85f, 0.05f) * rz(0.55f), 0.02f, 1.0f, -1.f, 0.f, false, true, false);
   view(mix(V(-1.05f, -0.65f, 1.48f), V(0.25f, -0.55f, 1.42f), u),
        V(0.05f, 1.55f, 1.15f), 0.76f, 0.44f);

  } else if (t < 54.19f) {
   // BEAT 9 (48.17..54.19s): COVER-MATCHED JOY! Boy smiling brightly outside holding steaming milk bottle & lantern as Grandma waves from window!
   float u = sm(48.17f, 54.19f, t);
   sceneMode = 2;
   vendingStreet(true, true, true);
   boy(at(-0.55f, 1.45f, 0.08f) * rz(-1.15f), 0.02f, 1.0f, -1.f, -0.15f, true, true, false);
   view(mix(V(-0.95f, -0.45f, 1.38f), V(-0.15f, -0.35f, 1.34f), u),
        V(0.05f, 2.25f, 1.15f), 0.78f, 0.46f);

  } else {
   // BEAT 10 (54.19..62.458s): Healing pull-back over the warm glowing vending machine corner & starry cobblestone lane!
   float u = sm(54.19f, 62.458f, t);
   sceneMode = 2;
   vendingStreet(true, true, true);
   boy(at(mixf(-0.55f, -1.65f, u), 1.35f, 0.08f) * rz(-1.25f), 0.02f, 1.0f, t * 1.1f, -0.10f, true, true, false);
   view(mix(V(-0.15f, -0.75f, 1.48f), V(-1.65f, -2.55f, 2.05f), u),
        mix(V(0.15f, 2.25f, 1.25f), V(0.25f, 2.65f, 1.45f), u), 0.72f, 0.54f);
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
 P.render(w, h, c > 2 ? atof(v[2]) : 31.0f);
 for (int i = 0; i < w * h; i++) {
  img[i * 3] = clamp(int(P.out[i].x), 0, 255);
  img[i * 3 + 1] = clamp(int(P.out[i].y), 0, 255);
  img[i * 3 + 2] = clamp(int(P.out[i].z), 0, 255);
 }
 printf("P6\n%d %d\n255\n", w, h);
 fwrite(img.data(), 1, w * h * 3, stdout);
}
