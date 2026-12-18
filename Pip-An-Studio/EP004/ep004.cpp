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
V sun = V(-.48f, .52f, .74f).unit();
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
 vector<Pixel> pix, ref, sh;
 vector<V> row, out;
 Cam cam, rc, sc;
 int W, H; float t, focus, ap; V target;
 float bend = 0, look = 0;
 mt19937 gen{4040};
 float rd(float a = 0, float b = 1) { return a + (b - a) * (gen() / 4294967296.f); }
 int pick(initializer_list<int> a) { return *(a.begin() + gen() % a.size()); }
 int mat = 0;

 void box(M m, V p, V d, int c, int flag = 0, float k = 1) { boxes.push_back({m * M(p), d * .5f, col(c) * k, flag, mat}); }
 void beam(M b, V p, V q, float w, float h, int c) {
  V a = (q - p).unit(), n = (abs(a.z) > .96f ? X : Z).cross(a).unit();
  box(b * M((p + q) * .5f, a, n, a.cross(n)), {}, V((q - p).len() + .006f, w, h), c);
 }
 void view(V c, V l, float f, float aperture = 0.84f, float dist = 0) {
  target = l; focus = dist ? dist : (c - l).len(); ap = aperture;
  cam.set(c, l, f, W, H);
  rc.set(c, l, f, W / 3, H / 3);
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
  Cam& a = pass == 0 ? cam : pass == 1 ? rc : sc;
  Pixel* buf = pass == 0 ? pix.data() : pass == 1 ? ref.data() : sh.data();
  for (const Box& b : boxes) {
   V p = b.m.p, d = b.d; float rad = d.x + d.y + d.z;
   if (pass == 1 && (p.z + rad < 0 || b.flag == 3)) continue;
   if (pass == 2 && b.flag > 0) continue;
   V cv = a.pr(pass == 1 ? V(p.x, p.y, -p.z) : p);
   if (pass < 2 && (cv.z + rad < .02f || abs(cv.x) > a.w * .5f / a.f * (cv.z + rad) + rad || abs(cv.y) > a.h * .5f / a.f * (cv.z + rad) + rad)) continue;
   if (pass == 2 && (abs(cv.x) > 8.5f + rad || abs(cv.y) > 8.5f + rad)) continue;
   V eye = pass == 2 ? sun : (pass == 1 ? V(a.p.x, a.p.y, -a.p.z) : a.p) - p;
   V axes[3] = {b.m.x, b.m.y, b.m.z}, size[3] = {b.m.x * d.x, b.m.y * d.y, b.m.z * d.z};
   for (int i = 0; i < 3; i++) {
    float dp = eye.dot(axes[i]); if (pass != 2 && fabs(dp) < (&d.x)[i]) continue;
    float dir = dp < 0 ? -1.f : 1.f; V norm = axes[i] * dir;
    V mid = p + size[i] * dir, u = size[(i + 1) % 3], v = size[(i + 2) % 3];
    V quad[4] = {mid - u - v, mid + u - v, mid + u + v, mid - u + v}, q[8]; int m = 0;
    for (V& pt : quad) { if (pass == 1) pt.z = -pt.z; pt = a.pr(pt); }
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
  // Magical crisp winter sunset sky warming toward golden-pink at the reunion!
  float warm = sm(30.f, 38.f, t);
  V hor = mix(V(235, 224, 240), V(255, 206, 186), warm);
  V zen = mix(V(114, 166, 224), V(94, 146, 212), warm);
  float glow = sat((r.dot(sun) - .4f) * 1.9f);
  V skycolor = mix(hor, zen, sm(-.05f, .48f, r.z)) + V(125, 92, 68) * (glow * glow * glow * (0.6f + 0.5f * warm));
  if (r.z > .06f && r.z < .55f) {
   float v = 1 / r.z;
   float u = (cam.p.x * .022f + r.x * v - .005f * t), w = (cam.p.y * .022f + r.y * v);
   float cloud = .71f * tile(u * .72f, w * 1.3f) + .28f * tile(u * 2.88f, w * 5.2f);
   skycolor = mix(skycolor, mix(V(252, 250, 255), V(255, 232, 222), warm), sm(.42f, .84f, cloud) * .56f * sm(.06f, .19f, r.z) * sm(.55f, .36f, r.z));
  }
  return skycolor;
 }

 V lit(const Face& f, V p, V r, float z, float ao = 1) {
  float a = f.n.dot(sun); float b = a > 0 ? a * shadow(p, a) : 0;
  float top = f.n.z, side = f.n.x;
  V amb = V(.84f, .88f, .98f) + V(.10f, .11f, .12f) * top + V(.05f, .04f, .04f) * side;
  V c = f.c * (amb * ao + V(.52f, .40f, .28f) * b);
  if (f.flag == 1) {
   float elev = sat(.5f + (p.z - f.center.z) / (.01f + 2 * (f.du * fabsf(f.U.z) + f.dv * fabsf(f.Vv.z))));
   return f.c * V(1.24f, 1.18f + (1 - elev) * .12f, 1.16f + (1 - elev) * .30f);
  }
  if (f.flag == 2 || f.flag == 7) return f.c;
  if (f.flag == 0) {
   float fres = 1 - sat(fabsf(f.n.dot(r)));
   float edge = fres * fres * fres;
   V d = p - f.center;
   float u = d.dot(f.U), v = d.dot(f.Vv);
   float du = f.du - fabsf(u), dv = f.dv - fabsf(v);
   float fw = z / cam.f;
   float bev = min(f.mat == 0 ? .008f : .004f, .23f * min(f.du, f.dv));
   float el = 1 - sm(bev * .16f, bev + fw * .7f, min(du, dv));
   V en = (du < dv ? f.U * (u > 0 ? 1 : -1) : f.Vv * (v > 0 ? 1 : -1));
   float light = en.dot(V(-.57f, -.43f, .87f));
   float amount = el * sat(bev / max(1e-5f, fw));
   float gx = (u + f.du), gy = (v + f.dv);
   float amp = 0;
   if (f.mat == 0) amp = .038f * tile(gx * 16, gy * 16) + .020f * tile(gx * 8, gy * 8);
   else if (f.mat == 1) amp = .064f * tile(gx * 62, gy * 7) + .025f * tile(gx * 84, gy * 20);
   else if (f.mat == 2) amp = .019f * tile(gx * 69, gy * 69) + .013f * tile(gx * 32, gy * 32);
   else if (f.mat == 3) amp = .072f * tile(gx * 58, gy * 23);
   else if (f.mat == 4) amp = .028f * tile(gx * 55, gy * 55) + .019f * tile(gx * 27, gy * 27);
   else if (f.mat == 5) amp = .070f * tile(gx * 9, gy * 9);
   float up = sat(.5f + .5f * (u * f.U.z / (f.du + .00001f) + v * f.Vv.z / (f.dv + .00001f)));
   c = c * (1 + amp * (1 - sm(.009f, .034f, fw)) + .10f * (up - .5f) + amount * (.072f * light - .025f));
   c = c + V(30, 30, 34) * (edge * (.25f + b) + amount * (.32f + max(0.f, light) * .85f));
   if (f.mat == 6) {
    float shine = sat(f.n.dot((V(-.24f, -.5f, .82f) - r).unit()));
    shine *= shine; shine *= shine; shine *= shine; shine *= shine;
    c = c + V(46, 46, 48) * (shine + edge * .89f + .29f * amount);
   }
  }
  float haze = 1 - expf(-max(0.f, z - 4.0f) * .018f);
  V fogCol = mix(V(218, 226, 240), V(244, 214, 206), sm(30.f, 38.f, t));
  return mix(c, fogCol, haze);
 }

 float aoAt(int x, int y, V r, V n, float z) {
  int base = y * W + x; float ao = 0;
  float rad = min(W * .065f, cam.f * .095f / z);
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
  return 1 - min(.43f, ao * .098f);
 }

 // Iconic shimmering icy winter creek water shader (from rain.cpp!)
 V water(V p, int x, int y, V r, float z) {
  float A = sinf(p.x * 10 + p.y * 19 - 2 * t) + .42f * sinf(p.x * 25 - p.y * 37 - 4 * t) + .32f * sinf(p.y * 75 + 4 * t);
  int u = clamp((int)(x / 3 + A * 1.35f), 0, rc.w - 1), v = clamp((int)(y / 3 + A * 2.2f), 0, rc.h - 1);
  auto a = ref[v * rc.w + u]; V k = rc.ray(u, v); V reflect = sky(V(r.x, r.y, -r.z));
  if (a.d > 0) {
   V o = rc.p + k * (1 / a.d);
   if (o.z <= .005f) reflect = lit(faces[a.face], V(o.x, o.y, -o.z), V(k.x, k.y, -k.z).unit(), 1 / a.d);
  }
  float glint = powf(sat(.62f * A), 9);
  float streak = sm(.7f, .96f, tile((p.x - t * .45f) * 9.f, p.y * 54.f)) * sm(.18f, 1.f, A);
  glint += .36f * streak;
  float s = shadow(p);
  V creek = mix(V(26, 118, 162), V(78, 182, 214), sat(p.y * .4f + 0.6f)) * (.80f + .20f * s);
  return mix(creek, reflect, .24f + .56f * powf(1 - sat(-r.z), 3)) + V(100, 118, 126) * (glint * s) + V(5, 6, 7) * A;
 }

 void render(int w, int h, float time) {
  W = w; H = h; t = time;
  pix.assign(W * H, Pixel{});
  ref.assign((W / 3) * (H / 3), Pixel{});
  sh.assign(SH * SH, Pixel{});
  faces.clear(); boxes.clear();
  faces.reserve(85000); boxes.reserve(22000);
  bend = 0; look = 0;
  scene();
  draw(2);
  draw(1);
  draw(0);
  row.resize(W * H); out.resize(W * H);
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
   int i = y * W + x; V r = cam.ray(x, y); auto px = pix[i];
   float z = px.d ? 1 / px.d : 150; V p = cam.p + r * z;
   if (r.z < 0 && p.z < 0 && cam.p.z > 0) {
    z = -cam.p.z / r.z; p = cam.p + r * z;
    row[i] = water(p, x, y, r.unit(), z); pix[i].d = 1 / z;
   } else if (px.face < 0) row[i] = sky(r.unit());
   else { auto f = faces[px.face]; row[i] = lit(f, p, r.unit(), z, aoAt(x, y, r, f.n, z)); }
  }
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
   int i = y * W + x; V c = row[i]; float d = pix[i].d;
   float a = sat((fabsf(1 - focus * d) - .27f) * 1.10f) * ap * W * .0020f;
   if (a > .86f) {
    V sum = c; float weight = 1;
    for (int j = 0; j < 12; j++) {
     static const auto disk = []() { array<V, 12> m; for (int k = 0; k < 12; k++) m[k] = V(cosf(k * 2.4f), sinf(k * 2.4f)) * sqrtf((k + .5f) / 12.f); return m; }();
     int l = clamp(int(x + disk[j].x * a + .5f), 0, W - 1), b = clamp(int(y + disk[j].y * a + .5f), 0, H - 1), idx = b * W + l;
     if (d < 1 / focus && pix[idx].d > d + .16f / focus) continue;
     sum = sum + row[idx]; weight += 1;
    }
    c = sum * (1 / weight);
   }
   float U = (x - W * .5f) / W, v = (y - H * .5f) / H;
   c = c * (1 - .18f * (U * U + v * v));
   float warmEnd = sm(33.5f, 40.0f, t) * (.07f + .24f * sat(.86f - v * 1.7f - U * U * 2.6f));
   c = c * V(1 + warmEnd * .24f, 1 + warmEnd * .08f, 1 - warmEnd * .14f) + V(26, 11, 4) * warmEnd;
   for (int l = 0; l < 3; l++) { float& q = (&c.x)[l]; if (q > 228) q = 228 + (q - 228) * 28.f / (28.f + q - 228); }
   out[i] = c;
  }
 }

 // === CANONICAL RED BOOT & AN (with cozy red winter scarf added for snow!) ===
 void boot(M m) {
  int prev = mat; mat = 6;
  auto b = [&](float x, float z, float sx, float sy, float sz, int c) { box(m, {x, 0, z}, {sx, sy, sz}, c); };
  b(.027f, .019f, .271f, .157f, .038f, 0xffedb5);
  b(.027f, .041f, .27f, .153f, .018f, 0xb22228);
  b(.02f, .074f, .253f, .15f, .06f, 0xe9322b); b(.143f, .065f, .045f, .123f, .04f, 0xfa3726);
  b(-.012f, .126f, .178f, .148f, .096f, 0xe72a25);
  b(-.013f, .183f, .184f, .158f, .043f, 0xfb3a26); b(-.013f, .207f, .192f, .166f, .015f, 0xff5440);
  b(-.013f, .216f, .158f, .14f, .007f, 0x72192a);
  for (int k : {-1, 1}) {
   box(m, {-.024f, k * .076f, .135f}, {.047f, .005f, .017f}, 0xffce6b);
   box(m, {-.099f, k * .022f, .232f}, {.014f, .01f, .069f}, 0x352632);
  }
  b(-.099f, .265f, .014f, .055f, .014f, 0x3a2433); mat = prev;
 }

 // Canonical An — UPGRADED TO MICRO-VOXEL (Contoured head, layered messy hair, glossy sclera+glint eyes, cozy crimson winter scarf, yellow parka & shiny red boots! Exact EP004 Cover match!)
 void kid(M m, float pose, float feeling, float arm = 0, float walk = 0.25f) {
  mat = 2; float cycle = walk * tau, bob = .026f * abs(cosf(cycle));
  M h = m * at(0, 0, .606f + bob - .27f * bend);
  M torso = h * ry(pose * .35f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  B(h, 0, 0, 0, .248f, .348f, .168f, 0x284060);
  B(torso, 0, 0, .216f, .258f, .372f, .382f, 0xffb822);
  B(torso, 0, 0, .232f, .270f, .352f, .318f, 0xffc636);
  B(torso, 0, 0, .060f, .278f, .392f, .084f, 0xe48d16);
  B(torso, -.105f, 0, .378f, .185f, .430f, .148f, 0xe69214);
  // Cozy chunky crimson knitted winter scarf wrapped around neck (zero neck gap — exact EP004 Cover!)
  B(torso, .022f, 0, .410f, .272f, .362f, .096f, 0xd83a36);
  B(torso, .030f, 0, .455f, .240f, .315f, .058f, 0xe84c44);
  B(torso, .152f, .085f, .305f, .048f, .088f, .185f, 0xe64a42);
  B(torso, .015f, 0, .498f, .168f, .168f, .105f, 0xf6b684);
  B(torso, .136f, 0, .215f, .022f, .024f, .285f, 0x854026);
  for (int s : {-1, 1}) {
   B(torso, .136f, s * .108f, .145f, .028f, .128f, .115f, 0xe28d14);
   B(torso, .144f, s * .108f, .195f, .026f, .132f, .028f, 0xffd442);
   M side = torso * at(0, s * .226f, .330f);
   float a = arm > 0.1f ? (-0.75f * arm) : (.55f * cosf(cycle) * s);
   M upper = side * ry(a) * rx(.15f * s);
   B(upper, 0, 0, -.086f, .128f, .130f, .220f, 0xffbe22);
   B(upper, 0, 0, -.075f, .136f, .122f, .165f, 0xffca3a);
   M fore = upper * at(0, 0, -.172f) * ry(arm > 0.1f ? -0.45f : -.28f);
   B(fore, 0, 0, -.076f, .124f, .128f, .158f, 0xffbe22);
   B(fore, 0, 0, -.146f, .132f, .134f, .036f, 0xd9881b);
   B(fore, 0, 0, -.200f, .106f, .110f, .102f, 0xd83a36); // crimson mittens!
   float ph = fmod(cycle + (s == 1 ? pi : 0), tau);
   float footz = .08f * max(0.f, sinf(ph)), footx = ph < pi ? -.18f * cosf(ph) : .18f - .36f * (ph - pi) / pi;
   V ankle(footx, s * .102f, .12f + footz - .606f - bob + .27f * bend), knee = ankle * .5f + V(.038f + footz + .152f * bend, .05f * s, .009f);
   beam(h, {0, s * .10f, 0}, knee, .148f, .147f, 0x344768); beam(h, knee, ankle, .120f, .122f, 0x2c3c5a);
   boot(m * at(footx, s * .102f, footz));
  }
  M face = torso * at(.017f, 0, .685f) * ry(pose * .70f + .024f * sinf(t * 3)) * rz(look + .032f * sinf(t * 2.5f));
  B(face, 0, 0, .01f, .40f, .43f, .41f, 0xffc394);
  B(face, .01f, 0, -.01f, .44f, .39f, .35f, 0xffc799);
  B(face, 0, 0, -.02f, .37f, .465f, .35f, 0xfdba8a);
  B(face, .04f, 0, -.188f, .31f, .34f, .078f, 0xf8b482);
  B(face, .228f, 0, -.058f, .050f, .044f, .044f, 0xf4a474);
  for (int s : {-1, 1}) {
   B(face, .01f, s * .242f, -.045f, .080f, .054f, .098f, 0xf4a87a);
   B(face, .216f, s * .150f, -.092f, .018f, .080f, .034f, 0xfc9480);
   float y = s * .106f;
   if (feeling > .93f || fabsf(sinf(t * 1.81f + .12f)) < .08f) {
    B(face, .226f, y, -.018f, .022f, .076f, .018f, 0x2c1b26);
   } else {
    B(face, .220f, y, -.016f, .016f, .094f, .098f, 0xfff8f0);
    B(face, .228f, y - s * .006f, -.018f, .020f, .066f, .088f, 0x26161c);
    B(face, .236f, y - s * .006f, -.044f, .010f, .052f, .022f, 0x62362c);
    B(face, .240f, y - .016f, .006f, .012f, .024f, .026f, 0xffffff);
    B(face, .224f, y, .038f, .024f, .100f, .016f, 0x26161c);
   }
   box(face * at(.226f, y, .074f) * rx(.20f * min(0.f, feeling) * s), {}, {.024f, .078f, .022f}, 0x35222c);
  }
  B(face, .220f, 0, -.138f, .018f, .070f, .016f, 0x8c3842);
  for (int s : {-1, 1}) B(face, .222f, s * .042f, -.132f + feeling * .016f, .016f, .020f, .018f, 0x8c3842);

  mat = 3;
  int h1 = 0x2b1d26, h2 = 0x3a2832, h3 = 0x48323c;
  B(face, -.045f, 0, .190f, .45f, .50f, .16f, h1);
  B(face, -.030f, 0, .270f, .37f, .43f, .095f, h2);
  B(face, -.188f, 0, -.01f, .135f, .48f, .34f, h1);
  B(face, .04f, -.08f, .330f, .11f, .09f, .085f, h3);
  B(face, -.04f, .09f, .340f, .12f, .10f, .095f, h2);
  const float bangLen[9] = {.11f, .15f, .10f, .16f, .21f, .14f, .11f, .16f, .10f};
  for (int i = 0; i < 9; i++) {
   float yy = (i - 4) * .055f, le = bangLen[i];
   B(face, .188f + (i == 4 ? .025f : 0.f), yy, .218f - le * .42f, .098f, .058f, le, (i % 3 == 0 ? h3 : (i % 2 ? h2 : h1)));
  }
  for (int s : {-1, 1}) {
   B(face, .04f, s * .248f, .09f, .16f, .065f, .19f, h2);
   B(face, -.07f, s * .258f, .02f, .18f, .062f, .24f, h1);
  }
  mat = 0;
 }

 // === MIA — UPGRADED TO MICRO-VOXEL (Contoured face, big glossy eyes, stepped chestnut bob, ribbed pink knit beanie + fluffy white pom-pom, fur-trimmed pink parka! Exact EP004 Cover match!) ===
 void mia(M m, float pose, float feeling, float arm = 0, float walk = 0.25f, float lookYaw = 0.f) {
  mat = 2; float cycle = walk * tau, bob = .025f * abs(cosf(cycle));
  M h = m * at(0, 0, .590f + bob);
  M torso = h * ry(pose * .35f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  int pkA = 0xd96884, pkB = 0xec849d, pkDk = 0xb84e6a;
  B(h, 0, 0, 0, .244f, .344f, .164f, 0x4b3f52);
  // Quilted berry-pink puffer parka with white fluffy hem & center zipper trim!
  B(torso, 0, 0, .215f, .272f, .385f, .382f, pkA);
  B(torso, 0, 0, .235f, .284f, .365f, .312f, pkB);
  B(torso, 0, 0, .058f, .294f, .405f, .088f, 0xfaf6f2); // fluffy white parka hem!
  B(torso, .020f, 0, .408f, .260f, .355f, .098f, 0xf8e2e8); // cozy blush knit scarf
  B(torso, .015f, 0, .492f, .165f, .165f, .102f, 0xf8bc90); // clean neck
  B(torso, .146f, 0, .220f, .024f, .026f, .305f, 0xfaf6f2);
  for (int s : {-1, 1}) {
   B(torso, .145f, s * .110f, .145f, .026f, .125f, .112f, pkDk); // pockets
   B(torso, .150f, s * .110f, .195f, .024f, .130f, .028f, 0xfaf6f2);
   M side = torso * at(0, s * .228f, .325f);
   float a = arm > 0.1f ? (-0.75f * arm) : (.55f * cosf(cycle) * s);
   M upper = side * ry(a) * rx(.14f * s);
   B(upper, 0, 0, -.085f, .130f, .132f, .215f, pkB);
   M fore = upper * at(0, 0, -.17f) * ry(arm > 0.1f ? -0.45f : -.26f);
   B(fore, 0, 0, -.075f, .126f, .130f, .155f, pkA);
   B(fore, 0, 0, -.146f, .134f, .136f, .040f, 0xfaf6f2);
   B(fore, 0, 0, -.200f, .106f, .110f, .102f, pkDk);
   float ph = fmod(cycle + (s == 1 ? pi : 0), tau);
   float footz = .08f * max(0.f, sinf(ph)), footx = ph < pi ? -.18f * cosf(ph) : .18f - .36f * (ph - pi) / pi;
   V ankle(footx, s * .10f, .11f + footz - .59f - bob), knee = ankle * .5f + V(.035f + footz, .04f * s, .01f);
   beam(h, {0, s * .10f, 0}, knee, .142f, .142f, 0x4b3f52); beam(h, knee, ankle, .118f, .118f, 0x42384a);
   M foot = m * at(footx, s * .10f, footz);
   B(foot, .022f, 0, .06f, .232f, .142f, .112f, 0x7c4e32);
   B(foot, .015f, 0, .126f, .206f, .154f, .048f, 0xfaf6f2);
   B(foot, .022f, 0, .015f, .242f, .150f, .032f, 0x422a1e);
  }
  // Contoured Micro-Voxel Mia Head + Ribbed Pink-and-White Pom-Pom Beanie!
  M face = torso * at(.016f, 0, .678f) * ry(pose * .70f + .024f * sinf(t * 2.8f)) * rz(lookYaw + .030f * sinf(t * 2.4f));
  B(face, 0, 0, .01f, .395f, .425f, .405f, 0xffc698);
  B(face, .01f, 0, -.01f, .435f, .385f, .345f, 0xffca9d);
  B(face, 0, 0, -.02f, .365f, .460f, .345f, 0xfdbe90);
  B(face, .04f, 0, -.184f, .305f, .335f, .075f, 0xf8b686);
  B(face, .224f, 0, -.058f, .046f, .040f, .042f, 0xf4a476);
  for (int s : {-1, 1}) {
   B(face, .216f, s * .150f, -.090f, .018f, .078f, .034f, 0xfc9488);
   float y = s * .104f;
   if (feeling > .93f || fabsf(sinf(t * 1.65f + .9f)) < .08f) {
    B(face, .226f, y, -.018f, .022f, .072f, .016f, 0x3a222c);
   } else {
    B(face, .220f, y, -.016f, .016f, .092f, .096f, 0xfff8f2);
    B(face, .228f, y - s * .005f, -.018f, .020f, .064f, .086f, 0x2e1a24);
    B(face, .236f, y - s * .005f, -.042f, .010f, .050f, .022f, 0x6e3a32);
    B(face, .240f, y - .015f, .006f, .012f, .024f, .026f, 0xffffff);
    B(face, .224f, y, .036f, .024f, .096f, .016f, 0x2e1a24);
   }
   box(face * at(.226f, y, .070f), {}, {.022f, .072f, .018f}, 0x5c362c);
  }
  B(face, .218f, 0, -.136f, .018f, .068f, .016f, 0xc24858);
  for (int s : {-1, 1}) B(face, .220f, s * .040f, -.130f + feeling * .016f, .016f, .020f, .018f, 0xc24858);
  mat = 3;
  B(face, -.165f, 0, -.03f, .16f, .50f, .38f, 0x583424);
  for (int s : {-1, 1}) {
   B(face, .04f, s * .246f, -.02f, .18f, .074f, .30f, 0x5c3626);
   B(face, .02f, s * .256f, -.12f, .16f, .070f, .18f, 0x4c2c1e);
  }
  for (int i = 0; i < 7; i++) B(face, .182f, (i - 3) * .066f, .115f, .10f, .064f, .105f, i % 2 ? 0x6b412e : 0x583424);
  mat = 2;
  // Stepped pink-and-white striped knit beanie + fluffy multi-layer white pom-pom!
  B(face, -.01f, 0, .185f, .495f, .545f, .105f, 0xfaf6f2);
  B(face, -.02f, 0, .275f, .465f, .515f, .115f, pkA);
  B(face, -.02f, 0, .345f, .415f, .465f, .065f, 0xf6c2d0); // pastel pink stripe!
  B(face, -.02f, 0, .400f, .335f, .375f, .075f, pkB);
  B(face, -.02f, 0, .475f, .175f, .175f, .155f, 0xffffff); // fluffy pom-pom!
  B(face, -.02f, 0, .475f, .205f, .145f, .120f, 0xf4f6fc);
  mat = 0;
 }

 // Canonical Pip — UPGRADED TO FLUFFY MICRO-VOXEL (Matches EP003 & EP004 Covers 1:1!)
 V puppy(M m, float phase, float tilt, float turn, float mouth, float ears, float joy = 0.8f, float nod = 0.f) {
  mat = 4; bool running = phase >= 0; float cy = tau * phase;
  float bounce = running ? .043f * abs(cosf(cy)) : .008f * sinf(t * 4.3f);
  M body = m * at(0, 0, .333f + bounce) * ry(running ? .092f * sinf(cy * 2) : 0);
  auto b = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  int gold = 0xf4a83c, goldLt = 0xffc458, goldDk = 0xe08d28, cream = 0xffe4a8;
  b(body, 0, 0, 0, .51f, .288f, .254f, gold);
  b(body, .01f, 0, .02f, .44f, .312f, .210f, goldLt);
  b(body, .02f, 0, -.076f, .489f, .268f, .145f, cream);
  b(body, -.205f, 0, .012f, .155f, .265f, .236f, goldDk);
  b(body, .160f, 0, .046f, .212f, .316f, .246f, goldLt);
  b(body, .210f, 0, -.020f, .120f, .220f, .140f, cream);
  for (int s : {-1, 1}) {
   for (int i : {-1, 1}) {
    float k = cy + (i < 0 ? pi : 0) + (s < 0 ? pi : 0);
    M joint = body * at(i * .177f, s * .096f, -.042f);
    float ext = running ? (.136f * sinf(k)) : .012f * i;
    V end = m({i * .185f + ext, s * .105f, .046f + (running ? .106f * max(0.f, cosf(k)) : 0.f)});
    V knee = mix(end, joint.p, .55f) + body.x * (i < 0 ? .05f : -.021f);
    beam({}, joint.p, knee, .106f, .102f, gold); beam({}, knee, end, .084f, .084f, 0xf9c268);
    M pm(end, m.x, m.y, m.z);
    b(pm, .022f, 0, 0, .134f, .102f, .088f, cream);
    b(pm, .068f, 0, -.016f, .060f, .086f, .052f, 0xfff0c8);
   }
   b(body, .207f, s * .165f, .071f, .052f, .008f, .048f, 0xfdd153);
   b(body, .179f, s * .165f, .041f, .008f, .008f, .156f, 0x10bba1);
  }
  float wag = sinf(t * (10.f + joy * 5.f)) * (0.16f + 0.55f * joy);
  M tail = body * at(-.235f, 0, .085f) * rz(wag) * ry(-.35f + 0.85f * joy);
  b(tail, -.078f, 0, 0, .185f, .088f, .090f, gold);
  b(tail * at(-.142f, 0, 0) * ry(.45f), -.068f, 0, 0, .148f, .082f, .084f, cream);
  b(body, .205f, 0, .091f, .125f, .352f, .275f, 0x008b85);
  b(body, .212f, 0, .091f, .130f, .360f, .055f, 0x14b8ab);
  b(body, .260f, 0, -.026f, .034f, .098f, .098f, 0xffda50);
  b(body, .278f, 0, -.028f, .018f, .058f, .058f, 0xf2a024);

  M head = m * at(.256f, 0, .528f + bounce + nod) * rz(turn) * ry(tilt) * rx(.045f * sinf(t * 4));
  b(head, 0, 0, 0, .295f, .335f, .292f, 0xffbe50);
  b(head, .01f, 0, -.025f, .255f, .372f, .220f, 0xffca64);
  b(head, -.02f, 0, .125f, .250f, .298f, .095f, 0xffc65a);
  b(head, .02f, .03f, .178f, .120f, .140f, .055f, 0xffd274);
  b(head, .145f, 0, .002f, .026f, .052f, .205f, cream);
  for (int s : {-1, 1}) {
   float y = s * .182f;
   M ear = head * at(-.032f, y, .098f) * rx(s * (.16f + ears * .95f + (running ? .25f * cosf(cy * 2) : .055f * cosf(t * 7)))) * ry(-.12f);
   b(ear, 0, 0, -.072f, .162f, .074f, .220f, s > 0 ? 0x8c4520 : 0xa85828);
   b(ear, .01f, s * .018f, -.085f, .130f, .062f, .175f, s > 0 ? 0x9c5026 : 0xb86632);
   b(ear, .001f, 0, -.180f, .128f, .072f, .078f, s > 0 ? 0x74351c : 0x8e421e);
   b(head, .154f, s * .092f, .092f, .020f, .062f, .028f, 0xffe6b0);
   b(head, .152f, s * .088f, .016f, .018f, .082f, .086f, 0xfff8f0);
   b(head, .162f, s * .084f, .014f, .022f, .058f, .076f, 0x2a1820);
   b(head, .174f, s * .084f - .014f, .032f, .010f, .022f, .024f, 0xffffff);
   b(head, .152f, s * .142f, -.042f, .018f, .052f, .026f, 0xf89a64);
  }
  b(head, .186f, 0, -.058f, .120f, .168f, .092f, 0xffe4a8);
  mat = 6; b(head, .244f, 0, -.024f, .062f, .096f, .054f, 0x2d1a24); mat = 4;
  b(head, .190f, 0, -.106f, .102f, .132f, .022f + mouth * .030f, 0x4f2432);
  b(head, .180f, 0, -.122f - mouth * .026f, .114f, .136f, .024f, 0xffdf96);
  if (mouth > .2f) b(head, .232f, 0, -.128f - mouth * .027f, .076f, .068f, .036f, 0xff7a80);
  mat = 0; return head({.245f, 0, -.105f});
 }

 // === FLUFFY MICRO-VOXEL SNOWY WHITE BUNNY (Multi-layered plump fluffy fur, contoured cheeks, big glossy sclera eyes, tall pink-lined ears! Exact EP004 Cover match!) ===
 void bunny(V pos, float dir, float scale, float hopPhase, float shiver = 0.f, float happy = 0.f) {
  mat = 4;
  float sh = shiver * 0.008f * sinf(t * 42.f);
  float hopZ = (hopPhase >= 0.f) ? (0.14f * scale * max(0.f, sinf(hopPhase * pi))) : (happy > 0.5f ? 0.045f * scale * max(0.f, sinf(t * 8.f)) : 0.f);
  M b = M(pos + V(sh, 0, hopZ)) * rz(dir) * ry(hopPhase >= 0.f ? (-0.18f * cosf(hopPhase * pi)) : 0.f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x * scale, y * scale, z * scale}, {w * scale, d * scale, s * scale}, c); };
  int w1 = 0xfffbf6, w2 = 0xf0e9e4, w3 = 0xffffff, pk = 0xff9eb2, blk = 0x241c28;
  // Plump multi-stepped fluffy bunny torso + puffy cotton-ball tail!
  B(b, 0, 0, .145f, .31f, .25f, .225f, w1);
  B(b, -.01f, 0, .155f, .25f, .29f, .185f, w3);
  B(b, -.05f, 0, .120f, .24f, .27f, .180f, w2);
  B(b, -.195f, 0, .150f, .115f, .115f, .115f, w3);
  B(b, -.215f, 0, .160f, .080f, .130f, .085f, w2); // extra puffy cotton tail!
  for (int s : {-1, 1}) {
   B(b, .12f, s * .085f, .036f, .11f, .076f, .068f, w2);
   B(b, -.08f, s * .108f, .042f, .17f, .088f, .078f, w1);
  }
  // Fluffy Contoured Micro-Voxel Bunny Head + Big Expressive Sclera Eyes + Stepped Pink-Lined Ears!
  M hd = b * at(.128f * scale, 0, .288f * scale);
  B(hd, 0, 0, 0, .235f, .255f, .225f, w1);
  B(hd, .005f, 0, -.018f, .205f, .292f, .165f, w3); // adorable chubby bunny cheeks!
  B(hd, -.01f, 0, .100f, .185f, .210f, .065f, w3);  // rounded crown
  B(hd, .125f, 0, -.028f, .038f, .048f, .032f, 0xff8aa0); // twitching pink bunny nose!
  if (happy > 0.35f) B(hd, .122f, 0, -.068f, .026f, .046f, .022f, 0xff7888);
  for (int s : {-1, 1}) {
   M er = hd * at(-.02f * scale, s * .076f * scale, .105f * scale) * ry(-0.18f) * rx(s * (0.12f + 0.06f * sinf(t * 5.f)));
   B(er, 0, 0, .115f, .068f, .074f, .235f, w1);
   B(er, -.005f, 0, .235f, .054f, .058f, .058f, w3); // rounded ear tip!
   B(er, .028f, 0, .115f, .024f, .042f, .185f, pk);  // soft pink inner ear!
   B(hd, .110f, s * .072f, .016f, .018f, .068f, .070f, 0xfffaf4); // white sclera!
   B(hd, .120f, s * .070f, .016f, .020f, .048f, .058f, blk);      // glossy dark eye!
   B(hd, .132f, s * .070f - .010f, .032f, .009f, .018f, .020f, 0xffffff);
   B(hd, .114f, s * .108f, -.032f, .014f, .048f, .026f, 0xffaebc); // rosy cheeks!
  }
  mat = 0;
 }

 // Cute Voxel Snowman with carrot nose & stick arms!
 void snowman(M m) {
  mat = 0;
  box(m, {0, 0, .22f}, {.46f, .46f, .44f}, 0xf8fbff);
  box(m, {0, 0, .58f}, {.34f, .34f, .32f}, 0xffffff);
  box(m, {0, 0, .86f}, {.24f, .24f, .24f}, 0xf8fbff);
  // Coal eyes & buttons + bright orange carrot nose!
  for (int s : {-1, 1}) box(m, {.125f, s * .055f, .89f}, {.025f, .032f, .032f}, 0x241e28);
  box(m, {.16f, 0, .85f}, {.10f, .035f, .035f}, 0xf47a24); // carrot nose!
  for (float bz : {.52f, .62f}) box(m, {.175f, 0, bz}, {.025f, .034f, .034f}, 0x241e28);
  for (int s : {-1, 1}) beam(m, {0, s * .17f, .60f}, {.04f, s * .36f, .72f}, .024f, .024f, 0x5c3a24);
  // Cozy red scarf on snowman too!
  box(m, {0, 0, .74f}, {.28f, .28f, .055f}, 0xd8423c);
 }

 // Rustic Wooden Plank Bridge Board (carried by An & Mia, then laid cleanly across the icy creek!)
 void woodenBridgePlank(M m, bool withPosts = false) {
  mat = 1;
  for (int k = -2; k <= 2; k++)
   box(m, {k * .14f, 0, 0}, {.132f, 2.55f, .085f}, k % 2 ? 0x9c6236 : 0x8e562e);
  for (float cy : {-0.95f, 0.f, 0.95f})
   box(m, {0, cy, -.05f}, {.72f, .12f, .06f}, 0x6b3e22);
  if (withPosts) {
   // Little snow dusting & low wooden side cleats once placed across creek!
   for (int sx : {-1, 1}) for (float py : {-1.05f, 0.f, 1.05f}) {
    box(m, {sx * .36f, py, .16f}, {.08f, .08f, .34f}, 0x6b3e22);
    box(m, {sx * .36f, py, .34f}, {.09f, .09f, .04f}, 0xf6faff); // snow cap on post!
   }
   for (int sx : {-1, 1}) box(m, {sx * .36f, 0, .24f}, {.05f, 2.20f, .06f}, 0x84502b);
  }
  mat = 0;
 }

 // === EXPANDED NEW SETTING: SNOWY ALPINE PINE VALLEY & ICY CREEK ===
 void winterValley() {
  M I; mat = 0;
  // Snow-covered pine banks on BOTH sides of the icy blue creek (creek runs along y = -1.75..0.55!)
  for (int i = -18; i <= 18; i++) {
   float e1 = .04f * sinf(i * 0.7f), e2 = .04f * cosf(i * 0.6f);
   // Near/North snowy bank (y = 0.55..8.5, top surface z = 0.16!)
   box(I, {i * 1.0f, 4.55f + e1, -.36f}, {1.02f, 8.0f, .92f}, 0x7a8ca8);
   box(I, {i * 1.0f, 4.55f + e1, .12f}, {1.02f, 8.0f, .10f}, pick({0xf2f7ff, 0xeaf2fc, 0xf7faff}));
   // Far/South snowy bank (y = -5.8..-1.75, top surface z = 0.16!)
   box(I, {i * 1.0f, -3.75f + e2, -.36f}, {1.02f, 4.0f, .92f}, 0x7a8ca8);
   box(I, {i * 1.0f, -3.75f + e2, .12f}, {1.02f, 4.0f, .10f}, pick({0xf2f7ff, 0xeaf2fc, 0xf7faff}));
  }
  // Floating icy snow floes & snowy mid-stream boulder where Baby Bunny is stranded! (x = 0.45, y = -0.62)
  box(I, {0.45f, -0.62f, .04f}, {.82f, .76f, .32f}, 0x748298); // cold creek stone
  box(I, {0.45f, -0.62f, .21f}, {.76f, .70f, .07f}, 0xf6faff); // snowy boulder cap (z_top = 0.245!)
  for (float fx : {-3.2f, -1.5f, 2.8f, 5.4f})
   box(I, {fx + .08f * sinf(t + fx), -0.65f + .35f * sinf(fx), .01f}, {.42f, .36f, .04f}, 0xdceeff, 2);

  // Snow-laden Alpine Voxel Pine Trees!
  auto snowPine = [&](float x, float y, float s) {
   mat = 5;
   box(I, {x, y, .55f * s}, {.28f * s, .28f * s, 1.15f * s}, 0x5c3c2a);
   for (int k = 0; k < 5; k++) {
    float w = (1.65f - k * .28f) * s;
    float z = (0.95f + k * .58f) * s;
    box(I, {x, y, z}, {w, w, .46f * s}, k % 2 ? 0x2d5e4c : 0x386e58);
    box(I, {x, y, z + .24f * s}, {w * .94f, w * .94f, .15f * s}, 0xf4f8ff); // crisp snow blanket on boughs!
   }
   box(I, {x, y, 3.85f * s}, {.28f * s, .28f * s, .32f * s}, 0xffffff);
   mat = 0;
  };
  snowPine(-4.5f, 3.8f, 1.05f);
  snowPine(-1.6f, 5.2f, 1.15f);
  snowPine(3.6f, 4.2f, 1.12f);
  snowPine(6.8f, 3.6f, 1.05f);
  snowPine(-3.8f, -3.9f, 0.95f);
  snowPine(4.2f, -4.1f, 1.02f);

  // Cozy Glowing Alpine Wooden Cabin with warm golden windows & curling chimney smoke! (x = 1.4, y = 7.4)
  {
   M cb = at(1.4f, 7.6f, 0.16f);
   mat = 1;
   box(cb, {0, 0, 1.15f}, {3.6f, 2.8f, 2.3f}, 0x865030);
   for (int k = 0; k < 6; k++) {
    box(cb, {0, 0, 2.35f + k * .22f}, {3.8f - k * .52f, 3.0f, .24f}, 0x6e4028);
    box(cb, {0, 0, 2.48f + k * .22f}, {3.9f - k * .52f, 3.1f, .12f}, 0xf4f8ff); // snowy roof!
   }
   // Warm glowing cabin windows & wooden door!
   box(cb, {-0.85f, -1.44f, 1.05f}, {.72f, .08f, .76f}, 0xffcf6e, 1);
   box(cb, {0.85f, -1.44f, 1.05f}, {.72f, .08f, .76f}, 0xffcf6e, 1);
   box(cb, {0.f, -1.44f, 0.85f}, {.72f, .10f, 1.45f}, 0x5c3420);
   box(cb, {0.f, -1.44f, 2.75f}, {.55f, .08f, .55f}, 0xffcf6e, 1);
   // Stone chimney + gentle drifting white smoke puffs!
   box(cb, {1.05f, 0.2f, 3.45f}, {.48f, .48f, 1.25f}, 0x6c7280);
   for (int k = 0; k < 6; k++) {
    float p = fmodf(t * 0.35f + k / 6.f, 1.f);
    float sz = 0.22f + 0.28f * p;
    box(cb, {1.05f + 0.35f * p, 0.2f + 0.12f * sinf(t + k), 4.15f + p * 1.65f}, {sz, sz, sz}, 0xf2f6fc, 2);
   }
   mat = 0;
  }

  // Distant majestic snow-capped alpine mountains!
  for (int i = -4; i <= 5; i++) {
   float mx = i * 6.5f;
   float mh = 5.5f + 2.8f * fabsf(sinf(i * 1.3f));
   for (int k = 0; k < 4; k++)
    box(I, {mx, 22.f, mh * (k * .24f + .12f)}, {8.2f - k * 1.5f, 5.f, mh * .28f}, k >= 2 ? 0xeef4ff : 0x8ea4c4);
  }

  // Sparkling drifting 3D voxel snowflakes!
  for (int k = 0; k < 160; k++) {
   float sx = rd(-6.5f, 7.5f) + .35f * sinf(1.4f * t + k);
   float sy = rd(-4.5f, 6.5f) + .22f * cosf(1.1f * t + k);
   float sz = fmodf(rd(0, 4.2f) + 40.f - t * .42f, 4.2f);
   if ((V(sx, sy, sz) - cam.p).len() < .55f) continue;
   box(at(sx, sy, sz) * rz(t * 2 + k), {}, {.038f, .038f, .038f}, 0xffffff, 1);
  }
 }

 void scene() {
  winterValley();
  // Snowman stands cheerfully on the north snowbank at (-1.85, 2.25, 0.17)!
  snowman(at(-1.85f, 2.25f, 0.17f) * rz(-0.35f));

  if (t < 8.5f) {
   // === ACT 1 (0.0..8.5s): COZY WINTER PLAY — An, Mia & Pip smiling beside their freshly built Snowman! ===
   woodenBridgePlank(at(-2.85f, 1.55f, 0.22f) * rz(0.25f), false);
   kid(at(-1.15f, 2.05f, 0.17f) * rz(-pi * 0.58f), 0.05f, 0.90f, 0.f, 0.25f);
   mia(at(-2.45f, 2.05f, 0.17f) * rz(-pi * 0.42f), 0.05f, 0.92f, 0.f, 0.25f, 0.12f);
   float happyBounce = (t > 5.2f && t < 6.4f) ? (t - 5.2f) * 2.0f : -1.f;
   puppy(at(-1.75f, 1.35f, 0.17f) * rz(-pi * 0.48f), happyBounce, -0.15f, 0.f, 0.72f, 0.55f, 1.15f);
   // Stranded Baby Bunny & worried Mother Bunny already visible in creek!
   bunny({0.45f, -0.62f, 0.245f}, -1.5f, 0.85f, -1.f, 1.0f, 0.f);
   bunny({0.45f, -2.35f, 0.17f}, 1.55f, 1.25f, -1.f, 0.f, 0.f);

   view({-1.65f + 0.35f * sm(0, 8.5f, t), -1.45f, 1.38f},
        {-1.75f, 1.85f, 0.86f}, 1.00f, 0.74f);

  } else if (t < 17.5f) {
   // === ACT 2 (8.5..17.5s): OBSTACLE — Pip hears squeaks and spots Baby Bunny stranded on icy mid-creek boulder! ===
   float s = t - 8.5f;
   woodenBridgePlank(at(-2.85f, 1.55f, 0.22f) * rz(0.25f), false);
   kid(at(-1.15f, 2.05f, 0.17f) * rz(-0.75f), 0.08f, 0.25f, 0.f, 0.25f);
   mia(at(-2.45f, 2.05f, 0.17f) * rz(-0.65f), 0.08f, 0.25f, 0.f, 0.25f, -0.2f);
   float runEdge = sm(0.5f, 3.2f, s);
   float px = -1.75f + 1.85f * runEdge;
   float py = 1.35f - 0.55f * runEdge;
   puppy(at(px, py, 0.17f) * rz(-1.35f), (runEdge > 0.05f && runEdge < 0.95f) ? s * 1.6f : -1.f,
         0.18f, 0.05f, (t > 12.9f && t < 13.7f) ? 0.85f : 0.20f, 0.80f, 0.25f);

   // Stranded shivering Baby Bunny on icy creek stone + anxious Mother Bunny hopping on far snowbank!
   bunny({0.45f, -0.62f, 0.245f}, -1.5f, 0.85f, -1.f, 1.0f, 0.f);
   bunny({0.45f + 0.25f * sinf(s * 2.2f), -2.25f, 0.17f}, 1.55f, 1.25f, fmodf(s * 1.2f, 1.f), 0.f, 0.f);

   if (s < 4.5f) {
    view({1.85f, -2.55f, 1.25f}, {0.35f, -0.55f, 0.45f}, 1.08f, 0.78f);
   } else {
    // Heart-tugging close-up of tiny shivering Baby Bunny on the icy boulder!
    view({-0.65f, -1.65f, 0.78f}, {0.45f, -0.62f, 0.42f}, 1.32f + 0.12f * sm(4.5f, 9.0f, s), 0.86f);
   }

  } else if (t < 27.0f) {
   // === ACT 3 (17.5..27.0s): TEAMWORK — Pip alerts An & Mia, who carry the wooden plank & lay a sturdy bridge across the creek! ===
   float s = t - 17.5f;
   float carry = sm(2.2f, 7.6f, s); // t = 19.7..25.1
   float setBridge = sm(7.6f, 8.7f, s); // t = 25.1..26.2 (thud at 26.2s!)
   float bx = -2.2f + 2.65f * carry;
   float by = 1.60f - 0.75f * carry;
   kid(at(bx + 0.48f, by + 0.25f, 0.17f) * rz(-1.55f), 0.12f * setBridge, 0.75f, 0.85f * (1.f - setBridge),
       (carry > 0.05f && carry < 0.95f) ? s * 0.95f : 0.25f);
   mia(at(bx - 0.48f, by + 0.25f, 0.17f) * rz(-1.55f), 0.12f * setBridge, 0.75f, 0.85f * (1.f - setBridge),
       (carry > 0.05f && carry < 0.95f) ? s * 0.95f : 0.25f, 0.f);
   puppy(at(bx + 0.95f, by - 0.15f, 0.17f) * rz(-1.85f), (carry > 0.05f && carry < 0.95f) ? s * 1.4f : -1.f,
         -0.12f, 0.1f, 0.75f, 0.70f, 1.0f);

   if (setBridge < 0.85f) {
    // Carried horizontally by An & Mia toward the creek!
    woodenBridgePlank(at(bx, by - 0.25f - 0.40f * setBridge, 0.78f - 0.56f * setBridge) * rz(pi * 0.5f * (1.f - setBridge)), false);
   } else {
    // Bridge firmly placed across the icy blue creek connecting boulder to safe snowbank!
    woodenBridgePlank(at(0.45f, -0.62f, 0.26f), true);
   }
   bunny({0.45f, -0.62f, 0.245f + 0.08f * setBridge}, -1.5f, 0.85f, -1.f, 1.f - setBridge, 0.f);
   bunny({0.45f, -2.25f, 0.17f}, 1.55f, 1.25f, -1.f, 0.f, 0.f);

   view({-1.65f + 1.95f * sm(0, 9.5f, s), -3.55f, 1.62f},
        {-0.45f + 0.70f * sm(0, 9.5f, s), 0.25f, 0.65f}, 0.94f, 0.72f);

  } else if (t < 33.8f) {
   // === ACT 4 (27.0..33.8s): BRAVE HOPS & REUNION — Baby Bunny hops across wooden bridge into Mother Bunny's warm nuzzle! ===
   float s = t - 27.0f;
   woodenBridgePlank(at(0.45f, -0.62f, 0.26f), true);
   kid(at(1.25f, 1.25f, 0.17f) * rz(-1.95f), 0.08f, 0.92f, 0.f, 0.25f);
   mia(at(0.25f, 1.45f, 0.17f) * rz(-1.65f), 0.08f, 0.92f, 0.f, 0.25f, 0.f);
   // Pip cheering cheerfully at the north head of the wooden bridge!
   puppy(at(-0.28f, 0.72f, 0.17f) * rz(-1.15f), -1.f, -0.10f, -0.10f, 0.78f, 0.72f, 1.20f);

   float cross = sm(1.5f, 5.2f, s); // t = 28.5..32.2s (synced to wood_hop SFX!)
   float by = -0.62f - 1.38f * cross;
   float bz = (cross < 0.88f) ? 0.305f : (0.305f + (0.17f - 0.305f) * sm(0.88f, 1.f, cross));
   float hopP = (cross > 0.01f && cross < 0.98f) ? fmodf(cross * 5.0f, 1.0f) : -1.f;
   bunny({0.45f, by, bz}, -1.55f, 0.85f, hopP, 0.f, sm(5.0f, 6.5f, s));
   bunny({0.45f, -2.32f + 0.12f * sm(4.8f, 6.2f, s), 0.17f}, 1.55f, 1.25f, -1.f, 0.f, sm(4.8f, 6.2f, s));

   // Iconic cover-art angle cleanly framing Pip, An, Mia, Wooden Bridge, Hopping Baby Bunny & Waiting Mother Bunny!
   view({-2.05f + 0.35f * sm(0, 6.8f, s), -3.35f - 0.15f * sm(0, 6.8f, s), 1.36f},
        {0.32f, -0.78f, 0.56f}, 0.98f, 0.76f);

  } else {
   // === ACT 5 (33.8..42.0s): GOLDEN WINTER SUNSET FINALE — Reunion nuzzle & warm family portrait by the snowman & cabin! ===
   float s = t - 33.8f;
   float pull = sm(1.2f, 8.2f, s);
   woodenBridgePlank(at(0.45f, -0.62f, 0.26f), true);
   kid(at(1.22f, 1.28f, 0.17f) * rz(-1.85f), 0.04f, 0.95f, 0.f, 0.25f);
   mia(at(0.35f, 1.48f, 0.17f) * rz(-1.55f), 0.04f, 0.95f, 0.f, 0.25f, 0.f);
   puppy(at(-0.35f, 0.95f, 0.17f) * rz(-1.25f), -1.f, -0.12f, 0.f, 0.80f, 0.65f, 1.30f);
   // Mother & Baby Bunny nuzzling happily on the safe snowy bank!
   bunny({0.36f, -2.02f, 0.17f}, -1.25f, 0.85f, -1.f, 0.f, 1.0f);
   bunny({0.58f, -2.35f, 0.17f}, 1.75f, 1.25f, -1.f, 0.f, 1.0f);

   // Sparkling golden winter sunset motes!
   for (int k = 0; k < 28; k++) {
    float ang = k * 2.4f + s * 0.45f;
    float rr = 0.6f + 1.8f * ((k * 7) % 11) / 10.f;
    float zz = fmodf(0.4f + k * 0.15f + s * 0.22f, 2.8f);
    box(at(0.4f + cosf(ang) * rr, -0.5f + sinf(ang) * rr, zz), {}, {.024f, .024f, .024f}, 0xffe696, 1);
   }
   view({-1.55f - 0.65f * pull, -3.45f - 1.15f * pull, 1.48f + 0.52f * pull},
        {0.35f, 0.15f + 0.45f * pull, 0.72f + 0.22f * pull}, 0.98f, 0.70f);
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
