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
V sun = V(-.56f, -.44f, .68f).unit();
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
 mt19937 gen{5012};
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
  sc.set(l + sun * 38, l, 1, SH, SH);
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
   if (pass == 2 && (abs(cv.x) > 10.5f + rad || abs(cv.y) > 10.5f + rad)) continue;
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
  float h = sat(r.z * 1.35f + .16f);
  V base = mix(V(204, 236, 254), V(92, 178, 240), sm(0.f, .88f, h));
  float sd = max(0.f, r.dot(V(-.52f, .62f, .58f).unit()));
  base = base + V(255, 248, 212) * (powf(sd, 12.f) * .35f);
  float c = r.z > .06f ? (sinf(r.x * 5.0f / (r.z + .24f) + t * .06f) * cosf(r.y * 4.4f / (r.z + .24f))) : 0;
  return mix(base, V(255, 254, 248), sm(.32f, .76f, c) * sm(.08f, .35f, r.z) * .62f);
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
  V amb = mix(V(.48f, .52f, .54f), V(.80f, .88f, .96f), b) * (.70f + .30f * ao);
  V c = f.c * (amb * .62f + V(1.12f, 1.05f, .92f) * (nd * s * .84f));
  if (z < 18) {
   float fres = 1 - sat(fabsf(f.n.dot(r))); float edge = fres * fres * fres;
   V d = p - f.center; float u = d.dot(f.U), v = d.dot(f.Vv);
   float du = f.du - fabsf(u), dv = f.dv - fabsf(v); float fw = z / cam.f;
   float bev = min(f.mat == 0 ? .007f : .004f, .22f * min(f.du, f.dv));
   float el = 1 - sm(bev * .16f, bev + fw * .7f, min(du, dv));
   V en = (du < dv ? f.U * (u > 0 ? 1 : -1) : f.Vv * (v > 0 ? 1 : -1));
   float light = en.dot(sun); float amount = el * sat(bev / max(1e-5f, fw));
   float gx = (u + f.du), gy = (v + f.dv); float amp = 0;
   if (f.mat == 0) amp = .044f * tile(gx * 16, gy * 16);
   else if (f.mat == 1) amp = .060f * tile(gx * 58, gy * 7);
   else if (f.mat == 2 || f.mat == 4) amp = .024f * tile(gx * 64, gy * 64);
   else if (f.mat == 3) amp = .070f * tile(gx * 56, gy * 24);
   float up = sat(.5f + .5f * (u * f.U.z / (f.du + .00001f) + v * f.Vv.z / (f.dv + .00001f)));
   c = c * (1 + amp * (1 - sm(.009f, .034f, fw)) + .09f * (up - .5f) + amount * (.072f * light - .025f));
   c = c + V(36, 36, 34) * (edge * (.25f + b) + amount * (.32f + max(0.f, light) * .85f));
  }
  float haze = 1 - expf(-max(0.f, z - 6.8f) * .018f);
  return mix(c, V(198, 228, 246), haze);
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
  bend = 0; look = 0;
  scene(); draw(2); draw(0);
  row.resize(W * H); out.resize(W * H);
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
   int i = y * W + x; V r = cam.ray(x, y); auto px = pix[i];
   float z = px.d ? 1 / px.d : 150; V p = cam.p + r * z;
   if (px.face < 0) row[i] = sky(r.unit());
   else { const auto& f = faces[px.face]; row[i] = lit(f, p, r.unit(), z, aoAt(x, y, r, f.n, z)); }
  }
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
   int i = y * W + x; V c = row[i]; float d = pix[i].d;
   float a = sat((fabsf(1 - focus * d) - .30f) * 1.05f) * ap * W * .0016f;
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
   float U = (x - W * .5f) / W, v = (y - H * .5f) / H;
   c = c * (1 - .16f * (U * U + v * v));
   for (int l = 0; l < 3; l++) { float& q = (&c.x)[l]; if (q > 226) q = 226 + (q - 226) * 30.f / (30.f + q - 226); }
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
 void kid(M m, float pose, float feeling, float waveBoth = 0, float walk = -1.f) {
  mat = 2; bool stand = walk < 0; float cycle = walk * tau, bob = stand ? 0 : .024f * abs(cosf(cycle));
  M h = m * at(0, 0, .606f + bob - .27f * bend);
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
   float a = waveBoth > 0.1f ? (-2.45f + 0.35f * sinf(t * 10.f + s * 1.4f)) : (bend > 0.2f ? -0.68f : (stand ? -.18f : .60f * cosf(cycle) * s));
   M upper = side * ry(a) * rx((waveBoth > 0.1f ? .36f : .15f) * s);
   B(upper, 0, 0, -.086f, .128f, .130f, .220f, 0xffbe22);
   M fore = upper * at(0, 0, -.172f) * ry(-.28f);
   B(fore, 0, 0, -.076f, .124f, .128f, .158f, 0xffbe22);
   B(fore, 0, 0, -.146f, .132f, .134f, .036f, 0xd9881b);
   B(fore, 0, 0, -.200f, .100f, .104f, .098f, 0xfab684);
   float ph = stand ? 0.f : fmod(cycle + (s == 1 ? pi : 0), tau);
   float footz = stand ? 0.f : .09f * max(0.f, sinf(ph));
   float footx = stand ? 0.f : (ph < pi ? -.20f * cosf(ph) : .2f - .4f * (ph - pi) / pi);
   V ankle(footx, s * .102f, .12f + footz - .606f - bob + .27f * bend), knee = ankle * .5f + V(.038f + footz + .152f * bend, .05f * s, .009f);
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
 void puppy(M m, float phase, float tilt, float turn, float mouth, float ears, float joy = 0.9f, bool playBow = false) {
  mat = 4; bool running = phase >= 0; float cy = tau * phase;
  float bounce = running ? .045f * abs(cosf(cy)) : .008f * sinf(t * 4.3f);
  M body = m * at(0, 0, (playBow ? .26f : .333f) + bounce) * ry(playBow ? 0.30f : (running ? .09f * sinf(cy * 2) : 0));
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
   float ext = (playBow && i == 1) ? 0.16f : (running ? (.136f * sinf(k)) : .012f * i);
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
  M head = m * at(.256f + (playBow ? .05f : 0.f), 0, (playBow ? .42f : .528f) + bounce) * rz(turn) * ry(tilt);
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
  mat = 0;
 }

 // === CHARACTER 3: MAMA MALLARD DUCK (Emerald head, white neck ring, brown feathers — matches cover!) ===
 void mallardDuck(V p, float yaw, float waddle) {
  mat = 4;
  M dm = at(p.x, p.y, p.z + 0.015f * fabsf(sinf(waddle))) * rz(yaw) * rx(0.08f * sinf(waddle));
  box(dm, {0, 0, .19f}, {.42f, .24f, .22f}, 0x8c6244); // mottled brown body
  box(dm, {-.12f, 0, .20f}, {.22f, .26f, .14f}, 0xb49678); // wing markings
  box(dm, {.16f, 0, .26f}, {.14f, .16f, .06f}, 0xfff8f0); // iconic white neck collar!
  box(dm, {.18f, 0, .38f}, {.18f, .18f, .18f}, 0x1d7c4a); // shimmering emerald Mallard head!
  box(dm, {.30f, 0, .35f}, {.12f, .10f, .06f}, 0xf4a828); // orange duck bill!
  for (int s : {-1, 1}) {
   box(dm, {.24f, s * .092f, .40f}, {.04f, .02f, .04f}, 0x18141c);
   box(dm, {.02f, s * .08f, .04f}, {.12f, .08f, .05f}, 0xf08826); // orange webbed feet!
  }
  mat = 0;
 }

 // === CHARACTER 4: TINY FLUFFY GOLDEN-YELLOW BABY DUCKLING ===
 void duckling(V p, float yaw, float phase, bool stuck = false) {
  mat = 4;
  float hop = stuck ? 0.03f * fabsf(sinf(t * 14.f)) : 0.025f * fabsf(sinf(t * 7.f + phase));
  M km = at(p.x, p.y, p.z + hop) * rz(yaw) * rx(stuck ? 0.22f * sinf(t * 15.f) : 0.08f * sinf(t * 7.f + phase));
  box(km, {0, 0, .11f}, {.20f, .15f, .14f}, 0xffdc3c);
  box(km, {.09f, 0, .21f}, {.15f, .15f, .14f}, 0xffe658);
  box(km, {.18f, 0, .20f}, {.08f, .07f, .04f}, 0xf48c24); // tiny orange bill!
  for (int s : {-1, 1}) {
   box(km, {.13f, s * .076f, .22f}, {.035f, .02f, .035f}, 0x1a141c);
   box(km, {0, s * .05f, .025f}, {.08f, .05f, .04f}, 0xf48c24);
  }
  mat = 0;
 }

 // === HERO PROP + CHARACTER 5: VINTAGE FOREST-GREEN & BRASS STEAM TRAIN + CHEERFUL CONDUCTOR ===
 void steamTrain(float tx, bool conductorWave, float steamBoost) {
  // Train runs along rear track (y = 2.65), front facing +X (moving right toward crossing!)
  M tm = at(tx, 2.65f, 0.14f);
  mat = 1;
  // Chassis & Crimson Buffer Beam / Cowcatcher!
  box(tm, {0, 0, .38f}, {3.85f, 1.38f, .28f}, 0x262a32);
  box(tm, {1.98f, 0, .36f}, {.24f, 1.46f, .34f}, 0xc8322c); // crimson front buffer beam!
  box(tm, {2.12f, 0, .18f}, {.34f, 1.15f, .24f}, 0x383e48); // cowcatcher!
  // 4 Pairs of Black-and-Crimson Iron Wheels!
  for (float wx : {-1.45f, -.55f, .45f, 1.35f}) {
   for (int sy : {-1, 1}) {
    box(tm, {wx, sy * .70f, .28f}, {.56f, .12f, .56f}, 0x22262e);
    box(tm, {wx, sy * .74f, .28f}, {.30f, .08f, .30f}, 0xd63c34);
   }
  }
  // Forest-Green Cylindrical Voxel Boiler + Gleaming Brass Boiler Bands & Steam Dome!
  mat = 0;
  box(tm, {.55f, 0, 1.05f}, {2.45f, 1.12f, 1.06f}, 0x246b42);
  box(tm, {.55f, 0, 1.05f}, {2.40f, 1.24f, .76f}, 0x2a7a4c);
  box(tm, {1.76f, 0, 1.05f}, {.32f, 1.16f, 1.08f}, 0x22262e); // black smokebox front!
  for (float bx : {-.05f, .55f, 1.15f}) box(tm, {bx, 0, 1.05f}, {.08f, 1.28f, 1.12f}, 0xecc044); // gleaming brass bands!
  box(tm, {.55f, 0, 1.72f}, {.42f, .42f, .44f}, 0xebc044); // gleaming brass steam dome!
  // Glowing Golden Brass Headlamp!
  box(tm, {1.96f, 0, 1.48f}, {.18f, .26f, .26f}, 0xffe87a, 1);
  // Tall Iron Smokestack + Animated Puffy White Micro-Voxel Steam Clouds!
  box(tm, {1.58f, 0, 1.88f}, {.34f, .34f, .78f}, 0x22262e);
  box(tm, {1.58f, 0, 2.26f}, {.44f, .44f, .14f}, 0xecc044);
  for (int k = 0; k < 8; k++) {
   float ph = fmodf(t * (0.65f + steamBoost * 0.4f) + k * 0.125f, 1.f);
   float sz = 0.28f + ph * (0.48f + steamBoost * 0.25f);
   box(tm, {1.55f - ph * 2.15f, -0.05f + 0.15f * sinf(k * 2.f + t), 2.45f + ph * 1.45f}, {sz, sz * .85f, sz * .85f}, 0xf6f8fc);
  }
  // Forest-Green Train Cab + Roof + CHEERFUL WHITE-MUSTACHED CONDUCTOR WAVING FROM CAB WINDOW!
  box(tm, {-1.15f, 0, 1.32f}, {1.25f, 1.38f, 1.56f}, 0x246b42);
  box(tm, {-1.15f, 0, 2.15f}, {1.48f, 1.56f, .18f}, 0x203428);
  // Cab window cutout framing the smiling Conductor facing -Y toward camera!
  box(tm, {-1.15f, -.70f, 1.55f}, {.72f, .08f, .58f}, 0x182420);
  M cm = tm * at(-1.12f, -.66f, 1.32f) * rz(-pi * .5f);
  mat = 2;
  box(cm, {0, 0, .14f}, {.24f, .34f, .32f}, 0x264272); // navy conductor uniform!
  box(cm, {.02f, 0, .42f}, {.28f, .30f, .28f}, 0xf6bc92); // smiling conductor face!
  box(cm, {.17f, 0, .36f}, {.04f, .20f, .06f}, 0xf0f4f8); // cheerful white mustache!
  for (int s : {-1, 1}) box(cm, {.165f, s * .07f, .44f}, {.02f, .04f, .04f}, 0x1e1820);
  box(cm, {0, 0, .58f}, {.34f, .34f, .10f}, 0x1e345c); // navy conductor cap!
  box(cm, {.14f, 0, .54f}, {.14f, .30f, .04f}, 0xf2c646); // gold cap badge/visor!
  // Conductor waving hand warmly!
  M waveA = cm * at(.06f, .22f, .24f) * ry(conductorWave ? (-2.35f + 0.42f * sinf(t * 8.f)) : -0.85f);
  box(waveA, {0, 0, -.12f}, {.10f, .10f, .24f}, 0x264272);
  box(waveA, {0, 0, -.25f}, {.09f, .09f, .09f}, 0xf6bc92);

  // Coupled Green Coal Tender behind Locomotive!
  mat = 0;
  box(tm, {-3.05f, 0, .82f}, {2.15f, 1.32f, .95f}, 0x246b42);
  box(tm, {-3.05f, 0, 1.32f}, {1.75f, 1.05f, .34f}, 0x282a30); // heaped coal!
  for (float wx : {-3.65f, -2.45f}) for (int sy : {-1, 1}) box(tm, {wx, sy * .68f, .28f}, {.48f, .12f, .48f}, 0x22262e);
 }

 // === SETTING: SUNLIT ALPINE MEADOW RAILWAY CROSSING ===
 void alpineCrossing() {
  M I; mat = 0;
  // Vibrant emerald-green wildflower alpine meadow!
  for (int i = -14; i <= 14; i++) for (int j = -4; j <= 8; j++) {
   int c = pick({0x5ca440, 0x68b246, 0x52963a, 0x72ba4e});
   box(I, {i * .78f, j * .76f, -.05f}, {.77f, .75f, .10f}, c);
   if ((i * 5 + j * 9) % 4 == 0 && (j < 0 || j > 4)) {
    int fc = ((i + j) % 3 == 0) ? 0xffe24e : ((i + j) % 3 == 1 ? 0xfff8f0 : 0xa674f2);
    box(I, {i * .78f + .16f, j * .76f - .10f, .04f}, {.10f, .10f, .08f}, fc);
   }
  }
  // Gravel ballast bed + Wooden railway ties + Gleaming Steel Rails (both foreground crossing track y = 0.65 & rear train track y = 2.65 -> Wait: put ONE single main railway line at y = 2.65 and put crossing right across it? Even better: ONE iconic railway track at y = 1.65 so the train stops RIGHT on the SAME track the ducklings are crossing!!)
  // YES!! Putting the train & ducklings on the SAME track (y = 2.65, wait — let's put the track at y = 2.05 so camera is super close & intimate!)
  for (int i = -16; i <= 16; i++) {
   box(I, {i * .78f, 2.65f, .01f}, {.78f, 1.75f, .04f}, 0x9c9892); // ballast stones
   mat = 1;
   box(I, {i * .68f, 2.65f, .05f}, {.18f, 1.55f, .06f}, 0x6c482e); // wooden railway ties!
  }
  mat = 0;
  for (float ryPos : {2.05f, 3.25f}) box(I, {0, ryPos, .10f}, {26.f, .09f, .08f}, 0xbac4ce); // gleaming steel rails!
  // Cozy stone slab pedestrian/duckling crossing walkway spanning the rails (x = -0.35..1.35)!
  for (int k = 0; k < 5; k++)
   box(I, {0.50f, 1.65f + k * 0.50f, .07f}, {1.65f, .42f, .07f}, (k % 2 ? 0xb4b0a8 : 0xa6a29a));

  // Classic Wooden Railway Crossing Post & White X-Sign on LEFT side (x = -1.65, y = 1.15)!
  mat = 1;
  box(I, {-2.55f, 3.85f, 1.15f}, {.16f, .16f, 2.3f}, 0x6b482e);
  mat = 0;
  box(at(-2.55f, 3.74f, 1.95f) * ry(.78f), {0, 0, 0}, {.95f, .08f, .18f}, 0xf6f6f6);
  box(at(-2.55f, 3.74f, 1.95f) * ry(-.78f), {0, 0, 0}, {.95f, .08f, .18f}, 0xf6f6f6);
  box(I, {-2.85f, 3.72f, 1.52f}, {.16f, .12f, .16f}, 0xe63832, 1); // red crossing lamps!
  box(I, {-2.25f, 3.72f, 1.52f}, {.16f, .12f, .16f}, 0xe63832, 1);

  // Rolling Alpine Hills & Snow-Capped Distant Mountain Peaks!
  box(I, {-5.5f, 11.8f, 1.65f}, {9.5f, 3.8f, 3.4f}, 0x6ca84c);
  box(I, {5.5f, 12.2f, 1.85f}, {10.5f, 3.8f, 3.8f}, 0x629e44);
  box(I, {-4.2f, 15.5f, 4.4f}, {4.2f, 2.8f, 3.8f}, 0x9aa6b4); // alpine peak
  box(I, {-4.2f, 15.4f, 6.1f}, {2.2f, 2.2f, 1.2f}, 0xf4f8fc); // snowy peak cap!
  // Pine trees dotting alpine slope
  for (float tx : {-5.2f, -3.4f, 4.4f, 6.2f}) {
   mat = 1; box(I, {tx, 7.6f, .85f}, {.34f, .34f, 1.7f}, 0x5c3c24);
   mat = 0;
   box(I, {tx, 7.6f, 1.95f}, {1.65f, 1.65f, .95f}, 0x2e6a3c);
   box(I, {tx, 7.6f, 2.85f}, {1.15f, 1.15f, .85f}, 0x387a46);
  }
 }

 void scene() {
  gen.seed(5012);
  alpineCrossing();

  if (t < 7.0f) {
   // === ACT 1 (0..7.0s): SUNNY ALPINE CROSSING — Mama Mallard & 3 fluffy golden ducklings start crossing the tracks! ===
   float u = sm(0.f, 7.0f, t);
   float my = mixf(3.85f, 2.45f, u);
   mallardDuck({0.35f, my, 0.08f}, -pi * .5f, t * 7.f);
   for (int k = 0; k < 3; k++)
    duckling({0.42f + k * 0.14f, my + 0.42f + k * 0.34f, 0.08f}, -pi * .5f, k * 1.5f, false);
   steamTrain(mixf(-13.5f, -9.2f, u), false, 0.2f);
   kid(at(1.75f, 1.05f, 0.f) * rz(2.35f), 0.06f, 0.85f, 0.f, -1.f);
   puppy(at(-0.85f, 1.05f, 0.f) * rz(0.75f), -1.f, 0.05f, 0.f, 0.65f, 0.45f, 0.9f);
   view(mix(V(0.65f, -1.45f, 1.45f), V(0.35f, -0.95f, 1.25f), u),
        V(0.45f, 2.35f, 0.55f), 0.84f, 0.68f);

  } else if (t < 14.0f) {
   // === ACT 2 (7.0..14.0s): OH NO! The 3rd tiny duckling gets stuck on the stone rail right as the steam train puffs closer! ===
   float u = sm(7.0f, 14.0f, t);
   mallardDuck({0.30f, 1.75f, 0.08f}, pi * .5f, t * 9.f); // Mama turns back anxiously!
   duckling({0.45f, 2.08f, 0.08f}, pi * .5f, 0.f, false);
   duckling({0.75f, 2.15f, 0.08f}, pi * .5f, 1.5f, false);
   duckling({0.55f, 2.72f, 0.08f}, -pi * .5f, 3.0f, true); // 3rd duckling stuck on the rail!
   steamTrain(mixf(-9.2f, -4.6f, u), false, 0.6f);
   kid(at(1.75f, 1.05f, 0.f) * rz(2.55f), 0.08f, -0.65f, 0.f, -1.f);
   puppy(at(mixf(-0.85f, -0.55f, u), mixf(1.05f, 2.15f, u), 0.f) * rz(2.65f), t * 2.2f, -0.10f, 0.f, 0.65f, 0.55f, 0.8f);
   view(mix(V(0.35f, -0.95f, 1.25f), V(-0.35f, -1.55f, 1.48f), u),
        mix(V(0.45f, 2.65f, 0.45f), V(-1.45f, 2.65f, 1.15f), u), 0.80f, 0.66f);

  } else if (t < 21.0f) {
   // === ACT 3 (14.0..21.0s): HEROIC STOP! Pip barks boldly & An waves both arms high; Conductor brakes train to a gentle halt! ===
   float u = sm(14.0f, 21.0f, t);
   float tx = mixf(-4.6f, -2.75f, sm(14.0f, 20.4f, t));
   steamTrain(tx, t >= 19.5f, t >= 18.0f ? 1.5f : 0.8f);
   kid(at(1.65f, 1.45f, 0.f) * rz(2.65f), -0.08f, t >= 19.5f ? 0.85f : -0.35f, 1.0f, -1.f);
   puppy(at(-0.45f, 2.25f, 0.f) * rz(3.05f), -1.f, -0.22f, 0.f, 0.85f, 0.68f, 1.1f);
   mallardDuck({0.35f, 1.75f, 0.08f}, pi * .5f, t * 8.f);
   duckling({0.55f, 2.02f, 0.08f}, pi * .5f, 0.f, false);
   duckling({0.80f, 2.08f, 0.08f}, pi * .5f, 1.5f, false);
   duckling({0.55f, 2.72f, 0.08f}, -pi * .5f, 3.0f, true);
   view(mix(V(-0.35f, -1.55f, 1.48f), V(0.85f, -1.35f, 1.42f), u),
        V(-1.05f, 2.45f, 1.15f), 0.78f, 0.64f);

  } else if (t < 28.5f) {
   // === ACT 4 (21.0..28.5s): GENTLE RESCUE! An crouches & gently frees the 3rd tiny duckling to rejoin Mama Mallard! ===
   float u = sm(21.0f, 28.5f, t);
   float freeU = sm(24.2f, 28.0f, t);
   steamTrain(-2.75f, true, 0.25f);
   bend = 0.72f;
   kid(at(1.25f, 2.15f, 0.f) * rz(-2.45f), 0.14f, 1.0f, 0.f, -1.f);
   puppy(at(-0.45f, 1.75f, 0.f) * rz(-0.25f), -1.f, 0.05f, 0.15f, 0.75f, 0.55f, 1.3f, true);
   mallardDuck({0.32f, 1.52f, 0.08f}, -0.35f, t * 7.f);
   duckling({0.58f, 1.68f, 0.08f}, -0.55f, 0.f, false);
   duckling({0.82f, 1.72f, 0.08f}, -0.55f, 1.5f, false);
   duckling({mixf(0.55f, 0.98f, freeU), mixf(2.72f, 1.80f, freeU), 0.08f}, -pi * .5f, 3.0f, t < 24.2f);
   view(mix(V(0.55f, -0.75f, 1.25f), V(0.35f, -0.55f, 1.05f), u),
        V(0.45f, 1.95f, 0.55f), 0.88f, 0.62f);

  } else if (t < 35.5f) {
   // === ACT 5 (28.5..35.5s): COVER-MATCHED SAFE PARADE! Mama Mallard & 3 ducklings waddle past Pip & crouching An while Conductor waves! ===
   float u = sm(28.5f, 35.5f, t);
   steamTrain(-2.75f, true, 0.35f);
   bend = 0.72f;
   kid(at(1.32f, 1.55f, 0.f) * rz(-2.35f), 0.10f, 1.0f, 0.f, -1.f);
   puppy(at(-0.68f, 1.48f, 0.f) * rz(-0.45f), -1.f, 0.02f, 0.15f, 0.80f, 0.65f, 1.5f, true);
   float walkOff = u * 0.65f;
   mallardDuck({0.10f - walkOff * .3f, 1.42f - walkOff, 0.08f}, -1.95f, t * 7.5f);
   duckling({0.42f - walkOff * .2f, 1.56f - walkOff * .85f, 0.08f}, -1.95f, 0.f, false);
   duckling({0.68f - walkOff * .2f, 1.66f - walkOff * .75f, 0.08f}, -1.95f, 1.5f, false);
   duckling({0.94f - walkOff * .2f, 1.75f - walkOff * .65f, 0.08f}, -1.95f, 3.0f, false);
   view(mix(V(0.35f, -1.25f, 1.32f), V(0.15f, -1.65f, 1.48f), u),
        V(-0.15f, 1.85f, 0.92f), 0.76f, 0.64f);

  } else {
   // === ACT 6 (35.5..42.0s): JOYFUL ALPINE MEADOW PULL-BACK — Conductor waves from steaming locomotive as ducks reach safety! ===
   float u = sm(35.5f, 42.0f, t);
   steamTrain(-2.75f, true, 0.95f);
   bend = 0.f;
   kid(at(1.32f, 1.55f, 0.f) * rz(-2.15f), -0.05f, 1.0f, 1.0f, -1.f);
   puppy(at(-0.68f, 1.48f, 0.f) * rz(-0.75f), -1.f, -0.15f, 0.12f, 0.82f, 0.68f, 1.5f);
   float walkOff = 0.65f + u * 0.85f;
   mallardDuck({-0.10f - u * .45f, 1.42f - walkOff, 0.08f}, -2.15f, t * 7.5f);
   for (int k = 0; k < 3; k++)
    duckling({0.25f + k * .26f - u * .35f, 1.58f + k * .12f - walkOff, 0.08f}, -2.15f, k * 1.5f, false);
   view(mix(V(0.15f, -1.65f, 1.48f), V(0.25f, -3.55f, 2.25f), u),
        mix(V(-0.15f, 1.85f, 0.92f), V(-0.65f, 2.45f, 1.45f), u), 0.70f, 0.70f);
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
