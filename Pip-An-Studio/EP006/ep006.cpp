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
 float bend = 0, look = 0, glowWarmth = 0.f;
 V lightA = {0, 0, -50.f}; float strA = 0.f;
 V lightB = {0, 0, -50.f}; float strB = 0.f;
 mt19937 gen{5006};
 float rd(float a = 0, float b = 1) { return a + (b - a) * (gen() / 4294967296.f); }
 int pick(initializer_list<int> a) { return *(a.begin() + gen() % a.size()); }
 int mat = 0;

 void box(M m, V p, V d, int c, int flag = 0, float k = 1) { boxes.push_back({m * M(p), d * .5f, col(c) * k, flag, mat}); }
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
  float d = 60 - f.z + .016f / max(.13f, cosA); const Pixel* s = &sh[j * SH + i]; float v = 0;
  for (int k = -1; k <= 1; k++) for (int l = -1; l <= 1; l++) v += s[k * SH + l].d <= d;
  return .111111f * v;
 }

 V sky(V r) {
  V base = mix(V(68, 86, 134), V(18, 30, 72), sat(r.z * 2.1f));
  if (r.z > .06f) {
   float st = tile(r.x * 46.f / max(.1f, r.z), r.y * 46.f / max(.1f, r.z));
   if (st > 0.960f) base = base + V(156, 168, 212) * ((st - 0.960f) * 20.f);
  }
  return base + V(24, 16, 6) * glowWarmth * (1.f - sat(r.z * 2.f));
 }

 V lit(const Face& f, V p, V r, float z, float ao = 1) {
  float a = f.n.dot(sun); float b = a > 0 ? a * shadow(p, a) : 0;
  float top = f.n.z, side = f.n.x;
  V amb = V(.78f, .84f, .98f) + V(.10f, .11f, .13f) * top + V(.05f, .04f, .04f) * side;
  V c = f.c * (amb * ao + V(.32f, .30f, .32f) * b);
  if (f.flag == 1) return f.c * V(1.26f, 1.22f, 1.18f);
  if (f.flag == 2 || f.flag == 7) return f.c;
  if (f.flag == 0) {
   float fres = 1 - sat(fabsf(f.n.dot(r))); float edge = fres * fres * fres;
   V d = p - f.center; float u = d.dot(f.U), v = d.dot(f.Vv);
   float du = f.du - fabsf(u), dv = f.dv - fabsf(v); float fw = z / cam.f;
   float bev = min(f.mat == 0 ? .007f : .004f, .23f * min(f.du, f.dv));
   float el = 1 - sm(bev * .16f, bev + fw * .7f, min(du, dv));
   V en = (du < dv ? f.U * (u > 0 ? 1 : -1) : f.Vv * (v > 0 ? 1 : -1));
   float light = en.dot(V(-.57f, -.43f, .87f)); float amount = el * sat(bev / max(1e-5f, fw));
   float gx = (u + f.du), gy = (v + f.dv); float amp = 0;
   if (f.mat == 0) amp = .044f * tile(gx * 16, gy * 16) + .022f * tile(gx * 8, gy * 8);
   else if (f.mat == 1) amp = .060f * tile(gx * 58, gy * 7) + .024f * tile(gx * 80, gy * 18);
   else if (f.mat == 2 || f.mat == 4) amp = .024f * tile(gx * 64, gy * 64);
   else if (f.mat == 3) amp = .070f * tile(gx * 56, gy * 24);
   float up = sat(.5f + .5f * (u * f.U.z / (f.du + .00001f) + v * f.Vv.z / (f.dv + .00001f)));
   c = c * (1 + amp * (1 - sm(.009f, .034f, fw)) + .10f * (up - .5f) + amount * (.072f * light - .025f));
   c = c + V(28, 28, 34) * (edge * (.25f + b) + amount * (.32f + max(0.f, light) * .85f));
  }
  auto addPt = [&](V lp, float lstr, float rad) {
   if (lstr <= 0.01f) return;
   V lv = lp - p; float ld = lv.len();
   float fall = 1.f - sm(0.08f, rad, ld); fall *= fall;
   float ndl = max(0.32f, f.n.dot(lv * (1.f / max(.01f, ld))));
   c = c + V(136, 94, 28) * (fall * ndl * lstr);
  };
  addPt(lightA, strA, 3.8f);
  addPt(lightB, strB, 5.8f);
  V tint = mix(V(.74f, .82f, .98f), V(.94f, .90f, .92f), glowWarmth);
  c = c * tint + mix(V(8, 12, 24), V(14, 12, 14), glowWarmth);
  float haze = 1 - expf(-max(0.f, z - 4.4f) * .018f);
  return mix(c, mix(V(68, 86, 130), V(92, 92, 124), glowWarmth), haze);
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
  bend = 0; look = 0; glowWarmth = 0;
  lightA = {0, 0, -50.f}; strA = 0.f; lightB = {0, 0, -50.f}; strB = 0.f;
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
   c = c * (1 - .20f * (U * U + v * v));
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

 // === CANONICAL AN (Winter Christmas look: Yellow Hooded Jacket + Cozy Red Scarf + Red Boots!) ===
 void kid(M m, float pose, float feeling, float armRaise = 0, float walk = 0.25f) {
  mat = 2; bool stand = walk < 0; float cycle = walk * tau, bob = stand ? 0 : .024f * abs(cosf(cycle));
  M h = m * at(0, 0, .606f + bob);
  M torso = h * ry(pose * .35f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  B(h, 0, 0, 0, .248f, .348f, .168f, 0x284060);
  B(torso, 0, 0, .216f, .258f, .372f, .382f, 0xffb822);
  B(torso, 0, 0, .232f, .270f, .352f, .318f, 0xffc636);
  B(torso, 0, 0, .060f, .278f, .392f, .084f, 0xe48d16);
  B(torso, -.105f, 0, .378f, .185f, .430f, .148f, 0xe69214);
  // Cozy Christmas red winter scarf!
  B(torso, .02f, 0, .435f, .275f, .345f, .095f, 0xd82a32);
  B(torso, .155f, .07f, .28f, .06f, .11f, .24f, 0xe6363e);
  B(torso, .015f, 0, .488f, .168f, .168f, .105f, 0xf6b684);
  for (int s : {-1, 1}) {
   M side = torso * at(0, s * .226f, .330f);
   float a = armRaise > 0.05f ? (-armRaise * 2.15f + (s == 1 ? .12f * sinf(t * 7.f) : 0.f)) : (stand ? -.18f : .60f * cosf(cycle) * s);
   M upper = side * ry(a) * rx(.15f * s);
   B(upper, 0, 0, -.086f, .128f, .130f, .220f, 0xffbe22);
   M fore = upper * at(0, 0, -.172f) * ry(armRaise > 0.05f ? -.20f : -.28f);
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
  for (int s : {-1, 1}) B(face, .222f, s * .042f, -.132f + feeling * .018f, .016f, .020f, .018f, 0x8c3842);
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
 V puppy(M m, float phase, float tilt, float turn, float mouth, float ears, float joy = 0.8f) {
  mat = 4; bool running = phase >= 0; float cy = tau * phase;
  float hop = (!running && joy > 1.0f) ? .065f * max(0.f, sinf(t * 8.5f)) : 0.f;
  float bounce = (running ? .043f * abs(cosf(cy)) : .008f * sinf(t * 4.3f)) + hop;
  M body = m * at(0, 0, .333f + bounce) * ry(running ? .092f * sinf(cy * 2) : 0);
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
   float pz = .046f + (running ? .106f * max(0.f, cosf(k)) : hop);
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

 // === HERO PROP: RADIANT GOLDEN VOXEL CHRISTMAS STAR ===
 void goldenStar(V p, float sc = 1.f, bool superBright = false) {
  M sm0 = at(p.x, p.y, p.z) * rz(0.25f * sinf(t * 2.5f));
  int cA = superBright ? 0xfff088 : 0xffcc44;
  int cB = superBright ? 0xffffff : 0xffe472;
  mat = 0;
  box(sm0, {0, 0, 0}, {.22f * sc, .10f * sc, .22f * sc}, cB, 1);
  box(sm0, {0, 0, 0}, {.44f * sc, .08f * sc, .11f * sc}, cA, 1);
  box(sm0, {0, 0, 0}, {.11f * sc, .08f * sc, .46f * sc}, cA, 1);
  box(sm0 * ry(pi * .25f), {0, 0, 0}, {.34f * sc, .07f * sc, .10f * sc}, cA, 1);
  box(sm0 * ry(-pi * .25f), {0, 0, 0}, {.34f * sc, .07f * sc, .10f * sc}, cA, 1);
  lightA = p; strA = superBright ? 1.85f : 0.95f;
 }

 // === CHARACTER 3: ADORABLE FLUFFY RED MICRO-VOXEL SQUIRREL ===
 void squirrel(V pos, float yaw, float hopAmt, bool holdStar, float joy) {
  mat = 4;
  float h = 0.05f * max(0.f, sinf(t * 9.f)) * hopAmt;
  M sq = at(pos.x, pos.y, pos.z + h) * rz(yaw);
  int fur = 0xb85c28, furLt = 0xd67438, belly = 0xf8e2bc;
  auto b = [&](M a, V p, V d, int c) { box(a, p, d, c); };
  b(sq, {0, 0, .18f}, {.18f, .17f, .24f}, fur);
  b(sq, {.06f, 0, .17f}, {.10f, .13f, .19f}, belly); // cute cream tummy!
  // Giant fluffy curled S-shaped bushy squirrel tail!
  M tail = sq * at(-.14f, 0, .14f) * rz(0.28f * sinf(t * 7.f) * joy);
  b(tail, {-.06f, 0, .06f}, {.16f, .15f, .22f}, furLt);
  b(tail, {-.12f, 0, .24f}, {.18f, .17f, .22f}, fur);
  b(tail, {-.04f, 0, .38f}, {.16f, .15f, .14f}, furLt);
  // Little paws reaching up holding golden star!
  for (int s : {-1, 1}) {
   b(sq, {.12f, s * .08f, .22f}, {.10f, .06f, .07f}, furLt);
   b(sq, {.02f, s * .08f, .04f}, {.13f, .07f, .07f}, fur);
  }
  // Cute round squirrel head + tufted pointy ears + big sparkling eyes!
  M head = sq * at(.06f, 0, .38f) * rz(0.10f * sinf(t * 3.5f));
  b(head, {0, 0, 0}, {.21f, .22f, .19f}, furLt);
  b(head, {.09f, 0, -.03f}, {.09f, .14f, .10f}, belly);
  b(head, {.14f, 0, -.01f}, {.035f, .042f, .030f}, 0x24181c);
  for (int s : {-1, 1}) {
   b(head, {-.02f, s * .08f, .12f}, {.06f, .06f, .10f}, fur);
   b(head, {.10f, s * .065f, .02f}, {.018f, .062f, .064f}, 0xfff8f0);
   b(head, {.11f, s * .062f, .02f}, {.020f, .044f, .054f}, 0x22161c);
   b(head, {.12f, s * .062f - .008f, .035f}, {.010f, .018f, .018f}, 0xffffff);
  }
  if (holdStar) goldenStar(sq({.24f, 0, .34f}), 0.85f, false);
  mat = 0;
 }

 // === CHARACTER 4: KINDLY ELDERLY VILLAGE CARETAKER ===
 void oldCaretaker(M m, float joy, bool claspHands) {
  mat = 2;
  M h = m * at(0, 0, 0.78f);
  M torso = h * ry(0.05f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  int coat = 0x7c5438, coatB = 0x946646;
  B(h, 0, 0, 0, .28f, .40f, .18f, 0x343238);
  B(torso, 0, 0, .26f, .30f, .44f, .48f, coat);
  B(torso, .02f, 0, .26f, .31f, .40f, .42f, coatB);
  B(torso, .02f, 0, .48f, .28f, .36f, .10f, 0x386648); // festive forest green scarf
  for (int s : {-1, 1}) {
   float a = claspHands ? -0.92f : -.22f;
   M arm = torso * at(0, s * .27f, .42f) * ry(a) * rx(claspHands ? -s * 0.35f : 0.f);
   B(arm, 0, 0, -.16f, .14f, .14f, .34f, coatB);
   B(arm, 0, 0, -.36f, .105f, .105f, .105f, 0xf2b890);
   beam(h, {0, s * .12f, 0}, {0, s * .12f, -.66f}, .16f, .16f, 0x343238);
   B(m * at(0, s * .12f, 0), .03f, 0, .06f, .24f, .14f, .10f, 0x2c2220);
  }
  M face = torso * at(.02f, 0, .74f) * ry(joy > 0.5f ? -0.14f : 0.06f);
  B(face, 0, 0, 0, .40f, .42f, .40f, 0xf4bc92);
  for (int s : {-1, 1}) {
   float y = s * .10f;
   B(face, .212f, s * .142f, -.075f, .018f, .072f, .032f, 0xf89684);
   if (joy > 0.6f) {
    B(face, .218f, y, -.005f, .022f, .082f, .020f, 0x2a1e1e); // happy smiling crescent eyes!
   } else {
    B(face, .214f, y, -.008f, .016f, .080f, .080f, 0xfff8f2);
    B(face, .222f, y, -.010f, .020f, .052f, .070f, 0x2a1e1e);
    B(face, .232f, y - .012f, .008f, .011f, .022f, .022f, 0xffffff);
   }
  }
  mat = 3;
  B(face, .216f, 0, -.092f, .038f, .20f, .042f, 0xeef2f8); // bushy snowy mustache!
  B(face, -.16f, 0, .02f, .15f, .44f, .26f, 0xe0e4ec);
  mat = 2;
  B(face, .222f, 0, -.134f, .020f, .086f, .022f, 0xa84248);
  // Cozy cream knitted winter pom-pom beanie!
  B(face, 0, 0, .20f, .45f, .47f, .16f, 0xe8dcc8);
  B(face, 0, 0, .32f, .16f, .16f, .14f, 0xfff8ec);
  mat = 0;
 }

 // === HERO PROP: DECORATED SNOW-DUSTED CHRISTMAS SPRUCE TREE ===
 void xmasTree(V p, bool treeLit, bool hasStar) {
  M tm = at(p.x, p.y, p.z);
  mat = 1; box(tm, {0, 0, .45f}, {.42f, .42f, .90f}, 0x543420);
  mat = 0;
  int bCols[4] = {0xe63238, 0xffcc42, 0x3894e6, 0xff7c38};
  for (int k = 0; k < 5; k++) {
   float w = 2.15f - k * .38f;
   float z = 0.85f + k * .48f;
   box(tm, {0, 0, z}, {w, w, .44f}, (k % 2 ? 0x1e5638 : 0x286b46));
   box(tm, {0, 0, z + .21f}, {w * .88f, w * .88f, .09f}, 0xeef6ff); // fresh snow dusting!
   // Colorful baubles + twinkling warm Christmas fairy lights!
   for (int a = 0; a < 4; a++) {
    float ang = a * (pi * .5f) + k * .45f;
    float r = w * .50f;
    box(tm, {cosf(ang) * r, sinf(ang) * r, z - .05f}, {.14f, .14f, .14f}, bCols[(k + a) % 4], treeLit ? 1 : 0);
    float ang2 = ang + .42f;
    box(tm, {cosf(ang2) * r, sinf(ang2) * r, z + .05f}, {.08f, .08f, .08f}, treeLit ? 0xffe478 : 0x566478, treeLit ? 1 : 0);
   }
  }
  box(tm, {0, 0, 3.12f}, {.34f, .34f, .36f}, 0x266844); // treetop spire
  if (hasStar) goldenStar(p + V(0, 0, 3.52f), 1.25f, true);
  if (treeLit) { lightB = p + V(0, -.55f, 1.95f); strB = 1.65f; }
 }

 // === WOODEN STEPLADDER ===
 void stepLadder(V p) {
  M lm = at(p.x, p.y, p.z);
  mat = 1;
  for (int sy : {-1, 1}) {
   beam(lm, {-.28f, sy * .24f, 0}, {-.05f, sy * .24f, .92f}, .06f, .06f, 0x865634);
   beam(lm, {.28f, sy * .24f, 0}, {.05f, sy * .24f, .92f}, .06f, .06f, 0x74482a);
  }
  box(lm, {0, 0, .92f}, {.34f, .54f, .06f}, 0x9c6840); // top step platform (z = 0.95)
  box(lm, {-.14f, 0, .58f}, {.16f, .52f, .05f}, 0x92603a);
  box(lm, {-.21f, 0, .28f}, {.16f, .52f, .05f}, 0x92603a);
  mat = 0;
 }

 // === SETTING: SNOWY CHRISTMAS EVE VILLAGE SQUARE ===
 void xmasVillageSquare(bool squareLit) {
  M I; mat = 0;
  for (int i = -12; i <= 12; i++) for (int j = -4; j <= 6; j++)
   box(I, {i * .74f, j * .68f, -.045f}, {.72f, .66f, .09f}, pick({0xd8e6f6, 0xe2eefc, 0xcfdff0}));
  // Charming snowy half-timbered European cottages framing the square!
  V houses[4] = {{-4.6f, 5.4f, 0}, {-1.2f, 6.2f, 0}, {2.4f, 6.2f, 0}, {5.4f, 5.2f, 0}};
  for (int hi = 0; hi < 4; hi++) {
   M hm = at(houses[hi].x, houses[hi].y, 0.06f);
   box(hm, {0, 0, 1.75f}, {3.1f, 2.8f, 3.5f}, (hi % 2 ? 0xd2c4b4 : 0xc4b4a4));
   for (int k = 0; k < 6; k++) {
    box(hm, {0, 0, 3.50f + k * .22f}, {3.2f - k * .46f, 2.82f, .23f}, 0xb4a498);
    for (int s : {-1, 1}) box(hm, {s * (1.65f - .24f * k), 0, 3.48f + k * .22f}, {.38f, 3.15f, .26f}, 0xeaf4ff);
   }
   for (float wx : {-.82f, .82f}) for (float wz : {1.15f, 2.45f})
    box(hm, {wx, -1.45f, wz}, {.58f, .08f, .72f}, 0xffc45c, 1);
  }
  // Glowing lampposts outside hero corridor!
  for (float lx : {-3.6f, 3.6f}) {
   box(I, {lx, 2.4f, .95f}, {.10f, .10f, 1.90f}, 0x222634);
   box(I, {lx, 2.4f, 2.08f}, {.22f, .22f, .28f}, 0xffd268, 1);
   box(I, {lx, 2.4f, 2.26f}, {.32f, .32f, .08f}, 0xeef6ff);
  }
  // Warm overhead festoon fairy string lights spanning across village square!
  for (int k = -6; k <= 6; k++) {
   float fx = k * 0.65f;
   float fz = 3.95f - 0.35f * (1.f - (fx * fx) / 18.f);
   box(I, {fx, 3.4f, fz}, {.09f, .09f, .09f}, squareLit ? 0xffe47c : 0x8694aa, squareLit ? 1 : 0);
  }
  // Falling winter snowflakes!
  for (int k = 0; k < 85; k++) {
   float sx = tile(k * 3.1f, 1.7f) * 5.0f + 0.25f * sinf(t * 1.1f + k);
   float sy = -0.4f + (tile(k * 4.3f, 2.9f) + 1.f) * 3.6f;
   float sz = 4.8f - fmodf(t * 0.85f + k * 0.37f, 4.8f);
   box(I, {sx, sy, sz}, {.042f, .042f, .042f}, 0xf2f8ff, 2);
  }
 }

 void scene() {
  gen.seed(5006);
  const V treePos(0.0f, 2.35f, 0.06f);
  bool magicOn = (t >= 28.0f);
  glowWarmth = sm(27.8f, 29.2f, t);
  xmasVillageSquare(magicOn);
  xmasTree(treePos, magicOn, magicOn);

  if (t < 7.0f) {
   // === ACT 1 (0..7.0s): SNOWY SQUARE — Caretaker looks wistfully at unlit tree; Pip spots fallen golden star in snow! ===
   float u = sm(0.f, 7.0f, t);
   oldCaretaker(at(1.75f, 1.55f, 0.06f) * rz(2.55f), 0.1f, false);
   float px = mixf(-2.85f, -1.45f, sm(1.2f, 5.2f, t));
   puppy(at(px, 0.55f, 0.06f) * rz(-0.25f), t < 5.2f ? t * 1.7f : -1.f, 0.10f, 0.f, 0.65f, 0.45f, 1.0f);
   kid(at(px - 0.85f, 1.05f, 0.06f) * rz(-0.35f), 0.05f, 0.45f, 0.f, t < 5.2f ? t * 1.2f : -1.f);
   goldenStar({-0.85f, 0.45f, 0.24f}, 0.90f, false); // fallen star glowing gently in the snow!
   view(mix(V(-1.65f, -2.25f, 1.68f), V(-0.85f, -1.65f, 1.38f), u),
        mix(V(0.15f, 2.15f, 1.55f), V(-0.65f, 0.85f, 0.68f), u), 0.82f, 0.64f);

  } else if (t < 13.5f) {
   // === ACT 2 (7.0..13.5s): TEAMWORK START! An climbs stepladder reaching high, too short — fluffy Squirrel hops in! ===
   float u = sm(7.0f, 13.5f, t);
   stepLadder({-1.15f, 1.55f, 0.06f});
   kid(at(-1.15f, 1.55f, 1.00f) * rz(-0.25f), -0.15f, 0.35f, 0.85f, -1.f);
   goldenStar({-0.75f, 1.65f, 2.38f}, 0.88f, false); // held up high by An — still below treetop (3.52)!
   puppy(at(-0.25f, 0.55f, 0.06f) * rz(1.45f), -1.f, -0.25f, 0.f, 0.55f, 0.45f, 0.9f);
   oldCaretaker(at(1.75f, 1.45f, 0.06f) * rz(-2.45f), 0.35f, false);
   // Cute fluffy red Squirrel hops eagerly into the right foreground chattering!
   float sx = mixf(2.95f, 0.95f, sm(9.5f, 13.0f, t));
   squirrel({sx, 0.65f, 0.06f}, 2.55f, t > 9.5f && t < 13.0f ? 1.f : 0.4f, false, 1.0f);
   view(mix(V(-0.35f, -1.85f, 1.85f), V(0.35f, -1.55f, 1.62f), u),
        V(0.05f, 1.85f, 1.65f), 0.78f, 0.64f);

  } else if (t < 21.5f) {
   // === ACT 3 (13.5..21.5s): HANDOFF & CLIMB! Squirrel grabs the golden star from An & climbs agilely up the snowy branches! ===
   float u = sm(13.5f, 21.5f, t);
   float climb = sm(16.2f, 21.5f, t);
   stepLadder({-1.15f, 1.55f, 0.06f});
   kid(at(-1.15f, 1.55f, 1.00f) * rz(-0.15f), -0.18f, 0.90f, 0.92f, -1.f);
   puppy(at(-0.25f, 0.55f, 0.06f) * rz(1.45f), -1.f, -0.32f, 0.f, 0.65f, 0.60f, 1.2f);
   oldCaretaker(at(1.75f, 1.45f, 0.06f) * rz(-2.45f), 0.65f, true);
   V sqPos = mix(V(-0.62f, 1.68f, 2.02f), V(-0.35f, 1.95f, 2.92f), climb);
   squirrel(sqPos, -1.35f, 0.8f, true, 1.0f);
   view(mix(V(-0.45f, -1.15f, 2.05f), V(-0.15f, -0.95f, 2.75f), u),
        sqPos + V(0.15f, 0.25f, 0.20f), 0.82f, 0.58f);

  } else if (t < 28.5f) {
   // === ACT 4 (21.5..28.5s): CROWNING THE TREE! Squirrel climbs right to the spire & places the Radiant Golden Star on top! ===
   float u = sm(21.5f, 28.5f, t);
   float place = sm(24.0f, 27.9f, t);
   stepLadder({-1.15f, 1.55f, 0.06f});
   kid(at(-1.15f, 1.55f, 1.00f) * rz(-0.25f), -0.25f, 1.0f, 1.0f, -1.f);
   puppy(at(-0.25f, 0.55f, 0.06f) * rz(1.45f), -1.f, -0.35f, 0.f, 0.75f, 0.65f, 1.4f);
   oldCaretaker(at(1.75f, 1.45f, 0.06f) * rz(-2.45f), 0.90f, true);
   squirrel({-0.38f, 2.15f, 3.05f}, -0.35f, 0.5f, !magicOn, 1.2f);
   if (!magicOn) goldenStar(mix(V(-0.14f, 2.15f, 3.38f), treePos + V(0, 0, 3.52f), place), mixf(0.95f, 1.25f, place), place > 0.8f);
   view(mix(V(-0.85f, -0.65f, 2.95f), V(0.35f, -0.55f, 3.45f), u),
        treePos + V(0, 0, 3.32f), 0.86f, 0.52f);

  } else if (t < 35.5f) {
   // === ACT 5 (28.5..35.5s): CHRISTMAS MAGIC! Whole village tree & square burst brightly into golden glow — everyone cheers! ===
   float u = sm(28.5f, 35.5f, t);
   stepLadder({-1.35f, 1.35f, 0.06f});
   kid(at(-1.35f, 1.35f, 1.00f) * rz(-0.95f), -0.10f, 1.0f, 1.0f, -1.f);
   puppy(at(-0.05f, 0.65f, 0.06f) * rz(-1.35f), -1.f, -0.15f, 0.f, 0.80f, 0.70f, 1.5f);
   oldCaretaker(at(1.65f, 1.35f, 0.06f) * rz(-2.15f), 1.0f, true);
   squirrel({-0.42f, 2.20f, 3.08f}, -1.55f, 1.0f, false, 1.4f);
   view(mix(V(0.15f, -1.55f, 1.85f), V(-0.25f, -1.95f, 2.05f), u),
        V(0.05f, 1.85f, 1.85f), 0.74f, 0.64f);

  } else {
   // === ACT 6 (35.5..42.0s): RADIANT SNOWY CHRISTMAS SQUARE PULL-BACK! ===
   float u = sm(35.5f, 42.0f, t);
   stepLadder({-1.35f, 1.35f, 0.06f});
   kid(at(-1.35f, 1.35f, 1.00f) * rz(-0.95f), -0.10f, 1.0f, 1.0f, -1.f);
   puppy(at(-0.05f, 0.65f, 0.06f) * rz(-1.35f), -1.f, -0.15f, 0.f, 0.80f, 0.70f, 1.5f);
   oldCaretaker(at(1.65f, 1.35f, 0.06f) * rz(-2.15f), 1.0f, true);
   squirrel({-0.42f, 2.20f, 3.08f}, -1.55f, 1.0f, false, 1.4f);
   view(mix(V(-0.25f, -1.95f, 2.05f), V(-0.95f, -3.85f, 2.65f), u),
        V(0.05f, 2.25f, 2.15f), 0.70f, 0.70f);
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
