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
V sun = V(-.45f, .52f, .76f).unit();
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
 mt19937 gen{5009};
 float rd(float a = 0, float b = 1) { return a + (b - a) * (gen() / 4294967296.f); }
 int pick(initializer_list<int> a) { return *(a.begin() + gen() % a.size()); }
 int mat = 0;

 void box(M m, V p, V d, int c, int flag = 0, float k = 1) { boxes.push_back({m * M(p), d * .5f, col(c) * k, flag, mat}); }
 void beam(M b, V p, V q, float w, float h, int c) {
  V a = (q - p).unit(), n = (abs(a.z) > .96f ? X : Z).cross(a).unit();
  box(b * M((p + q) * .5f, a, n, a.cross(n)), {}, V((q - p).len() + .006f, w, h), c);
 }
 void view(V c, V l, float f, float aperture = 0.78f, float dist = 0) {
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
  V skycolor = mix({252, 232, 198}, {86, 178, 240}, sm(-.04f, .46f, r.z)) + V(115, 96, 56) * (glow * glow * glow);
  if (r.z > .05f && r.z < .55f) {
   float v = 1 / r.z;
   float u = (cam.p.x * .022f + r.x * v - .006f * t), w = (cam.p.y * .022f + r.y * v);
   float cloud = .71f * tile(u * .72f, w * 1.3f) + .28f * tile(u * 2.88f, w * 5.2f);
   skycolor = mix(skycolor, {255, 250, 242}, sm(.42f, .84f, cloud) * .60f * sm(.05f, .19f, r.z) * sm(.55f, .36f, r.z));
  }
  return skycolor;
 }

 V lit(const Face& f, V p, V r, float z, float ao = 1) {
  float a = f.n.dot(sun); float b = a > 0 ? a * shadow(p, a) : 0;
  float top = f.n.z, side = f.n.x;
  V amb = V(.86f, .88f, .96f) + V(.11f, .11f, .11f) * top + V(.06f, .05f, .03f) * side;
  V c = f.c * (amb * ao + V(.56f, .46f, .30f) * b);
  if (f.flag == 1) return f.c * V(1.18f, 1.18f, 1.18f);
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
   if (f.mat == 0) amp = .048f * tile(gx * 16, gy * 16);
   else if (f.mat == 1) amp = .060f * tile(gx * 58, gy * 7);
   else if (f.mat == 2 || f.mat == 4) amp = .024f * tile(gx * 64, gy * 64);
   else if (f.mat == 3) amp = .070f * tile(gx * 56, gy * 24);
   float up = sat(.5f + .5f * (u * f.U.z / (f.du + .00001f) + v * f.Vv.z / (f.dv + .00001f)));
   c = c * (1 + amp * (1 - sm(.009f, .034f, fw)) + .10f * (up - .5f) + amount * (.072f * light - .025f));
   c = c + V(32, 32, 34) * (edge * (.27f + b) + amount * (.35f + max(0.f, light) * .88f));
   if (f.mat == 6) {
    float shine = sat(f.n.dot((V(-.24f, -.5f, .82f) - r).unit()));
    shine *= shine; shine *= shine; shine *= shine;
    c = c + V(58, 62, 68) * (shine + edge * .95f);
   }
  }
  c = c * V(1.01f, 1.00f, .96f) + V(4, 4, 2);
  float haze = 1 - expf(-max(0.f, z - 4.5f) * .014f);
  return mix(c, V(228, 236, 246), haze);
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
   c = c * (1 - .17f * (U * U + v * v));
   for (int l = 0; l < 3; l++) { float& q = (&c.x)[l]; if (q > 225) q = 225 + (q - 225) * 31.f / (31.f + q - 225); }
   out[i] = c;
  }
 }

 void boot(M m, int bootCol = 0xe9322b) {
  int prev = mat; mat = 6;
  auto b = [&](float x, float z, float sx, float sy, float sz, int c) { box(m, {x, 0, z}, {sx, sy, sz}, c); };
  b(.027f, .019f, .271f, .157f, .038f, 0xffedb5);
  b(.02f, .074f, .253f, .15f, .06f, bootCol);
  b(-.012f, .126f, .178f, .148f, .096f, bootCol);
  b(-.013f, .183f, .184f, .158f, .043f, bootCol);
  mat = prev;
 }

 // === CANONICAL AN ===
 void kid(M m, float pose, float feeling, float arm = 0, float walk = 0.25f) {
  mat = 2; bool sitting = walk < 0; float cycle = walk * tau, bob = sitting ? 0 : .026f * abs(cosf(cycle));
  M h = m * at(0, 0, sitting ? .201f : (.606f + bob - .27f * bend));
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
   float a = sitting ? (-.54f - arm * .95f) : (bend > 0.2f ? (-.62f - arm * .5f) : (.60f * cosf(cycle) * s));
   M upper = side * ry(a) * rx(.15f * s);
   B(upper, 0, 0, -.086f, .128f, .130f, .220f, 0xffbe22);
   M fore = upper * at(0, 0, -.172f) * ry(sitting ? -.45f : -.28f);
   B(fore, 0, 0, -.076f, .124f, .128f, .158f, 0xffbe22);
   B(fore, 0, 0, -.146f, .132f, .134f, .036f, 0xd9881b);
   B(fore, 0, 0, -.200f, .100f, .104f, .098f, 0xfab684);
   float ph = sitting ? 0.f : fmod(cycle + (s == 1 ? pi : 0), tau);
   float footz = sitting ? 0.f : .09f * max(0.f, sinf(ph));
   float footx = sitting ? 0.f : (ph < pi ? -.20f * cosf(ph) : .2f - .4f * (ph - pi) / pi);
   V ankle(footx, s * .102f, .12f + footz - .606f - bob + .27f * bend), knee = ankle * .5f + V(.038f + footz + .152f * bend, .05f * s, .009f);
   beam(h, {0, s * .10f, 0}, knee, .148f, .147f, 0x344768); beam(h, knee, ankle, .120f, .122f, 0x2c3c5a);
   boot(m * at(footx, s * .102f, footz));
  }
  M face = torso * at(.017f, 0, .685f) * ry(pose * .65f + .02f * sinf(t * 3)) * rz(look + .03f * sinf(t * 2.5f));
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

 // === CHARACTER 3: CUTE LITTLE NEIGHBOR GIRL (Sky-Blue Rain Cape, Chestnut Twin-Tails, Yellow Rain Boots!) ===
 void neighborGirl(M m, float feeling, float crouchAmt, float armReach) {
  mat = 2;
  M h = m * at(0, 0, .56f - .24f * crouchAmt);
  M torso = h * ry(crouchAmt * .24f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  int cape = 0x5caee8, capeDk = 0x4696d4;
  B(torso, 0, 0, .18f, .32f, .44f, .38f, cape); // cozy flared sky-blue rain cape!
  B(torso, 0, 0, .02f, .38f, .50f, .14f, capeDk);
  B(torso, .02f, 0, .38f, .24f, .32f, .09f, 0x76c2f4);
  for (int s : {-1, 1}) {
   M arm = torso * at(0, s * .22f, .30f) * ry(-.45f - armReach * .75f);
   B(arm, 0, 0, -.12f, .11f, .11f, .24f, cape);
   B(arm, 0, 0, -.25f, .085f, .085f, .085f, 0xffc69c);
   V ankle(0, s * .095f, .12f - .56f + .24f * crouchAmt), knee = ankle * .5f + V(.12f * crouchAmt, .04f * s, 0);
   beam(h, {0, s * .095f, 0}, knee, .12f, .12f, 0x364866);
   beam(h, knee, ankle, .10f, .10f, 0x364866);
   boot(m * at(0, s * .095f, 0), 0xf6c432); // cute sunny yellow rain boots!
  }
  M face = torso * at(.015f, 0, .64f) * ry(crouchAmt * .22f);
  B(face, 0, 0, 0, .38f, .40f, .38f, 0xffc89e);
  for (int s : {-1, 1}) {
   float y = s * .096f;
   B(face, .202f, s * .142f, -.075f, .018f, .076f, .032f, 0xfc9488);
   B(face, .204f, y, -.012f, .016f, .088f, .092f, 0xfff8f0);
   B(face, .212f, y, -.014f, .020f, .060f, .080f, 0x26161c);
   B(face, .222f, y - .014f, .006f, .012f, .022f, .024f, 0xffffff);
  }
  B(face, .208f, 0, -.124f, .018f, .070f, .016f, 0x8c3842);
  for (int s : {-1, 1}) B(face, .210f, s * .040f, -.118f + feeling * .018f, .016f, .020f, .018f, 0x8c3842);
  mat = 3;
  int hc = 0x6e4228, hc2 = 0x845234;
  B(face, -.04f, 0, .18f, .42f, .46f, .15f, hc);
  B(face, -.17f, 0, 0.f, .14f, .44f, .32f, hc);
  B(face, .18f, 0, .16f, .10f, .38f, .11f, hc2); // cute fringe bangs
  for (int s : {-1, 1}) {
   B(face, -.04f, s * .27f, -.04f, .14f, .14f, .22f, hc2); // chestnut twin-tails!
   B(face, .01f, s * .24f, .06f, .08f, .08f, .06f, 0xe83842); // red hair ties
  }
  mat = 0;
 }

 // === CANONICAL FLUFFY MICRO-VOXEL PIP (With playful water-splash paw lift!) ===
 V puppy(M m, float phase, float tilt, float turn, float mouth, float ears, float joy = 0.8f, bool splashPaw = false) {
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
  for (int s : {-1, 1}) for (int i : {-1, 1}) {
   float k = cy + (i < 0 ? pi : 0) + (s < 0 ? pi : 0);
   M joint = body * at(i * .177f, s * .096f, -.042f);
   bool sp = splashPaw && i == 1 && s == -1;
   float ext = sp ? (.14f + .06f * sinf(t * 9.f)) : (running ? (.136f * sinf(k)) : .012f * i);
   float pz = sp ? (.12f + .08f * max(0.f, sinf(t * 9.f))) : (.046f + (running ? .106f * max(0.f, cosf(k)) : 0.f));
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

 // === HERO PROP: COLORFUL STEPPED MICRO-VOXEL PAPER BOAT ===
 void paperBoat(V p, float yaw, int colA, int colB, float sc = 1.f) {
  float bob = 0.015f * sinf(t * 4.2f + p.x * 2.f);
  M bm = at(p.x, p.y, p.z + bob) * rz(yaw) * rx(0.06f * sinf(t * 3.5f + p.x));
  mat = 2;
  box(bm, {0, 0, .05f * sc}, {.38f * sc, .20f * sc, .08f * sc}, colA);
  box(bm, {0, 0, .10f * sc}, {.46f * sc, .24f * sc, .06f * sc}, colB);
  box(bm, {0, 0, .19f * sc}, {.18f * sc, .08f * sc, .14f * sc}, colB); // crisp center paper sail!
  box(bm, {0, 0, .28f * sc}, {.08f * sc, .06f * sc, .08f * sc}, colA);
  mat = 0;
 }

 // === WATER SPLASH DROPLETS ===
 void waterSplash(V p) {
  for (int k = 0; k < 8; k++) {
   float ang = k * (tau / 8.f) + t * 3.f;
   float ph = fmodf(t * 2.4f + k * .15f, 1.f);
   box(M(), p + V(cosf(ang) * ph * .42f, sinf(ang) * ph * .42f, .28f * sinf(ph * pi)), {.05f, .05f, .05f}, 0xeef8ff, 1);
  }
 }

 // === SETTING: SUNLIT AFTER-THE-RAIN COBBLESTONE VILLAGE LANE + SPARKLING STREAM + PASTEL RAINBOW! ===
 void afterRainLane() {
  M I; mat = 0;
  // Glistening wet cobblestones flanking the sparkling curb rainwater stream (y = -0.35..0.65)!
  for (int i = -14; i <= 14; i++) {
   for (int j = -4; j <= 4; j++) {
    bool isStream = (j == 0 || j == 1);
    int c = isStream ? pick({0x6ab4d8, 0x7ac4e6}) : pick({0x7a8090, 0x868c9c, 0x6e7484});
    mat = isStream ? 6 : 0;
    box(I, {i * .68f, j * .54f, isStream ? -.065f : -.04f}, {.67f, .53f, .09f}, c);
   }
   mat = 0;
   box(I, {i * 1.0f, 1.25f, .05f}, {.98f, .32f, .10f}, 0xa49e96); // sunlit sidewalk curb
   box(I, {i * 1.0f, 2.85f, .06f}, {.98f, 3.0f, .10f}, 0xb4aea6); // sidewalk
  }
  // Sparkling animated water ripples drifting down the stream!
  for (int k = 0; k < 14; k++) {
   float rxp = -5.5f + fmodf(t * 1.35f + k * 0.95f, 11.5f);
   box(I, {rxp, 0.25f + (k % 2 ? .20f : -.15f), -.012f}, {.34f, .06f, .015f}, 0xdcf4ff, 1);
  }
  // Iron storm drain grate at right end of curb stream (x = 5.4, y = 0.25)!
  box(I, {5.45f, 0.25f, -.01f}, {.56f, .62f, .04f}, 0x262a34);
  for (int k = -2; k <= 2; k++) box(I, {5.45f, 0.25f + k * .11f, .01f}, {.48f, .04f, .03f}, 0x4c5260);

  // Charming sunlit pastel European village houses with flower boxes!
  for (int j = -2; j <= 3; j++) {
   M hm = at(j * 4.2f, 5.45f, 0.08f);
   int wall = pick({0xf8e6c8, 0xf6dcd2, 0xe8ecd8, 0xfae8c4});
   int roof = pick({0xc6644a, 0x5c7c8e});
   box(hm, {0, 0, 1.85f}, {3.6f, 3.0f, 3.7f}, wall);
   for (int k = 0; k < 6; k++) {
    box(hm, {0, 0, 3.70f + k * .22f}, {3.65f - k * .52f, 3.0f, .23f}, wall);
    for (int s : {-1, 1}) box(hm, {s * (1.85f - .26f * k), 0, 3.68f + k * .22f}, {.40f, 3.3f, .26f}, roof);
   }
   for (float wx : {-1.05f, 1.05f}) {
    box(hm, {wx, -1.55f, 1.65f}, {.68f, .10f, .86f}, 0x6296a8);
    box(hm, {wx, -1.62f, 1.16f}, {.76f, .20f, .18f}, 0x7c4c2c); // window flower box
    box(hm, {wx, -1.62f, 1.30f}, {.68f, .16f, .14f}, 0xf06884); // pink blooms!
   }
  }

  // === GORGEOUS ARCHED STEPPED MICRO-VOXEL PASTEL RAINBOW IN THE FRESH SKY! ===
  int rCols[5] = {0xff6868, 0xffb84c, 0xffe664, 0x62de88, 0x5cb6ff};
  for (int band = 0; band < 5; band++) {
   float R = 5.2f - band * 0.34f;
   for (int step = 0; step <= 26; step++) {
    float ang = pi * 0.08f + (step / 26.f) * (pi * 0.84f);
    box(I, {0.35f + cosf(ang) * R, 9.2f, 4.35f + sinf(ang) * R}, {.50f, .20f, .34f}, rCols[band], 1);
   }
  }
 }

 void scene() {
  gen.seed(5009);
  afterRainLane();

  if (t < 7.5f) {
   // === ACT 1 (0..7.5s): SUNLIT CURB — Neighbor girl launches her beloved crimson red paper boat; An & Pip walk up smiling! ===
   float walkIn = sm(0.f, 4.5f, t);
   neighborGirl(at(-1.45f, 1.45f, 0.08f) * rz(-1.57f), 0.95f, 0.75f, 0.45f);
   paperBoat({mixf(-1.45f, -0.35f, sm(2.5f, 7.5f, t)), 0.25f, 0.01f}, 0.10f, 0xe22c34, 0xff4c52, 1.1f);
   kid(at(mixf(-4.2f, -2.55f, walkIn), 1.55f, 0.08f) * rz(-0.25f), 0.05f, 0.85f, 0.f, t < 4.5f ? t * 1.1f : 0.25f);
   puppy(at(mixf(-3.4f, -1.95f, walkIn), -0.65f, 0.f) * rz(0.35f), t < 4.5f ? t * 1.6f : -1.f, -0.05f, 0.f, 0.65f, 0.45f, 1.0f);
   view(mix(V(-2.45f, -2.35f, 1.38f), V(-1.25f, -1.85f, 1.18f), sm(0.f, 7.5f, t)),
        V(-1.45f, 0.65f, 0.65f), 0.92f, 0.70f);

  } else if (t < 15.5f) {
   // === ACT 2 (7.5..15.5s): SWEPT AWAY! Stream rushes crimson boat toward the storm drain; Pip sprints splashing after it! ===
   float sweep = sm(7.5f, 15.5f, t);
   float bx = mixf(-0.35f, 4.45f, sweep);
   float px = mixf(-1.55f, 3.65f, sm(8.2f, 15.5f, t));
   float ax = mixf(-2.35f, 1.85f, sm(8.8f, 15.5f, t));
   paperBoat({bx, 0.25f, 0.01f}, 0.25f * sinf(t * 5.f), 0xe22c34, 0xff4c52, 1.1f);
   puppy(at(px, 0.15f, 0.f) * rz(0.05f), t * 2.4f, -0.10f, 0.f, 0.65f, 0.55f, 1.0f);
   waterSplash({px, 0.15f, 0.02f});
   kid(at(ax, 1.45f, 0.08f) * rz(-0.15f), 0.18f, -0.35f, 0.f, t * 1.8f);
   neighborGirl(at(-1.45f, 1.45f, 0.08f) * rz(-0.35f), -0.75f, 0.10f, 0.85f);
   view({px + 1.85f, -1.95f, 1.24f}, {mixf(bx, px, 0.45f), 0.45f, 0.48f}, 0.96f, 0.72f);

  } else if (t < 23.5f) {
   // === ACT 3 (15.5..23.5s): HEROIC CATCH! Pip snatches the red paper boat inches from the iron storm grate & dashes proudly back! ===
   bool caught = (t >= 19.2f);
   float retU = sm(19.5f, 23.4f, t);
   float px = caught ? mixf(4.65f, -0.85f, retU) : mixf(3.65f, 4.65f, sm(15.5f, 18.8f, t));
   V mouthPos = puppy(at(px, 0.25f, 0.f) * rz(caught ? 3.10f : 0.02f),
                      t * 2.1f, caught ? -0.12f : 0.18f, 0.f, 0.45f, 0.55f, 1.3f);
   if (!caught) {
    paperBoat({mixf(4.45f, 5.05f, sm(15.5f, 19.0f, t)), 0.25f, 0.01f}, 0.15f, 0xe22c34, 0xff4c52, 1.15f);
    waterSplash({px + .25f, 0.25f, 0.02f});
   } else {
    paperBoat(mouthPos, pi * 0.5f, 0xe22c34, 0xff4c52, 1.05f);
   }
   view({px + (caught ? -1.45f : 1.15f), -1.55f, 1.05f}, {px + (caught ? -0.35f : 0.45f), 0.25f, 0.35f}, 0.98f, 0.66f);

  } else if (t < 29.5f) {
   // === ACT 4 (23.5..29.5s): HAPPY RETURN! Girl beams hugging her rescued crimson boat; An brings yellow & blue paper boats! ===
   float u = sm(23.5f, 29.5f, t);
   bend = 0.65f;
   neighborGirl(at(0.75f, 1.35f, 0.08f) * rz(-1.85f), 1.0f, 0.65f, 0.65f);
   kid(at(-0.25f, 1.35f, 0.08f) * rz(-1.35f), 0.12f, 1.0f, 0.55f, 0.25f);
   puppy(at(-0.62f, -0.45f, 0.f) * rz(0.72f), -1.f, -0.10f, 0.15f, 0.75f, 0.65f, 1.4f);
   paperBoat({0.62f, 0.85f, 0.42f}, 0.3f, 0xe22c34, 0xff4c52, 1.1f);
   paperBoat({-0.18f, 0.88f, 0.44f}, -0.3f, 0xf2be2c, 0xffd858, 1.05f);
   view(mix(V(-0.25f, -2.05f, 1.22f), V(0.15f, -1.95f, 1.15f), u),
        V(0.05f, 0.75f, 0.58f), 0.90f, 0.68f);

  } else if (t < 35.5f) {
   // === ACT 5 (29.5..35.5s): COVER-MATCHED PAPER BOAT PARADE! Pip splashes playfully beside crimson, yellow & sky-blue boats! ===
   float u = sm(29.5f, 35.5f, t);
   float sail = (t - 29.5f) * 0.20f;
   bend = 0.70f;
   neighborGirl(at(0.85f, 1.35f, 0.08f) * rz(-1.75f), 1.0f, 0.72f, 0.45f);
   kid(at(-0.12f, 1.35f, 0.08f) * rz(-1.42f), 0.14f, 1.0f, 0.45f, 0.25f);
   puppy(at(-0.68f, -0.42f, 0.f) * rz(0.32f), -1.f, 0.02f, 0.15f, 0.78f, 0.65f, 1.45f, true);
   waterSplash({-0.28f, -0.12f, 0.02f});
   paperBoat({-0.15f + sail, 0.12f, 0.01f}, 0.15f, 0xe22c34, 0xff4c52, 1.18f);
   paperBoat({0.48f + sail, 0.38f, 0.01f}, -0.10f, 0xf2be2c, 0xffdc5c, 1.10f);
   paperBoat({-0.75f + sail, 0.42f, 0.01f}, 0.08f, 0x389ce2, 0x62beff, 1.08f);
   view(mix(V(-0.35f, -2.10f, 1.15f), V(0.10f, -2.00f, 1.12f), u),
        V(0.05f, 0.55f, 0.52f), 0.90f, 0.64f);

  } else {
   // === ACT 6 (35.5..42.0s): JOYFUL AFTER-RAIN PULL-BACK UNDER THE PASTEL MICRO-VOXEL RAINBOW! ===
   float u = sm(35.5f, 42.0f, t);
   float sail = (t - 29.5f) * 0.20f;
   bend = 0.65f;
   neighborGirl(at(0.85f, 1.35f, 0.08f) * rz(-1.75f), 1.0f, 0.72f, 0.45f);
   kid(at(-0.12f, 1.35f, 0.08f) * rz(-1.42f), 0.14f, 1.0f, 0.45f, 0.25f);
   puppy(at(-0.68f, -0.42f, 0.f) * rz(0.32f), -1.f, 0.02f, 0.15f, 0.78f, 0.65f, 1.45f, true);
   paperBoat({-0.15f + sail, 0.12f, 0.01f}, 0.15f, 0xe22c34, 0xff4c52, 1.18f);
   paperBoat({0.48f + sail, 0.38f, 0.01f}, -0.10f, 0xf2be2c, 0xffdc5c, 1.10f);
   paperBoat({-0.75f + sail, 0.42f, 0.01f}, 0.08f, 0x389ce2, 0x62beff, 1.08f);
   view(mix(V(0.10f, -2.00f, 1.12f), V(-0.45f, -4.15f, 1.65f), u),
        mix(V(0.05f, 0.55f, 0.52f), V(0.35f, 3.65f, 3.35f), u), 0.72f, 0.72f);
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
 P.render(w, h, c > 2 ? atof(v[2]) : 32.0f);
 for (int i = 0; i < w * h; i++) {
  img[i * 3] = clamp(int(P.out[i].x), 0, 255);
  img[i * 3 + 1] = clamp(int(P.out[i].y), 0, 255);
  img[i * 3 + 2] = clamp(int(P.out[i].z), 0, 255);
 }
 printf("P6\n%d %d\n255\n", w, h);
 fwrite(img.data(), 1, w * h * 3, stdout);
}
