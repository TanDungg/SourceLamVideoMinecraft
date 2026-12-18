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
 mt19937 gen{5005};
 float rd(float a = 0, float b = 1) { return a + (b - a) * (gen() / 4294967296.f); }
 int pick(initializer_list<int> a) { return *(a.begin() + gen() % a.size()); }
 int mat = 0;

 void box(M m, V p, V d, int c, int flag = 0, float k = 1) { boxes.push_back({m * M(p), d * .5f, col(c) * k, flag, mat}); }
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
  V skycolor = mix({252, 218, 162}, {86, 166, 224}, sm(-.05f, .46f, r.z)) + V(136, 98, 52) * (glow * glow * glow);
  if (r.z > .05f && r.z < .55f) {
   float v = 1 / r.z;
   float u = (cam.p.x * .022f + r.x * v - .006f * t), w = (cam.p.y * .022f + r.y * v);
   float cloud = .71f * tile(u * .72f, w * 1.3f) + .28f * tile(u * 2.88f, w * 5.2f);
   skycolor = mix(skycolor, {255, 242, 220}, sm(.42f, .84f, cloud) * .56f * sm(.05f, .19f, r.z) * sm(.55f, .36f, r.z));
  }
  return skycolor;
 }

 V lit(const Face& f, V p, V r, float z, float ao = 1) {
  float a = f.n.dot(sun); float b = a > 0 ? a * shadow(p, a) : 0;
  float top = f.n.z, side = f.n.x;
  V amb = V(.84f, .86f, .92f) + V(.11f, .11f, .11f) * top + V(.07f, .05f, .03f) * side;
  V c = f.c * (amb * ao + V(.56f, .42f, .24f) * b);
  if (f.flag == 1) return f.c * V(1.22f, 1.18f, 1.16f);
  if (f.flag == 2 || f.flag == 7) return f.c;
  if (f.flag == 0) {
   float fres = 1 - sat(fabsf(f.n.dot(r))); float edge = fres * fres * fres;
   V d = p - f.center; float u = d.dot(f.U), v = d.dot(f.Vv);
   float du = f.du - fabsf(u), dv = f.dv - fabsf(v); float fw = z / cam.f;
   float bev = min(f.mat == 0 ? .008f : .004f, .23f * min(f.du, f.dv));
   float el = 1 - sm(bev * .16f, bev + fw * .7f, min(du, dv));
   V en = (du < dv ? f.U * (u > 0 ? 1 : -1) : f.Vv * (v > 0 ? 1 : -1));
   float light = en.dot(V(-.57f, -.43f, .87f)); float amount = el * sat(bev / max(1e-5f, fw));
   float gx = (u + f.du), gy = (v + f.dv); float amp = 0;
   if (f.mat == 0) amp = .050f * tile(gx * 16, gy * 16) + .024f * tile(gx * 8, gy * 8);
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
  c = c * V(1.03f, .98f, .90f) + V(8, 5, 0);
  float haze = 1 - expf(-max(0.f, z - 4.0f) * .018f);
  return mix(c, V(228, 212, 184), haze);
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
  pix.assign(W * H, Pixel{}); sh.assign(SH * SH, Pixel{});
  faces.clear(); boxes.clear();
  faces.reserve(85000); boxes.reserve(22000);
  bend = 0; look = 0;
  scene(); draw(2); draw(0);
  row.resize(W * H); out.resize(W * H);
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
   int i = y * W + x; V r = cam.ray(x, y); auto px = pix[i];
   float z = px.d ? 1 / px.d : 150; V p = cam.p + r * z;
   if (px.face < 0) row[i] = sky(r.unit());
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
   c = c * (1 - .19f * (U * U + v * v));
   float warmEnd = sm(34.5f, 40.5f, t) * (.06f + .22f * sat(.86f - v * 1.7f - U * U * 2.6f));
   c = c * V(1 + warmEnd * .24f, 1 + warmEnd * .08f, 1 - warmEnd * .14f) + V(22, 9, 0) * warmEnd;
   for (int l = 0; l < 3; l++) { float& q = (&c.x)[l]; if (q > 225) q = 225 + (q - 225) * 31.f / (31.f + q - 225); }
   out[i] = c;
  }
 }

 // === CANONICAL RED BOOTS ===
 void boot(M m) {
  int prev = mat; mat = 6;
  auto b = [&](float x, float z, float sx, float sy, float sz, int c) { box(m, {x, 0, z}, {sx, sy, sz}, c); };
  b(.027f, .019f, .271f, .157f, .038f, 0xffedb5);
  b(.027f, .041f, .27f, .153f, .018f, 0xb22228);
  b(.02f, .074f, .253f, .15f, .06f, 0xe9322b); b(.143f, .065f, .045f, .123f, .04f, 0xfa3726);
  b(-.012f, .126f, .178f, .148f, .096f, 0xe72a25);
  b(-.013f, .183f, .184f, .158f, .043f, 0xfb3a26); b(-.013f, .207f, .192f, .166f, .015f, 0xff5440);
  b(-.013f, .216f, .158f, .14f, .007f, 0x72192a);
  mat = prev;
 }

 // === CANONICAL MICRO-VOXEL AN (With toggleable Cozy Crimson Knitted Scarf!) ===
 void kid(M m, float pose, float feeling, float arm = 0, float walk = 0.25f, bool wearScarf = false) {
  mat = 2; bool sitting = walk < 0; float cycle = walk * tau, bob = sitting ? 0 : .026f * abs(cosf(cycle));
  M h = m * at(0, 0, sitting ? .201f : (.606f + bob - .27f * bend));
  M torso = h * ry(pose * .35f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  B(h, 0, 0, 0, .248f, .348f, .168f, 0x284060);
  B(torso, 0, 0, .216f, .258f, .372f, .382f, 0xffb822);
  B(torso, 0, 0, .232f, .270f, .352f, .318f, 0xffc636);
  B(torso, 0, 0, .060f, .278f, .392f, .084f, 0xe48d16);
  B(torso, -.105f, 0, .378f, .185f, .430f, .148f, 0xe69214);
  B(torso, -.142f, 0, .410f, .112f, .375f, .112f, 0xffbe28);
  for (int s : {-1, 1}) B(torso, -.01f, s * .192f, .398f, .165f, .086f, .112f, 0xf2a018);
  B(torso, .020f, 0, .405f, .238f, .322f, .082f, 0xf69818);
  if (wearScarf) {
   B(torso, .02f, 0, .435f, .275f, .345f, .095f, 0xd82a32); // bright crimson scarf loop!
   B(torso, .155f, .07f, .28f, .06f, .11f, .24f, 0xe6363e); // scarf dangling tail
   B(torso, .155f, .07f, .15f, .06f, .11f, .04f, 0xffcc52); // gold fringe
  }
  B(torso, .015f, 0, .488f, .168f, .168f, .105f, 0xf6b684);
  B(torso, .136f, 0, .225f, .022f, .024f, .318f, 0x854026);
  for (int s : {-1, 1}) {
   B(torso, .136f, s * .108f, .145f, .028f, .128f, .115f, 0xe28d14);
   B(torso, .144f, s * .084f, .318f, .018f, .018f, .138f, 0xfff0c8);
  }
  for (int s : {-1, 1}) {
   M side = torso * at(0, s * .226f, .330f);
   float a = sitting ? (-.54f - arm * .95f) : (bend > 0.2f ? (-.68f - arm * .6f) : (.60f * cosf(cycle) * s));
   M upper = side * ry(a) * rx(.15f * s);
   B(upper, 0, 0, -.086f, .128f, .130f, .220f, 0xffbe22);
   M fore = upper * at(0, 0, -.172f) * ry(sitting ? -.45f : -.28f);
   B(fore, 0, 0, -.076f, .124f, .128f, .158f, 0xffbe22);
   B(fore, 0, 0, -.146f, .132f, .134f, .036f, 0xd9881b);
   B(fore, 0, 0, -.200f, .100f, .104f, .098f, 0xfab684);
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
  M face = torso * at(.017f, 0, .685f) * ry(pose * .70f + .024f * sinf(t * 3)) * rz(look + .032f * sinf(t * 2.5f));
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
   box(face * at(.226f, y, .074f) * rx(.20f * min(0.f, feeling) * s), {}, {.024f, .078f, .022f}, 0x35222c);
  }
  B(face, .220f, 0, -.138f, .018f, .070f, .016f, 0x8c3842);
  for (int s : {-1, 1}) B(face, .222f, s * .042f, -.132f + feeling * .016f, .016f, .020f, .018f, 0x8c3842);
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

 // === CANONICAL FLUFFY MICRO-VOXEL PIP (Turquoise Collar + Gold Medal!) ===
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
  for (int s : {-1, 1}) for (int i : {-1, 1}) {
   float k = cy + (i < 0 ? pi : 0) + (s < 0 ? pi : 0);
   M joint = body * at(i * .177f, s * .096f, -.042f);
   float ext = running ? (.136f * sinf(k)) : .012f * i;
   float pz = .046f + (running ? .106f * max(0.f, cosf(k)) : 0.f);
   V end = m({i * .185f + ext, s * .105f, pz});
   V knee = mix(end, joint.p, .55f) + body.x * (i < 0 ? .05f : -.021f);
   beam({}, joint.p, knee, .106f, .102f, gold); beam({}, knee, end, .084f, .084f, 0xf9c268);
   M pm(end, m.x, m.y, m.z);
   b(pm, .022f, 0, 0, .134f, .102f, .088f, cream);
  }
  float wag = sinf(t * (10.f + joy * 5.f)) * (0.16f + 0.55f * joy);
  M tail = body * at(-.235f, 0, .085f) * rz(wag) * ry(-.35f + 0.85f * joy + .18f * sinf(t * 9));
  b(tail, -.078f, 0, 0, .185f, .088f, .090f, gold);
  b(tail * at(-.142f, 0, 0) * ry(.45f), -.068f, 0, 0, .148f, .082f, .084f, cream);
  b(body, .205f, 0, .091f, .125f, .352f, .275f, 0x008b85);
  b(body, .212f, 0, .091f, .130f, .360f, .055f, 0x14b8ab);
  b(body, .260f, 0, -.026f, .034f, .098f, .098f, 0xffda50);
  M head = m * at(.256f, 0, .528f + bounce + nod) * rz(turn) * ry(tilt) * rx(.045f * sinf(t * 4));
  b(head, 0, 0, 0, .295f, .335f, .292f, 0xffbe50);
  b(head, .01f, 0, -.025f, .255f, .372f, .220f, 0xffca64);
  b(head, -.02f, 0, .125f, .250f, .298f, .095f, 0xffc65a);
  b(head, .145f, 0, .002f, .026f, .052f, .205f, cream);
  for (int s : {-1, 1}) {
   M ear = head * at(-.032f, s * .182f, .098f) * rx(s * (.16f + ears * .95f + (running ? .25f * cosf(cy * 2) : .055f * cosf(t * 7)))) * ry(-.12f);
   b(ear, 0, 0, -.072f, .162f, .074f, .220f, s > 0 ? 0x8c4520 : 0xa85828);
   b(ear, .001f, 0, -.180f, .128f, .072f, .078f, s > 0 ? 0x74351c : 0x8e421e);
   b(head, .152f, s * .088f, .016f, .018f, .082f, .086f, 0xfff8f0);
   b(head, .162f, s * .084f, .014f, .022f, .058f, .076f, 0x2a1820);
   b(head, .174f, s * .084f - .014f, .032f, .010f, .022f, .024f, 0xffffff);
   b(head, .152f, s * .142f, -.042f, .018f, .052f, .026f, 0xf89a64);
  }
  b(head, .186f, 0, -.058f, .120f, .168f, .092f, 0xffe4a8);
  mat = 6; b(head, .244f, 0, -.024f, .062f, .096f, .054f, 0x2d1a24);
  mat = 4; b(head, .190f, 0, -.106f, .102f, .132f, .022f + mouth * .030f, 0x4f2432);
  if (mouth > .2f) b(head, .232f, 0, -.128f - mouth * .027f, .076f, .068f, .036f, 0xff7a80);
  mat = 0; return head({.245f, 0, -.105f});
 }

 // === FLUFFY MICRO-VOXEL BABY RED FOX KIT (Scalable for big brother & tiny baby sibling!) ===
 V foxKit(V pos, float dir, float pace, float tilt, float yaw, float happy = 0.f, float shiver = 0.f, float sc = 1.0f) {
  mat = 4;
  float sh = shiver * 0.009f * sinf(t * 44.f);
  M f = M(pos + V(sh, 0, 0)) * rz(dir);
  float hop = (happy > 0.6f && pace < 0) ? (0.036f * max(0.f, sinf(t * 9.f))) : 0.f;
  float b = pace < 0 ? (.005f * sinf(5 * t) + hop) : .024f * abs(cosf(pace * tau));
  int org = 0xe05d22, orgLt = 0xf47836, orgDk = 0xc64918, wht = 0xfff6e6, blk = 0x241c26;
  float h = (.208f + b) * sc;
  auto bx = [&](M a, V p, V d, int c) { box(a, p * sc, d * sc, c); };
  bx(f, {0, 0, .208f + b}, {.335f, .196f, .175f}, org);
  bx(f, {.01f, 0, .226f + b}, {.26f, .218f, .135f}, orgLt);
  bx(f, {.092f, 0, .186f + b}, {.192f, .206f, .148f}, wht);
  for (int i : {-1, 1}) for (int j : {-1, 1}) {
   float a = pace < 0 ? 0 : pace * tau + (i * j == 1 ? pi : 0);
   float y = j * .068f * sc, x = (i * .115f + (pace < 0 ? 0 : .08f * sinf(a))) * sc, z = (.028f + (pace < 0 ? 0 : .06f * max(0.f, cosf(a)))) * sc;
   beam(f, {i * .105f * sc, y, h}, {x, y, z}, .060f * sc, .064f * sc, org);
   box(f, {x + .014f * sc, y, z}, {.080f * sc, .066f * sc, .056f * sc}, blk);
  }
  M tail = f * at(-.165f * sc, 0, h + .022f * sc) * rz((0.25f + 0.45f * happy) * sinf(t * (5.f + 6.f * happy))) * ry(-0.22f + 0.62f * happy);
  bx(tail, {-.105f, 0, .012f}, {.23f, .125f, .125f}, orgLt);
  bx(tail, {-.235f, 0, .032f}, {.14f, .112f, .112f}, wht);
  M head = f * at(.168f * sc, 0, h + .142f * sc) * rz(yaw) * ry(tilt) * rx(.05f * sinf(4 * t));
  bx(head, {}, {.225f, .265f, .212f}, orgLt);
  bx(head, {.04f, 0, -.045f}, {.195f, .312f, .115f}, wht);
  bx(head, {.148f, 0, -.046f}, {.105f, .115f, .076f}, wht);
  mat = 6; bx(head, {.204f, 0, -.026f}, {.044f, .054f, .038f}, blk); mat = 4;
  for (int j : {-1, 1}) {
   for (int k = 0; k < 5; k++) {
    int ec = (k >= 3) ? blk : (k == 2 ? orgDk : org);
    bx(head, {-.01f, j * (.098f + .006f * k), .118f + .024f * k}, {.080f, .096f - .017f * k, .029f}, ec);
    if (k < 3) bx(head, {.034f, j * (.098f + .006f * k), .118f + .024f * k}, {.012f, .056f - .015f * k, .025f}, wht);
   }
   bx(head, {.112f, j * .072f, .016f}, {.018f, .068f, .070f}, 0xfff8f0);
   bx(head, {.122f, j * .070f, .016f}, {.020f, .048f, .060f}, blk);
   bx(head, {.134f, j * .070f - .011f, .032f}, {.009f, .018f, .020f}, 0xffffff);
   bx(head, {.108f, j * .115f, -.032f}, {.014f, .040f, .022f}, 0xff9b82);
  }
  if (happy > 0.35f) bx(head, {.152f, 0, -.082f}, {.034f, .056f, .024f}, 0xff7b80);
  mat = 0;
  return head({.20f * sc, 0, -.07f * sc});
 }

 // === HERO PROP: COZY CRIMSON KNITTED SCARF (Folded on log, fluttering in fox mouth, OR wrapped around twin foxes!) ===
 void crimsonScarf(V p, float yaw, int mode) {
  M sm0 = at(p.x, p.y, p.z) * rz(yaw);
  mat = 2;
  if (mode == 0) { // draped neatly over mossy log
   box(sm0, {0, 0, .04f}, {.38f, .18f, .08f}, 0xd82a32);
   box(sm0, {.22f, 0, -.04f}, {.14f, .16f, .12f}, 0xe63840);
   box(sm0, {.28f, 0, -.12f}, {.08f, .16f, .04f}, 0xffcc52);
  } else if (mode == 1) { // streaming playfully behind dashing baby fox!
   for (int k = 0; k < 6; k++) {
    float wave = 0.09f * sinf(t * 14.f - k * 1.1f);
    box(sm0, {-.08f - k * .14f, wave, .06f + k * .02f}, {.16f, .15f, .07f}, (k % 2 ? 0xe0262e : 0xff3b42));
   }
   box(sm0, {-.90f, 0.09f * sinf(t * 14.f - 6.f), .18f}, {.08f, .15f, .06f}, 0xffcc52);
  } else { // cozy warm crimson scarf nest tucked around BOTH baby fox siblings inside the hollow tree den!
   box(sm0, {0, 0, .12f}, {.72f, .44f, .22f}, 0xd82a32);
   box(sm0, {0, -.16f, .14f}, {.76f, .14f, .24f}, 0xea3a42);
   box(sm0, {-.38f, -.18f, .08f}, {.10f, .14f, .08f}, 0xffcc52);
   box(sm0, {.38f, -.18f, .08f}, {.10f, .14f, .08f}, 0xffcc52);
  }
  mat = 0;
 }

 // === SETTING: SUN-DAPPLED GOLDEN AUTUMN PINE & BIRCH FOREST + GIANT HOLLOW MOSSY OAK DEN ===
 void pineForestWorld() {
  M I; mat = 0;
  // Soft dirt woodland trail (y = -1.1..1.1) flanked by rich mossy forest floor!
  for (int i = -16; i <= 16; i++) {
   for (int j = -2; j <= 2; j++) {
    box(I, {i * 0.72f, j * 0.56f, -.045f}, {.71f, .55f, .09f}, pick({0x9e7e5c, 0xaa8a66, 0x927454}));
   }
   for (int si : {-1, 1})
    box(I, {i * 1.0f, si * 4.4f, -.04f}, {1.02f, 6.2f, .10f}, pick({0x5a7e3c, 0x6a8e42, 0x4e7034, 0x769444}));
  }
  // Mossy resting log on left trail (x = -2.2, y = 1.45) where An sets scarf!
  mat = 1;
  box(I, {-2.2f, 1.45f, .22f}, {1.35f, .44f, .42f}, 0x5c3c26);
  box(I, {-2.2f, 1.45f, .44f}, {1.15f, .34f, .06f}, 0x628c3c); // soft moss cap

  // === HERO LANDMARK: GIANT HOLLOW MOSSY OAK TREE DEN (x = 5.4, y = 1.85, opening faces -Y!) ===
  M den = at(5.4f, 1.85f, 0.f);
  mat = 1;
  // Massive left & right curved roots + thick hollow trunk arch (opening width 1.15m, height 0.92m!)
  box(den, {-.95f, 0, .95f}, {.76f, 1.25f, 1.90f}, 0x5a3a24);
  box(den, {.95f, 0, .95f}, {.76f, 1.25f, 1.90f}, 0x5a3a24);
  box(den, {0, .48f, .95f}, {1.35f, .35f, 1.90f}, 0x3b2416); // cozy dark warm den back interior
  box(den, {0, 0, 1.55f}, {2.45f, 1.35f, 1.15f}, 0x5c3c26); // massive upper trunk
  box(den, {0, 0, 2.85f}, {1.75f, 1.25f, 1.65f}, 0x624028);
  // Soft dried golden autumn leaf bed inside hollow den!
  box(den, {0, -.05f, .06f}, {1.18f, .86f, .12f}, 0xc87832);
  // Lush golden-emerald mossy tree canopy overhead!
  mat = 5;
  box(den, {0, 0, 3.85f}, {3.6f, 2.8f, 1.45f}, 0x487638);
  box(den, {-.85f, -.35f, 3.35f}, {1.85f, 1.65f, 1.15f}, 0xd8882c);
  box(den, {.95f, -.25f, 3.45f}, {1.75f, 1.55f, 1.05f}, 0xe69e32);
  // Mossy cushions & cute woodland toadstools flanking the den entrance!
  for (int s : {-1, 1}) {
   box(den, {s * 1.25f, -.65f, .18f}, {.62f, .52f, .32f}, 0x568438);
   box(den, {s * 1.10f, -.88f, .12f}, {.08f, .08f, .18f}, 0xf6eedc); // mushroom stem
   box(den, {s * 1.10f, -.88f, .24f}, {.22f, .22f, .10f}, 0xd83834); // cute red toadstool cap!
  }

  // Tall stepped Micro-Voxel Pine & Golden Birch Trees framing the forest!
  auto pineTree = [&](float x, float y, float sc, bool goldenBirch) {
   mat = 1;
   box(I, {x, y, 1.25f * sc}, {.30f * sc, .30f * sc, 2.5f * sc}, goldenBirch ? 0xe8e0d2 : 0x563824);
   mat = 5;
   for (int k = 0; k < 4; k++) {
    float w = (1.75f - k * .36f) * sc;
    int fc = goldenBirch ? (k % 2 ? 0xee9c2a : 0xf4be3c) : (k % 2 ? 0x265636 : 0x326b42);
    box(I, {x, y, (1.45f + k * .65f) * sc}, {w, w, .56f * sc}, fc);
   }
  };
  pineTree(-5.2f, 3.4f, 1.15f, false); pineTree(-1.8f, 3.8f, 1.10f, true);
  pineTree(1.6f, 3.5f, 1.22f, false);  pineTree(8.6f, 3.2f, 1.18f, true);
  pineTree(-3.4f, -3.6f, 1.10f, true); pineTree(2.4f, -3.8f, 1.15f, false);
  pineTree(7.4f, -3.6f, 1.12f, false);

  // Drifting golden pine needles & autumn leaves!
  mat = 0;
  for (int k = 0; k < 85; k++) {
   float x = rd(-6.f, 9.f) + .45f * sinf(1.4f * t + k);
   float y = rd(-2.2f, 3.2f) + .25f * cosf(1.1f * t + k);
   float h = fmodf(rd(0, 3.6f) + 30.f - t * .30f, 3.6f);
   box(at(x, y, h) * ry(2.4f * t + k) * rz(k + 1.6f * t), {}, {.062f, .048f, .014f}, pick({0xf4a42c, 0xe05828, 0xffca42}));
  }
 }

 void scene() {
  gen.seed(5005);
  pineForestWorld();
  const V denCenter(5.4f, 1.62f, 0.12f);

  if (t < 6.5f) {
   // === ACT 1 (0..6.5s): SUNNY PINE FOREST — An sets his bright crimson scarf on the mossy log! ===
   float walkIn = sm(0.f, 3.0f, t);
   bool scarfOnLog = (t >= 3.8f);
   float ax = mixf(-4.4f, -2.2f, walkIn);
   float px = mixf(-3.6f, -1.35f, walkIn);
   bend = sm(3.4f, 4.4f, t) * 0.45f;
   kid(at(ax, 0.65f, 0.f) * rz(0.85f), 0.12f, 0.85f, 0.f, t < 3.0f ? t * 1.1f : 0.25f, !scarfOnLog);
   puppy(at(px, 0.25f, 0.f) * rz(0.55f), t < 3.0f ? t * 1.6f : -1.f, -0.10f, 0.f, 0.45f, 0.40f, 1.0f);
   if (scarfOnLog) crimsonScarf({-2.2f, 1.45f, 0.48f}, 0.2f, 0);
   // Cute red fox peeking curiously from far bushes!
   foxKit({-0.6f, 2.35f, 0.f}, -2.2f, -1.f, 0.12f, -0.25f, 0.f, 0.4f, 0.95f);
   view(mix(V(-1.65f, -2.15f, 1.32f), V(-1.25f, -1.65f, 1.24f), sm(0.f, 6.5f, t)),
        {-2.15f, 0.85f, 0.72f}, 0.98f, 0.72f);

  } else if (t < 14.0f) {
   // === ACT 2 (6.5..14.0s): THE SCARF HEIST! Baby fox snatches the crimson scarf & dashes down the pine trail! ===
   float dash = sm(7.2f, 13.8f, t);
   float fx = mixf(-2.1f, 4.5f, dash);
   float fy = mixf(1.25f, 0.45f, dash);
   float px = mixf(-1.8f, 3.1f, sm(8.2f, 13.8f, t));
   float ax = mixf(-2.4f, 1.8f, sm(8.8f, 13.8f, t));
   V fMouth = foxKit({fx, fy, 0.f}, -0.15f, t * 2.4f, -0.05f, 0.f, 0.f, 0.f, 0.95f);
   crimsonScarf(fMouth, 0.f, 1);
   puppy(at(px, 0.15f, 0.f) * rz(0.10f), t > 8.2f ? t * 2.1f : -1.f, -0.12f, 0.f, 0.65f, 0.55f, 0.85f);
   kid(at(ax, 0.65f, 0.f) * rz(-0.10f), 0.18f, -0.35f, 0.f, t > 8.8f ? t * 1.6f : 0.25f, false);
   view({px + 2.45f, -2.05f, 1.28f}, {mixf(fx, px, 0.45f), 0.55f, 0.62f}, 0.96f, 0.74f);

  } else if (t < 21.0f) {
   // === ACT 3 (14.0..21.0s): HOLLOW MOSSY OAK DEN! Pip discovers the fox wrapping the red scarf around its tiny shivering sibling! ===
   float u = sm(14.0f, 21.0f, t);
   float pIn = sm(14.2f, 16.5f, t);
   // Twin baby foxes inside the hollow oak den: big brother wrapping red scarf around tiny shivering baby sibling!
   foxKit(denCenter + V(-.20f, -.05f, 0.f), -1.45f, -1.f, 0.14f, 0.15f, 0.2f, 0.f, 0.92f);
   foxKit(denCenter + V(.24f, -.02f, 0.f), -1.72f, -1.f, 0.22f, -0.18f, 0.f, 1.0f, 0.72f); // tiny shivering baby sibling!
   crimsonScarf(denCenter + V(.16f, -.05f, 0.f), 0.f, 2);
   // Pip halts gently in front-left tilting head tenderly!
   puppy(at(mixf(3.3f, 4.45f, pIn), 0.55f, 0.f) * rz(0.68f), pIn < 0.95f ? t * 1.8f : -1.f, 0.12f, 0.18f, 0.15f, -0.15f, 0.35f);
   view(mix(V(4.65f, -1.45f, 1.12f), V(5.35f, -0.65f, 0.88f), u),
        denCenter + V(-.10f, 0.f, 0.36f), 1.02f, 0.66f);

  } else if (t < 28.5f) {
   // === ACT 4 (21.0..28.5s): AN ARRIVES & GENTLY TUCKS THE CRIMSON SCARF AROUND BOTH BABY FOX SIBLINGS! ===
   float u = sm(21.0f, 28.5f, t);
   float aIn = sm(21.2f, 24.0f, t);
   bend = sm(24.0f, 26.2f, t) * 0.72f;
   float tuck = sm(25.2f, 27.8f, t);
   foxKit(denCenter + V(-.22f, -.05f, 0.f), -1.45f, -1.f, mixf(0.14f, -0.08f, tuck), 0.15f, tuck * 0.85f, 0.f, 0.92f);
   foxKit(denCenter + V(.24f, -.02f, 0.f), -1.72f, -1.f, mixf(0.20f, -0.06f, tuck), -0.15f, tuck * 0.90f, 1.f - tuck, 0.72f);
   crimsonScarf(denCenter + V(0.02f, -.06f, 0.f), 0.f, 2);
   kid(at(mixf(3.6f, 6.32f, aIn), mixf(0.35f, 1.02f, aIn), 0.f) * rz(-2.35f), 0.20f * bend, 0.95f, 0.45f * tuck, aIn < 0.95f ? t * 1.2f : 0.25f, false);
   puppy(at(4.45f, 0.95f, 0.f) * rz(-0.55f), -1.f, -0.08f, 0.15f, 0.55f, 0.45f, 1.0f);
   view(mix(V(4.85f, -1.35f, 1.15f), V(5.45f, -1.10f, 1.00f), u),
        denCenter + V(0.05f, -.18f, 0.48f), 0.94f, 0.68f);

  } else if (t < 35.5f) {
   // === ACT 5 (28.5..35.5s): PURE JOY! Both warm baby foxes pop up happily wrapped together in the red scarf nuzzling Pip! ===
   float u = sm(28.5f, 35.5f, t);
   bend = 0.62f;
   foxKit(denCenter + V(-.22f, -.06f, 0.f), -1.45f, -1.f, -0.10f, 0.18f, 1.0f, 0.f, 0.92f);
   foxKit(denCenter + V(.24f, -.04f, 0.f), -1.68f, -1.f, -0.12f, -0.15f, 1.0f, 0.f, 0.74f);
   crimsonScarf(denCenter + V(0.02f, -.06f, 0.f), 0.f, 2);
   kid(at(6.32f, 1.02f, 0.f) * rz(-2.20f), 0.14f, 1.0f, 0.30f, 0.25f, false);
   puppy(at(4.45f, 1.02f, 0.f) * rz(-0.65f), -1.f, -0.12f, 0.15f, 0.68f, 0.65f, 1.35f);
   view(mix(V(5.15f, -1.15f, 0.98f), V(5.55f, -1.05f, 0.96f), u),
        denCenter + V(0.0f, -.18f, 0.45f), 0.96f, 0.64f);

  } else {
   // === ACT 6 (35.5..42.0s): GOLDEN FOREST HEALING PULL-BACK! Warm family huddle at the hollow mossy oak tree den! ===
   float u = sm(35.5f, 42.0f, t);
   bend = 0.58f;
   foxKit(denCenter + V(-.22f, -.06f, 0.f), -1.45f, -1.f, -0.08f, 0.12f, 1.0f, 0.f, 0.92f);
   foxKit(denCenter + V(.24f, -.04f, 0.f), -1.68f, -1.f, -0.10f, -0.12f, 1.0f, 0.f, 0.74f);
   crimsonScarf(denCenter + V(0.02f, -.06f, 0.f), 0.f, 2);
   kid(at(6.32f, 1.02f, 0.f) * rz(-2.20f), 0.12f, 1.0f, 0.25f, 0.25f, false);
   puppy(at(4.45f, 1.02f, 0.f) * rz(-0.65f), -1.f, -0.10f, 0.12f, 0.65f, 0.60f, 1.25f);
   view(mix(V(5.25f, -1.25f, 1.08f), V(4.25f, -3.15f, 1.85f), u),
        mix(denCenter + V(0.f, -.15f, 0.55f), denCenter + V(0.f, 0.15f, 1.15f), u), 0.92f, 0.74f);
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
