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

 int sceneMode = 1; // 1 = freezing snowy blue night, 2 = cozy warm amber night reveal
 V lightA = {0, 0, -50.f}; float strA = 0.f;
 V lightB = {0, 0, -50.f}; float strB = 0.f;

 mt19937 gen{20270};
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
   ? mix(V(82, 94, 138), V(18, 28, 66), sat(r.z * 2.2f))
   : mix(V(52, 74, 118), V(12, 22, 56), sat(r.z * 2.3f));
  if (r.z > .08f) {
   float st = tile(r.x * 46.f / max(.1f, r.z), r.y * 46.f / max(.1f, r.z));
   if (st > 0.966f) base = base + V(134, 152, 192) * ((st - 0.966f) * 20.f);
  }
  return base;
 }

 V lit(const Face& f, V p, V r, float z, float ao = 1) {
  float a = f.n.dot(sun);
  float b = a > 0 ? a * shadow(p, a) : 0;
  float top = f.n.z, side = f.n.x;
  V amb = V(.76f, .82f, .96f) + V(.10f, .11f, .13f) * top + V(.05f, .04f, .04f) * side;
  V c = f.c * (amb * ao + V(.30f, .29f, .30f) * b);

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
   if (f.mat == 0) amp = .044f * tile(gx * 18, gy * 18) + .022f * tile(gx * 9, gy * 9);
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
   c = c + V(130, 82, 26) * (fall * ndl * lstr);
  };
  addPt(lightA, strA, 3.0f);
  addPt(lightB, strB, 4.4f);

  if (sceneMode == 1) {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 1.00f : 0.78f;
   c = c * V(.66f, .78f, .98f) * chBoost + V(8, 14, 28);
  } else {
   float chBoost = (f.mat >= 2 && f.mat <= 3) ? 1.08f : 0.88f;
   c = c * V(.88f, .86f, .92f) * chBoost + V(12, 12, 18);
  }

  float fogRate = (sceneMode == 1) ? 0.028f : 0.018f;
  float haze = 1.f - expf(-max(0.f, z - 3.6f) * fogRate);
  V fogCol = (sceneMode == 2) ? V(78, 86, 122) : V(60, 80, 124);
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

 // === GENTLE FALLING SNOWFLAKES ===
 void snowFlakes() {
  M I;
  for (int k = 0; k < 88; k++) {
   float sx = tile(k * 3.1f, 1.7f) * 4.8f + 0.25f * sinf(t * 1.1f + k);
   float sy = -0.2f + (tile(k * 4.3f, 2.9f) + 1.f) * 3.2f;
   float sz = 4.5f - fmodf(t * 0.85f + k * 0.37f, 4.5f);
   box(I, {sx, sy, sz}, {.042f, .042f, .042f}, 0xeef6ff, 2);
  }
 }

 // === HERO PROP: WARM BARE WOODEN BENCH + GLOWING COPPER STEAM COIL PIPE + RISING STEAM ===
 void warmBenchAndPipe(V p, bool strongPipeGlow) {
  M bm = at(p.x, p.y, p.z);
  int woodA = 0x865634, woodB = 0x9a663e, iron = 0x222632;
  int copA = 0xd67e3c, copB = 0xee9a52;
  mat = 0;
  // Melted bare warm cobblestone rectangle underneath bench (standing out starkly against white snow!)
  box(bm, {0, -.05f, -.03f}, {2.45f, 1.35f, .09f}, 0x5c4c44);
  for (int s : {-1, 1}) {
   float sx = s * 0.84f;
   box(bm, {sx, -.26f, .24f}, {.08f, .08f, .48f}, iron);
   box(bm, {sx, .26f, .46f}, {.08f, .08f, .92f}, iron);
   box(bm, {sx, 0.f, .45f}, {.08f, .60f, .08f}, iron);
   box(bm, {sx, -.02f, .68f}, {.09f, .52f, .07f}, iron);
   box(bm, {sx, -.26f, .56f}, {.07f, .07f, .24f}, iron);
  }
  mat = 1;
  // Bare, dry, warmly glowing wooden bench slats!
  for (int k = 0; k < 4; k++)
   box(bm, {0, -.24f + k * .155f, .48f}, {1.88f, .12f, .055f}, (k % 2 ? woodA : woodB));
  for (int k = 0; k < 3; k++)
   box(bm, {0, .27f + k * .025f, .66f + k * .16f}, {1.88f, .05f, .115f}, (k % 2 ? woodB : woodA));
  mat = 0;

  // === GLEAMING S-COILED COPPER STEAM PIPE RIGHT UNDER THE BENCH SLATS (z = 0.36)! ===
  int pf = strongPipeGlow ? 1 : 0;
  box(bm, {0.f, -.16f, .35f}, {1.48f, .085f, .085f}, strongPipeGlow ? 0xffa652 : copA, pf);
  box(bm, {0.f, .04f, .35f}, {1.48f, .085f, .085f}, strongPipeGlow ? 0xffb25e : copB, pf);
  box(bm, {0.f, .22f, .35f}, {1.48f, .085f, .085f}, strongPipeGlow ? 0xffa652 : copA, pf);
  box(bm, {.72f, -.06f, .35f}, {.10f, .26f, .10f}, copB, pf); // copper U-bend right
  box(bm, {-.72f, .13f, .35f}, {.10f, .24f, .10f}, copB, pf); // copper U-bend left
  // Brass pipe clamps + glowing warm orange steam vents under seat!
  for (float cx : {-.42f, 0.f, .42f}) box(bm, {cx, 0.f, .35f}, {.07f, .50f, .04f}, 0xffcc58, 1);

  // Supply copper pipe snaking from back of bench (y = 2.27) through the fence (y = 3.25) straight into Laundromat wall (y = 4.45)!
  beam(M(), p + V(.52f, .24f, .35f), p + V(.52f, .24f, .16f), .095f, .095f, copA, pf);
  beam(M(), p + V(.52f, .24f, .16f), V(.52f, 4.48f, .24f), .105f, .105f, strongPipeGlow ? 0xffa24c : copB, pf);
  // Warm melted snow groove right along the copper supply pipe!
  box(M(), {.52f, 3.30f, .03f}, {.38f, 2.35f, .04f}, 0x524640);

  // Gentle curling voxel steam puffs rising off the warm wooden bench!
  for (int k = 0; k < 12; k++) {
   float ph = fmodf(t * 0.42f + k * 0.083f, 1.f);
   float sx = -0.68f + (k % 5) * 0.34f + 0.12f * sinf(t * 2.1f + k);
   float sy = p.y - 0.12f + (k % 3) * 0.14f;
   float sz = p.z + 0.56f + ph * 0.95f;
   float ssz = mixf(0.11f, 0.03f, ph);
   box(M(), {sx, sy, sz}, {ssz, ssz, ssz}, 0xfff0d4, 1);
  }
  lightB = p + V(0, -.05f, 0.72f); strB = 1.25f;
 }

 void streetLamp(float x, float y, float h) {
  M I; mat = 0;
  box(I, {x, y, h * .5f}, {.095f, .095f, h}, 0x222634);
  box(I, {x, y, .18f}, {.22f, .22f, .36f}, 0x1b1e2c);
  box(I, {x, y, h}, {.24f, .24f, .07f}, 0x1f2330);
  box(I, {x, y, h + .17f}, {.19f, .19f, .27f}, 0xffcf6e, 1);
  for (int i : {-1, 1}) for (int j : {-1, 1}) box(I, {x + i * .10f, y + j * .10f, h + .17f}, {.024f, .024f, .28f}, 0x1f2330);
  box(I, {x, y, h + .34f}, {.32f, .32f, .075f}, 0x252938);
  box(I, {x, y, h + .39f}, {.28f, .28f, .045f}, 0xeef5ff); // snow cap on lamp!
 }

 void snowPine(float x, float y, float sc) {
  M pm = at(x, y, 0.06f);
  mat = 1; box(pm, {0, 0, .55f * sc}, {.26f * sc, .26f * sc, 1.1f * sc}, 0x4e3222);
  mat = 0;
  for (int k = 0; k < 4; k++) {
   float w = (1.55f - k * .32f) * sc;
   float z = (1.15f + k * .56f) * sc;
   box(pm, {0, 0, z}, {w, w, .48f * sc}, (k % 2 ? 0x1e4c36 : 0x265c42));
   box(pm, {0, 0, z + .24f * sc}, {w * .92f, w * .92f, .12f * sc}, 0xe8f2fc); // snowy boughs!
  }
 }

 // === SETTING: SNOWY WINTER PARK + WOODEN FENCE + OLD BRICK LAUNDROMAT BEHIND IT! ===
 void snowyParkAndLaundromat(bool windowOpenInterior) {
  M I; mat = 0;
  // Snow-blanketed ground (-10°C winter park!)
  for (int i = -12; i <= 12; i++) for (int j = -4; j <= 5; j++) {
   int c = pick({0xd8e6f6, 0xe2eefc, 0xcfdff0});
   box(I, {i * 0.72f, j * 0.65f, -.045f}, {0.70f, 0.63f, 0.09f}, c);
  }
  for (int lx : {-5, 5, -10, 10}) streetLamp(float(lx), 2.85f, 1.92f);
  snowPine(-3.65f, 2.75f, 1.15f);
  snowPine(3.65f, 2.75f, 1.10f);
  snowPine(-4.8f, 0.6f, 0.95f);
  snowPine(4.8f, 0.6f, 0.95f);

  // Charming wooden park fence (y = 3.25) with snow caps on top rail & clean gap for copper pipe at x = 0.52!
  mat = 1;
  for (int i = -10; i <= 10; i++) {
   float fx = i * 0.56f;
   box(I, {fx, 3.25f, .52f}, {.10f, .08f, 1.04f}, 0x6c4830);
  }
  box(I, {0, 3.25f, .86f}, {11.6f, .07f, .10f}, 0x5c3c26);
  box(I, {0, 3.25f, .38f}, {11.6f, .07f, .10f}, 0x5c3c26);
  mat = 0;
  box(I, {0, 3.25f, .96f}, {11.6f, .10f, .07f}, 0xeef6ff); // snow ridge along fence top!

  // === OLD BRICK LAUNDROMAT BUILDING RIGHT BEHIND THE PARK FENCE (y = 4.45..7.45) ===
  M lm = at(0.f, 5.95f, 0.08f);
  int brick = 0x7c483e, brickB = 0x6a3c34;
  // Front wall with open glowing basement/laundry window cutout if windowOpenInterior!
  if (windowOpenInterior) {
   box(lm, {-1.65f, -1.45f, 1.85f}, {1.60f, .24f, 3.70f}, brick);
   box(lm, {1.65f, -1.45f, 1.85f}, {1.60f, .24f, 3.70f}, brick);
   box(lm, {0.f, -1.45f, 2.85f}, {1.75f, .24f, 1.70f}, brick);
   box(lm, {0.f, -1.45f, .35f}, {1.75f, .24f, .70f}, brickB);
   // Solid warm indoor laundromat room behind the window (ZERO sky leaks!)
   mat = 1;
   box(lm, {0.f, -.25f, .04f}, {4.4f, 2.5f, .10f}, 0x6e4a30); // warm floor
   box(lm, {0.f, -.25f, 2.85f}, {4.4f, 2.5f, .15f}, 0x5c3a24); // SOLID ceiling!
   box(lm, {0.f, .95f, 1.45f}, {4.4f, .20f, 2.90f}, 0x8a5e3e); // back wall
   for (int sx : {-1, 1}) box(lm, {sx * 2.15f, -.25f, 1.45f}, {.20f, 2.5f, 2.90f}, 0x785036);
   // Giant vintage gleaming copper steam dryer drum inside!
   mat = 0;
   box(lm, {-1.15f, .25f, 1.05f}, {.95f, .85f, 1.15f}, 0xb8763c);
   box(lm, {-1.15f, -.20f, 1.12f}, {.62f, .08f, .62f}, 0xffcc68, 1); // warm glowing dryer glass!
   // Warm interior ceiling lamp
   box(lm, {0.f, -.15f, 2.45f}, {.42f, .42f, .22f}, 0xffe492, 1);
   // Window sill & warm wooden frame
   box(lm, {0.f, -1.55f, .70f}, {1.88f, .22f, .10f}, 0x4e3222);
   box(lm, {0.f, -1.52f, 2.02f}, {1.88f, .18f, .10f}, 0x4e3222);
   for (int sx : {-1, 1}) box(lm, {sx * .88f, -1.52f, 1.36f}, {.10f, .18f, 1.36f}, 0x4e3222);
  } else {
   box(lm, {0, 0, 1.85f}, {4.9f, 3.0f, 3.7f}, brick);
   // Warm glowing laundry shop window!
   box(lm, {0.f, -1.56f, 1.36f}, {1.88f, .14f, 1.36f}, 0x4a3022);
   box(lm, {0.f, -1.62f, 1.36f}, {1.62f, .06f, 1.12f}, 0xffcb64, 1);
   // Pipe exhaust collar on brick wall where copper pipe exits!
   box(lm, {.52f, -1.52f, .24f}, {.28f, .16f, .28f}, 0x3a322e);
  }
  // Steep snow-covered gabled roof + warm puffing brick chimney!
  for (int k = 0; k < 7; k++) {
   box(lm, {0, 0, 3.70f + k * .22f}, {5.0f - k * .62f, 3.1f, .23f}, brickB);
   for (int s : {-1, 1}) box(lm, {s * (2.52f - .32f * k), 0, 3.68f + k * .22f}, {.42f, 3.35f, .26f}, 0xe6f0fa);
  }
  // Flanking snowy town houses far left/right
  for (float hx : {-5.2f, 5.2f}) {
   M hm = at(hx, 6.1f, 0.08f);
   box(hm, {0, 0, 1.75f}, {3.6f, 3.0f, 3.5f}, 0x7a7680);
   for (int k = 0; k < 6; k++)
    for (int s : {-1, 1}) box(hm, {s * (1.85f - .26f * k), 0, 3.50f + k * .22f}, {.42f, 3.3f, .26f}, 0xe6f0fa);
   for (float wx : {-.95f, .95f}) box(hm, {wx, -1.56f, 1.65f}, {.62f, .08f, .78f}, 0xffc25c, 1);
  }
 }

 // === STEAMING HOT TEA MUG PROP ===
 void teaMug(M m) {
  mat = 0;
  box(m, {0, 0, 0}, {.12f, .12f, .15f}, 0xc83a36);
  box(m, {0, 0, .065f}, {.09f, .09f, .03f}, 0xffcf70, 1);
  float ph = fmodf(t * 0.7f, 1.f);
  box(m, {0, 0, .14f + ph * .18f}, {.05f, .05f, .05f}, 0xfff6e4, 1);
 }

 // === CHARACTER 1: SIGNATURE MICRO-VOXEL BOY (Stand, walk, sit, crouch/peek under bench, hold mug!) ===
 void boy(M m, float pose, float feeling, float walk, float lookYaw, bool holdLantern, bool sit = false, bool crouch = false, bool holdMug = false) {
  mat = 2;
  float cycle = walk * tau, bob = (walk < 0 || sit || crouch) ? 0.f : .024f * abs(cosf(cycle));
  M h = m * at(0, 0, crouch ? 0.28f : (sit ? 0.44f : (.58f + bob)));
  M torso = h * ry(crouch ? 0.62f : pose * .38f);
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
   bool isMug = holdMug && (s == 1);
   float a = isMug ? -0.95f : (isL ? (crouch ? -0.85f : -0.36f) : (walk >= 0 ? .55f * cosf(cycle) * s : -.18f));
   M upper = side * ry(a) * rx(.14f * s);
   B(upper, 0, 0, -.085f, .128f, .128f, .215f, hdA);
   M fore = upper * at(0, 0, -.17f) * ry(isMug ? -0.55f : (isL ? -0.40f : -.22f));
   B(fore, 0, 0, -.075f, .122f, .126f, .155f, hdA);
   B(fore, 0, 0, -.148f, .130f, .132f, .036f, hdDk);
   B(fore, 0, 0, -.200f, .098f, .102f, .095f, 0xf8b684);
   if (isL) lanternProp(fore({.04f, 0, -.23f}), atan2f(m.x.y, m.x.x), 0.95f);
   if (isMug) teaMug(fore * at(.06f, 0, -.23f) * ry(1.35f));

   if (sit || crouch) {
    V knee(crouch ? .22f : .28f, s * .10f, crouch ? -.08f : .01f);
    V ankle(crouch ? -.04f : .30f, s * .10f, crouch ? -.24f : -.32f);
    beam(h, {0, s * .10f, 0}, knee, .142f, .142f, 0x283854);
    beam(h, knee, ankle, .118f, .118f, 0x23314a);
    M foot = h * at(ankle.x, s * .10f, ankle.z - .05f);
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
  M face = torso * at(.015f, 0, .685f) * ry((crouch ? -0.35f : pose * .42f) + .018f * sinf(t * 2.8f)) * rz(lookYaw + .022f * sinf(t * 2.3f));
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

 // === CHARACTER 2: KINDLY SILVER-HAIRED LAUNDROMAT GRANDPA ===
 void laundryGrandpa(M m, bool sit, bool wave, bool holdTea) {
  mat = 2;
  M h = m * at(0, 0, sit ? 0.48f : 0.76f);
  M torso = h * ry(0.05f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  int swA = 0x823238, swB = 0x983e46, apron = 0xe8e2d4;
  B(h, 0, 0, 0, .28f, .40f, .18f, 0x303846);
  B(torso, 0, 0, .26f, .30f, .44f, .48f, swA);
  B(torso, .02f, 0, .26f, .31f, .40f, .42f, swB);
  B(torso, .155f, 0, .18f, .04f, .32f, .42f, apron); // clean crisp laundromat cloth apron!
  for (int s : {-1, 1}) {
   bool isW = wave && (s == 1);
   bool isT = holdTea && (s == -1);
   float a = isW ? (-2.35f + 0.25f * sinf(t * 7.f)) : (isT ? -0.95f : -.22f);
   M arm = torso * at(0, s * .27f, .42f) * ry(a);
   B(arm, 0, 0, -.16f, .14f, .14f, .34f, swB);
   B(arm, 0, 0, -.36f, .105f, .105f, .105f, 0xf2b890);
   if (isT) teaMug(arm * at(.06f, 0, -.40f) * ry(1.1f));
   if (sit) {
    V knee(.30f, s * .12f, 0.f), ankle(.32f, s * .12f, -.38f);
    beam(h, {0, s * .12f, 0}, knee, .16f, .16f, 0x303846);
    beam(h, knee, ankle, .14f, .14f, 0x28303c);
    B(h * at(.32f, s * .12f, -.44f), .03f, 0, .06f, .24f, .14f, .10f, 0x2c2220);
   } else {
    beam(h, {0, s * .12f, 0}, {0, s * .12f, -.66f}, .16f, .16f, 0x303846);
    B(m * at(0, s * .12f, 0), .03f, 0, .06f, .24f, .14f, .10f, 0x2c2220);
   }
  }
  M face = torso * at(.02f, 0, .74f);
  B(face, 0, 0, 0, .40f, .42f, .40f, 0xf4bc92);
  for (int s : {-1, 1}) {
   float y = s * .10f;
   B(face, .212f, s * .142f, -.075f, .018f, .072f, .032f, 0xf69882);
   B(face, .214f, y, -.008f, .016f, .080f, .080f, 0xfff8f2);
   B(face, .222f, y, -.010f, .020f, .052f, .070f, 0x2a1e1e);
   B(face, .232f, y - .012f, .008f, .011f, .022f, .022f, 0xffffff);
   B(face, .220f, y, .064f, .026f, .084f, .024f, 0xe8ecf4);
   B(face, .236f, y, -.008f, .014f, .105f, .015f, 0xc89a3c); // round gold spectacles
   B(face, .236f, y, -.054f, .014f, .105f, .015f, 0xc89a3c);
  }
  mat = 3;
  B(face, .216f, 0, -.092f, .034f, .18f, .036f, 0xe8ecf4);
  B(face, .18f, 0, -.20f, .12f, .28f, .12f, 0xdce0ea);
  B(face, -.04f, 0, .20f, .44f, .48f, .14f, 0xe4e8f0); // fluffy silver hair!
  B(face, -.16f, 0, .02f, .15f, .44f, .28f, 0xdce0ea);
  mat = 2;
  B(face, .222f, 0, -.134f, .020f, .082f, .020f, 0xa24046);
  mat = 0;
 }

 // === CHARACTER 3: NIGHT WORKER WARMING HANDS ON BENCH (Beat 8) ===
 void nightWorker(M m) {
  mat = 2;
  M h = m * at(0, 0, 0.48f);
  M torso = h * ry(0.14f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  B(h, 0, 0, 0, .28f, .40f, .18f, 0x262e3c);
  B(torso, 0, 0, .26f, .30f, .44f, .48f, 0x2e425c); // warm dark winter parka
  B(torso, .02f, 0, .48f, .28f, .36f, .10f, 0x427c5e); // green wool scarf
  for (int s : {-1, 1}) {
   M arm = torso * at(0, s * .27f, .40f) * ry(-0.78f) * rx(-s * 0.25f);
   B(arm, 0, 0, -.16f, .14f, .14f, .34f, 0x2e425c);
   B(arm, 0, 0, -.36f, .105f, .105f, .105f, 0x7c4832); // warm mittens
   V knee(.30f, s * .12f, 0.f), ankle(.32f, s * .12f, -.38f);
   beam(h, {0, s * .12f, 0}, knee, .16f, .16f, 0x262e3c);
   beam(h, knee, ankle, .14f, .14f, 0x1e2634);
   B(h * at(.32f, s * .12f, -.44f), .03f, 0, .06f, .24f, .14f, .10f, 0x241e1c);
  }
  M face = torso * at(.02f, 0, .74f);
  B(face, 0, 0, 0, .39f, .41f, .39f, 0xf2ba90);
  for (int s : {-1, 1}) {
   float y = s * .10f;
   B(face, .212f, y, -.008f, .016f, .078f, .078f, 0xfff8f2);
   B(face, .220f, y, -.010f, .020f, .052f, .068f, 0x261a1a);
  }
  B(face, .216f, 0, -.126f, .018f, .074f, .018f, 0x983e44);
  B(face, 0, 0, .20f, .44f, .46f, .16f, 0x385678); // knit winter beanie
  B(face, 0, 0, .30f, .14f, .14f, .12f, 0xe8eef6); // beanie pom-pom
  mat = 0;
 }

 // === 10-BEAT MASTER STORYBOARD FOR EP010 (0.00s -> 60.833s, 1460 frames) ===
 void scene() {
  gen.seed(20270);
  const V benchPos(0.0f, 2.05f, 0.08f);

  if (t < 7.45f) {
   // BEAT 1 (0.00..7.45s) — Hook: Snowy -10°C park, bare dry steaming wooden bench glowing warmly!
   float u = sm(0.f, 7.45f, t);
   sceneMode = 1;
   snowyParkAndLaundromat(false);
   warmBenchAndPipe(benchPos, false);
   snowFlakes();
   view(mix(V(-1.85f, -1.45f, 1.56f), V(-0.92f, -0.45f, 1.38f), u),
        V(0.0f, 2.05f, 0.92f), 0.74f, 0.50f);

  } else if (t < 12.88f) {
   // BEAT 2 (7.45..12.88s) — Rumor of a fire spirit hidden underneath! Glowing steam rises in freezing snow!
   float u = sm(7.45f, 12.88f, t);
   sceneMode = 1;
   snowyParkAndLaundromat(false);
   warmBenchAndPipe(benchPos, false);
   snowFlakes();
   view(mix(V(1.75f, -0.85f, 1.48f), V(1.05f, -0.15f, 1.24f), u),
        V(0.0f, 2.05f, 0.76f), 0.78f, 0.46f);

  } else if (t < 18.30f) {
   // BEAT 3 (12.88..18.30s) — Shivering Boy walks into snowy park with lantern & sits down on the bench!
   float u = sm(12.88f, 18.30f, t);
   bool seated = t >= 15.6f;
   float walkU = sm(13.0f, 15.5f, t);
   sceneMode = 1;
   snowyParkAndLaundromat(false);
   warmBenchAndPipe(benchPos, false);
   snowFlakes();
   if (!seated) {
    boy(at(mixf(-2.35f, -0.25f, walkU), mixf(0.95f, 1.48f, walkU), 0.08f) * rz(-0.22f),
        0.16f, -0.55f, t * 2.2f, 0.15f, true, false, false, false);
   } else {
    boy(at(-0.18f, 1.98f, 0.10f) * rz(-1.57f), 0.06f, -0.15f, -1.f, 0.f, true, true, false, false);
   }
   view(mix(V(-1.75f, -0.85f, 1.48f), V(-0.95f, -0.25f, 1.32f), u),
        V(-0.12f, 1.98f, 1.02f), 0.76f, 0.48f);

  } else if (t < 23.54f) {
   // BEAT 4 (18.30..23.54s) — Instant cozy warmth! Boy relaxes & smiles happily in golden steam!
   float u = sm(18.30f, 23.54f, t);
   sceneMode = 2;
   snowyParkAndLaundromat(false);
   warmBenchAndPipe(benchPos, false);
   snowFlakes();
   boy(at(-0.18f, 1.98f, 0.10f) * rz(-1.57f), -0.06f, 0.85f, -1.f, -0.12f, true, true, false, false);
   view(mix(V(-0.95f, -0.15f, 1.32f), V(0.35f, -0.05f, 1.28f), u),
        V(-0.12f, 1.98f, 1.02f), 0.80f, 0.46f);

  } else if (t < 29.67f) {
   // BEAT 5 (23.54..29.67s) — Curious Boy crouches low shining lantern right under bench — reveals gleaming S-COILED COPPER PIPE!
   float u = sm(23.54f, 29.67f, t);
   sceneMode = 2;
   snowyParkAndLaundromat(false);
   warmBenchAndPipe(benchPos, true);
   snowFlakes();
   boy(at(-0.88f, 1.25f, 0.08f) * rz(0.68f), 0.45f, 0.25f, -1.f, -0.18f, true, false, true, false);
   lightB = V(0.05f, 1.95f, 0.42f); strB = 1.65f;
   view(mix(V(1.15f, 0.05f, 0.78f), V(0.62f, 0.32f, 0.58f), u),
        V(-0.18f, 1.88f, 0.45f), 0.78f, 0.44f);

  } else if (t < 35.11f) {
   // BEAT 6 (29.67..35.11s) — Boy follows the glowing copper pipe through the wooden park fence straight to the Old Laundromat!
   float u = sm(29.67f, 35.11f, t);
   sceneMode = 2;
   snowyParkAndLaundromat(false);
   warmBenchAndPipe(benchPos, true);
   snowFlakes();
   boy(at(mixf(1.22f, 1.25f, u), mixf(1.95f, 2.75f, u), 0.08f) * rz(1.95f),
       0.12f, 0.35f, u < 0.85f ? t * 1.9f : -1.f, -0.25f, true, false, false, false);
   view(mix(V(1.95f, 0.55f, 1.38f), V(1.65f, 1.55f, 1.48f), u),
        mix(V(0.52f, 3.05f, 0.45f), V(0.35f, 4.35f, 1.15f), u), 0.76f, 0.48f);

  } else if (t < 40.82f) {
   // BEAT 7 (35.11..40.82s) — WARM TWIST REVEAL! Through the glowing steaming laundromat window, silver-haired Owner waves with hot tea!
   float u = sm(35.11f, 40.82f, t);
   sceneMode = 2;
   snowyParkAndLaundromat(true);
   warmBenchAndPipe(benchPos, true);
   snowFlakes();
   // Kindly Grandpa inside glowing warm laundromat window waving right at Boy & camera!
   laundryGrandpa(at(0.18f, 5.05f, 0.14f) * rz(-1.57f), false, true, true);
   // Boy standing cleanly to the left looking up smiling in 3/4 profile!
   boy(at(-1.25f, 2.75f, 0.08f) * rz(0.75f), -0.05f, 0.95f, -1.f, -0.15f, true, false, false, false);
   lightB = V(0.10f, 4.75f, 1.65f); strB = 1.75f;
   view(mix(V(0.55f, 1.75f, 1.48f), V(0.15f, 2.35f, 1.54f), u),
        V(-0.15f, 4.85f, 1.38f), 0.80f, 0.44f);

  } else if (t < 47.32f) {
   // BEAT 8 (40.82..47.32s) — Heartwarming sight: A tired night worker rests warmly on the steaming bench in the snow!
   float u = sm(40.82f, 47.32f, t);
   sceneMode = 2;
   snowyParkAndLaundromat(false);
   warmBenchAndPipe(benchPos, true);
   snowFlakes();
   nightWorker(at(0.05f, 1.98f, 0.08f) * rz(-1.57f));
   view(mix(V(-1.55f, -0.55f, 1.44f), V(1.15f, -0.45f, 1.40f), u),
        V(0.05f, 2.05f, 1.02f), 0.76f, 0.46f);

  } else if (t < 52.53f) {
   // BEAT 9 (47.32..52.53s) — Laundromat Grandpa & Boy share steaming hot mugs of tea on the warm wooden bench!
   float u = sm(47.32f, 52.53f, t);
   sceneMode = 2;
   snowyParkAndLaundromat(false);
   warmBenchAndPipe(benchPos, false);
   snowFlakes();
   laundryGrandpa(at(0.38f, 1.98f, 0.08f) * rz(-1.72f), true, false, true);
   boy(at(-0.42f, 1.98f, 0.10f) * rz(-1.42f), 0.02f, 1.0f, -1.f, -0.15f, false, true, false, true);
   lanternProp(V(-0.82f, 1.96f, 0.82f), 0.2f, 1.25f);
   view(mix(V(-0.95f, 0.05f, 1.34f), V(0.35f, 0.02f, 1.30f), u),
        V(0.0f, 1.98f, 1.05f), 0.82f, 0.44f);

  } else {
   // BEAT 10 (52.53..60.833s) — Cozy snowy sanctuary pull-back: Boy & Grandpa sipping warm tea together on the steaming bench!
   float u = sm(52.53f, 60.833f, t);
   sceneMode = 2;
   snowyParkAndLaundromat(false);
   warmBenchAndPipe(benchPos, false);
   snowFlakes();
   laundryGrandpa(at(0.38f, 1.98f, 0.08f) * rz(-1.72f), true, false, true);
   boy(at(-0.42f, 1.98f, 0.10f) * rz(-1.42f), 0.02f, 1.0f, -1.f, -0.15f, false, true, false, true);
   lanternProp(V(-0.82f, 1.96f, 0.82f), 0.2f, 1.30f);
   view(mix(V(-0.75f, -0.45f, 1.40f), V(-2.05f, -2.15f, 1.88f), u),
        mix(V(0.0f, 2.00f, 1.12f), V(0.0f, 2.25f, 1.28f), u), 0.72f, 0.54f);
  }
 }
};

int main(int c, char** v) {
#ifdef _WIN32
 _setmode(_fileno(stdout), _O_BINARY);
#endif
 int w = c > 1 ? atoi(v[1]) : 540, h = w * 16 / 9;
 bool a = c > 2 && v[2][0] == 'a';
 int N = 1460; // 60.833s @ 24fps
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
 P.render(w, h, c > 2 ? atof(v[2]) : 26.5f);
 for (int i = 0; i < w * h; i++) {
  img[i * 3] = clamp(int(P.out[i].x), 0, 255);
  img[i * 3 + 1] = clamp(int(P.out[i].y), 0, 255);
  img[i * 3 + 2] = clamp(int(P.out[i].z), 0, 255);
 }
 printf("P6\n%d %d\n255\n", w, h);
 fwrite(img.data(), 1, w * h * 3, stdout);
}
