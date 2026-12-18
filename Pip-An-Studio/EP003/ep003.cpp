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
V sun = V(-.48f, .52f, .76f).unit();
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
 float bend = 0, look = 0;
 mt19937 gen{3030};
 float rd(float a = 0, float b = 1) { return a + (b - a) * (gen() / 4294967296.f); }
 int pick(initializer_list<int> a) { return *(a.begin() + gen() % a.size()); }
 int mat = 0;

 void box(M m, V p, V d, int c, int flag = 0, float k = 1) { boxes.push_back({m * M(p), d * .5f, col(c) * k, flag, mat}); }
 void beam(M b, V p, V q, float w, float h, int c) {
  V a = (q - p).unit(), n = (abs(a.z) > .96f ? X : Z).cross(a).unit();
  box(b * M((p + q) * .5f, a, n, a.cross(n)), {}, V((q - p).len() + .006f, w, h), c);
 }
 void view(V c, V l, float f, float aperture = 0.85f, float dist = 0) {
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
  float glow = sat((r.dot(sun) - .42f) * 1.9f);
  V skycolor = mix({255, 214, 158}, {72, 162, 224}, sm(-.05f, .46f, r.z)) + V(140, 102, 54) * (glow * glow * glow);
  if (r.z > .05f && r.z < .55f) {
   float v = 1 / r.z;
   float u = (cam.p.x * .022f + r.x * v - .006f * t), w = (cam.p.y * .022f + r.y * v);
   float cloud = .71f * tile(u * .72f, w * 1.3f) + .28f * tile(u * 2.88f, w * 5.2f);
   skycolor = mix(skycolor, {255, 240, 216}, sm(.42f, .84f, cloud) * .58f * sm(.05f, .19f, r.z) * sm(.55f, .36f, r.z));
  }
  return skycolor;
 }

 V lit(const Face& f, V p, V r, float z, float ao = 1) {
  float a = f.n.dot(sun); float b = a > 0 ? a * shadow(p, a) : 0;
  float top = f.n.z, side = f.n.x;
  V amb = V(.84f, .84f, .92f) + V(.11f, .11f, .11f) * top + V(.07f, .05f, .03f) * side;
  V c = f.c * (amb * ao + V(.56f, .41f, .22f) * b);
  if (f.flag == 1) {
   float elev = sat(.5f + (p.z - f.center.z) / (.01f + 2 * (f.du * fabsf(f.U.z) + f.dv * fabsf(f.Vv.z))));
   return f.c * V(1.22f, 1.18f + (1 - elev) * .12f, 1.16f + (1 - elev) * .30f);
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
   if (f.mat == 0) { float rep = (f.c.y > f.c.x * 1.05f) ? 11.f : 18.f; amp = .052f * tile(gx * rep, gy * rep) + .026f * tile(gx * rep * .5f, gy * rep * .5f); }
   else if (f.mat == 1) amp = .064f * tile(gx * 62, gy * 7) + .025f * tile(gx * 84, gy * 20);
   else if (f.mat == 2) amp = .019f * tile(gx * 69, gy * 69) + .013f * tile(gx * 32, gy * 32);
   else if (f.mat == 3) amp = .072f * tile(gx * 58, gy * 23);
   else if (f.mat == 4) amp = .028f * tile(gx * 55, gy * 55) + .019f * tile(gx * 27, gy * 27);
   else if (f.mat == 5) amp = .080f * tile(gx * 7.8f, gy * 7.8f) + .040f * tile(gx * 17, gy * 17);
   float up = sat(.5f + .5f * (u * f.U.z / (f.du + .00001f) + v * f.Vv.z / (f.dv + .00001f)));
   c = c * (1 + amp * (1 - sm(.009f, .034f, fw)) + .103f * (up - .5f) + amount * (.072f * light - .025f));
   c = c + V(32, 28, 22) * (edge * (.27f + b) + amount * (.35f + max(0.f, light) * .88f));
   if (f.mat == 2 || f.mat == 4) {
    float rim = sat(.22f + f.n.dot(V(.21f, -.43f, .85f)));
    c = c + V(13, 9, 5) * (rim * (.3f + .7f * up));
   }
   if (f.mat == 6) {
    float shine = sat(f.n.dot((V(-.24f, -.5f, .82f) - r).unit()));
    shine *= shine; shine *= shine; shine *= shine; shine *= shine;
    c = c + V(46, 46, 48) * (shine + edge * .89f + .29f * amount);
   }
  }
  // Golden autumn afternoon warmth!
  c = c * V(1.03f, .96f, .88f) + V(8, 4, 0);
  float haze = 1 - expf(-max(0.f, z - 3.6f) * .016f);
  float far = sm(2.2f, 7.2f, z);
  return mix(c * V(1.f - .06f * far, 1.f - .07f * far, 1.f - .05f * far), V(232, 206, 178), haze);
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

 void render(int w, int h, float time) {
  W = w; H = h; t = time;
  pix.assign(W * H, Pixel{});
  sh.assign(SH * SH, Pixel{});
  faces.clear(); boxes.clear();
  faces.reserve(85000); boxes.reserve(22000);
  bend = 0; look = 0;
  scene();
  draw(2);
  draw(0);
  row.resize(W * H); out.resize(W * H);
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
   int i = y * W + x; V r = cam.ray(x, y); auto px = pix[i];
   float z = px.d ? 1 / px.d : 150; V p = cam.p + r * z;
   if (px.face < 0) row[i] = sky(r.unit());
   else { auto f = faces[px.face]; row[i] = lit(f, p, r.unit(), z, aoAt(x, y, r, f.n, z)); }
  }
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
   int i = y * W + x; V c = row[i]; float d = pix[i].d;
   float a = sat((fabsf(1 - focus * d) - .27f) * 1.10f) * ap * W * .0021f;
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
   c = c * (1 - .19f * (U * U + v * v));
   float warmEnd = sm(34.5f, 40.0f, t) * (.06f + .24f * sat(.86f - v * 1.7f - U * U * 2.6f));
   c = c * V(1 + warmEnd * .26f, 1 + warmEnd * .08f, 1 - warmEnd * .16f) + V(24, 9, 0) * warmEnd;
   for (int l = 0; l < 3; l++) { float& q = (&c.x)[l]; if (q > 225) q = 225 + (q - 225) * 31.f / (31.f + q - 225); }
   out[i] = c;
  }
 }

 // === CANONICAL PIP & AN ASSETS (100% faithful to rain.cpp!) ===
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
   box(m, {-.013f, k * .079f, .189f}, {.179f, .002f, .006f}, 0xff8f55);
   box(m, {.099f, k * .075f, .095f}, {.034f, .003f, .006f}, 0xff7964);
   for (int j = 0; j < 8; j++) box(m, {-.088f + j * .033f, k * .0783f, .007f}, {.017f, .002f, .012f}, 0xd4aa69);
   box(m, {-.099f, k * .022f, .232f}, {.014f, .01f, .069f}, 0x352632);
  }
  b(-.099f, .265f, .014f, .055f, .014f, 0x3a2433); mat = prev;
 }

 // Canonical An — UPGRADED TO MICRO-VOXEL (Contoured stepped head, layered hair, pocket/zipper detail, bright sclera+glint eyes, iconic yellow jacket & shiny red boots!)
 void kid(M m, float pose, float feeling, float arm = 0, float walk = 0.25f) {
  mat = 2; bool sitting = walk < 0; float cycle = walk * tau, bob = sitting ? 0 : .026f * abs(cosf(cycle));
  M h = m * at(0, 0, sitting ? .201f : (.606f + bob - .27f * bend));
  M torso = h * ry(pose * .35f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  B(h, 0, 0, 0, .248f, .348f, .168f, 0x284060);
  // Layered stepped yellow hooded jacket (matching Thumbnail micro-voxel pockets, cuffs, hood & hem!)
  B(torso, 0, 0, .216f, .258f, .372f, .382f, 0xffb822);
  B(torso, 0, 0, .232f, .270f, .352f, .318f, 0xffc636);
  B(torso, 0, 0, .060f, .278f, .392f, .084f, 0xe48d16);
  // Layered yellow hood draped behind neck + cream inner tee + clean neck (ZERO gap!)
  B(torso, -.105f, 0, .378f, .185f, .430f, .148f, 0xe69214);
  B(torso, -.142f, 0, .410f, .112f, .375f, .112f, 0xffbe28);
  for (int s : {-1, 1}) B(torso, -.01f, s * .192f, .398f, .165f, .086f, .112f, 0xf2a018);
  B(torso, .020f, 0, .405f, .238f, .322f, .082f, 0xf69818);
  B(torso, .015f, 0, .488f, .168f, .168f, .105f, 0xf6b684);
  // Front zipper + metallic pull + stepped hip pockets + cream drawstrings
  B(torso, .136f, 0, .225f, .022f, .024f, .318f, 0x854026);
  B(torso, .148f, 0, .315f, .016f, .026f, .042f, 0xffd250);
  for (int s : {-1, 1}) {
   B(torso, .136f, s * .108f, .145f, .028f, .128f, .115f, 0xe28d14);
   B(torso, .144f, s * .108f, .195f, .026f, .132f, .028f, 0xffd442);
   B(torso, .144f, s * .084f, .318f, .018f, .018f, .138f, 0xfff0c8);
   B(torso, .146f, s * .084f, .248f, .022f, .022f, .026f, 0x7b4438);
  }
  for (int s : {-1, 1}) {
   M side = torso * at(0, s * .226f, .330f);
   float a = sitting ? (-.54f - arm * .95f) : (bend > 0.2f ? (-.68f - arm * .6f) : (.60f * cosf(cycle) * s));
   M upper = side * ry(a) * rx(.15f * s);
   B(upper, 0, 0, -.086f, .128f, .130f, .220f, 0xffbe22);
   B(upper, 0, 0, -.075f, .136f, .122f, .165f, 0xffca3a);
   M fore = upper * at(0, 0, -.172f) * ry(sitting ? -.45f : -.28f);
   B(fore, 0, 0, -.076f, .124f, .128f, .158f, 0xffbe22);
   B(fore, 0, 0, -.146f, .132f, .134f, .036f, 0xd9881b);
   B(fore, 0, 0, -.200f, .100f, .104f, .098f, 0xfab684);
   B(fore, .036f, -s * .036f, -.190f, .036f, .032f, .048f, 0xf2a674);
   M leg;
   if (sitting) {
    beam(h, {0, s * .098f, 0}, {.225f, s * .102f, .059f}, .157f, .148f, 0x344768);
    beam(h, {.225f, s * .102f, .059f}, {.431f, s * .109f, -.083f}, .115f, .122f, 0x2c3c5a);
    leg = h * at(.505f, s * .11f, -.113f) * ry(-1.04f);
   } else {
    float ph = fmod(cycle + (s == 1 ? pi : 0), tau);
    float footz = .09f * max(0.f, sinf(ph)), footx = ph < pi ? -.20f * cosf(ph) : .2f - .4f * (ph - pi) / pi;
    V ankle(footx, s * .102f, .12f + footz - .606f - bob + .27f * bend), knee = ankle * .5f + V(.038f + footz + .152f * bend, .05f * s, .009f);
    beam(h, {0, s * .10f, 0}, knee, .148f, .147f, 0x344768); beam(h, knee, ankle, .120f, .122f, 0x2c3c5a);
    leg = m * at(footx, s * .102f, footz);
   }
   boot(leg);
  }
  // Contoured Micro-Voxel Head (soft beveled silhouette, 3D stepped nose, glossy eyes, layered messy dark hair!)
  M face = torso * at(.017f, 0, .685f) * ry(pose * .70f + .024f * sinf(t * 3)) * rz(look + .032f * sinf(t * 2.5f));
  B(face, 0, 0, .01f, .40f, .43f, .41f, 0xffc394);
  B(face, .01f, 0, -.01f, .44f, .39f, .35f, 0xffc799);
  B(face, 0, 0, -.02f, .37f, .465f, .35f, 0xfdba8a);
  B(face, .04f, 0, -.188f, .31f, .34f, .078f, 0xf8b482);
  B(face, .228f, 0, -.058f, .050f, .044f, .044f, 0xf4a474);
  B(face, .242f, 0, -.068f, .028f, .034f, .026f, 0xf8b082);
  for (int s : {-1, 1}) {
   B(face, .01f, s * .242f, -.045f, .080f, .054f, .098f, 0xf4a87a);
   B(face, .216f, s * .150f, -.092f, .018f, .080f, .034f, 0xfc9480);
   float blink = fabsf(sinf(t * 1.81f + .12f)); float y = s * .106f;
   if ((blink < .08f && feeling > 0) || feeling > .93f) {
    B(face, .226f, y, -.018f, .022f, .076f, .018f, 0x2c1b26);
    for (int k : {-1, 1}) B(face, .222f, y + k * .035f, -.032f, .018f, .018f, .020f, 0x2c1b26);
   } else {
    B(face, .220f, y, -.016f, .016f, .094f, .098f, 0xfff8f0);
    B(face, .228f, y - s * .006f, -.018f, .020f, .066f, .088f, 0x26161c);
    B(face, .236f, y - s * .006f, -.044f, .010f, .052f, .022f, 0x62362c);
    B(face, .240f, y - .016f, .006f, .012f, .024f, .026f, 0xffffff);
    B(face, .240f, y + .014f, -.034f, .010f, .012f, .012f, 0xffeedc);
    B(face, .224f, y, .038f, .024f, .100f, .016f, 0x26161c);
   }
   box(face * at(.226f, y, .074f) * rx(.20f * min(0.f, feeling) * s), {}, {.024f, .078f, .022f}, 0x35222c);
  }
  B(face, .220f, 0, -.138f, .018f, .070f, .016f, 0x8c3842);
  for (int s : {-1, 1}) B(face, .222f, s * .042f, -.132f + feeling * .016f, .016f, .020f, .018f, 0x8c3842);

  // Layered Tousled Micro-Voxel Dark Espresso Hair (26 stepped locks matching Thumbnail!)
  mat = 3;
  int h1 = 0x2b1d26, h2 = 0x3a2832, h3 = 0x48323c;
  B(face, -.045f, 0, .190f, .45f, .50f, .16f, h1);
  B(face, -.030f, 0, .270f, .37f, .43f, .095f, h2);
  B(face, -.188f, 0, -.01f, .135f, .48f, .34f, h1);
  B(face, .04f, -.08f, .330f, .11f, .09f, .085f, h3);
  B(face, -.04f, .09f, .340f, .12f, .10f, .095f, h2);
  B(face, .10f, .04f, .310f, .10f, .12f, .075f, h3);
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

 // Canonical Pip — UPGRADED TO FLUFFY MICRO-VOXEL (Contoured fluffy cheeks, big sclera+iris+glint eyes, stepped fur tufts, turquoise collar + gold medal!)
 V puppy(M m, float phase, float tilt, float turn, float mouth, float ears, float joy = 0.8f, float nod = 0.f, float pawLift = 0.f) {
  mat = 4; bool running = phase >= 0; float cy = tau * phase;
  float bounce = running ? .043f * abs(cosf(cy)) : .008f * sinf(t * 4.3f);
  M body = m * at(0, 0, .333f + bounce) * ry(running ? .092f * sinf(cy * 2) : 0);
  auto b = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  int gold = 0xf4a83c, goldLt = 0xffc458, goldDk = 0xe08d28, cream = 0xffe4a8;
  // Fluffy stepped micro-voxel puppy torso
  b(body, 0, 0, 0, .51f, .288f, .254f, gold);
  b(body, .01f, 0, .02f, .44f, .312f, .210f, goldLt);
  b(body, .02f, 0, -.076f, .489f, .268f, .145f, cream);
  b(body, -.205f, 0, .012f, .155f, .265f, .236f, goldDk);
  b(body, .160f, 0, .046f, .212f, .316f, .246f, goldLt); // fluffy chest ruff!
  b(body, .210f, 0, -.020f, .120f, .220f, .140f, cream);  // soft cream chest bib!
  for (int s : {-1, 1}) {
   for (int i : {-1, 1}) {
    float k = cy + (i < 0 ? pi : 0) + (s < 0 ? pi : 0);
    M joint = body * at(i * .177f, s * .096f, -.042f);
    bool nudgePaw = (i == 1 && s == -1 && pawLift > 0.01f);
    float ext = nudgePaw ? (0.16f * pawLift) : (running ? (.136f * sinf(k)) : .012f * i);
    float pz = nudgePaw ? (0.046f + 0.14f * pawLift) : (.046f + (running ? .106f * max(0.f, cosf(k)) : 0.f));
    V end = m({i * .185f + ext, s * .105f, pz});
    V knee = mix(end, joint.p, .55f) + body.x * (i < 0 ? .05f : -.021f);
    beam({}, joint.p, knee, .106f, .102f, gold); beam({}, knee, end, .084f, .084f, 0xf9c268);
    M pm(end, m.x, m.y, m.z);
    b(pm, .022f, 0, 0, .134f, .102f, .088f, cream);
    b(pm, .068f, 0, -.016f, .060f, .086f, .052f, 0xfff0c8); // cute stepped toes!
   }
   b(body, -.125f, s * .148f, .048f, .092f, .020f, .078f, goldDk);
   b(body, .207f, s * .165f, .071f, .052f, .008f, .048f, 0xfdd153);
   b(body, .179f, s * .165f, .041f, .008f, .008f, .156f, 0x10bba1);
  }
  // Fluffy stepped wagging tail!
  float wag = sinf(t * (10.f + joy * 5.f)) * (0.16f + 0.55f * joy);
  M tail = body * at(-.235f, 0, .085f) * rz(wag) * ry(-.35f + 0.85f * joy + .18f * sinf(t * 9));
  b(tail, -.078f, 0, 0, .185f, .088f, .090f, gold);
  b(tail * at(-.142f, 0, 0) * ry(.45f), -.068f, 0, 0, .148f, .082f, .084f, cream);
  // Signature turquoise collar + gleaming gold medal tag!
  b(body, .205f, 0, .091f, .125f, .352f, .275f, 0x008b85);
  b(body, .212f, 0, .091f, .130f, .360f, .055f, 0x14b8ab);
  b(body, .260f, 0, -.026f, .034f, .098f, .098f, 0xffda50);
  b(body, .278f, 0, -.028f, .018f, .058f, .058f, 0xf2a024);

  // Fluffy Contoured Micro-Voxel Puppy Head (beveled cheeks, brow tufts, big glossy eyes with white sclera!)
  M head = m * at(.256f, 0, .528f + bounce + nod) * rz(turn) * ry(tilt) * rx(.045f * sinf(t * 4));
  b(head, 0, 0, 0, .295f, .335f, .292f, 0xffbe50);
  b(head, .01f, 0, -.025f, .255f, .372f, .220f, 0xffca64); // fluffy stepped puppy cheeks!
  b(head, -.02f, 0, .125f, .250f, .298f, .095f, 0xffc65a); // rounded crown
  b(head, .02f, .03f, .178f, .120f, .140f, .055f, 0xffd274); // cute head fur tuft!
  b(head, .145f, 0, .002f, .026f, .052f, .205f, cream);
  for (int s : {-1, 1}) {
   float y = s * .182f;
   M ear = head * at(-.032f, y, .098f) * rx(s * (.16f + ears * .95f + (running ? .25f * cosf(cy * 2) : .055f * cosf(t * 7)))) * ry(-.12f);
   b(ear, 0, 0, -.072f, .162f, .074f, .220f, s > 0 ? 0x8c4520 : 0xa85828);
   b(ear, .01f, s * .018f, -.085f, .130f, .062f, .175f, s > 0 ? 0x9c5026 : 0xb86632); // fluffy ear texture
   b(ear, .001f, 0, -.180f, .128f, .072f, .078f, s > 0 ? 0x74351c : 0x8e421e);
   b(head, .154f, s * .092f, .092f, .020f, .062f, .028f, 0xffe6b0); // expressive puppy eyebrows!
   // Big glossy expressive eyes with crisp white sclera & double sparkle glints (exact Thumbnail match!)
   if (fabsf(sinf(t * 1.44f + .8f)) < .08f || joy > 1.35f) {
    b(head, .156f, s * .088f, .022f, .022f, .068f, .018f, 0x341e28);
   } else {
    b(head, .152f, s * .088f, .016f, .018f, .082f, .086f, 0xfff8f0);       // white sclera!
    b(head, .162f, s * .084f, .014f, .022f, .058f, .076f, 0x2a1820);       // big glossy iris!
    b(head, .174f, s * .084f - .014f, .032f, .010f, .022f, .024f, 0xffffff); // main eye glint!
    b(head, .174f, s * .084f + .012f, -.006f, .009f, .012f, .012f, 0xffdfbc); // lower brown rim glint
   }
   b(head, .152f, s * .142f, -.042f, .018f, .052f, .026f, 0xf89a64); // rosy puppy blush
  }
  b(head, .186f, 0, -.058f, .120f, .168f, .092f, 0xffe4a8);
  mat = 6; b(head, .244f, 0, -.024f, .062f, .096f, .054f, 0x2d1a24); b(head, .265f, -.018f, -.005f, .022f, .034f, .014f, 0x6c4a52);
  mat = 4; b(head, .190f, 0, -.106f, .102f, .132f, .022f + mouth * .030f, 0x4f2432);
  b(head, .180f, 0, -.122f - mouth * .026f, .114f, .136f, .024f, 0xffdf96);
  if (mouth > .2f) b(head, .232f, 0, -.128f - mouth * .027f, .076f, .068f, .036f, 0xff7a80);
  mat = 0; return head({.245f, 0, -.105f});
 }

 // Canonical Gray Kitten — UPGRADED TO FLUFFY MICRO-VOXEL (Contoured head, tabby stripes, bright sclera + teal-green glossy eyes!)
 void kitten(V pos, float dir, float pace, float tilt, float yaw) {
  mat = 4; M cat = M(pos) * rz(dir);
  float b = pace < 0 ? .004f * sinf(5 * t) : .021f * abs(cosf(pace * tau));
  int gray = 0x7d88a2, grayDk = 0x5d6780, white = 0xfff5e4, black = 0x221c2e;
  float h = .183f + b;
  box(cat, {0, 0, h}, {.304f, .178f, .160f}, gray);
  box(cat, {0, 0, h + .078f}, {.22f, .13f, .022f}, grayDk); // cute tabby back stripe!
  box(cat, {.062f, 0, h - .030f}, {.206f, .182f, .125f}, white);
  for (int i : {-1, 1}) for (int j : {-1, 1}) {
   float a = pace < 0 ? 0 : pace * tau + (i * j == 1 ? pi : 0);
   float y = j * .060f, x = i * .104f + (pace < 0 ? 0 : .072f * sinf(a)), z = .025f + (pace < 0 ? 0 : .058f * max(0.f, cosf(a)));
   beam(cat, {i * .098f, y, h}, {x, y, z}, .058f, .062f, gray);
   box(cat, {x + .014f, y, z}, {.080f, .066f, .054f}, white);
  }
  M tail = cat * at(-.135f, 0, h) * rz(.32f * sinf(t * 6)) * ry(.78f);
  box(tail, {-.062f, 0, 0}, {.142f, .048f, .050f}, gray); box(tail, {-.145f, 0, 0}, {.054f, .048f, .052f}, white);
  M head = cat * at(.140f, 0, h + .118f) * rz(yaw) * ry(tilt) * rx(.06f * sinf(4 * t));
  box(head, {}, {.198f, .238f, .195f}, gray);
  box(head, {.005f, 0, -.018f}, {.175f, .265f, .148f}, gray); // fluffy contoured kitty cheeks!
  box(head, {.02f, 0, .095f}, {.11f, .04f, .025f}, grayDk);   // forehead tabby M-stripe
  box(head, {.098f, 0, -.039f}, {.030f, .140f, .105f}, white);
  for (int j : {-1, 1}) {
   for (int k = 0; k < 4; k++) {
    box(head, {.006f, j * (.080f + .005f * k), .104f + .019f * k}, {.074f, .080f - .016f * k, .024f}, gray);
    if (k < 3) box(head, {.046f, j * (.080f + .005f * k), .104f + .019f * k}, {.010f, .046f - .014f * k, .021f}, 0xff9ea4);
   }
   if (fabsf(sinf(t * 2.7f)) < .08f) box(head, {.110f, j * .060f, .006f}, {.021f, .048f, .010f}, black);
   else {
    box(head, {.104f, j * .060f, .010f}, {.016f, .062f, .064f}, 0xfffaf2); // bright white sclera!
    box(head, {.112f, j * .058f, .010f}, {.019f, .044f, .054f}, black);
    box(head, {.120f, j * .058f, -.008f}, {.008f, .034f, .018f}, 0x36b89c); // emerald-teal kitty iris!
    box(head, {.124f, j * .058f - .009f, .024f}, {.008f, .016f, .016f}, 0xffffff);
   }
   box(head, {.098f, j * .094f, -.022f}, {.010f, .034f, .015f}, 0xff9888);
  }
  box(head, {.124f, 0, -.029f}, {.024f, .030f, .018f}, 0xf47a84);
  mat = 0;
 }

 // === BABY RED FOX KIT — UPGRADED TO FLUFFY MICRO-VOXEL (Stepped cheeks, bright sclera+amber-glossy eyes, bushy white-tipped tail!) ===
 void foxKit(V pos, float dir, float pace, float tilt, float yaw, float happy = 0.f, float shiver = 0.f) {
  mat = 4;
  float sh = shiver * 0.008f * sinf(t * 42.f);
  M f = M(pos + V(sh, 0, 0)) * rz(dir);
  float hop = (happy > 0.6f && pace < 0) ? (0.04f * max(0.f, sinf(t * 9.f))) : 0.f;
  float b = pace < 0 ? (.005f * sinf(5 * t) + hop) : .024f * abs(cosf(pace * tau));
  int org = 0xe05d22, orgLt = 0xf47836, orgDk = 0xc64918, wht = 0xfff6e6, blk = 0x241c26;
  float h = .208f + b;
  box(f, {0, 0, h}, {.335f, .196f, .175f}, org);
  box(f, {.01f, 0, h + .018f}, {.26f, .218f, .135f}, orgLt); // fluffy stepped back coat
  box(f, {.092f, 0, h - .022f}, {.192f, .206f, .148f}, wht); // fluffy white chest ruff!
  for (int i : {-1, 1}) for (int j : {-1, 1}) {
   float a = pace < 0 ? 0 : pace * tau + (i * j == 1 ? pi : 0);
   float y = j * .068f, x = i * .115f + (pace < 0 ? 0 : .08f * sinf(a)), z = .028f + (pace < 0 ? 0 : .06f * max(0.f, cosf(a)));
   beam(f, {i * .105f, y, h}, {x, y, z}, .060f, .064f, org);
   box(f, {x + .014f, y, z}, {.080f, .066f, .056f}, blk);
  }
  // Extra-fluffy stepped bushy white-tipped fox tail!
  M tail = f * at(-.165f, 0, h + .022f) * rz((0.25f + 0.45f * happy) * sinf(t * (5.f + 6.f * happy))) * ry(-0.22f + 0.62f * happy);
  box(tail, {-.105f, 0, .012f}, {.23f, .125f, .125f}, orgLt);
  box(tail, {-.115f, 0, .018f}, {.18f, .145f, .105f}, org);
  box(tail, {-.235f, 0, .032f}, {.14f, .112f, .112f}, wht);
  box(tail, {-.295f, 0, .038f}, {.07f, .072f, .072f}, 0xffffff);

  // Contoured Fluffy Micro-Voxel Fox Head (wide stepped white cheeks, tall dark-tipped ears, big bright sclera+glossy eyes!)
  M head = f * at(.168f, 0, h + .142f) * rz(yaw) * ry(tilt) * rx(.05f * sinf(4 * t));
  box(head, {}, {.225f, .265f, .212f}, orgLt);
  box(head, {-.01f, 0, .095f}, {.185f, .225f, .065f}, org);      // rounded crown
  box(head, {.04f, 0, -.045f}, {.195f, .312f, .115f}, wht);      // adorable fluffy wide white fox cheeks!
  box(head, {.06f, 0, -.052f}, {.165f, .332f, .072f}, 0xffffff); // cheek cheek-tufts!
  box(head, {.148f, 0, -.046f}, {.105f, .115f, .076f}, wht);     // cute pointed snout
  mat = 6; box(head, {.204f, 0, -.026f}, {.044f, .054f, .038f}, blk); mat = 4;
  for (int j : {-1, 1}) {
   for (int k = 0; k < 5; k++) {
    int ec = (k >= 3) ? blk : (k == 2 ? orgDk : org);
    box(head, {-.01f, j * (.098f + .006f * k), .118f + .024f * k}, {.080f, .096f - .017f * k, .029f}, ec);
    if (k < 3) box(head, {.034f, j * (.098f + .006f * k), .118f + .024f * k}, {.012f, .056f - .015f * k, .025f}, wht);
   }
   if (fabsf(sinf(t * 2.1f + 0.5f)) < .08f) {
    box(head, {.120f, j * .072f, .016f}, {.020f, .054f, .012f}, blk);
   } else {
    box(head, {.112f, j * .072f, .016f}, {.018f, .068f, .070f}, 0xfff8f0); // bright white sclera!
    box(head, {.122f, j * .070f, .016f}, {.020f, .048f, .060f}, blk);      // glossy dark iris!
    box(head, {.134f, j * .070f - .011f, .032f}, {.009f, .018f, .020f}, 0xffffff);
    box(head, {.132f, j * .070f + .008f, -.004f}, {.009f, .028f, .016f}, 0xd6742a); // warm amber lower rim
   }
   box(head, {.108f, j * .115f, -.032f}, {.014f, .040f, .022f}, 0xff9b82); // warm cheek blush
  }
  if (happy > 0.35f) box(head, {.152f, 0, -.082f}, {.034f, .056f, .024f}, 0xff7b80);
  mat = 0;
 }

 // === KIND OLD BAKER — UPGRADED TO MICRO-VOXEL (Contoured head, rosy cheeks, layered mustache, pleated white toque, detailed apron!) ===
 void baker(M m, float walk, float bendAmt, bool holdTray) {
  mat = 2; float cy = walk * tau;
  float bob = walk >= 0 ? .022f * abs(cosf(cy)) : 0.f;
  M h = m * at(0, 0, .82f + bob);
  M torso = h * ry(bendAmt * .38f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  B(h, 0, 0, 0, .30f, .44f, .18f, 0x3b3842);
  B(torso, 0, 0, .28f, .32f, .46f, .50f, 0xf8f2e6);
  B(torso, .165f, 0, .14f, .042f, .39f, .46f, 0x8c3c36);
  B(torso, .172f, 0, .32f, .032f, .31f, .16f, 0xa24a42);
  for (int s : {-1, 1}) {
   B(torso, .14f, s * .12f, .46f, .052f, .046f, .15f, 0x76302a);
   B(torso, .182f, s * .10f, .10f, .024f, .12f, .11f, 0x78322c); // apron pockets
  }
  B(torso, .02f, 0, .54f, .24f, .30f, .075f, 0xeee4d2);
  B(torso, .01f, 0, .61f, .17f, .17f, .115f, 0xf5be94);

  for (int s : {-1, 1}) {
   float a = holdTray ? -0.62f : (walk >= 0 ? .45f * cosf(cy) * s : -0.25f - bendAmt * 0.65f);
   M upper = torso * at(0, s * .29f, .45f) * ry(a) * rx(.10f * s);
   B(upper, 0, 0, -.11f, .14f, .14f, .24f, 0xf6f0e4);
   M fore = upper * at(0, 0, -.21f) * ry(holdTray ? -0.58f : -.28f);
   B(fore, 0, 0, -.09f, .12f, .12f, .18f, 0xf5be94);
   B(fore, 0, 0, -.21f, .11f, .11f, .10f, 0xfac49a);
   float ph = walk >= 0 ? fmod(cy + (s == 1 ? pi : 0), tau) : 0.f;
   float fz = walk >= 0 ? .06f * max(0.f, sinf(ph)) : 0.f;
   float fx = walk >= 0 ? (ph < pi ? -.18f * cosf(ph) : .18f - .36f * (ph - pi) / pi) : 0.f;
   V ankle(fx, s * .115f, .10f + fz - .82f - bob);
   V knee = ankle * .5f + V(.03f, .02f * s, .01f);
   beam(h, {0, s * .115f, -.04f}, knee, .145f, .145f, 0x3b3842);
   beam(h, knee, ankle, .125f, .125f, 0x323038);
   B(m * at(fx, s * .115f, fz), .025f, 0, .055f, .24f, .14f, .095f, 0x5c3a28);
  }
  if (holdTray) {
   M tr = torso * at(.38f, 0, .14f);
   mat = 1; B(tr, 0, 0, 0, .34f, .52f, .04f, 0x9c6234); mat = 2;
   for (int bi = -1; bi <= 1; bi++) biscuit(tr * at(0.f, bi * .14f, .045f) * rz(pi * 0.5f));
  }

  // Contoured Micro-Voxel Old Baker Head (soft stepped cheeks, snowy side hair, bushy white mustache, pleated toque!)
  M face = torso * at(.02f, 0, .828f) * ry(bendAmt * .45f + .02f * sinf(t * 2.2f));
  B(face, 0, 0, .01f, .40f, .43f, .40f, 0xf9c398);
  B(face, .01f, 0, -.01f, .44f, .39f, .34f, 0xfbc79c);
  B(face, 0, 0, -.02f, .37f, .46f, .34f, 0xf2ba8e);
  B(face, .04f, 0, -.182f, .31f, .34f, .075f, 0xedb184);
  B(face, .232f, 0, -.048f, .056f, .052f, .050f, 0xefa276);
  for (int s : {-1, 1}) {
   B(face, .01f, s * .242f, -.045f, .078f, .052f, .096f, 0xeea478);
   B(face, .216f, s * .152f, -.085f, .018f, .080f, .036f, 0xfa9682);
   float y = s * .102f;
   B(face, .220f, y, -.010f, .016f, .086f, .086f, 0xfff8f2);
   B(face, .228f, y, -.012f, .020f, .056f, .078f, 0x2c2020);
   B(face, .240f, y - .012f, .008f, .011f, .020f, .022f, 0xffffff);
   B(face, .228f, y, .062f, .026f, .088f, .026f, 0xe8ecf4); // fluffy white brows
  }
  mat = 3;
  B(face, .224f, 0, -.092f, .042f, .205f, .042f, 0xeef2f8); // bushy curved white mustache!
  for (int s : {-1, 1}) B(face, .216f, s * .115f, -.110f, .038f, .050f, .042f, 0xe0e5ee);
  B(face, -.04f, 0, .16f, .46f, .50f, .12f, 0xd8dce4);
  for (int s : {-1, 1}) B(face, -.04f, s * .248f, .06f, .19f, .065f, .18f, 0xdce0ea);
  mat = 2;
  B(face, .224f, 0, -.138f, .018f, .078f, .018f, 0xa8464c);
  // Sculpted puffy pleated white chef toque hat!
  B(face, 0, 0, .248f, .45f, .46f, .12f, 0xf4f0e8);
  B(face, 0, 0, .380f, .54f, .54f, .20f, 0xffffff);
  for (int s : {-1, 1}) B(face, s * .12f, 0, .465f, .28f, .48f, .10f, 0xfaf7f2);
  B(face, 0, 0, .495f, .40f, .40f, .08f, 0xffffff);
  mat = 0;
 }

 // Hero Prop: Golden Bone-Shaped Biscuit!
 void biscuit(M m, float sc = 1.0f) {
  int prev = mat; mat = 2;
  box(m, {0, 0, 0}, {.22f * sc, .085f * sc, .052f * sc}, 0xeaa23c);
  box(m, {0, 0, .018f * sc}, {.20f * sc, .068f * sc, .025f * sc}, 0xffcf6a);
  for (int sx : {-1, 1}) for (int sy : {-1, 1})
   box(m, {sx * .105f * sc, sy * .045f * sc, 0}, {.072f * sc, .066f * sc, .056f * sc}, 0xe59b36);
  mat = prev;
 }

 // Wooden Bakery Cart with spoked wheels, glowing pastries & striped awning!
 void bakeryCart(M m) {
  mat = 1;
  box(m, {0, 0, .58f}, {1.65f, .86f, .68f}, 0x8b522e); // cart wood body
  box(m, {0, 0, .94f}, {1.76f, .96f, .07f}, 0xb57240); // countertop
  for (int sx : {-1, 1}) {
   // Wooden spoked wheels
   box(m, {sx * .62f, -.46f, .26f}, {.48f, .08f, .48f}, 0x5c341e);
   box(m, {sx * .62f, -.48f, .26f}, {.32f, .09f, .32f}, 0x8c5530);
   box(m, {sx * .62f, -.50f, .26f}, {.10f, .10f, .10f}, 0x3b2216);
   for (int sy : {-1, 1}) box(m, {sx * .78f, sy * .42f, 1.48f}, {.08f, .08f, 1.06f}, 0x6b3d22);
  }
  // Striped teal-and-cream bakery roof awning!
  for (int k = 0; k < 7; k++) {
   box(m, {-0.84f + k * .28f, -.22f, 2.02f}, {.27f, .68f, .08f}, (k % 2 ? 0x2d8a84 : 0xfff0d4));
   box(m, {-0.84f + k * .28f, .22f, 2.02f}, {.27f, .68f, .08f}, (k % 2 ? 0x2d8a84 : 0xfff0d4));
  }
  // Glowing warm pastry display on counter!
  box(m, {-.38f, -.05f, 1.06f}, {.62f, .52f, .18f}, 0xffe49c, 1);
  for (int k = -1; k <= 1; k++) biscuit(m * at(-.38f + k * .18f, -.08f, 1.18f) * rz(0.3f), 0.85f);
  box(m, {.36f, -.05f, 1.08f}, {.56f, .44f, .22f}, 0xd68c40); // wicker croissant basket
  for (int k = -1; k <= 1; k++) box(m, {.36f + k * .15f, -.05f, 1.22f}, {.12f, .24f, .10f}, 0xf2aa42);
  mat = 0;
 }

 // === EXPANDED NEW SETTING: GOLDEN AUTUMN MAPLE PARK ===
 void autumnPark() {
  M I; mat = 0;
  // Warm cobblestone park pathway (y = -1.6..1.8) + golden-green autumn lawns on both sides!
  for (int i = -18; i <= 18; i++) {
   for (int j = -3; j <= 3; j++) {
    float cx = i * 0.64f + (j % 2 ? 0.30f : 0.f);
    float cy = j * 0.52f;
    float dz = 0.004f * tile(i * 3.f, j * 5.f);
    int c = pick({0x9e9286, 0xab9e90, 0x91867c, 0xb4a696});
    box(I, {cx, cy, -.045f + dz}, {0.61f, 0.49f, 0.09f}, c);
   }
   for (int si : {-1, 1}) {
    box(I, {i * 1.0f, si * 2.05f, .025f}, {.98f, .24f, .09f}, 0x827870); // stone park curb
    box(I, {i * 1.0f, si * 5.5f, -.04f}, {1.02f, 6.8f, .10f}, pick({0x8da642, 0x9eb244, 0x809a3c, 0xa8ab3e}));
   }
  }
  // Scattered fallen golden & crimson autumn maple leaves on cobblestones & grass!
  for (int k = 0; k < 180; k++) {
   float lx = rd(-8.f, 10.f), ly = rd(-3.8f, 4.5f);
   int lc = pick({0xe86b28, 0xf4a62a, 0xd44028, 0xf2c238, 0xc84c24});
   box(at(lx, ly, .012f) * rz(rd(0, tau)), {}, {.11f, .08f, .012f}, lc);
  }
  // Glowing golden-orange & crimson autumn voxel maple trees!
  auto mapleTree = [&](float x, float y, float s, int colA, int colB) {
   mat = 5;
   box(I, {x, y, .95f * s}, {.32f * s, .32f * s, 1.95f * s}, 0x623b28);
   for (int k : {-1, 1}) box(I * at(x + k * .24f * s, y, 1.38f * s) * ry(k * .64f), {}, {s * .14f, s * .15f, s * .82f}, 0x6a412d);
   for (int i = 0; i < 18; i++) {
    float ax = rd(-1, 1), ay = rd(-1, 1); float f = 1.15f - .30f * (ax * ax + ay * ay);
    box(I, {x + ax * s, y + ay * s, s * (1.32f + f + rd(-.15f, .70f))}, V(.88f, .88f, .82f) * s * rd(.68f, 1.28f), (i % 2 ? colA : colB), 0, rd(.86f, 1.16f));
   }
   mat = 0;
  };
  mapleTree(-5.2f, 3.6f, 1.15f, 0xe86a24, 0xf6a828);
  mapleTree(-0.5f, 4.4f, 1.25f, 0xd64826, 0xee8a28);
  mapleTree(4.6f, 3.4f, 1.18f, 0xf09c24, 0xdc5824);
  mapleTree(9.2f, 4.0f, 1.22f, 0xe66424, 0xf6b432);
  mapleTree(-3.8f, -4.4f, 1.15f, 0xdc5228, 0xf29a28);
  mapleTree(2.8f, -4.5f, 1.10f, 0xf2a42a, 0xd84c24);
  mapleTree(7.8f, -4.2f, 1.20f, 0xe46224, 0xf4ae2c);

  // Cozy wooden park bench & leafy bush hiding spot for Baby Fox Kit (around x = 3.2, y = 2.4)!
  mat = 1;
  M bn = at(1.6f, 2.35f, 0.f);
  box(bn, {0, 0, .42f}, {1.55f, .50f, .07f}, 0x8e522e);
  box(bn, {0, .24f, .76f}, {1.55f, .07f, .38f}, 0x844b2a);
  for (int sx : {-1, 1}) box(bn, {sx * .64f, 0, .22f}, {.09f, .46f, .44f}, 0x3b363e);
  // Warm mossy autumn maple bush behind which Fox Kit peeks shyly! (x = 4.0, y = 2.1)
  mat = 5;
  for (int k = 0; k < 14; k++) {
   float bx = 4.15f + rd(-.55f, .55f), by = 2.35f + rd(-.38f, .38f), bz = .24f + rd(0, .38f);
   box(I, {bx, by, bz}, {.36f, .34f, .32f}, pick({0xd85824, 0xe88a28, 0x768c34, 0xc84624}));
  }
  mat = 0;
  // Warm park street lamps
  for (float lx : {-4.5f, 0.2f, 5.2f, 10.0f}) {
   box(I, {lx, 2.25f, .95f}, {.10f, .10f, 1.90f}, 0x3a3238);
   box(I, {lx, 2.25f, 2.04f}, {.20f, .20f, .26f}, 0xffd57c, 1);
   box(I, {lx, 2.25f, 2.20f}, {.30f, .30f, .07f}, 0x322b32);
  }
  // Distant cozy alpine village houses softly framing the autumn park background!
  for (int j = -3; j <= 4; j++) {
   M hm = at(j * 4.8f, 9.5f, 0.f);
   box(hm, {0, 0, 1.5f}, {3.4f, 3.0f, 3.0f}, pick({0xf8d898, 0xf2c288, 0xfae0b0}));
   for (int k = 0; k < 6; k++) box(hm, {0, 0, 3.05f + k * .22f}, {3.6f - k * .5f, 3.2f, .24f}, pick({0xa6442e, 0x4b6874}));
  }
  // Bakery Cart stationed cleanly on left plaza (x = -2.4, y = 2.6)!
  bakeryCart(at(-2.4f, 2.65f, 0.f));

  // Gently drifting falling golden & crimson autumn maple leaves in the breeze!
  for (int k = 0; k < 95; k++) {
   float x = rd(-6.f, 9.f) + .45f * sinf(1.5f * t + k);
   float y = rd(-2.5f, 4.0f) + .25f * cosf(1.2f * t + k);
   float h = fmodf(rd(0, 3.6f) + 32.f - t * .32f, 3.6f);
   box(at(x, y, h) * ry(2.5f * t + k) * rz(k + 1.8f * t), {}, {.065f, .052f, .014f}, pick({0xf29628, 0xe05224, 0xffc438, 0xd43e26}));
  }
 }

 void scene() {
  autumnPark();
  // Exact 42.0s wordless story arc synced to ep003_audio.py!
  if (t < 7.0f) {
   // === ACT 1 (0.0..7.0s): BAKERY CART — Kind Baker gifts Pip a prized golden bone biscuit! ===
   float walkIn = sm(0.f, 2.0f, t);
   float giveB = sm(2.0f, 3.8f, t);
   bool pipHolding = (t >= 3.8f);
   float ax = -4.2f + 1.15f * walkIn;
   float px = -3.6f + 1.10f * walkIn;
   float kx = -4.6f + 1.15f * walkIn;
   baker(at(-2.2f, 1.85f, 0.f) * rz(-pi * 0.55f), -1.f, 0.45f * giveB * (1.f - sm(4.2f, 5.4f, t)), false);
   kid(at(ax, 0.88f, 0.f) * rz(0.45f), 0.06f, 0.85f, 0.f, t < 2.0f ? t * 1.1f : 0.25f);
   V mouthPos = puppy(at(px, 0.92f, 0.f) * rz(0.95f), t < 2.0f ? t * 1.6f : -1.f,
                      -0.18f + 0.15f * sinf(t * 6.f) * (pipHolding ? 1.f : 0.f), 0.f,
                      pipHolding ? 0.45f : 0.70f, 0.45f, 1.0f);
   kitten({kx, 0.45f, 0.f}, 0.65f, t < 2.0f ? t * 1.8f : -1.f, -0.1f, 0.1f);

   if (!pipHolding) {
    V bPos = mix({-2.25f, 1.50f, 0.96f}, {px + 0.25f, 1.12f, 0.46f}, giveB);
    biscuit(at(bPos.x, bPos.y, bPos.z) * rz(0.4f), 1.10f);
   } else {
    biscuit(at(mouthPos.x, mouthPos.y, mouthPos.z) * rz(0.95f + pi * 0.5f), 1.05f);
   }
   foxKit({3.65f, 1.65f, 0.f}, -2.4f, -1.f, 0.15f, -0.2f, 0.f, 1.0f);
   view({-1.45f - 0.35f * sm(0, 7, t), -1.45f, 1.24f},
        {-2.60f, 1.28f, 0.82f}, 1.02f, 0.74f);

  } else if (t < 13.0f) {
   // === ACT 2 (7.0..13.0s): AUTUMN STROLL — Pip prances proudly with golden biscuit along sunny leaf path! ===
   float s = t - 7.0f;
   float travel = s / 6.0f;
   float px = -1.8f + travel * 3.8f;
   float ax = -2.5f + travel * 3.6f;
   float kx = -2.9f + travel * 3.5f;
   baker(at(-2.2f, 1.85f, 0.f) * rz(-pi * 0.5f), -1.f, 0.f, false);
   kid(at(ax, 0.72f, 0.f), 0.04f, 0.88f, 0.f, s * 0.92f);
   V mouthPos = puppy(at(px, 0.05f, 0.f), s * 1.55f, -0.10f, 0.f, 0.45f, 0.40f, 1.0f);
   biscuit(at(mouthPos.x, mouthPos.y, mouthPos.z) * rz(pi * 0.5f), 1.05f);
   kitten({kx, -0.35f, 0.f}, 0.05f, s * 1.75f, -0.05f, 0.f);
   foxKit({3.65f, 1.65f, 0.f}, -2.35f, -1.f, 0.18f, -0.2f, 0.f, 1.0f);
   view({px + 2.35f, -1.85f, 1.24f}, {px - 0.15f, 0.25f, 0.72f}, 1.04f, 0.74f);

  } else if (t < 18.5f) {
   // === ACT 3 (13.0..18.5s): DISCOVERY — Pip hears a tiny whimper & discovers shivering hungry Baby Fox Kit! ===
   float s = t - 13.0f;
   float stepCloser = sm(0.6f, 3.2f, s);
   float px = 2.05f + 0.52f * stepCloser;
   float py = 0.25f + 0.65f * stepCloser;
   baker(at(-2.2f, 1.85f, 0.f) * rz(-pi * 0.45f), -1.f, 0.f, false);
   kid(at(1.25f, 0.95f, 0.f) * rz(0.28f), 0.12f, 0.20f, 0.f, 0.25f);
   kitten({1.55f, 0.22f, 0.f}, 0.52f, -1.f, -0.05f, 0.15f);
   V mouthPos = puppy(at(px, py, 0.f) * rz(0.62f), (s > 0.6f && s < 3.2f) ? s * 1.3f : -1.f,
                      -0.06f, 0.15f * sinf(s * 2.f), 0.42f, 0.75f, 0.35f);
   biscuit(at(mouthPos.x, mouthPos.y, mouthPos.z) * rz(0.62f + pi * 0.5f), 1.05f);
   // Tiny shivering Baby Fox Kit looking wistfully at the biscuit!
   foxKit({3.55f, 1.55f, 0.f}, -2.42f, -1.f, 0.22f - 0.25f * sm(1.5f, 4.0f, s), 0.10f, 0.f, 1.0f);

   if (s < 2.6f) {
    view({2.85f, -0.85f, 0.92f}, {3.25f, 1.35f, 0.48f}, 1.18f, 0.84f);
   } else {
    // Unobstructed heartwarming close-up of the tiny shivering fox kit's hungry eyes!
    view({3.45f, 0.05f, 0.62f}, {3.52f, 1.55f, 0.32f}, 1.38f + 0.14f * sm(2.6f, 5.5f, s), 0.88f);
   }

  } else if (t < 28.0f) {
   // === ACT 4 (18.5..28.0s): THE CHOICE — Pip sets down his prized golden biscuit & gently nudges it to the Fox Kit! ===
   float s = t - 18.5f;
   float setDown = sm(2.6f, 4.0f, s);
   float nudge = sm(5.2f, 6.8f, s);
   float stepBack = sm(7.0f, 8.8f, s);
   baker(at(-1.8f, 1.85f, 0.f) * rz(-0.2f), -1.f, 0.f, false);
   bend = 0.62f * sm(5.2f, 7.2f, s);
   kid(at(1.75f, 1.65f, 0.f) * rz(-0.48f), 0.16f, 0.55f + 0.35f * nudge, 0.f, 0.25f);
   kitten({2.18f, 1.25f, 0.f}, -0.35f, -1.f, 0.f, 0.12f);

   float px = 2.55f - 0.35f * stepBack;
   float py = 0.88f - 0.18f * stepBack;
   float paw = sinf(nudge * pi);
   float headDip = 0.38f * sinf(setDown * pi);
   V mouthPos = puppy(at(px, py, 0.f) * rz(0.45f), (stepBack > 0.05f && stepBack < 0.95f) ? s * 1.1f : -1.f,
                      headDip - 0.12f * stepBack, 0.22f * sinf(sm(0.f, 2.4f, s) * pi),
                      setDown < 0.5f ? 0.42f : 0.65f, 0.55f, 0.45f + 0.50f * stepBack, -0.10f * sinf(setDown * pi), paw);

   if (setDown < 0.5f) {
    biscuit(at(mouthPos.x, mouthPos.y, mouthPos.z) * rz(0.45f + pi * 0.5f), 1.05f);
   } else {
    V bPos = mix({2.92f, 1.10f, 0.03f}, {3.30f, 1.34f, 0.03f}, nudge);
    biscuit(at(bPos.x, bPos.y, bPos.z) * rz(0.42f - 0.35f * nudge), 1.10f);
   }
   foxKit({3.68f, 1.56f, 0.f}, -2.42f, -1.f, 0.18f * (1.f - nudge), 0.08f, 0.35f * nudge, 1.f - nudge);

   // Cover-art angle showing An (red boots!), Kitten, Pip nudging biscuit, & Baby Fox Kit together!
   view({3.25f - 0.15f * sm(0, 9.5f, s), -1.55f + 0.22f * sm(0, 9.5f, s), 1.06f},
        {2.65f, 1.32f, 0.56f}, 1.04f + 0.08f * sm(0, 9.5f, s), 0.80f);

  } else if (t < 34.5f) {
   // === ACT 5 (28.0..34.5s): PAYOFF — Fox Kit munches happily & bounces joyfully with Pip, An & Kitten! ===
   float s = t - 28.0f;
   float stepToBiscuit = sm(0.f, 1.2f, s);
   float munchT = sm(1.0f, 3.2f, s);
   float joyBounce = sm(3.0f, 4.5f, s);
   float bakerWalk = sm(2.5f, 6.5f, s);
   baker(at(-1.2f + bakerWalk * 2.3f, 1.95f, 0.f) * rz(-0.22f), bakerWalk > 0.f ? s * 0.95f : -1.f, 0.f, true);

   bend = 0.68f;
   kid(at(1.75f, 1.65f, 0.f) * rz(-0.48f), 0.15f, 0.92f, 0.25f, 0.25f);
   kitten({2.18f, 1.25f, 0.f}, -0.25f, -1.f, -0.08f, 0.15f);
   puppy(at(2.22f, 0.70f, 0.f) * rz(0.48f), -1.f, -0.10f, 0.05f, 0.72f, 0.62f, 1.15f);

   float fx = 3.68f - 0.28f * stepToBiscuit;
   float fy = 1.56f - 0.18f * stepToBiscuit;
   float eatDip = (s > 1.0f && s < 3.2f) ? (0.35f + 0.12f * sinf(t * 14.f)) : -0.10f;
   foxKit({fx, fy, 0.f}, -2.42f, stepToBiscuit < 0.95f ? s * 1.4f : -1.f, eatDip, 0.05f, 0.45f + 0.65f * joyBounce, 0.f);
   if (munchT < 0.95f) biscuit(at(3.28f, 1.34f, 0.03f) * rz(0.1f), 1.05f * (1.f - 0.35f * munchT));

   view({3.15f, -1.45f, 1.04f}, {2.62f, 1.30f, 0.58f}, 1.06f, 0.80f);

  } else {
   // === ACT 6 (34.5..42.0s): WARM RESOLUTION — Baker shares a whole tray of biscuits; everyone feasts together in golden autumn sun! ===
   float s = t - 34.5f;
   float setTray = sm(0.f, 1.6f, s);
   float pull = sm(1.4f, 7.5f, s);
   baker(at(1.25f, 1.98f, 0.f) * rz(-0.62f), -1.f, 0.55f * (1.f - sm(1.8f, 3.2f, s)), setTray < 0.75f);
   if (setTray >= 0.75f) {
    M tr = at(2.58f, 1.22f, 0.02f) * rz(0.18f);
    mat = 1; box(tr, {0, 0, .02f}, {.42f, .58f, .04f}, 0x9c6234); mat = 2;
    for (int bi = -1; bi <= 1; bi++) biscuit(tr * at(0.f, bi * .16f, .06f) * rz(pi * 0.5f), 0.96f);
    mat = 0;
   }
   bend = 0.55f * (1.f - sm(1.5f, 3.2f, s));
   kid(at(2.02f, 1.95f, 0.f) * rz(-0.95f), 0.08f, 0.95f, 0.f, 0.25f);
   float dipP = 0.22f + 0.08f * sinf(t * 9.f);
   puppy(at(2.08f, 0.88f, 0.f) * rz(0.55f), -1.f, dipP * sm(1.8f, 2.8f, s), 0.f, 0.75f, 0.55f, 1.25f);
   foxKit({3.18f, 1.48f, 0.f}, -2.55f, -1.f, dipP * sm(1.8f, 2.8f, s), 0.f, 1.0f, 0.f);
   kitten({2.58f, 0.65f, 0.f}, 1.55f, -1.f, dipP * sm(1.8f, 2.8f, s), 0.f);

   for (int k = 0; k < 28; k++) {
    float ang = k * 2.4f + s * 0.4f;
    float rr = 0.5f + 1.5f * ((k * 7) % 11) / 10.f;
    float zz = fmodf(0.35f + k * 0.14f + s * 0.22f, 2.6f);
    box(at(2.4f + cosf(ang) * rr, 1.3f + sinf(ang) * rr, zz), {}, {.022f, .022f, .022f}, 0xffe482, 1);
   }
   view({2.55f - 0.55f * pull, -1.35f - 1.15f * pull, 1.12f + 0.45f * pull},
        {2.32f, 1.40f, 0.72f + 0.18f * pull}, 1.00f, 0.72f);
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
