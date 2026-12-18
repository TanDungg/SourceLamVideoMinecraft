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
V sun = V(-.45f, -.32f, .78f).unit();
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
 float bend = 0, look = 0, glowWarmth = 0;
 V lightA{0, 0, -50}, lightB{0, 0, -50};
 float strA = 0, strB = 0;
 mt19937 gen{5011};
 float rd(float a = 0, float b = 1) { return a + (b - a) * (gen() / 4294967296.f); }
 int pick(initializer_list<int> a) { return *(a.begin() + gen() % a.size()); }
 int mat = 0;

 void box(M m, V p, V d, int c, int flag = 0, float k = 1) { boxes.push_back({m * M(p), d * .5f, col(c) * k, flag, mat}); }
 void beam(M b, V p, V q, float w, float h, int c, int flag = 0) {
  V a = (q - p).unit(), n = (abs(a.z) > .96f ? X : Z).cross(a).unit();
  box(b * M((p + q) * .5f, a, n, a.cross(n)), {}, V((q - p).len() + .006f, w, h), c, flag);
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
   float b0 = (x0 + .5f - a.x) * u + (j + .5f - a.y) * v, c0 = (x0 + .5f - a.x) * r + (j + .5f - a.y) * s;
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
   if (pass == 2 && (abs(cv.x) > 9.5f + rad || abs(cv.y) > 9.5f + rad)) continue;
   V ax = b.m.x * d.x, ay = b.m.y * d.y, az = b.m.z * d.z, v[8];
   for (int i = 0; i < 8; i++) v[i] = a.pr(p + ax * (i & 1 ? 1 : -1) + ay * (i & 2 ? 1 : -1) + az * (i & 4 ? 1 : -1));
   static const int Q[6][4] = {{1,3,7,5},{0,4,6,2},{2,6,7,3},{0,1,5,4},{4,5,7,6},{0,2,3,1}};
   V N[6] = {b.m.x, -b.m.x, b.m.y, -b.m.y, b.m.z, -b.m.z};
   V U[6] = {b.m.y, b.m.y, b.m.x, b.m.x, b.m.x, b.m.x};
   V Vv[6] = {b.m.z, b.m.z, b.m.z, b.m.z, b.m.y, b.m.y};
   float Du[6] = {d.y, d.y, d.x, d.x, d.x, d.x};
   float Dv[6] = {d.z, d.z, d.z, d.z, d.y, d.y};
   for (int f = 0; f < 6; f++) {
    const int* q = Q[f];
    if (pass == 0 && N[f].dot(p + N[f] * (f < 2 ? d.x : f < 4 ? d.y : d.z) - a.p) >= 0) continue;
    if (pass == 2 && N[f].dot(sun) <= 0) continue;
    V s[8]; int m = 0;
    for (int i = 0; i < 4; i++) {
     V A = v[q[i]], B = v[q[(i + 1) & 3]]; bool ia = A.z > .02f, ib = B.z > .02f;
     if (ia) s[m++] = A;
     if (ia != ib) s[m++] = A + (B - A) * ((.02f - A.z) / (B.z - A.z));
    }
    if (m < 3) continue;
    int id = 0;
    if (pass == 0) {
     id = (int)faces.size();
     faces.push_back({N[f], b.c, b.flag, b.mat, p + N[f] * (f < 2 ? d.x : f < 4 ? d.y : d.z), U[f], Vv[f], Du[f], Dv[f]});
    }
    for (int i = 0; i < m; i++) s[i] = a.proj(s[i]);
    for (int i = 1; i < m - 1; i++) tri(s[0], s[i], s[i + 1], buf, a.w, a.h, id);
   }
  }
 }

 V sky(V r) {
  float h = sat(r.z * 1.45f + .18f);
  V base = mix(V(114, 92, 138), V(42, 54, 108), sm(0.f, .42f, h));
  base = mix(base, V(18, 28, 66), sm(.38f, .92f, h));
  float st = tile(floorf(r.x * 84.f), floorf(r.z * 84.f + r.y * 42.f));
  if (r.z > .12f && st > .955f) base = base + V(240, 226, 195) * (0.6f + 0.4f * sinf(t * 3.f + st * 40.f));
  return base;
 }

 V lit(const Face& f, V p, V r, float z, float ao) {
  if (f.flag == 1) return f.c;
  float s = 0;
  V q = sc.pr(p + f.n * .022f + sun * .018f);
  if (q.z > .1f) {
   V u = sc.proj(q);
   int cx = int(u.x), cy = int(u.y);
   for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
    int Xx = cx + i, Yy = cy + j;
    s += (Xx >= 0 && Xx < SH && Yy >= 0 && Yy < SH && sh[Yy * SH + Xx].d > u.z + .000015f) ? 0 : 1;
   }
   s /= 9.f;
  } else s = 1;
  float nd = max(0.f, f.n.dot(sun)), b = sat(.5f + .5f * f.n.z);
  V amb = mix(V(.38f, .36f, .52f), V(.64f, .64f, .82f), b) * (.70f + .30f * ao);
  V c = f.c * (amb * .72f + V(.88f, .86f, 1.05f) * (nd * s * .42f));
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
   c = c * (1 + amp * (1 - sm(.009f, .034f, fw)) + .09f * (up - .5f) + amount * (.072f * light - .025f));
   c = c + V(32, 28, 36) * (edge * (.25f + b) + amount * (.32f + max(0.f, light) * .85f));
  }
  auto addPt = [&](V lp, float lstr, float rad) {
   if (lstr <= 0.01f) return;
   V lv = lp - p; float ld = lv.len();
   float fall = 1.f - sm(0.08f, rad, ld); fall *= fall;
   float ndl = max(0.38f, f.n.dot(lv * (1.f / max(.01f, ld))));
   c = c + V(148, 92, 30) * (fall * ndl * lstr);
  };
  addPt(lightA, strA, 4.6f);
  addPt(lightB, strB, 4.8f);
  V tint = mix(V(.80f, .82f, .96f), V(.98f, .90f, .86f), glowWarmth);
  c = c * tint + V(10, 10, 18);
  float haze = 1 - expf(-max(0.f, z - 5.5f) * .022f);
  return mix(c, V(72, 68, 106), haze);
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
  bend = 0; look = 0; glowWarmth = 0.25f;
  lightA = {2.4f, 2.2f, 2.2f}; strA = 1.0f;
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
   c = c * (1 - .19f * (U * U + v * v));
   for (int l = 0; l < 3; l++) { float& q = (&c.x)[l]; if (q > 228) q = 228 + (q - 228) * 28.f / (28.f + q - 228); }
   out[i] = c;
  }
 }

 void boot(M m) {
  int prev = mat; mat = 6;
  auto b = [&](float x, float z, float sx, float sy, float sz, int c) { box(m, {x, 0, z}, {sx, sy, sz}, c); };
  b(.027f, .019f, .271f, .157f, .038f, 0xffedb5);
  b(.027f, .041f, .27f, .153f, .018f, 0xb22228);
  b(.02f, .074f, .253f, .15f, .06f, 0xe9322b);
  b(-.012f, .126f, .178f, .148f, .096f, 0xe72a25);
  b(-.013f, .183f, .184f, .158f, .043f, 0xfb3a26);
  mat = prev;
 }

 // === CANONICAL AN ===
 void kid(M m, float pose, float feeling, float liftArms = 0, float walk = -1.f) {
  mat = 2; bool stand = walk < 0; float cycle = walk * tau, bob = stand ? 0 : .024f * abs(cosf(cycle));
  M h = m * at(0, 0, .606f + bob);
  M torso = h * ry(pose * .35f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  B(h, 0, 0, 0, .248f, .348f, .168f, 0x284060);
  B(torso, 0, 0, .216f, .258f, .372f, .382f, 0xffb822);
  B(torso, 0, 0, .232f, .270f, .352f, .318f, 0xffc636);
  B(torso, 0, 0, .060f, .278f, .392f, .084f, 0xe48d16);
  B(torso, -.105f, 0, .378f, .185f, .430f, .148f, 0xe69214);
  B(torso, .020f, 0, .405f, .238f, .322f, .082f, 0xf69818);
  B(torso, .015f, 0, .488f, .168f, .168f, .105f, 0xf6b684);
  for (int s : {-1, 1}) {
   M side = torso * at(0, s * .226f, .330f);
   float a = liftArms > 0.05f ? (-0.75f - liftArms * 0.95f) : (stand ? -.18f : .60f * cosf(cycle) * s);
   M upper = side * ry(a) * rx(.15f * s);
   B(upper, 0, 0, -.086f, .128f, .130f, .220f, 0xffbe22);
   M fore = upper * at(0, 0, -.172f) * ry(liftArms > 0.05f ? -.35f : -.24f);
   B(fore, 0, 0, -.076f, .124f, .128f, .158f, 0xffbe22);
   B(fore, 0, 0, -.146f, .132f, .134f, .036f, 0xd9881b);
   B(fore, 0, 0, -.200f, .100f, .104f, .098f, 0xfab684);
   float ph = stand ? 0.f : fmod(cycle + (s == 1 ? pi : 0), tau);
   float footz = stand ? 0.f : .09f * max(0.f, sinf(ph));
   float footx = stand ? 0.f : (ph < pi ? -.20f * cosf(ph) : .2f - .4f * (ph - pi) / pi);
   V ankle(footx, s * .102f, .12f + footz - .606f - bob), knee = ankle * .5f + V(.038f + footz, .05f * s, .009f);
   beam(h, {0, s * .10f, 0}, knee, .148f, .147f, 0x344768); beam(h, knee, ankle, .120f, .122f, 0x2c3c5a);
   boot(m * at(footx, s * .102f, footz));
  }
  M face = torso * at(.017f, 0, .685f) * ry(pose * .60f + .02f * sinf(t * 3)) * rz(look + .03f * sinf(t * 2.5f));
  B(face, 0, 0, .01f, .40f, .43f, .41f, 0xffc394);
  B(face, .01f, 0, -.01f, .44f, .39f, .35f, 0xffc799);
  B(face, 0, 0, -.02f, .37f, .465f, .35f, 0xfdba8a);
  B(face, .228f, 0, -.058f, .050f, .044f, .044f, 0xf4a474);
  for (int s : {-1, 1}) {
   B(face, .01f, s * .242f, -.045f, .080f, .054f, .098f, 0xf4a87a);
   B(face, .216f, s * .150f, -.092f, .018f, .080f, .034f, 0xfc9480);
   float y = s * .106f;
   B(face, .220f, y, -.016f, .016f, .094f, .098f, 0xfff8f0);
   B(face, .228f, y - s * .006f, -.018f, .020f, .066f, .088f, 0x26161c);
   B(face, .240f, y - .016f, .006f, .012f, .024f, .026f, 0xffffff);
   B(face, .224f, y, .038f, .024f, .100f, .016f, 0x26161c);
  }
  B(face, .220f, 0, -.138f, .018f, .070f, .016f, 0x8c3842);
  for (int s : {-1, 1}) B(face, .222f, s * .042f, -.132f + feeling * .020f, .016f, .020f, .018f, 0x8c3842);
  mat = 3;
  int h1 = 0x2b1d26, h2 = 0x3a2832, h3 = 0x48323c;
  B(face, -.045f, 0, .190f, .45f, .50f, .16f, h1);
  B(face, -.030f, 0, .270f, .37f, .43f, .095f, h2);
  B(face, -.188f, 0, -.01f, .135f, .48f, .34f, h1);
  const float bangLen[9] = {.11f, .15f, .10f, .16f, .21f, .14f, .11f, .16f, .10f};
  for (int i = 0; i < 9; i++)
   B(face, .188f + (i == 4 ? .025f : 0.f), (i - 4) * .055f, .218f - bangLen[i] * .42f, .098f, .058f, bangLen[i], (i % 3 == 0 ? h3 : (i % 2 ? h2 : h1)));
  for (int s : {-1, 1}) { B(face, .04f, s * .248f, .09f, .16f, .065f, .19f, h2); B(face, -.07f, s * .258f, .02f, .18f, .062f, .24f, h1); }
  mat = 0;
 }

 // === CANONICAL FLUFFY MICRO-VOXEL PIP ===
 V puppy(M m, float phase, float tilt, float turn, float mouth, float ears, float joy = 0.9f) {
  mat = 4; bool running = phase >= 0; float cy = tau * phase;
  float bounce = running ? .045f * abs(cosf(cy)) : .008f * sinf(t * 4.3f);
  M body = m * at(0, 0, .333f + bounce) * ry(running ? .09f * sinf(cy * 2) : 0);
  auto b = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  int gold = 0xf4a83c, goldLt = 0xffc458, goldDk = 0xe08d28, cream = 0xffe4a8;
  b(body, 0, 0, 0, .51f, .288f, .254f, gold);
  b(body, .01f, 0, .02f, .44f, .312f, .210f, goldLt);
  b(body, .02f, 0, -.076f, .489f, .268f, .145f, cream);
  b(body, -.205f, 0, .012f, .155f, .265f, .236f, goldDk);
  b(body, .160f, 0, .046f, .212f, .316f, .246f, goldLt);
  for (int s : {-1, 1}) for (int i : {-1, 1}) {
   float k = cy + (i < 0 ? pi : 0) + (s < 0 ? pi : 0);
   M joint = body * at(i * .177f, s * .096f, -.042f);
   float ext = running ? (.136f * sinf(k)) : .012f * i;
   float pz = .046f + (running ? .106f * max(0.f, cosf(k)) : 0.f);
   V end = m({i * .185f + ext, s * .105f, pz});
   V knee = mix(end, joint.p, .55f) + body.x * (i < 0 ? .05f : -.021f);
   beam({}, joint.p, knee, .106f, .102f, gold); beam({}, knee, end, .084f, .084f, 0xf9c268);
   b(M(end, m.x, m.y, m.z), .022f, 0, 0, .134f, .102f, .088f, cream);
  }
  float wag = sinf(t * (10.f + joy * 5.f)) * (0.16f + 0.55f * joy);
  M tail = body * at(-.235f, 0, .085f) * rz(wag) * ry(-.35f + 0.85f * joy);
  b(tail, -.078f, 0, 0, .185f, .088f, .090f, gold);
  b(tail * at(-.142f, 0, 0) * ry(.45f), -.068f, 0, 0, .148f, .082f, .084f, cream);
  b(body, .205f, 0, .091f, .125f, .352f, .275f, 0x008b85);
  b(body, .212f, 0, .091f, .130f, .360f, .055f, 0x14b8ab);
  b(body, .260f, 0, -.026f, .034f, .098f, .098f, 0xffda50);
  M head = m * at(.256f, 0, .528f + bounce) * rz(turn) * ry(tilt);
  b(head, 0, 0, 0, .295f, .335f, .292f, 0xffbe50);
  b(head, .01f, 0, -.025f, .255f, .372f, .220f, 0xffca64);
  b(head, .145f, 0, .002f, .026f, .052f, .205f, cream);
  for (int s : {-1, 1}) {
   M ear = head * at(-.032f, s * .182f, .098f) * rx(s * (.16f + ears * .95f)) * ry(-.12f);
   b(ear, 0, 0, -.072f, .162f, .074f, .220f, s > 0 ? 0x8c4520 : 0xa85828);
   b(head, .152f, s * .088f, .016f, .018f, .082f, .086f, 0xfff8f0);
   b(head, .162f, s * .084f, .014f, .022f, .058f, .076f, 0x2a1820);
   b(head, .174f, s * .084f - .014f, .032f, .010f, .022f, .024f, 0xffffff);
  }
  b(head, .186f, 0, -.058f, .120f, .168f, .092f, 0xffe4a8);
  mat = 6; b(head, .244f, 0, -.024f, .062f, .096f, .054f, 0x2d1a24);
  mat = 4; b(head, .190f, 0, -.106f, .102f, .132f, .022f + mouth * .030f, 0x4f2432);
  if (mouth > .2f) b(head, .232f, 0, -.128f - mouth * .027f, .076f, .068f, .036f, 0xff7a80);
  mat = 0; return head({.245f, 0, -.105f});
 }

 // === CHARACTER 3: LITTLE GIRL IN CHERRY-RED QUILTED WINTER COAT & TWIN HAIR BUNS ===
 void lanternGirl(M m, float feeling, float liftArms) {
  mat = 2;
  M h = m * at(0, 0, .54f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  B(h, 0, 0, -.26f, .22f, .30f, .44f, 0x363240); // warm dark winter leggings
  for (int s : {-1, 1}) B(m, .02f, s * .095f, .07f, .20f, .13f, .14f, 0x764c34); // cozy brown winter boots
  B(h, 0, 0, .16f, .28f, .40f, .46f, 0xd8323e); // cherry-red quilted coat!
  B(h, .02f, 0, .38f, .26f, .38f, .09f, 0xf2b4b8); // soft pink fur collar trim
  for (int s : {-1, 1}) {
   M arm = h * at(0, s * .22f, .32f) * ry(-0.55f - liftArms * 1.05f) * rx(s * .16f);
   B(arm, 0, 0, -.14f, .115f, .115f, .28f, 0xe43c48);
   B(arm, 0, 0, -.30f, .095f, .095f, .095f, 0xffc69a);
  }
  M face = h * at(.015f, 0, .62f);
  B(face, 0, 0, 0, .38f, .40f, .38f, 0xffc69a);
  B(face, .20f, 0, -.05f, .04f, .04f, .04f, 0xf4a478);
  for (int s : {-1, 1}) {
   B(face, .196f, s * .14f, -.08f, .018f, .075f, .032f, 0xfc8e84);
   B(face, .198f, s * .098f, -.01f, .016f, .090f, .094f, 0xfff8f0);
   B(face, .206f, s * .098f, -.01f, .020f, .064f, .082f, 0x24161a);
   B(face, .218f, s * .098f - .015f, .01f, .012f, .024f, .024f, 0xffffff);
  }
  B(face, .198f, 0, -.128f, .018f, .066f, .016f, 0x8c3842);
  for (int s : {-1, 1}) B(face, .200f, s * .038f, -.124f + feeling * .018f, .016f, .020f, .018f, 0x8c3842);
  // Dark-brown hair with cute twin side buns & golden ribbons!
  mat = 3;
  B(face, -.04f, 0, .17f, .42f, .46f, .14f, 0x32201c);
  B(face, -.16f, 0, -.01f, .12f, .44f, .32f, 0x32201c);
  B(face, .17f, 0, .16f, .08f, .40f, .09f, 0x422c24); // cute front bangs
  for (int s : {-1, 1}) {
   B(face, -.02f, s * .25f, .18f, .16f, .16f, .16f, 0x3c2620); // twin hair buns!
   B(face, .02f, s * .21f, .18f, .07f, .06f, .18f, 0xffd24c); // golden bun ribbons!
  }
  mat = 0;
 }

 // === CHARACTER 4: KINDLY SILVER-HAIRED GRANDFATHER LANTERN MAKER ===
 void lanternGrandpa(M m, bool holdCandle) {
  mat = 2;
  M h = m * at(0, 0, .70f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  B(h, 0, 0, -.32f, .28f, .38f, .64f, 0x383a46);
  B(h, 0, 0, .24f, .34f, .48f, .56f, 0x364a78); // cozy navy-indigo festival cloak!
  B(h, .02f, 0, .48f, .30f, .46f, .10f, 0x485e94);
  for (int s : {-1, 1}) {
   M arm = h * at(0, s * .28f, .36f) * ry(holdCandle && s == -1 ? -1.15f : -0.35f);
   B(arm, 0, 0, -.14f, .13f, .13f, .28f, 0x364a78);
   B(arm, 0, 0, -.30f, .11f, .11f, .11f, 0xf6be94);
   if (holdCandle && s == -1) {
    V tip = arm({.04f, 0, -.34f});
    box(M(), tip + V(0, 0, .14f), {.04f, .04f, .24f}, 0xfff4d8);
    box(M(), tip + V(0, 0, .28f), {.07f, .07f, .10f}, 0xffe464, 1);
   }
  }
  M face = h * at(.02f, 0, .74f);
  B(face, 0, 0, 0, .38f, .40f, .38f, 0xf6be94);
  B(face, .20f, 0, -.04f, .05f, .06f, .05f, 0xe8a47c);
  B(face, .20f, 0, -.12f, .02f, .14f, .03f, 0x8c4246); // warm gentle grandfather smile
  for (int s : {-1, 1}) {
   B(face, .196f, s * .10f, .03f, .02f, .08f, .04f, 0x261e22); // happy squinting smile-eyes!
   B(face, .192f, s * .14f, -.06f, .02f, .07f, .03f, 0xf49888);
   B(face, -.03f, s * .21f, .06f, .18f, .06f, .20f, 0xe8ecf4); // silver hair
  }
  B(face, -.04f, 0, .20f, .44f, .46f, .12f, 0xedf0f6);
  B(face, -.17f, 0, .02f, .12f, .44f, .30f, 0xe4e8f0);
  mat = 0;
 }

 // === HERO PROP: RADIANT GLOWING SKY LANTERN ===
 void skyLantern(V pos, bool lit, float sc = 1.f, bool setLight = false) {
  M lm = at(pos.x, pos.y, pos.z) * rz(0.08f * sinf(t * 2.2f + pos.x));
  int bodyC = lit ? 0xff922e : 0xc89a78;
  int coreC = lit ? 0xffe478 : 0x9c765a;
  int fl = lit ? 1 : 0;
  box(lm, {0, 0, .20f * sc}, {.42f * sc, .42f * sc, .46f * sc}, bodyC, fl);
  box(lm, {0, 0, .14f * sc}, {.32f * sc, .32f * sc, .24f * sc}, coreC, fl);
  box(lm, {0, 0, -.03f * sc}, {.30f * sc, .30f * sc, .04f * sc}, 0x563822); // dark bamboo rim
  if (lit) box(lm, {0, 0, .02f * sc}, {.10f * sc, .10f * sc, .10f * sc}, 0xfff8c8, 1); // glowing inner flame!
  if (setLight && lit) { lightB = pos + V(0, 0, .15f * sc); strB = 1.65f; }
 }

 // === SETTING: ENCHANTED TWILIGHT MOUNTAIN STONE TERRACE & FLOATING SKY LANTERNS ===
 void lanternTerrace() {
  M I; mat = 0;
  // Ancient carved cobblestone mountain terrace floor (x = -6..6, y = -3.2..3.6)
  for (int i = -9; i <= 9; i++) for (int j = -4; j <= 5; j++)
   box(I, {i * .74f, j * .70f, -.045f}, {.72f, .68f, .09f}, pick({0x6a6e7c, 0x747886, 0x5f6472}));
  // Carved antique stone terrace balustrade overlooking the river valley (y = 3.55)!
  for (int i = -6; i <= 6; i++) {
   if (i % 2 == 0) box(I, {i * .88f, 3.55f, .46f}, {.26f, .26f, .92f}, 0x8a8e9c);
   else box(I, {i * .88f, 3.55f, .36f}, {.72f, .16f, .52f}, 0x7a7e8c);
  }
  box(I, {0, 3.55f, .86f}, {11.6f, .30f, .12f}, 0x969aa8);

  // Traditional Wooden Lantern Pavilion & Stall on RIGHT side (x = 2.65, y = 2.55) + overhanging corner beam on LEFT!
  mat = 1;
  box(I, {2.85f, 2.55f, 1.45f}, {2.65f, 1.95f, 2.9f}, 0x543422);
  box(I, {2.65f, 1.65f, .55f}, {2.45f, .52f, 1.1f}, 0x6e442c); // wooden lantern counter!
  // Stepped dark slate pavilion eaves!
  mat = 0;
  box(I, {2.75f, 2.45f, 3.10f}, {3.65f, 2.85f, .35f}, 0x3a4254);
  box(I, {2.75f, 2.45f, 3.48f}, {2.95f, 2.25f, .35f}, 0x444e64);
  box(I, {2.75f, 2.45f, 3.82f}, {2.05f, 1.65f, .30f}, 0x363e50);
  // Warm hanging pavilion lanterns!
  for (float lx : {1.45f, 2.55f, 3.65f}) {
   box(I, {lx, 1.45f, 2.35f}, {.26f, .26f, .34f}, 0xffcc58, 1);
   box(I, {lx, 1.45f, 2.35f}, {.16f, .16f, .20f}, 0xfff8c8, 1);
  }
  // Wooden courtyard lantern post on LEFT terrace (where the girl's lantern snags!)
  mat = 1;
  box(I, {-2.15f, 2.85f, 1.35f}, {.20f, .20f, 2.7f}, 0x5a3824);
  box(I, {-1.65f, 2.85f, 2.35f}, {1.15f, .16f, .16f}, 0x6c442c); // overhanging wooden beam!

  // Misty indigo pine hills & glowing shimmering river far below terrace!
  mat = 0;
  box(I, {-5.5f, 12.5f, .2f}, {9.5f, 3.5f, 3.8f}, 0x263652);
  box(I, {4.5f, 13.5f, .5f}, {9.5f, 3.5f, 4.4f}, 0x22304a);
  box(I, {-1.2f, 10.5f, -1.5f}, {14.f, 5.5f, .3f}, 0x2d4468);

  // 22 Enchanted Glowing Golden Sky Lanterns rising steadily across the twilight starry sky!
  for (int k = 0; k < 22; k++) {
   float sx = -5.2f + fmodf(k * 1.73f, 10.4f);
   float sy = 6.2f + (k % 5) * 1.65f;
   float sz = 1.6f + fmodf(k * 0.92f + t * (0.14f + (k % 3) * 0.04f), 8.2f);
   float sc = 0.55f + (k % 3) * 0.14f;
   skyLantern({sx + 0.18f * sinf(t + k), sy, sz}, true, sc, false);
  }
 }

 void scene() {
  gen.seed(5011);
  lanternTerrace();

  if (t < 7.0f) {
   // === ACT 1 (0..7.0s): NEW YEAR SKY LANTERN FESTIVAL — Girl & An admire rising lanterns; Pip sits happily! ===
   float u = sm(0.f, 7.0f, t);
   lanternGrandpa(at(2.15f, 1.15f, 0.f) * rz(-2.15f), false);
   kid(at(-0.25f, 0.55f, 0.f) * rz(-1.35f), -0.10f, 0.95f, 0.25f, -1.f);
   lanternGirl(at(0.75f, 0.55f, 0.f) * rz(-1.75f), 0.95f, 0.45f);
   puppy(at(-1.25f, 0.35f, 0.f) * rz(-0.75f), -1.f, -0.15f, 0.10f, 0.72f, 0.55f, 1.1f);
   skyLantern({0.30f, 0.22f, 0.86f + 0.04f * sinf(t * 2.f)}, true, 0.96f, true);
   glowWarmth = 0.75f;
   view(mix(V(0.15f, -2.55f, 1.45f), V(-0.15f, -1.95f, 1.32f), u),
        V(0.15f, 0.95f, 1.15f), 0.78f, 0.64f);

  } else if (t < 14.5f) {
   // === ACT 2 (7.0..14.5s): OH NO! Gust blows the girl's lantern into the wooden post beam — flame goes out & it falls! ===
   float gust = sm(7.2f, 11.2f, t);
   float fall = sm(11.4f, 14.3f, t);
   bool isLit = (t < 11.3f);
   glowWarmth = isLit ? 0.65f : 0.20f;
   lanternGrandpa(at(2.15f, 1.15f, 0.f) * rz(-2.25f), false);
   kid(at(-0.25f, 0.55f, 0.f) * rz(2.15f), -0.15f, isLit ? 0.25f : -0.65f, 0.15f, -1.f);
   lanternGirl(at(0.75f, 0.55f, 0.f) * rz(2.45f), isLit ? 0.10f : -0.85f, 0.10f);
   puppy(at(mixf(-1.25f, -1.55f, sm(10.5f, 14.5f, t)), mixf(0.35f, 1.65f, sm(10.5f, 14.5f, t)), 0.f) * rz(1.65f),
         t > 10.5f ? t * 2.1f : -1.f, -0.25f, 0.f, 0.55f, 0.55f, 0.9f);
   V snagP(-1.55f, 2.75f, 2.25f);
   V lp = (t < 11.3f) ? mix(V(0.55f, 0.22f, 1.15f), snagP, gust) : mix(snagP, V(-1.65f, 3.05f, 0.35f), fall);
   skyLantern(lp, isLit, 1.05f, isLit);
   view(mix(V(-0.15f, -1.95f, 1.32f), V(-0.65f, -0.85f, 1.55f), sm(7.0f, 14.5f, t)),
        mix(V(0.05f, 0.95f, 1.25f), lp, sm(8.0f, 12.0f, t)), 0.80f, 0.64f);

  } else if (t < 22.0f) {
   // === ACT 3 (14.5..22.0s): HEROIC CATCH! Pip leaps by the stone terrace railing, catches the lantern & trots back! ===
   bool caught = (t >= 17.8f);
   float retU = sm(18.0f, 21.8f, t);
   float px = caught ? mixf(-1.65f, -0.75f, retU) : mixf(-1.55f, -1.65f, sm(14.5f, 17.5f, t));
   float py = caught ? mixf(2.75f, 0.65f, retU) : mixf(1.65f, 2.75f, sm(14.5f, 17.5f, t));
   lanternGrandpa(at(2.15f, 1.15f, 0.f) * rz(-2.25f), false);
   kid(at(-0.25f, 0.55f, 0.f) * rz(2.15f), 0.05f, 0.75f, 0.f, -1.f);
   lanternGirl(at(0.75f, 0.55f, 0.f) * rz(2.55f), 0.65f, 0.f);
   V mouthP = puppy(at(px, py, 0.f) * rz(caught ? -1.15f : 1.65f), t * 2.1f, caught ? -0.10f : 0.15f, 0.f, 0.45f, 0.65f, 1.3f);
   if (!caught) skyLantern({-1.65f, 3.05f, 0.18f}, false, 0.95f, false);
   else skyLantern(mouthP + V(0, 0, -.05f), false, 0.88f, false);
   view({px - 1.35f, py - 1.85f, 1.25f}, {px + 0.15f, py + 0.15f, 0.50f}, 0.86f, 0.62f);

  } else if (t < 28.5f) {
   // === ACT 4 (22.0..28.5s): WARM RELIGHT! Grandfather lights the lantern flame; radiant orange glow fills every face! ===
   bool litNow = (t >= 25.0f);
   float relU = sm(25.0f, 27.5f, t);
   glowWarmth = 0.25f + 0.75f * relU;
   lanternGrandpa(at(1.35f, 0.95f, 0.f) * rz(-2.55f), true);
   kid(at(-0.15f, 0.65f, 0.f) * rz(-1.35f), 0.04f, 1.0f, 0.55f, -1.f);
   lanternGirl(at(0.72f, 0.65f, 0.f) * rz(-1.85f), 1.0f, 0.55f);
   puppy(at(-1.05f, 0.45f, 0.f) * rz(-0.75f), -1.f, -0.15f, 0.15f, 0.78f, 0.65f, 1.4f);
   skyLantern({0.28f, 0.26f, 0.88f}, litNow, 0.98f, litNow);
   if (!litNow) { lightB = {0.85f, 0.55f, 1.05f}; strB = 0.85f; }
   view(mix(V(0.25f, -1.75f, 1.22f), V(0.05f, -1.55f, 1.18f), sm(22.0f, 28.5f, t)),
        V(0.25f, 0.55f, 1.05f), 0.84f, 0.58f);

  } else if (t < 36.0f) {
   // === ACT 5 (28.5..36.0s): COVER-MATCHED RELEASE! An & Girl lift the radiant sky lantern together as Pip beams! ===
   float u = sm(28.5f, 36.0f, t);
   float rise = sm(31.8f, 36.0f, t);
   glowWarmth = 1.0f;
   lanternGrandpa(at(1.85f, 1.45f, 0.f) * rz(-1.85f), false);
   kid(at(-0.15f, 0.55f, 0.f) * rz(-1.35f), -0.14f * rise, 1.0f, 0.65f + 0.35f * rise, -1.f);
   lanternGirl(at(0.75f, 0.55f, 0.f) * rz(-1.75f), 1.0f, 0.65f + 0.35f * rise);
   puppy(at(-1.05f, 0.35f, 0.f) * rz(-0.85f), -1.f, -0.25f, 0.12f, 0.82f, 0.68f, 1.5f);
   V lp(0.28f - 0.18f * rise, 0.25f + 0.45f * rise, 0.90f + 1.95f * rise);
   skyLantern(lp, true, 1.02f, true);
   view(mix(V(0.05f, -1.85f, 1.22f), V(-0.10f, -2.25f, 1.38f), u),
        mix(V(0.15f, 0.65f, 1.15f), V(0.15f, 0.95f, 1.75f), rise), 0.78f, 0.62f);

  } else {
   // === ACT 6 (36.0..42.0s): GRAND TWILIGHT SKY LANTERN FINALE PULL-BACK! ===
   float u = sm(36.0f, 42.0f, t);
   glowWarmth = 0.95f;
   lanternGrandpa(at(1.85f, 1.45f, 0.f) * rz(-1.85f), false);
   kid(at(-0.15f, 0.55f, 0.f) * rz(-1.35f), -0.18f, 1.0f, 0.85f, -1.f);
   lanternGirl(at(0.75f, 0.55f, 0.f) * rz(-1.75f), 1.0f, 0.85f);
   puppy(at(-1.05f, 0.35f, 0.f) * rz(-0.85f), -1.f, -0.28f, 0.12f, 0.82f, 0.68f, 1.5f);
   V lp(0.10f - 0.45f * u, 0.70f + 1.45f * u, 2.93f + 2.55f * u);
   skyLantern(lp, true, 1.10f, true);
   view(mix(V(-0.10f, -2.25f, 1.38f), V(-0.25f, -4.15f, 2.05f), u),
        mix(V(0.15f, 0.95f, 1.75f), V(0.05f, 2.65f, 2.85f), u), 0.70f, 0.70f);
  }
 }
};

int main(int c, char** v) {
#ifdef _WIN32
 _setmode(_fileno(stdout), _O_BINARY);
#endif
 int w = c > 1 ? atoi(v[1]) : 540, h = w * 16 / 9;
 bool a = c > 2 && v[2][0] == 'a';
 int N = 42 * 24;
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
