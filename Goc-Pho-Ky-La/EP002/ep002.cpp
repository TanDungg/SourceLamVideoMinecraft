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
V sun = V(-.42f, -.52f, .78f).unit();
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

 // 0=golden afternoon bakery street, 1=warm dining room, 2=moonlit night hallway, 3=warm bedside grandma room
 int sceneMode = 0;
 V warmLightPos = {0, 0, 1.6f};
 float warmLightRad = 3.0f;
 float warmLightStr = 1.0f;
 V lanternLightPos = {0, 0, -50.f};
 float lanternLightStr = 0.f;

 mt19937 gen{20262};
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
  if (sceneMode == 0) {
   // Golden-hour warm sunset sky matching EP002 Thumbnail!
   float glow = sat((r.dot(sun) - .2f) * 1.8f);
   V base = mix(V(246, 186, 134), V(76, 112, 174), sm(-.04f, .52f, r.z));
   return base + V(110, 74, 34) * (glow * glow);
  }
  // Starlit deep indigo night sky outside bedroom window
  V base = mix(V(44, 56, 98), V(16, 24, 54), sat(r.z * 2.2f));
  if (r.z > .08f) {
   float st = tile(r.x * 42.f / max(.1f, r.z), r.y * 42.f / max(.1f, r.z));
   if (st > 0.93f) base = base + V(140, 145, 175) * ((st - 0.93f) * 14.f);
  }
  return base;
 }

 V lit(const Face& f, V p, V r, float z, float ao = 1) {
  float a = f.n.dot(sun);
  float b = (sceneMode >= 1) ? max(0.f, a) * 0.22f : (a > 0 ? a * shadow(p, a) : 0);
  float top = f.n.z, side = f.n.x;
  V amb = V(.82f, .84f, .92f) + V(.11f, .11f, .10f) * top + V(.06f, .05f, .035f) * side;
  V c = f.c * (amb * ao + V(.54f, .40f, .24f) * b);

  if (f.flag == 1) {
   float elev = sat(.5f + (p.z - f.center.z) / (.01f + 2 * (f.du * fabsf(f.U.z) + f.dv * fabsf(f.Vv.z))));
   return f.c * V(1.26f, 1.20f + (1 - elev) * .12f, 1.18f + (1 - elev) * .25f);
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
   else if (f.mat == 6) amp = .012f * tile(gx * 42, gy * 42);
   float up = sat(.5f + .5f * (u * f.U.z / (f.du + .00001f) + v * f.Vv.z / (f.dv + .00001f)));
   c = c * (1 + amp * (1 - sm(.009f, .034f, fw)) + .10f * (up - .5f) + amount * (.075f * light - .025f));
   c = c + V(32, 29, 25) * (edge * (.25f + b) + amount * (.34f + max(0.f, light) * .88f));
   if (f.mat == 2) {
    float rim = sat(.24f + f.n.dot(V(.22f, -.44f, .85f)));
    c = c + V(15, 11, 7) * (rim * (.35f + .65f * up));
   }
  }

  if (lanternLightStr > 0.01f) {
   V lv = lanternLightPos - p;
   float ld = lv.len();
   float fall = (1.f - sm(0.08f, 2.4f, ld));
   fall *= fall;
   float ndl = max(0.18f, f.n.dot(lv * (1.f / max(.01f, ld))));
   c = c + V(95, 58, 16) * (fall * ndl * lanternLightStr);
  }

  if (sceneMode == 0) {
   // Warm sunlit golden-hour cobblestone glow!
   c = c * V(1.04f, .96f, .88f) + V(10, 6, 2);
   if (p.z < .03f && f.mat == 0) {
    float sheen = powf(sat(0.55f + 0.45f * cosf(p.x * (tau / 4.8f))), 3.5f);
    c = c + V(38, 22, 8) * sheen;
   }
  } else if (sceneMode == 1) {
   float dl = (p - warmLightPos).len();
   float spot = 1.f - sm(0.4f, warmLightRad, dl);
   c = c * mix(V(.58f, .60f, .76f), V(1.12f, .98f, .84f), spot) + V(26, 12, 2) * spot;
  } else if (sceneMode == 2) {
   float dl = (p - warmLightPos).len();
   float spot = 1.f - sm(0.30f, warmLightRad, dl);
   c = c * mix(V(.32f, .40f, .66f), V(1.16f, .96f, .76f), spot) + V(44, 22, 4) * spot + V(5, 9, 20);
  } else if (sceneMode == 3) {
   float dl = (p - warmLightPos).len();
   float spot = 1.f - sm(0.35f, warmLightRad, dl);
   c = c * mix(V(.40f, .46f, .70f), V(1.16f, .98f, .82f), max(spot, (f.mat >= 2 ? 0.42f : 0.f))) + V(42, 20, 4) * (spot * warmLightStr) + V(5, 9, 18);
  }

  float haze = (sceneMode >= 1) ? 0.f : (1 - expf(-max(0.f, z - 4.5f) * .022f));
  V fogCol = V(232, 198, 166);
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
  lanternLightPos = {0, 0, -50.f};
  lanternLightStr = 0.f;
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
   c = c + bloom * 0.50f;

   float U = (x - W * .5f) / W, v = (y - H * .5f) / H;
   c = c * (1 - .20f * (U * U + v * v));
   float warmEnd = sm(49.5f, 54.0f, t) * (.08f + .24f * sat(.9f - v * 1.5f - U * U * 2.5f));
   c = c * V(1 + warmEnd * .26f, 1 + warmEnd * .10f, 1 - warmEnd * .14f) + V(26, 12, 2) * warmEnd;
   for (int l = 0; l < 3; l++) { float& q = (&c.x)[l]; if (q > 228) q = 228 + (q - 228) * 28.f / (28.f + q - 228); }
   out[i] = c;
  }
 }

 // === SIGNATURE EP002 EFFECT: GLOWING 3D VOXEL FLOATING WORD COUNTER ABOVE HEADS! ===
 // Uses camera basis (cam.r, -cam.l, Z) so digits ALWAYS face viewer cleanly & legibly!
 // mode: 0 = cyan-white normal, 1 = radiant golden Dad counter, 2 = flashing crimson-red zero!
 void wordCounter(V pos, int num, int mode = 0, float scale = 1.0f) {
  static const char* FONT[10][5] = {
   {"111", "101", "101", "101", "111"}, // 0
   {"010", "110", "010", "010", "111"}, // 1
   {"111", "001", "111", "100", "111"}, // 2
   {"111", "001", "111", "001", "111"}, // 3
   {"101", "101", "111", "001", "001"}, // 4
   {"111", "100", "111", "001", "111"}, // 5
   {"111", "100", "111", "101", "111"}, // 6
   {"111", "001", "001", "010", "010"}, // 7
   {"111", "101", "111", "101", "111"}, // 8
   {"111", "101", "111", "001", "111"}, // 9
  };
  num = clamp(num, 0, 999);
  string s = to_string(num);
  float bob = 0.025f * sinf(t * 3.2f + pos.x * 2.1f);
  float shake = (mode == 2) ? 0.018f * sinf(t * 38.f) : 0.f;
  V rAxis = cam.r;
  V fAxis = V(-cam.l.x, -cam.l.y, 0.f).unit();
  if (fAxis.len() < 0.01f) fAxis = -Y;
  rAxis = Z.cross(fAxis).unit(); // points right on screen!
  M bm(pos + V(0, 0, bob) + rAxis * shake, rAxis, fAxis, Z);

  float vs = 0.052f * scale;
  int totalCols = (int)s.size() * 4 - 1;
  float xOff = -(totalCols - 1) * 0.5f * vs;

  int mainCol = (mode == 1) ? 0xffd24c : (mode == 2 ? 0xff3b48 : 0x9ceeff);
  int coreCol = (mode == 1) ? 0xfff6b8 : (mode == 2 ? 0xff8c88 : 0xe8fcff);
  int backCol = (mode == 1) ? 0x6b4212 : (mode == 2 ? 0x5c1218 : 0x1a3c52);

  for (size_t di = 0; di < s.size(); di++) {
   int dg = s[di] - '0';
   for (int row = 0; row < 5; row++) {
    for (int colIdx = 0; colIdx < 3; colIdx++) {
     if (FONT[dg][row][colIdx] == '1') {
      float lx = xOff + (di * 4 + colIdx) * vs;
      float lz = (2 - row) * vs;
      // Subtle dark 3D back bevel so glowing digits pop even against bright sunlit sky!
      box(bm, {lx, -vs * 0.36f, lz}, {vs * 1.12f, vs * 0.48f, vs * 1.12f}, backCol, 2);
      // Glowing emissive front voxel (triggers Bloom!)
      box(bm, {lx, vs * 0.08f, lz}, {vs * 0.96f, vs * 0.52f, vs * 0.96f}, (row <= 1 ? coreCol : mainCol), 1);
     }
    }
   }
  }
  // Tiny magical sparkles orbiting golden counter
  if (mode == 1) {
   for (int k = 0; k < 5; k++) {
    float ang = t * 2.2f + k * 1.256f;
    float sx = cosf(ang) * (totalCols * vs * 0.58f + 0.06f);
    float sz = sinf(ang) * (0.16f * scale);
    box(bm, {sx, 0.03f, sz}, {.020f * scale, .020f * scale, .020f * scale}, 0xfff2a6, 1);
   }
  }
 }

 void sparkles(V center, float dt, int colA, int colB, int count = 36) {
  if (dt < 0.f || dt > 2.4f) return;
  float fade = 1.f - sm(1.2f, 2.4f, dt);
  if (fade <= .01f) return;
  for (int k = 0; k < count; k++) {
   float ang = k * 2.39996f;
   float spread = 0.05f + dt * (0.18f + 0.14f * ((k * 5) % 7) / 6.f);
   float rise = dt * (0.24f + 0.30f * ((k * 3) % 5) / 4.f);
   float sz = (0.016f + 0.014f * (k % 3)) * fade;
   V pos = center + V(cosf(ang + dt) * spread, sinf(ang + dt) * spread, rise);
   box(at(pos.x, pos.y, pos.z) * rz(dt * 3 + k), {}, {sz, sz, sz}, (k % 2 ? colA : colB), 1);
  }
 }

 void heartVoxel(V p, float scale) {
  if (scale <= 0.01f) return;
  float d = 0.044f * scale;
  V fAxis = V(-cam.l.x, -cam.l.y, 0.f).unit();
  V rAxis = Z.cross(fAxis).unit();
  M h(p, rAxis, fAxis, Z);
  string pat[] = {"0110110", "1111111", "1111111", "0111110", "0011100", "0001000"};
  for (int i = 0; i < 6; i++) for (int k = 0; k < 7; k++) if (pat[i][k] == '1') {
   box(h, {(k - 3) * d, 0, (2 - i) * d}, {d * 1.02f, d * 1.2f, d * 1.02f},
       (i == 1 && k == 1) ? 0xfff0c0 : (i >= 3 ? 0xf59e38 : 0xffd25a), 1);
  }
 }

 void handheldLantern(V handPos, float yaw, float glowStr = 0.85f) {
  M lm = at(handPos.x, handPos.y, handPos.z - 0.14f) * rz(yaw + 0.08f * sinf(t * 3.5f));
  mat = 0;
  box(lm, {0, 0, .135f}, {.09f, .02f, .022f}, 0x26222c);
  for (int s : {-1, 1}) box(lm, {s * .045f, 0, .105f}, {.02f, .02f, .065f}, 0x26222c);
  box(lm, {0, 0, .068f}, {.115f, .115f, .028f}, 0x322b36);
  box(lm, {0, 0, .048f}, {.155f, .155f, .026f}, 0x2a2430);
  box(lm, {0, 0, -.092f}, {.150f, .150f, .030f}, 0x2a2430);
  for (int ix : {-1, 1}) for (int iy : {-1, 1})
   box(lm, {ix * .062f, iy * .062f, -.022f}, {.020f, .020f, .135f}, 0x26222c);
  box(lm, {0, 0, -.022f}, {.102f, .102f, .118f}, 0xffc852, 1);
  box(lm, {0, 0, -.026f}, {.055f, .055f, .072f}, 0xfff5be, 1);
  lanternLightPos = {handPos.x, handPos.y, handPos.z - 0.16f};
  lanternLightStr = glowStr;
 }

 // --- SETTING 1: GOLDEN-HOUR SUNLIT BAKERY STREET (Matches EP002 Thumbnail!) ---
 void streetLamp(float x, float y, float h) {
  M I; mat = 0;
  box(I, {x, y, h * .5f}, {.095f, .095f, h}, 0x2c2b35);
  box(I, {x, y, .18f}, {.22f, .22f, .36f}, 0x23222b);
  box(I, {x, y, h}, {.24f, .24f, .07f}, 0x25242e);
  box(I, {x, y, h + .17f}, {.19f, .19f, .27f}, 0xffd578, 1);
  box(I, {x, y, h + .17f}, {.10f, .10f, .16f}, 0xfff7cc, 1);
  for (int i : {-1, 1}) for (int j : {-1, 1})
   box(I, {x + i * .10f, y + j * .10f, h + .17f}, {.024f, .024f, .28f}, 0x25242e);
  box(I, {x, y, h + .34f}, {.32f, .32f, .075f}, 0x2b2a36);
 }

 void bakeryStreet() {
  M I; mat = 0;
  // Warm sunlit golden cobblestone avenue
  for (int i = -20; i <= 20; i++) {
   for (int j = -4; j <= 4; j++) {
    float cx = i * 0.64f + (j % 2 ? 0.30f : 0.f);
    float cy = j * 0.54f;
    float dz = 0.004f * tile(i * 3.f, j * 5.f);
    int c = pick({0x7a6d68, 0x857872, 0x6f635f, 0x8f817a, 0x776a64});
    box(I, {cx, cy, -.045f + dz}, {0.61f, 0.51f, 0.09f}, c);
   }
  }
  // Raised sidewalks & warm street lamps
  for (int si : {-1, 1}) {
   for (int i = -18; i <= 18; i++) {
    int curb = pick({0xa6988c, 0xb2a496, 0x9c8e82});
    box(I, {i * 1.0f, si * 3.45f, .04f}, {0.98f, 2.2f, .08f}, curb);
    if (i % 5 == 0) streetLamp(i * 1.0f, si * 2.48f, 1.90f);
   }
   // Warm colorful European bakery & market townhouses
   for (int j = -5; j <= 5; j++) {
    float hx = j * 3.85f;
    float hy = si * 5.65f;
    M hm = at(hx, hy, 0.08f) * rz(si > 0 ? 0.f : pi);
    bool isBakery = (si == 1 && j == 0);
    int wall = isBakery ? 0xd9a87e : pick({0xd8be9c, 0xcba98c, 0xc8b298, 0xd4b692});
    int roof = isBakery ? 0x7c362c : pick({0x823e35, 0x4b5c70, 0x764538, 0x526274});
    int trim = 0x543626;
    box(hm, {0, 0, 1.80f}, {3.60f, 3.0f, 3.6f}, wall);
    for (int k = 0; k < 7; k++) {
     box(hm, {0, 0, 3.60f + k * .22f}, {3.68f - k * .46f, 3.05f, .23f}, wall);
     for (int s : {-1, 1}) box(hm, {s * (1.88f - .24f * k), 0, 3.57f + k * .22f}, {.38f, 3.35f, .26f}, roof);
    }
    for (float bx : {-1.74f, -.58f, .58f, 1.74f}) box(hm, {bx, -1.52f, 1.80f}, {.11f, .12f, 3.6f}, trim);
    for (float bz : {.22f, 1.80f, 3.46f}) box(hm, {0, -1.52f, bz}, {3.64f, .13f, .11f}, trim);

    if (isBakery) {
     // Hero Cozy Bakery Shopfront with glowing golden bread display shelves & striped awning!
     mat = 1;
     box(hm, {0, -1.56f, 0.92f}, {3.42f, .18f, 1.82f}, 0x5e3824); // rich oak storefront
     box(hm, {-0.88f, -1.62f, 0.98f}, {1.28f, .10f, 1.12f}, 0xffcf78, 1); // glowing bakery display window!
     // Shelves with golden voxel baguettes & loaves inside window
     for (float sz : {.66f, 1.02f, 1.34f}) {
      box(hm, {-0.88f, -1.68f, sz}, {1.22f, .06f, .05f}, 0x4a2a1a);
      for (int bi = -2; bi <= 2; bi++)
       box(hm, {-0.88f + bi * .22f, -1.66f, sz + .08f}, {.16f, .08f, .10f}, 0xe09238);
     }
     // Bakery arched wooden door on right
     box(hm, {0.82f, -1.62f, 0.82f}, {.88f, .12f, 1.56f}, 0x6c3e26);
     box(hm, {0.82f, -1.66f, 1.12f}, {.56f, .06f, .62f}, 0xffda8c, 1);
     box(hm, {1.12f, -1.70f, 0.78f}, {.08f, .08f, .08f}, 0xffd24c);
     // Warm red-and-cream striped bakery awning!
     for (int s = 0; s < 9; s++)
      box(hm * at(-1.44f + s * .36f, -1.96f, 1.86f) * rx(0.32f), {}, {.35f, .86f, .07f}, (s % 2 ? 0xc2483c : 0xf4e4ca));
     // Hanging golden bakery lantern & outdoor bread stand!
     box(hm, {-1.52f, -1.95f, 1.50f}, {.18f, .18f, .28f}, 0xffc85a, 1);
     box(hm, {0.f, -2.18f, 0.42f}, {1.10f, .52f, .82f}, 0x7c4a2a); // outdoor pastry table
     box(hm, {0.f, -2.18f, 0.85f}, {1.16f, .58f, .06f}, 0xf2e2c8); // tablecloth
     for (int bi = -2; bi <= 2; bi++)
      box(hm, {bi * .20f, -2.18f, 0.94f}, {.16f, .32f, .11f}, (bi % 2 ? 0xe59c42 : 0xd4852c));
     mat = 0;
    } else {
     for (float wx : {-1.12f, 0.f, 1.12f}) for (float wz : {.95f, 2.58f}) {
      box(hm, {wx, -1.56f, wz}, {.76f, .14f, .92f}, trim);
      if (wx == 0.f && wz < 1.5f) {
       box(hm, {0, -1.57f, .68f}, {.78f, .14f, 1.36f}, 0x5c3624);
       continue;
      }
      box(hm, {wx, -1.64f, wz}, {.60f, .06f, .76f}, 0xffcf7a, 1);
      box(hm, {wx, -1.69f, wz}, {.06f, .06f, .80f}, trim);
      box(hm, {wx, -1.69f, wz}, {.66f, .06f, .06f}, trim);
      // Colorful flower boxes under windows!
      box(hm, {wx, -1.72f, wz - .48f}, {.82f, .20f, .10f}, trim);
      for (int fl = -2; fl <= 2; fl++)
       box(hm, {wx + fl * .14f, -1.72f, wz - .38f}, {.11f, .13f, .11f}, (fl % 2 ? 0x4c8c42 : 0xf06e6e));
     }
     if ((j + 10) % 2 == 0) {
      for (int s = 0; s < 5; s++)
       box(hm * at(-0.96f + s * .22f, -1.82f, 1.55f) * rx(0.32f), {}, {.21f, .52f, .06f}, (s % 2 ? 0x9c4242 : 0xe8d9c4));
     }
    }
    // Second-floor windows on bakery too
    if (isBakery) {
     for (float wx : {-0.92f, 0.92f}) {
      box(hm, {wx, -1.56f, 2.68f}, {.78f, .14f, .94f}, trim);
      box(hm, {wx, -1.64f, 2.68f}, {.62f, .06f, .78f}, 0xffd584, 1);
      box(hm, {wx, -1.70f, 2.20f}, {.84f, .20f, .10f}, trim);
      for (int fl = -2; fl <= 2; fl++)
       box(hm, {wx + fl * .14f, -1.70f, 2.30f}, {.11f, .13f, .11f}, (fl % 2 ? 0x4c8c42 : 0xf4a442));
     }
    }
   }
  }
 }

 // --- SETTING 2: WARM FAMILY DINING ROOM ---
 void diningRoom() {
  M I; mat = 1;
  // Ceiling & warm recessed beams (enclosed cozy dining room — zero open sky!)
  for (int j = -10; j <= 10; j++) box(I, {j * .32f, 0.f, 3.15f}, {.316f, 6.4f, .12f}, j % 2 ? 0x5c3624 : 0x522f1f);
  for (int j = -10; j <= 10; j++) box(I, {j * .28f, 0, -.05f}, {.276f, 6.2f, .10f}, j % 2 ? 0x9c5a34 : 0x8f502c);
  for (int j = 0; j < 20; j++) box(I, {0, 1.88f, j * .19f}, {6.4f, .14f, .188f}, j % 2 ? 0x865640 : 0x7a4c38);
  for (int j = 0; j < 20; j++) box(I, {-2.65f, 0, j * .19f}, {.14f, 4.4f, .188f}, j % 2 ? 0x7d4e3a : 0x724634);
  for (int j = 0; j < 20; j++) box(I, {2.65f, 0, j * .19f}, {.14f, 4.4f, .188f}, j % 2 ? 0x7d4e3a : 0x724634);
  box(I, {0.2f, 1.78f, 1.38f}, {1.62f, .12f, 1.16f}, 0x4a2e24);
  box(I, {0.2f, 1.74f, 1.38f}, {1.48f, .04f, 1.02f}, 0x263c64, 2);
  for (int k = 0; k < 16; k++) box(I, {0.2f + rd(-.65f, .65f), 1.71f, 1.38f + rd(-.42f, .42f)}, {.022f, .01f, .022f}, 0xdce8ff, 1);
  box(I, {0.2f, 1.70f, 1.38f}, {.06f, .06f, 1.06f}, 0x4e3226);
  box(I, {0.2f, 1.70f, 1.38f}, {1.54f, .06f, .06f}, 0x4e3226);
  box(I, {0, 0.1f, 2.40f}, {.035f, .035f, .95f}, 0x2a2228);
  box(I, {0, 0.1f, 1.92f}, {.44f, .44f, .14f}, 0xd06a38);
  box(I, {0, 0.1f, 1.81f}, {.26f, .26f, .14f}, 0xffd278, 1);
  box(I, {0, 0.1f, 0.58f}, {1.42f, 0.94f, 0.08f}, 0xb56d3d);
  for (int sx : {-1, 1}) for (int sy : {-1, 1})
   box(I, {sx * 0.60f, 0.1f + sy * 0.36f, 0.28f}, {.09f, .09f, 0.56f}, 0x7d4526);
  for (int sx : {-1, 1}) {
   float cx = sx * 0.94f;
   box(I, {cx, 0.1f, 0.34f}, {.42f, .42f, .06f}, 0x8f522e);
   for (int lx : {-1, 1}) for (int ly : {-1, 1})
    box(I, {cx + lx * .16f, 0.1f + ly * .16f, 0.16f}, {.06f, .06f, .32f}, 0x6e3d22);
   box(I, {cx + sx * .18f, 0.1f, 0.64f}, {.06f, .42f, .56f}, 0x854a28);
  }
  mat = 0;
 }

 // --- SETTING 3: NIGHT HALLWAY & GRANDMA'S COZY BEDSIDE ROOM ---
 void grandmaRoom(float doorAngle = 0.65f) {
  M I; mat = 1;
  // Enclosed cozy ceiling over both hallway & bedroom (zero sky leaks!)
  for (int j = -12; j <= 12; j++) box(I, {j * .30f, 0.4f, 3.12f}, {.296f, 7.2f, .12f}, j % 2 ? 0x45384c : 0x3d3144);
  // Warm wooden floorboards across hallway & bedroom
  for (int j = -12; j <= 12; j++) box(I, {j * .28f, 0.4f, -.05f}, {.276f, 6.8f, .10f}, j % 2 ? 0x8c5230 : 0x7f4828);
  // Soft cozy oval bedroom rug
  mat = 2;
  box(I, {0.35f, 0.65f, 0.01f}, {2.10f, 1.65f, 0.025f}, 0x9b5a68);
  box(I, {0.35f, 0.65f, 0.016f}, {1.80f, 1.38f, 0.020f}, 0xc88d7c);
  mat = 1;
  // Back bedroom wall (y = 2.10) & right wall (x = 2.45)
  for (int j = 0; j < 20; j++) box(I, {0.2f, 2.12f, j * .19f}, {6.6f, .14f, .188f}, j % 2 ? 0x625068 : 0x58485e);
  for (int j = 0; j < 20; j++) box(I, {2.45f, 0.4f, j * .19f}, {.14f, 4.8f, .188f}, j % 2 ? 0x5c4c62 : 0x524258);
  // Partition wall with doorway on the left (x = -1.35) so Boy peeks through warm crack!
  for (int j = 0; j < 18; j++) {
   box(I, {-1.38f, 1.55f, j * .20f}, {.14f, 1.35f, .195f}, j % 2 ? 0x5a4c60 : 0x504256);
   box(I, {-1.38f, -1.05f, j * .20f}, {.14f, 1.60f, .195f}, j % 2 ? 0x5a4c60 : 0x504256);
  }
  box(I, {-1.38f, 0.30f, 2.25f}, {.16f, 1.25f, .80f}, 0x524458); // header above door
  // Swinging wooden door hinged at (-1.38, 0.85) opening INWARD cleanly into Grandma's room!
  M dm = at(-1.38f, 0.85f, 0.f) * rz(doorAngle);
  box(dm, {0, -0.52f, 0.95f}, {.09f, 1.04f, 1.90f}, 0x70422a);
  box(dm, {0.02f, -0.52f, 1.38f}, {.10f, .72f, .60f}, 0x5c3420);
  box(dm, {0.02f, -0.52f, 0.54f}, {.10f, .72f, .64f}, 0x5c3420);
  box(dm, {0.08f, -0.92f, 0.92f}, {.08f, .08f, .08f}, 0xe8b848); // brass doorknob

  // Moonlit bedroom window on back wall (left side)
  box(I, {-0.15f, 2.02f, 1.50f}, {1.25f, .12f, 1.15f}, 0x4c3024);
  box(I, {-0.15f, 1.98f, 1.50f}, {1.10f, .04f, 1.00f}, 0x20345c, 2);
  box(I, {0.10f, 1.95f, 1.72f}, {.22f, .02f, .22f}, 0xfff0c4, 1); // glowing crescent moon!
  box(I, {-0.15f, 1.94f, 1.50f}, {.05f, .06f, 1.04f}, 0x4c3024);
  box(I, {-0.15f, 1.94f, 1.50f}, {1.14f, .06f, .05f}, 0x4c3024);

  // Framed happy Family Photo hanging on back wall (x = 1.15)
  box(I, {1.15f, 2.00f, 1.52f}, {.62f, .08f, .52f}, 0xd8a24a);
  box(I, {1.15f, 1.96f, 1.52f}, {.50f, .04f, .40f}, 0xf2e4cc);
  box(I, {1.03f, 1.94f, 1.48f}, {.10f, .03f, .18f}, 0x5b95c4); // Dad in photo
  box(I, {1.16f, 1.94f, 1.49f}, {.10f, .03f, .17f}, 0x9e7eb8); // Grandma in photo
  box(I, {1.28f, 1.94f, 1.45f}, {.09f, .03f, .13f}, 0x1e6f6e); // Boy in photo

  // Grandma's Cozy Plush Armchair (centered at x = 0.92, y = 0.85, angled 3/4 toward camera & Dad!)
  M cm = at(0.92f, 0.85f, 0.f) * rz(pi + 0.42f);
  mat = 2;
  box(cm, {0, 0, 0.32f}, {.76f, .86f, .30f}, 0x6e4a62); // seat cushion
  box(cm, {0.06f, 0, 0.44f}, {.68f, .76f, .12f}, 0x865d78); // soft topper
  box(cm, {-0.34f, 0, 0.82f}, {.22f, .86f, .92f}, 0x6e4a62); // tall cozy backrest
  box(cm, {-0.26f, 0, 0.88f}, {.14f, .72f, .64f}, 0x8c6480); // quilted pillow
  for (int s : {-1, 1}) box(cm, {-0.02f, s * .42f, 0.56f}, {.78f, .16f, .34f}, 0x604056); // armrests
  mat = 1;
  for (int lx : {-1, 1}) for (int ly : {-1, 1})
   box(cm, {lx * .30f, ly * .36f, 0.09f}, {.09f, .09f, .18f}, 0x4e2d1e);

  // Nightstand + Warm Glowing Bedside Lamp (x = 1.72, y = 1.25)
  box(I, {1.72f, 1.25f, 0.34f}, {.56f, .52f, .68f}, 0x7a482a);
  box(I, {1.72f, 0.98f, 0.48f}, {.42f, .04f, .18f}, 0x683c22);
  box(I, {1.72f, 0.96f, 0.48f}, {.06f, .06f, .06f}, 0xe8b848);
  // Warm bedside lamp!
  box(I, {1.70f, 1.24f, 0.78f}, {.14f, .14f, .20f}, 0xd29c52);
  box(I, {1.70f, 1.24f, 1.02f}, {.34f, .34f, .28f}, 0xffe08c, 1); // warm glowing lampshade!
  box(I, {1.70f, 1.24f, 0.98f}, {.18f, .18f, .16f}, 0xfff8d4, 1);
  mat = 0;
 }

 // === CHARACTER 1: MICRO-VOXEL BOY (Exact match to Avatar.png & EP002 Thumbnail!) ===
 void boy(M m, float pose, float feeling, float armLift, float walk, float lookYaw,
          bool holdLantern = false, bool sitting = false) {
  mat = 2;
  float cycle = walk * tau;
  float bob = (sitting || walk < 0) ? 0.f : .024f * abs(cosf(cycle));
  M h = m * at(0, 0, sitting ? .37f : (.58f + bob));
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
  B(torso, .138f, 0, .22f, .014f, .016f, .30f, 0x1a1e26);
  B(torso, -.095f, 0, .38f, .18f, .43f, .14f, hdDk);
  B(torso, -.135f, 0, .41f, .11f, .37f, .11f, hdB);
  for (int s : {-1, 1}) B(torso, -.01f, s * .19f, .40f, .16f, .085f, .11f, hdA);
  B(torso, .02f, 0, .41f, .245f, .31f, .085f, scA);
  B(torso, .03f, 0, .455f, .215f, .27f, .060f, scB);
  B(torso, .04f, .03f, .38f, .255f, .16f, .065f, 0xffc64d);
  B(torso, .01f, 0, .495f, .165f, .165f, .095f, 0xf2b484);
  for (int s : {-1, 1}) {
   B(torso, .142f, s * .082f, .315f, .018f, .018f, .145f, 0xd8cdb4);
   B(torso, .144f, s * .082f, .240f, .022f, .022f, .026f, 0xb8ad94);
  }

  for (int s : {-1, 1}) {
   M side = torso * at(0, s * .225f, .325f);
   bool isLanternArm = holdLantern && (s == -1);
   float a = isLanternArm ? -0.32f : (sitting ? (-.52f - armLift * .65f) : (walk >= 0 ? .55f * cosf(cycle) * s : (-.15f - armLift * 1.15f)));
   M upper = side * ry(a) * rx(.14f * s);
   B(upper, 0, 0, -.085f, .128f, .128f, .215f, hdA);
   B(upper, 0, 0, -.075f, .135f, .120f, .165f, hdB);
   M fore = upper * at(0, 0, -.17f) * ry(isLanternArm ? -0.38f : (sitting ? -.45f : (-.22f - armLift * .45f)));
   B(fore, 0, 0, -.075f, .122f, .126f, .155f, hdA);
   B(fore, 0, 0, -.148f, .130f, .132f, .036f, hdDk);
   B(fore, 0, 0, -.200f, .098f, .102f, .095f, 0xf8b684);
   B(fore, .038f, -s * .038f, -.190f, .036f, .032f, .048f, 0xf0a876);
   if (isLanternArm) {
    V handWorld = fore({.04f, 0, -.23f});
    handheldLantern(handWorld, atan2f(m.x.y, m.x.x), 0.90f);
   }

   if (sitting) {
    beam(h, {0, s * .095f, 0}, {.24f, s * .098f, .02f}, .14f, .14f, 0x263550);
    beam(h, {.24f, s * .098f, .02f}, {.28f, s * .098f, -.29f}, .115f, .115f, 0x263550);
    B(h, .31f, s * .098f, -.325f, .21f, .125f, .082f, 0x7c4b2b);
    B(h, .31f, s * .098f, -.365f, .225f, .134f, .032f, 0xf2eee6);
   } else {
    float ph = walk >= 0 ? fmod(cycle + (s == 1 ? pi : 0), tau) : 0.f;
    float fz = walk >= 0 ? .075f * max(0.f, sinf(ph)) : 0.f;
    float fx = walk >= 0 ? (ph < pi ? -.17f * cosf(ph) : .17f - .34f * (ph - pi) / pi) : 0.f;
    V ankle(fx, s * .098f, .11f + fz - .58f - bob);
    V knee = ankle * .5f + V(.032f + fz, .03f * s, .01f);
    beam(h, {0, s * .098f, 0}, knee, .142f, .142f, 0x283854);
    beam(h, knee, ankle, .118f, .118f, 0x23314a);
    M foot = m * at(fx, s * .098f, fz);
    B(foot, .022f, 0, .058f, .21f, .125f, .078f, 0x7a4829);
    B(foot, .065f, 0, .066f, .11f, .105f, .048f, 0x945b35);
    B(foot, .040f, 0, .096f, .065f, .055f, .020f, 0xf2eee6);
    B(foot, .022f, 0, .016f, .225f, .135f, .032f, 0xf4f0e8);
   }
  }

  M face = torso * at(.015f, 0, .685f) * ry(pose * .60f + .022f * sinf(t * 2.8f)) * rz(lookYaw + .028f * sinf(t * 2.3f));
  B(face, 0, 0, .01f, .39f, .42f, .40f, 0xffc394);
  B(face, .01f, 0, -.01f, .43f, .38f, .34f, 0xffc698);
  B(face, 0, 0, -.02f, .36f, .46f, .34f, 0xfdb98a);
  B(face, .04f, 0, -.185f, .31f, .34f, .075f, 0xf8b482);
  B(face, .225f, 0, -.058f, .048f, .044f, .044f, 0xf4a678);
  B(face, .240f, 0, -.068f, .028f, .034f, .026f, 0xf8b286);

  for (int s : {-1, 1}) {
   B(face, .01f, s * .238f, -.045f, .078f, .052f, .095f, 0xf4a87a);
   B(face, .212f, s * .148f, -.092f, .018f, .078f, .034f, 0xfc9880);
   float blink = fabsf(sinf(t * 1.7f + .2f));
   float y = s * .104f;
   if (blink < .07f || feeling > .82f) {
    B(face, .222f, y, -.018f, .022f, .074f, .018f, 0x2a1b24);
    for (int k : {-1, 1}) B(face, .218f, y + k * .034f, -.032f, .018f, .018f, .020f, 0x2a1b24);
   } else {
    B(face, .216f, y, -.016f, .016f, .092f, .096f, 0xfff8f0);
    B(face, .224f, y - s * .006f, -.018f, .020f, .064f, .086f, 0x24161a);
    B(face, .232f, y - s * .006f, -.044f, .010f, .052f, .022f, 0x5c362c);
    B(face, .236f, y - .016f, .006f, .012f, .024f, .026f, 0xffffff);
    B(face, .236f, y + .014f, -.034f, .010f, .012f, .012f, 0xffeedc);
    B(face, .220f, y, .036f, .024f, .098f, .016f, 0x24161a);
    if (feeling < -.55f) {
     float drip = fmodf(t * 1.3f + s + 1.f, 1.f);
     B(face, .234f, y, -.068f - drip * .068f, .018f, .024f, .030f, 0x9ce8fc);
    }
   }
   box(face * at(.222f, y, .072f) * rx(.22f * min(0.f, feeling) * s), {}, {.024f, .076f, .022f}, 0x2a222c);
  }
  if (feeling < -0.45f) {
   B(face, .212f, 0, -.136f, .022f, .062f, .038f, 0x5c242c);
   B(face, .218f, 0, -.148f, .016f, .044f, .014f, 0xc8646a);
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
  B(face, .10f, .04f, .305f, .10f, .12f, .075f, h3);
  B(face, -.12f, -.04f, .315f, .13f, .14f, .080f, h2);
  const float bangLen[9] = {.11f, .15f, .09f, .16f, .21f, .14f, .11f, .16f, .10f};
  for (int i = 0; i < 9; i++) {
   float yy = (i - 4) * .054f, le = bangLen[i];
   B(face, .185f + (i == 4 ? .025f : 0.f), yy, .215f - le * .42f, .095f, .056f, le, (i % 3 == 0 ? h3 : (i % 2 ? h2 : h1)));
  }
  for (int s : {-1, 1}) {
   B(face, .04f, s * .245f, .09f, .16f, .065f, .19f, h2);
   B(face, -.07f, s * .255f, .02f, .18f, .062f, .24f, h1);
   B(face, .11f, s * .232f, .03f, .07f, .048f, .14f, h3);
  }
  mat = 0;
 }

 // === CHARACTER 2: MICRO-VOXEL DAD (Exact match to EP002 Thumbnail! Blue plaid + brown baker apron + round glasses + graying hair!) ===
 void dad(M m, float pose, float feeling, float armReach, float walk, float lookYaw,
          bool holdBasket = false, bool sitting = false, bool kneeling = false) {
  mat = 2;
  float cycle = walk * tau;
  float bob = (sitting || kneeling || walk < 0) ? 0.f : .022f * abs(cosf(cycle));
  float baseZ = sitting ? .42f : (kneeling ? .44f : (.82f + bob));
  M h = m * at(0, 0, baseZ);
  M torso = h * ry(pose * .36f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };

  // Blue plaid collared shirt core + stepped plaid pattern
  int shA = 0x5c96c6, shB = 0x7cb2dc, shDk = 0x4274a0;
  int apA = 0x7d4c2d, apB = 0x693e23, apDk = 0x54301a;

  // Dark trousers pelvis
  B(h, 0, 0, 0, .28f, .40f, .18f, 0x2d384c);
  // Shirt torso
  B(torso, 0, 0, .27f, .29f, .42f, .48f, shA);
  for (int k = -1; k <= 1; k++) B(torso, 0, k * .12f, .27f, .296f, .045f, .46f, shB);
  for (int k = 0; k < 3; k++) B(torso, 0, 0, .14f + k * .14f, .298f, .426f, .035f, shDk);
  // White-blue shirt collar & solid neck into head!
  B(torso, .02f, 0, .51f, .24f, .30f, .072f, 0x8ec0e6);
  B(torso, .01f, 0, .585f, .17f, .17f, .12f, 0xf2b588);

  // Brown leather baker apron (chest bib, shoulder straps, brass rings, waist tie & front pocket!)
  B(torso, .148f, 0, .18f, .036f, .34f, .42f, apA);
  B(torso, .155f, 0, .34f, .028f, .28f, .16f, apB);
  if (!sitting && !kneeling) B(torso, .148f, 0, -.09f, .036f, .36f, .20f, apA); // lower apron skirt
  for (int s : {-1, 1}) {
   B(torso, .135f, s * .115f, .46f, .052f, .042f, .14f, apDk); // apron strap
   B(torso, .162f, s * .115f, .395f, .022f, .030f, .030f, 0xe8b848); // brass ring buckle!
   B(torso, .164f, s * .088f, .11f, .024f, .125f, .115f, apB); // apron pockets
  }
  B(torso, 0, 0, .06f, .315f, .445f, .055f, apDk); // waist strap

  for (int s : {-1, 1}) {
   M side = torso * at(0, s * .27f, .44f);
   float a = holdBasket ? -0.58f : (sitting ? (-.58f - armReach * .55f) : (kneeling ? (-.78f - armReach * .35f) : (walk >= 0 ? .50f * cosf(cycle) * s : (-.15f - armReach * .95f))));
   M upper = side * ry(a) * rx(.10f * s);
   B(upper, 0, 0, -.11f, .135f, .135f, .25f, shA);
   B(upper, 0, 0, -.12f, .140f, .140f, .06f, shB);
   M fore = upper * at(0, 0, -.21f) * ry(holdBasket ? -0.58f : (sitting ? -.38f : (-.24f - armReach * .40f)));
   B(fore, 0, 0, -.05f, .125f, .125f, .10f, shB); // rolled sleeve cuff
   B(fore, 0, 0, -.14f, .108f, .112f, .14f, 0xf2b588); // forearm
   B(fore, 0, 0, -.228f, .102f, .106f, .102f, 0xf8be92); // hand
   B(fore, .038f, -s * .036f, -.220f, .036f, .032f, .046f, 0xeba97e);

   if (sitting) {
    beam(h, {0, s * .11f, 0}, {.28f, s * .11f, .02f}, .145f, .145f, 0x2c384d);
    beam(h, {.28f, s * .11f, .02f}, {.32f, s * .11f, -.36f}, .120f, .120f, 0x263144);
    B(h, .36f, s * .11f, -.39f, .23f, .13f, .085f, 0x5c3824);
   } else if (kneeling) {
    beam(h, {0, s * .115f, 0}, {.18f, s * .115f, -.37f}, .15f, .15f, 0x2c384d);
    beam(h, {.18f, s * .115f, -.37f}, {-.18f, s * .115f, -.39f}, .13f, .13f, 0x253042);
   } else {
    float ph = walk >= 0 ? fmod(cycle + (s == 1 ? pi : 0), tau) : 0.f;
    float fz = walk >= 0 ? .07f * max(0.f, sinf(ph)) : 0.f;
    float fx = walk >= 0 ? (ph < pi ? -.19f * cosf(ph) : .19f - .38f * (ph - pi) / pi) : 0.f;
    V ankle(fx, s * .11f, .10f + fz - .82f - bob);
    V knee = ankle * .5f + V(.03f + fz, .02f * s, .01f);
    beam(h, {0, s * .11f, -.04f}, knee, .142f, .142f, 0x2c384d);
    beam(h, knee, ankle, .120f, .120f, 0x253042);
    M foot = m * at(fx, s * .11f, fz);
    B(foot, .026f, 0, .060f, .24f, .135f, .095f, 0x5c3824);
    B(foot, .026f, 0, .015f, .25f, .142f, .030f, 0x36241a);
   }
  }

  // Optional woven basket of warm glowing baguettes in front of Dad!
  if (holdBasket) {
   M bk = torso * at(.34f, 0, .14f);
   mat = 1;
   B(bk, 0, 0, -.04f, .26f, .44f, .16f, 0xb88244);
   B(bk, 0, 0, .04f, .29f, .48f, .045f, 0x9c6b32);
   mat = 2;
   for (int bi = -1; bi <= 1; bi++) {
    M bg = bk * at(0.01f, bi * .125f, .09f) * ry(-0.32f) * rz(bi * 0.14f);
    B(bg, 0, 0, 0, .13f, .10f, .28f, 0xe89c3c);
    B(bg, .04f, 0, .03f, .07f, .08f, .20f, 0xffbe54);
   }
   box(bk, {0, 0, .12f}, {.08f, .14f, .06f}, 0xffe490, 1); // warm bakery glow!
  }

  // === MICRO-VOXEL DAD HEAD, ROUND GLASSES & GRAYING NEAT HAIR ===
  M face = torso * at(.018f, 0, .815f) * ry(pose * .55f + .020f * sinf(t * 2.4f)) * rz(lookYaw + .024f * sinf(t * 2.0f));
  B(face, 0, 0, .01f, .40f, .43f, .41f, 0xf6be92);
  B(face, .01f, 0, -.01f, .44f, .39f, .35f, 0xf9c396);
  B(face, 0, 0, -.02f, .37f, .46f, .35f, 0xf0b588);
  B(face, .04f, 0, -.185f, .31f, .34f, .075f, 0xeba97d);
  B(face, .228f, 0, -.055f, .052f, .046f, .048f, 0xeaa072);

  for (int s : {-1, 1}) {
   B(face, .01f, s * .240f, -.045f, .078f, .052f, .096f, 0xeca476);
   B(face, .214f, s * .152f, -.092f, .018f, .076f, .032f, 0xf49880);
   float blink = fabsf(sinf(t * 1.5f + .6f));
   float y = s * .104f;
   if (blink < .07f || feeling > .88f) {
    B(face, .226f, y, -.016f, .020f, .072f, .016f, 0x2c1e22);
   } else {
    B(face, .218f, y, -.016f, .016f, .086f, .088f, 0xfff8f2);
    B(face, .226f, y - s * .005f, -.018f, .020f, .058f, .080f, 0x261a1c);
    B(face, .238f, y - .014f, .006f, .011f, .020f, .022f, 0xffffff);
    B(face, .222f, y, .032f, .024f, .092f, .015f, 0x261a1c);
   }
   // Signature thin round glasses frames! (Exact EP002 Thumbnail!)
   int gf = 0x5c4c40;
   B(face, .246f, y, .040f, .016f, .112f, .016f, gf);
   B(face, .246f, y, -.072f, .016f, .112f, .016f, gf);
   B(face, .246f, y - .052f, -.016f, .016f, .016f, .118f, gf);
   B(face, .246f, y + .052f, -.016f, .016f, .016f, .118f, gf);
   // Kind brows
   box(face * at(.224f, y, .074f) * rx(.12f * min(0.f, feeling) * s), {}, {.024f, .078f, .022f}, 0x3b3d46);
  }
  B(face, .246f, 0, -.005f, .016f, .062f, .016f, 0x5c4c40); // glasses bridge
  // Warm gentle Dad smile
  B(face, .218f, 0, -.136f, .018f, .078f, .016f, 0x8e4244);
  for (int s : {-1, 1}) B(face, .220f, s * .044f, -.128f + feeling * .014f, .016f, .020f, .016f, 0x8e4244);

  // Neat brushed-back dark hair with distinguished silver-gray temples!
  mat = 3;
  int dh1 = 0x2b2e38, dh2 = 0x393d4a, grH = 0x8c929e;
  B(face, -.04f, 0, .195f, .46f, .51f, .15f, dh1);
  B(face, -.02f, 0, .275f, .40f, .45f, .090f, dh2);
  B(face, -.19f, 0, -.01f, .14f, .48f, .34f, dh1);
  for (int i = 0; i < 6; i++)
   B(face, .165f, (i - 2.5f) * .076f, .215f, .12f, .072f, .090f, (i % 2 ? dh2 : dh1));
  for (int s : {-1, 1}) {
   B(face, .04f, s * .245f, .08f, .18f, .065f, .18f, grH); // silver-gray temples!
   B(face, -.08f, s * .252f, .02f, .16f, .060f, .22f, dh1);
  }
  mat = 0;
 }

 // === CHARACTER 3: MICRO-VOXEL GRANDMA (Silver bun hair, lilac knitted shawl, warm loving expression!) ===
 void grandma(M m, float pose, float feeling, bool sleeping = false, float headTilt = 0.f) {
  mat = 2;
  M h = m * at(0, 0, .44f); // seated warmly in armchair
  M torso = h * ry(pose * .32f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };

  // Cozy knitted quilt blanket draped over lap!
  B(h, .16f, 0, -.08f, .52f, .60f, .30f, 0xb8848c);
  B(h, .20f, 0, -.04f, .48f, .52f, .16f, 0xd4a498);
  // Warm cream cardigan + knitted lilac shawl draped across shoulders!
  B(torso, 0, 0, .24f, .27f, .40f, .44f, 0xeee0cc);
  B(torso, .02f, 0, .38f, .32f, .46f, .20f, 0x9b7bb8); // lilac shawl wrap!
  B(torso, .14f, 0, .26f, .04f, .34f, .24f, 0xb292cc); // shawl front drape
  B(torso, .01f, 0, .52f, .16f, .16f, .11f, 0xf4c29a); // solid neck

  // Gentle hands resting forward toward Dad's hands
  for (int s : {-1, 1}) {
   M upper = torso * at(0, s * .25f, .38f) * ry(-0.55f) * rx(.10f * s);
   B(upper, 0, 0, -.10f, .12f, .12f, .22f, 0x9b7bb8);
   M fore = upper * at(0, 0, -.19f) * ry(-0.42f);
   B(fore, 0, 0, -.08f, .11f, .11f, .16f, 0xeee0cc);
   B(fore, 0, 0, -.19f, .092f, .096f, .092f, 0xf6c69e);
  }

  // Micro-Voxel Grandma Head + Silver Bun Hair!
  M face = torso * at(.02f, 0, .745f) * ry(pose * .45f + (sleeping ? 0.14f : .018f * sinf(t * 2.0f))) * rz(headTilt);
  B(face, 0, 0, .01f, .38f, .41f, .39f, 0xf8c8a0);
  B(face, .01f, 0, -.01f, .42f, .37f, .33f, 0xfacca4);
  B(face, 0, 0, -.02f, .35f, .44f, .33f, 0xf2bf96);
  B(face, .04f, 0, -.180f, .29f, .32f, .070f, 0xedb88e);
  B(face, .220f, 0, -.052f, .044f, .038f, .040f, 0xebaa80);

  for (int s : {-1, 1}) {
   B(face, .01f, s * .232f, -.045f, .072f, .048f, .090f, 0xeeac82);
   B(face, .208f, s * .146f, -.088f, .018f, .076f, .032f, 0xf8a090);
   float y = s * .100f;
   if (sleeping || fabsf(sinf(t * 1.4f + .5f)) < .07f) {
    // Peaceful serene smiling closed eyes!
    B(face, .220f, y, -.018f, .022f, .074f, .016f, 0x4a383c);
    for (int k : {-1, 1}) B(face, .216f, y + k * .032f, -.028f, .018f, .018f, .016f, 0x4a383c);
   } else {
    B(face, .214f, y, -.016f, .016f, .082f, .082f, 0xfff8f2);
    B(face, .222f, y - s * .005f, -.018f, .020f, .054f, .074f, 0x322428);
    B(face, .234f, y - .014f, .005f, .011f, .020f, .022f, 0xffffff);
    B(face, .218f, y, .030f, .022f, .086f, .014f, 0x322428);
   }
   B(face, .220f, y, .064f, .020f, .070f, .018f, 0xc8ccd6); // soft silver brows
  }
  B(face, .214f, 0, -.132f, .018f, .068f, .015f, 0xb85860);
  for (int s : {-1, 1}) B(face, .216f, s * .038f, -.126f + feeling * .014f, .016f, .018f, .015f, 0xb85860);

  // Soft silver-white hair + neat back bun + warm wooden hairpin!
  mat = 3;
  int s1 = 0xd8dce4, s2 = 0xe8ecf4, s3 = 0xc2c7d2;
  B(face, -.045f, 0, .185f, .44f, .50f, .155f, s1);
  B(face, -.035f, 0, .260f, .36f, .42f, .088f, s2);
  B(face, -.185f, 0, -.01f, .14f, .48f, .34f, s3);
  B(face, -.285f, 0, .06f, .18f, .22f, .20f, s2); // cozy silver bun!
  B(face, -.27f, .10f, .11f, .04f, .16f, .04f, 0xd89c46); // gold hairpin
  for (int s : {-1, 1}) {
   B(face, .05f, s * .238f, .06f, .18f, .068f, .20f, s2);
   B(face, .16f, s * .14f, .175f, .14f, .20f, .11f, s1);
  }
  mat = 0;
 }

 // === CHARACTER 4: MICRO-VOXEL TOWNSFOLK (Colorful lively residents with optional hands-on-mouth panic!) ===
 void citizen(M m, float walk, int coatCol, int hairCol, int style = 0, bool coverMouth = false, float talkBounce = 0.f) {
  mat = 2;
  float cy = walk * tau;
  float bob = walk >= 0 ? .024f * abs(cosf(cy)) : 0.f;
  M h = m * at(0, 0, .78f + bob);
  int coatDk = ((int(((coatCol >> 16) & 255) * 0.80f) << 16) | (int(((coatCol >> 8) & 255) * 0.80f) << 8) | int((coatCol & 255) * 0.80f));
  int scarfCol = (style == 0) ? 0xe4be6a : (style == 1 ? 0xf2e4d0 : 0x5c8c82);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };

  if (style == 1) {
   for (int tier = 0; tier < 4; tier++)
    B(h, 0, 0, -.28f + tier * .085f, .34f - tier * .016f, .44f - tier * .020f, .090f, (tier % 2 ? 0x9c7c6e : 0x8a6c60));
  } else {
   B(h, 0, 0, .02f, .29f, .40f, .12f, coatDk);
  }
  B(h, -.005f, 0, .30f, .235f, .24f, .44f, 0xf2e8d8);
  for (int s : {-1, 1}) {
   B(h, .012f, s * .104f, .18f, .275f, .198f, .27f, coatCol);
   B(h, .012f, s * .128f, .37f, .270f, .150f, .22f, coatCol);
   B(h, .132f, s * .072f, .36f, .036f, .048f, .20f, coatDk);
  }
  B(h, -.08f, 0, .28f, .14f, .40f, .48f, coatCol);
  B(h, .02f, 0, .485f, .25f, .32f, .082f, scarfCol);
  B(h, .01f, 0, .565f, .16f, .16f, .12f, 0xf4bd92);

  for (int s : {-1, 1}) {
   float a = coverMouth ? -1.45f : (walk >= 0 ? .50f * cosf(cy) * s : (-0.25f * talkBounce * sinf(t * 7.f + s)));
   M upper = h * at(0, s * .255f, .42f) * ry(a) * rx((coverMouth ? -0.45f : 0.10f) * s);
   B(upper, 0, 0, -.11f, .126f, .126f, .25f, coatCol);
   M fore = upper * at(0, 0, -.21f) * ry(coverMouth ? -1.15f : -.24f);
   B(fore, 0, 0, -.075f, .120f, .122f, .16f, coatCol);
   B(fore, 0, 0, -.165f, .128f, .128f, .042f, coatDk);
   B(fore, 0, 0, -.228f, .096f, .100f, .098f, 0xf8c298);

   float ph = walk >= 0 ? fmod(cy + (s == 1 ? pi : 0), tau) : 0.f;
   float fz = walk >= 0 ? .065f * max(0.f, sinf(ph)) : 0.f;
   float fx = walk >= 0 ? (ph < pi ? -.19f * cosf(ph) : .19f - .38f * (ph - pi) / pi) : 0.f;
   V ankle(fx, s * .105f, .10f + fz - .78f - bob);
   V knee = ankle * .5f + V(.03f + fz, .02f * s, .01f);
   beam(h, {0, s * .105f, -.05f}, knee, .136f, .136f, 0x354056);
   beam(h, knee, ankle, .114f, .114f, 0x2c364a);
   M foot = m * at(fx, s * .105f, fz);
   B(foot, .024f, 0, .060f, .23f, .13f, .096f, 0x5c3e2e);
   B(foot, .024f, 0, .015f, .24f, .138f, .030f, 0xe8e4dc);
  }

  M head = h * at(.015f, 0, .795f) * ry(.03f * sinf(t * 3.0f + m.p.x));
  B(head, 0, 0, .01f, .39f, .42f, .40f, 0xf8c498);
  B(head, .01f, 0, -.01f, .43f, .38f, .34f, 0xfac79c);
  B(head, 0, 0, -.02f, .36f, .45f, .34f, 0xf2bc90);
  B(head, .04f, 0, -.182f, .30f, .33f, .072f, 0xedb488);
  B(head, .224f, 0, -.055f, .046f, .040f, .042f, 0xeba478);

  for (int s : {-1, 1}) {
   B(head, .01f, s * .235f, -.045f, .076f, .050f, .092f, 0xeea67a);
   float y = s * .102f;
   B(head, .216f, y, -.016f, .016f, .086f, .090f, 0xfff8f2);
   B(head, .224f, y - s * .005f, -.018f, .020f, .058f, .080f, 0x261c22);
   B(head, .235f, y - .014f, .005f, .011f, .020f, .022f, 0xffffff);
   B(head, .220f, y, .032f, .024f, .090f, .015f, 0x261c22);
   box(head * at(.222f, y, .068f) * rx((coverMouth ? -0.22f : 0.f) * s), {}, {.022f, .072f, .018f}, hairCol);
  }
  float talkOpen = (talkBounce > 0.f && !coverMouth) ? (0.015f + 0.025f * fabsf(sinf(t * 11.f))) : 0.014f;
  B(head, .216f, 0, -.134f, .018f, .062f, talkOpen, 0x803840);

  mat = 3;
  B(head, -.045f, 0, .185f, .45f, .50f, .155f, hairCol);
  B(head, -.185f, 0, -.01f, .14f, .48f, .34f, hairCol);
  for (int s : {-1, 1}) B(head, .03f, s * .242f, .07f, .17f, .065f, .20f, hairCol);
  if (style == 1) {
   B(head, -.28f, 0, -.06f, .17f, .24f, .20f, hairCol);
   for (int s : {-1, 1}) B(head, .16f, s * .14f, .18f, .13f, .20f, .11f, hairCol);
  } else {
   B(head, -.03f, 0, .262f, .36f, .42f, .090f, hairCol);
   for (int i = 0; i < 6; i++) B(head, .180f, (i - 2.5f) * .070f, .190f, .09f, .066f, .105f, hairCol);
  }
  mat = 0;
 }

 void scene() {
  // Exact 10 scenes synced to EP002/timeline.json (59.917s, 1438 frames @ 24fps)
  if (t < 4.15f) {
   // === SCENE 1 (0.00..4.15s): HOOK — Golden sunlit bakery street with floating voxel word counters! ===
   sceneMode = 0;
   bakeryStreet();
   float bx = -1.2f + t * 0.38f;
   view({bx + 2.75f - .25f * sm(0, 4.15f, t), -2.45f, 1.52f}, {bx + .45f, 0.35f, 1.38f}, 0.94f, 0.65f);
   boy(at(bx, -0.35f, 0.f), 0.02f, 0.65f, 0.f, t * 0.92f, 0.15f, true);
   wordCounter({bx, -0.35f, 1.92f}, 64, 0, 0.95f);

   float c1x = 1.65f - t * 0.32f;
   citizen(at(c1x, 0.85f, 0.f) * rz(pi), t * 0.80f, 0x4b7856, 0x3b2a22, 0, false, 0.5f);
   wordCounter({c1x, 0.85f, 2.28f}, max(12, 48 - int(t * 2.2f)), 0, 0.92f);

   float c2x = 0.15f + t * 0.30f;
   citizen(at(c2x, 1.35f, 0.f), t * 0.76f, 0xc27848, 0x523426, 1, false, 0.6f);
   wordCounter({c2x, 1.35f, 2.28f}, max(18, 86 - int(t * 2.5f)), 0, 0.92f);

   citizen(at(2.9f - t * 0.25f, -0.75f, 0.f) * rz(pi), t * 0.74f, 0xb84044, 0x2c2224, 3);
   wordCounter({2.9f - t * 0.25f, -0.75f, 2.28f}, 14, 0, 0.90f);

  } else if (t < 10.60f) {
   // === SCENE 2 (4.15..10.60s): ZERO MUTE — Chatty red-jacket man drops 5->4->3->2->1->0 and loses his voice! ===
   sceneMode = 0;
   float s = t - 4.15f;
   bakeryStreet();
   bool isZero = (t >= 8.10f);
   int manCount = isZero ? 0 : max(1, 6 - int((t - 4.4f) / 0.72f));
   float zoom = sm(0.f, 6.45f, s);
   view({0.25f - 0.15f * zoom, -2.55f + 0.45f * zoom, 1.44f + 0.08f * zoom},
        {0.05f, 0.15f, 1.48f}, 1.04f + 0.14f * zoom, 0.78f);

   // Red-jacket citizen on right talking rapidly until hitting 0!
   citizen(at(0.55f, 0.20f, 0.f) * rz(pi + 0.35f), -1.f, 0xc44246, 0x3b2620, 3, isZero, isZero ? 0.f : 1.0f);
   wordCounter({0.55f, 0.20f, 2.28f}, manCount, isZero ? 2 : 0, isZero ? 1.15f : 1.0f);
   if (isZero) sparkles({0.55f, 0.20f, 2.26f}, t - 8.10f, 0xff4650, 0xff9a8a, 34);

   // Listener woman on left watching in surprise
   citizen(at(-0.62f, 0.15f, 0.f) * rz(-0.28f), -1.f, 0xc68a52, 0x4f3024, 1, false, 0.3f);
   wordCounter({-0.62f, 0.15f, 2.28f}, max(15, 22 - int(s * 0.9f)), 0, 0.95f);

   // Background passerby
   citizen(at(-3.2f + s * 0.42f, 1.75f, 0.f), t * 0.75f, 0x467268, 0x2a2a34, 0);
   wordCounter({-3.2f + s * 0.42f, 1.75f, 2.28f}, 71, 0, 0.85f);

  } else if (t < 16.65f) {
   // === SCENE 3 (10.60..16.65s): DAD'S BAKERY (Matches EP002 Thumbnail!) — Dad silently smiles with unbroken golden 100! ===
   sceneMode = 0;
   float s = t - 10.60f;
   bakeryStreet();
   float zoom = sm(0.f, 6.05f, s);
   view({-0.45f + 0.20f * zoom, -2.65f + 0.45f * zoom, 1.40f + 0.10f * zoom},
        {0.10f + 0.10f * zoom, 0.50f, 1.38f + 0.12f * zoom}, 1.00f + 0.14f * zoom, 0.78f);

   // Dad standing proudly in front of bakery holding golden bread basket — unbroken golden 100!
   float nod = 0.08f * sinf(s * 2.6f);
   dad(at(0.56f, 0.55f, 0.f) * rz(pi + 0.48f), 0.04f + nod, 0.85f, 0.1f, -1.f, -0.22f, true);
   wordCounter({0.56f, 0.55f, 2.38f}, 100, 1, 1.12f);

   // Boy on left with glowing lantern looking up puzzled at Dad's golden 100!
   boy(at(-0.62f, 0.10f, 0.f) * rz(-0.35f), -0.04f, 0.05f, 0.f, -1.f, 0.30f, true);
   wordCounter({-0.62f, 0.10f, 1.95f}, 64, 0, 0.95f);

   // Background happy customer walking past bakery
   float cx = -1.8f + s * 0.48f;
   citizen(at(cx, 2.10f, 0.f), t * 0.78f, 0x4c7c5c, 0x3b2a22, 0, false, 0.4f);
   wordCounter({cx, 2.10f, 2.28f}, max(18, 31 - int(s * 1.2f)), 0, 0.85f);

  } else if (t < 22.90f) {
   // === SCENE 4 (16.65..22.90s): DINNER 100 -> 97 — Dad serves food and whispers "Ăn đi con" (3 words!) ===
   sceneMode = 1;
   warmLightPos = {0.f, 0.1f, 1.78f};
   warmLightRad = 3.5f;
   float s = t - 16.65f;
   diningRoom();
   float pushBowl = sm(1.2f, 3.2f, s);
   int dadNum = (t < 21.45f) ? 100 : (t < 21.82f ? 99 : (t < 22.18f ? 98 : 97));
   view({-0.04f + 0.18f * sm(0, 6.25f, s), -3.25f + 0.30f * sm(0, 6.25f, s), 1.54f},
        {0.02f, 0.10f, 1.15f}, 0.88f + 0.08f * sm(0, 6.25f, s), 0.70f);

   boy(at(-0.94f, 0.1f, 0.f), 0.04f, 0.30f - 0.50f * sm(4.8f, 6.2f, s), 0.12f, -1.f, 0.f, false, true);
   wordCounter({-0.94f, 0.1f, 1.76f}, 52, 0, 0.86f);

   dad(at(0.94f, 0.1f, 0.f) * rz(pi), 0.12f, 0.86f, 0.42f * pushBowl, -1.f, 0.f, false, true);
   wordCounter({0.94f, 0.1f, 2.02f}, dadNum, 1, 1.05f);
   if (t >= 21.45f) sparkles({0.94f, 0.1f, 2.00f}, t - 21.45f, 0xffe066, 0xffaa44, 34);

   // Steaming bowl pushed from Dad to Boy
   mat = 6;
   float fullX = 0.12f - 0.48f * pushBowl;
   box(at(fullX, 0.1f, 0.68f), {}, {.26f, .26f, .12f}, 0xe6823c);
   box(at(fullX, 0.1f, 0.74f), {}, {.22f, .22f, .05f}, 0xffcb66);
   for (int k = 0; k < 4; k++) {
    float st = fmodf(t * 0.7f + k * 0.25f, 1.f);
    box(at(fullX + .03f * sinf(t * 3 + k), 0.1f, 0.80f + st * 0.24f), {}, {.034f, .034f, .042f}, 0xffffff, 1);
   }
   box(at(0.42f, 0.1f, 0.67f), {}, {.20f, .20f, .10f}, 0xe8e4dc);

  } else if (t < 28.80f) {
   // === SCENE 5 (22.90..28.80s): BOY HURT — Dad's 97 stays frozen, Boy steps away sadly from table! ===
   sceneMode = 1;
   warmLightPos = {0.f, 0.1f, 1.78f};
   warmLightRad = 3.5f;
   float s = t - 22.90f;
   diningRoom();
   float walkOff = max(0.f, s - 2.4f) * 0.48f;
   float bx = -0.94f - walkOff;
   float by = (s < 2.4f) ? 0.10f : (-0.42f - 0.12f * sm(2.4f, 3.2f, s));
   view({-0.18f - 0.25f * sm(0, 5.9f, s), -3.20f, 1.48f},
        {-0.05f - 0.25f * sm(2.4f, 5.9f, s), 0.05f, 1.18f}, 0.88f, 0.76f);

   dad(at(0.94f, 0.1f, 0.f) * rz(pi), 0.08f, 0.35f, 0.05f, -1.f, 0.f, false, true);
   wordCounter({0.94f, 0.1f, 2.02f}, 97, 1, 1.04f);

   if (s < 2.4f) {
    boy(at(-0.94f, 0.1f, 0.f), 0.16f, -0.88f, 0.f, -1.f, -0.35f * sm(0.4f, 2.0f, s), false, true);
    wordCounter({-0.94f, 0.1f, 1.76f}, 52, 0, 0.86f);
   } else {
    boy(at(bx, by, 0.f) * rz(pi + 0.18f), 0.14f, -0.92f, 0.f, (s - 2.4f) * 0.90f, 0.f, false, false);
    wordCounter({bx, by, 1.92f}, 52, 0, 0.86f);
   }

  } else if (t < 34.35f) {
   // === SCENE 6 (28.80..34.35s): NIGHT PEEK — Boy with lantern walks up to warm glowing doorway opening inward! ===
   sceneMode = 2;
   warmLightPos = {0.45f, 0.80f, 1.15f};
   warmLightRad = 4.0f;
   float s = t - 28.80f;
   float doorOpen = 0.55f + 0.65f * sm(2.0f, 4.5f, s);
   grandmaRoom(doorOpen);
   float walkP = sm(0.f, 2.8f, s);
   float bx = -2.45f + 0.82f * walkP;
   view({-3.35f + 0.65f * sm(0, 5.5f, s), -0.45f + 0.45f * sm(0, 5.5f, s), 1.36f},
        {-0.20f + 0.55f * sm(1.5f, 5.5f, s), 0.55f, 1.16f}, 0.94f, 0.74f);

   boy(at(bx, 0.12f, 0.f) * rz(0.24f), 0.08f, -0.25f, 0.f, s < 2.8f ? s * 0.82f : -1.f, 0.15f, true);
   grandma(at(0.92f, 0.85f, 0.f) * rz(pi + 0.42f), 0.04f, 0.65f, false, 0.1f);
   dad(at(-0.08f, 0.68f, 0.f) * rz(-0.18f), 0.14f, 0.88f, 0.38f, -1.f, 0.f, false, false, true);
   wordCounter({-0.08f, 0.68f, 2.02f}, 82, 1, 0.96f);

  } else if (t < 40.45f) {
   // === SCENE 7 (34.35..40.45s): GRANDMA REVEAL — Side-front 3/4 view showing BOTH Dad's warm face & Grandma's loving smile! ===
   sceneMode = 3;
   warmLightPos = {1.55f, 1.15f, 1.15f};
   warmLightRad = 4.0f;
   warmLightStr = 1.05f;
   float s = t - 34.35f;
   grandmaRoom(1.15f);
   int dadNum = max(34, 78 - int(s * 7.2f));
   float zoom = sm(0.f, 6.1f, s);
   view({0.05f + 0.18f * zoom, -2.15f + 0.32f * zoom, 1.38f},
        {0.25f, 0.72f, 1.24f}, 0.94f + 0.10f * zoom, 0.74f);

   grandma(at(0.92f, 0.85f, 0.f) * rz(pi + 0.42f), 0.06f, 0.72f, false, 0.14f);
   dad(at(-0.06f, 0.68f, 0.f) * rz(-0.22f), 0.14f + 0.03f * sinf(t * 3.5f), 0.90f, 0.48f, -1.f, -0.05f, false, false, true);
   wordCounter({-0.06f, 0.68f, 2.04f}, dadNum, 1, 1.08f);
   sparkles({-0.06f, 0.68f, 2.02f}, fmodf(s, 1.4f), 0xffe274, 0xffaa48, 22);

   // Boy peeking astonished from open left doorway!
   boy(at(-1.05f, 0.25f, 0.f) * rz(0.28f), 0.06f, -0.35f, 0.f, -1.f, 0.10f, true);

  } else if (t < 48.20f) {
   // === SCENE 8 (40.45..48.20s): ALZHEIMER TWIST — Intimate 3/4 two-shot of Dad (glasses visible!) & Grandma recognizing him! ===
   sceneMode = 3;
   warmLightPos = {1.55f, 1.15f, 1.15f};
   warmLightRad = 4.2f;
   warmLightStr = 1.10f;
   float s = t - 40.45f;
   grandmaRoom(1.15f);
   int dadNum = max(4, 32 - int(s * 3.8f));
   float push = sm(0.f, 7.75f, s);
   view({0.28f + 0.14f * push, -1.72f + 0.28f * push, 1.36f},
        {0.42f, 0.76f, 1.24f + 0.04f * push}, 1.04f + 0.12f * push, 0.80f);

   grandma(at(0.92f, 0.85f, 0.f) * rz(pi + 0.42f), 0.05f, 0.35f + 0.55f * sm(1.5f, 5.5f, s), false, 0.14f);
   dad(at(-0.04f, 0.68f, 0.f) * rz(-0.22f), 0.13f + 0.03f * sinf(t * 3.8f), 0.92f, 0.52f, -1.f, -0.05f, false, false, true);
   wordCounter({-0.04f, 0.68f, 2.04f}, dadNum, 1, 1.10f);
   sparkles({-0.04f, 0.68f, 2.02f}, fmodf(s, 1.25f), 0xffe880, 0xffb858, 24);

  } else if (t < 53.65f) {
   // === SCENE 9 (48.20..53.65s): FINAL 3 WORDS ("Con yêu mẹ": 3 -> 2 -> 1 -> 0 GOLD!) — Grandma sleeps peacefully! ===
   sceneMode = 3;
   warmLightPos = {1.35f, 1.05f, 1.18f};
   warmLightRad = 4.5f;
   warmLightStr = 1.22f;
   float s = t - 48.20f;
   grandmaRoom(1.15f);
   int dadNum = (t < 49.55f) ? 3 : (t < 50.00f ? 2 : (t < 50.45f ? 1 : 0));
   bool reachedZero = (t >= 50.45f);
   float push = sm(0.f, 5.45f, s);
   view({0.34f + 0.10f * push, -1.52f + 0.18f * push, 1.36f},
        {0.44f, 0.76f, 1.26f}, 1.08f + 0.10f * push, 0.84f);

   grandma(at(0.92f, 0.85f, 0.f) * rz(pi + 0.42f), 0.08f, 0.95f, reachedZero, 0.16f);
   dad(at(-0.02f, 0.68f, 0.f) * rz(-0.22f), 0.15f, 0.95f, 0.56f, -1.f, -0.05f, false, false, true);
   wordCounter({-0.02f, 0.68f, 2.06f}, dadNum, 1, reachedZero ? 1.22f : 1.14f);
   if (reachedZero) {
    sparkles({-0.02f, 0.68f, 2.04f}, t - 50.45f, 0xfff096, 0xffbd48, 52);
   }

  } else {
   // === SCENE 10 (53.65..59.92s): HEARTWARMING ENDING HUG & CTA — Boy steps in and hugs Dad warmly beside peaceful Grandma! ===
   sceneMode = 3;
   float s = t - 53.65f;
   float walkIn = sm(0.f, 1.65f, s);
   float hugP = sm(1.50f, 2.25f, s);
   warmLightPos = {0.45f, 0.75f, 1.22f};
   warmLightRad = 4.8f;
   warmLightStr = 1.28f;
   grandmaRoom(1.15f);

   float pull = sm(1.8f, 6.2f, s);
   view({0.02f - 0.18f * pull, -2.18f - 0.35f * pull, 1.44f + 0.14f * pull},
        {0.25f, 0.74f, 1.24f + 0.08f * pull}, 0.96f, 0.68f);

   handheldLantern({-0.88f, 0.05f, 0.25f}, 0.3f, 0.85f);
   grandma(at(0.92f, 0.85f, 0.f) * rz(pi + 0.42f), 0.08f, 0.95f, true, 0.16f);
   dad(at(-0.02f, 0.68f, 0.f) * rz(-0.22f), 0.15f, 0.95f, 0.52f, -1.f, -0.30f * hugP, false, false, true);

   float bx = -1.05f + 0.62f * walkIn;
   float by = 0.35f + 0.25f * walkIn;
   boy(at(bx, by, 0.f) * rz(0.18f), 0.18f * hugP, 0.96f, 0.62f * hugP, s < 1.60f ? s * 1.25f : -1.f, 0.08f);

   float hv = sm(1.4f, 2.4f, s);
   heartVoxel({0.30f, 0.74f, 2.02f + 0.16f * hv + 0.025f * sinf(s * 4.f)}, hv);
   for (int k = 0; k < 40; k++) {
    float ang = k * 2.4f + s * 0.45f;
    float rr = 0.40f + 1.25f * ((k * 7) % 13) / 12.f;
    float zz = fmodf(0.35f + k * 0.12f + s * 0.24f, 2.6f);
    box(at(0.30f + cosf(ang) * rr, 0.72f + sinf(ang) * rr, zz), {}, {.022f, .022f, .022f}, (k % 2 ? 0xffe485 : 0xffb058), 1);
   }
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
