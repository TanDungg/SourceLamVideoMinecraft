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
V sun = V(-.62f, -.38f, .56f).unit();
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
 mt19937 gen{5010};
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
  V base = mix(V(255, 198, 138), V(244, 166, 136), sm(0.f, .38f, h));
  base = mix(base, V(118, 156, 214), sm(.28f, .92f, h));
  float sd = max(0.f, r.dot(V(-.48f, .76f, .42f).unit()));
  base = base + V(255, 224, 150) * (powf(sd, 14.f) * .60f + powf(sd, 3.f) * .22f);
  float c = r.z > .04f ? (sinf(r.x * 5.2f / (r.z + .24f) + t * .07f) * cosf(r.y * 4.5f / (r.z + .24f))) : 0;
  return mix(base, V(255, 234, 206), sm(.28f, .78f, c) * sm(.06f, .34f, r.z) * .36f);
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
  V amb = mix(V(.54f, .44f, .40f), V(.88f, .80f, .78f), b) * (.72f + .28f * ao);
  V c = f.c * (amb * .62f + V(1.18f, .98f, .76f) * (nd * s * .84f));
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
   else if (f.mat == 1) amp = .062f * tile(gx * 58, gy * 7);
   else if (f.mat == 2 || f.mat == 4) amp = .024f * tile(gx * 64, gy * 64);
   else if (f.mat == 3) amp = .070f * tile(gx * 56, gy * 24);
   float up = sat(.5f + .5f * (u * f.U.z / (f.du + .00001f) + v * f.Vv.z / (f.dv + .00001f)));
   c = c * (1 + amp * (1 - sm(.009f, .034f, fw)) + .09f * (up - .5f) + amount * (.072f * light - .025f));
   c = c + V(42, 34, 24) * (edge * (.25f + b) + amount * (.32f + max(0.f, light) * .85f));
  }
  c = c * V(1.04f, .99f, .91f);
  float haze = 1 - expf(-max(0.f, z - 6.0f) * .020f);
  return mix(c, V(248, 198, 152), haze);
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
   c = c * (1 - .17f * (U * U + v * v));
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

 // === CANONICAL AN (Holding wooden kite spool!) ===
 V kid(M m, float pose, float feeling, float armRaise = 0.f, float walk = -1.f, bool showSpool = true) {
  mat = 2; bool stand = walk < 0; float cycle = walk * tau, bob = stand ? 0 : .030f * abs(cosf(cycle));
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
  V spoolHand = m({.3f, 0, 1.0f});
  for (int s : {-1, 1}) {
   M side = torso * at(0, s * .226f, .330f);
   bool isR = (s == -1);
   float a = isR ? (-0.65f - armRaise * 1.10f) : (stand ? (-0.25f - armRaise * 0.45f) : .65f * cosf(cycle) * s);
   M upper = side * ry(a) * rx(.16f * s);
   B(upper, 0, 0, -.086f, .128f, .130f, .220f, 0xffbe22);
   M fore = upper * at(0, 0, -.172f) * ry(isR ? -.36f : -.24f);
   B(fore, 0, 0, -.076f, .124f, .128f, .158f, 0xffbe22);
   B(fore, 0, 0, -.146f, .132f, .134f, .036f, 0xd9881b);
   B(fore, 0, 0, -.200f, .100f, .104f, .098f, 0xfab684);
   if (isR) {
    spoolHand = fore({.05f, 0, -.24f});
    if (showSpool) {
     mat = 1;
     box(at(spoolHand.x, spoolHand.y, spoolHand.z), {0, 0, 0}, {.12f, .16f, .12f}, 0x8b5a34);
     box(at(spoolHand.x, spoolHand.y, spoolHand.z), {0, 0, 0}, {.09f, .11f, .09f}, 0xf8f4ec);
     mat = 2;
    }
   }
   float ph = stand ? 0.f : fmod(cycle + (s == 1 ? pi : 0), tau);
   float footz = stand ? 0.f : .11f * max(0.f, sinf(ph));
   float footx = stand ? 0.f : (ph < pi ? -.22f * cosf(ph) : .22f - .44f * (ph - pi) / pi);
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
  mat = 0; return spoolHand;
 }

 // === CANONICAL FLUFFY MICRO-VOXEL PIP (With joyful bounding leap!) ===
 void puppy(M m, float phase, float tilt, float turn, float mouth, float ears, float joy = 0.9f, float leap = 0.f) {
  mat = 4; bool running = phase >= 0; float cy = tau * phase;
  float bounce = (running ? .050f * abs(cosf(cy)) : .008f * sinf(t * 4.3f)) + leap;
  M body = m * at(0, 0, .333f + bounce) * ry(leap > .05f ? -0.22f : (running ? .10f * sinf(cy * 2) : 0));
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
   float ext = running ? (.145f * sinf(k)) : .012f * i;
   float pz = .046f + (running ? .115f * max(0.f, cosf(k)) : 0.f) + leap * .85f;
   V end = m({i * .185f + ext, s * .105f, pz});
   V knee = mix(end, joint.p, .55f) + body.x * (i < 0 ? .05f : -.021f);
   beam({}, joint.p, knee, .106f, .102f, gold); beam({}, knee, end, .084f, .084f, 0xf9c268);
   b(M(end, m.x, m.y, m.z), .022f, 0, 0, .134f, .102f, .088f, cream);
  }
  float wag = sinf(t * (11.f + joy * 5.f)) * (0.18f + 0.55f * joy);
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
  mat = 0;
 }

 // === CHARACTER 3: KINDLY SILVER-HAIRED OLD MILLER ON BALCONY ===
 void oldMiller(M m, bool wave, float leverPull) {
  mat = 2;
  M h = m * at(0, 0, .68f);
  auto B = [&](M a, float x, float y, float z, float w, float d, float s, int c) { box(a, {x, y, z}, {w, d, s}, c); };
  B(h, 0, 0, -.32f, .26f, .36f, .64f, 0x4f563e); // olive-brown miller trousers
  B(h, 0, 0, .26f, .30f, .44f, .48f, 0xf6f0e4); // crisp white linen shirt
  // Brown suspenders!
  for (int s : {-1, 1}) B(h, .14f, s * .12f, .26f, .04f, .06f, .46f, 0x6e4428);
  for (int s : {-1, 1}) {
   M arm = h * at(0, s * .28f, .40f);
   float a = (s == -1 && wave) ? (-2.35f + 0.38f * sinf(t * 7.5f)) : (s == 1 && leverPull > 0.1f ? (-0.95f - leverPull * 0.45f) : -.22f);
   M upper = arm * ry(a) * rx(s * .14f);
   B(upper, 0, 0, -.14f, .13f, .13f, .28f, 0xf6f0e4);
   B(upper, 0, 0, -.30f, .11f, .11f, .11f, 0xf6b88e);
  }
  M face = h * at(.02f, 0, .74f);
  B(face, 0, 0, 0, .38f, .40f, .38f, 0xf6b88e);
  B(face, .20f, 0, -.03f, .05f, .06f, .05f, 0xe8a074); // kindly nose
  B(face, .20f, 0, -.10f, .05f, .24f, .07f, 0xeef2f6); // bushy silver-white mustache!
  for (int s : {-1, 1}) {
   B(face, .195f, s * .10f, .04f, .02f, .07f, .07f, 0xfff8f0);
   B(face, .205f, s * .10f, .04f, .02f, .045f, .055f, 0x241a20);
   B(face, .192f, s * .14f, -.05f, .02f, .07f, .03f, 0xf29686); // rosy cheeks!
   B(face, -.04f, s * .21f, .05f, .18f, .06f, .18f, 0xe6eaf0); // silver hair sides
  }
  B(face, -.16f, 0, .04f, .12f, .42f, .24f, 0xe6eaf0);
  // Warm brown miller flat cap!
  B(face, -.02f, 0, .20f, .44f, .46f, .12f, 0x5c3c24);
  B(face, .18f, 0, .15f, .18f, .40f, .05f, 0x482e1a);
  mat = 0;
 }

 // === CHARACTER 4: CUTE NAVY-AND-CREAM MICRO-VOXEL SWALLOW ===
 void swallow(V pos, float yaw, float phase) {
  mat = 4;
  M smM = at(pos.x, pos.y, pos.z) * rz(yaw);
  int navy = 0x244276, navyDk = 0x1a3058, crm = 0xfaf2e4, rust = 0xd25c36;
  box(smM, {0, 0, 0}, {.28f, .16f, .14f}, navy);
  box(smM, {.02f, 0, -.04f}, {.22f, .14f, .08f}, crm); // cream belly
  box(smM, {.15f, 0, .04f}, {.14f, .14f, .12f}, navy); // sleek head
  box(smM, {.19f, 0, -.01f}, {.08f, .10f, .06f}, rust); // chestnut throat
  box(smM, {.24f, 0, .03f}, {.07f, .04f, .04f}, 0xf6c23e); // golden beak
  // Forked swallow tail!
  box(smM * rz(0.24f), {-.20f, .04f, 0}, {.18f, .04f, .03f}, navyDk);
  box(smM * rz(-0.24f), {-.20f, -.04f, 0}, {.18f, .04f, .03f}, navyDk);
  float flap = sinf(t * 16.f + phase) * 0.72f;
  for (int s : {-1, 1}) {
   box(smM, {.18f, s * .072f, .06f}, {.03f, .02f, .03f}, 0xffffff);
   M w = smM * at(.02f, s * .08f, .02f) * rx(s * flap);
   box(w, {0, s * .18f, 0}, {.14f, .34f, .03f}, navy);
   box(w, {-.04f, s * .30f, 0}, {.08f, .16f, .025f}, navyDk);
  }
  mat = 0;
 }

 // === HERO PROP: BRIGHT RAINBOW DIAMOND VOXEL KITE + FLUTTERING RIBBON TAIL ===
 void rainbowKite(V pos, float roll, float pitch, V spoolPos, bool attached) {
  M km = at(pos.x, pos.y, pos.z) * ry(roll) * rx(pitch);
  mat = 2;
  // 4 bright stepped diamond quadrants (faces -Y toward camera cleanly!)
  box(km, {-.17f, 0, .20f}, {.34f, .06f, .38f}, 0xf44638); // coral red top-left
  box(km, {.17f, 0, .20f}, {.34f, .06f, .38f}, 0xffcc28);  // sunny gold top-right
  box(km, {-.17f, 0, -.20f}, {.34f, .06f, .38f}, 0x26bdd4); // turquoise bottom-left
  box(km, {.17f, 0, -.20f}, {.34f, .06f, .38f}, 0xa45ce0);  // lavender bottom-right
  // Pointed diamond tip caps!
  box(km, {0, 0, .46f}, {.22f, .06f, .18f}, 0xff8a30);
  box(km, {0, 0, -.46f}, {.22f, .06f, .18f}, 0x42d478);
  box(km, {-.40f, 0, 0}, {.16f, .06f, .24f}, 0xf44638);
  box(km, {.40f, 0, 0}, {.16f, .06f, .24f}, 0xffcc28);
  // Crisp white wooden cross spars!
  box(km, {0, -.03f, 0}, {.05f, .04f, .98f}, 0xfffaf0, 1);
  box(km, {0, -.03f, 0}, {.86f, .04f, .05f}, 0xfffaf0, 1);
  // Fluttering 6-bow colorful kite tail streaming in the golden breeze!
  const int bowCols[6] = {0xf44638, 0xffcc28, 0x42d478, 0x26bdd4, 0xa45ce0, 0xff7eb6};
  V prev = km({0, 0, -.52f});
  for (int k = 1; k <= 6; k++) {
   V nxt = pos + V(k * .24f + 0.08f * sinf(t * 7.f - k * .9f), 0.06f * cosf(t * 5.f - k), -0.52f - k * .16f + 0.06f * sinf(t * 6.f - k));
   beam(M(), prev, nxt, .026f, .026f, 0xfff8e8, 1);
   box(at(nxt.x, nxt.y, nxt.z) * ry(0.4f * sinf(t * 8.f - k)), {0, 0, 0}, {.14f, .04f, .09f}, bowCols[k - 1]);
   prev = nxt;
  }
  if (attached) {
   beam(M(), spoolPos, km({0, -.04f, -.08f}), .024f, .024f, 0xfffaf0, 1);
  }
  mat = 0;
 }

 // === SETTING: GOLDEN SUNSET WILDFLOWER WINDMILL HILL + ANTIQUE DUTCH WINDMILL ===
 M windmillHill(float sailAngle, bool millerWave, float leverPull) {
  M I; mat = 0;
  // Lush rolling emerald-and-gold wildflower hilltop meadow!
  for (int i = -12; i <= 12; i++) for (int j = -4; j <= 8; j++) {
   float hillZ = sm(2.5f, 7.5f, float(j)) * 0.42f;
   int c = pick({0x589c3c, 0x64aa42, 0x4e8e36, 0x72b448});
   box(I, {i * .78f, j * .76f, -.05f + hillZ}, {.77f, .75f, .12f}, c);
   if ((i * 7 + j * 11) % 5 == 0 && j < 4) {
    int fc = ((i + j) & 1) ? 0xffdf54 : 0xff94b4;
    box(I, {i * .78f + .18f, j * .76f - .12f, .04f + hillZ}, {.11f, .11f, .08f}, fc);
   }
  }
  // Distant rolling golden hillside silhouette & hedgerow!
  box(I, {-6.5f, 11.5f, 1.15f}, {9.5f, 3.5f, 2.4f}, 0x5c8c42);
  box(I, {6.5f, 12.2f, 1.35f}, {10.5f, 3.8f, 2.8f}, 0x52823c);

  // Charming Antique Stepped Micro-Voxel Dutch Windmill on hilltop at (0.0, 5.2, 0.30)!
  M wm = at(0.0f, 5.20f, 0.28f);
  // Warm limestone stone base (z = 0..2.15)
  box(wm, {0, 0, 1.05f}, {2.65f, 2.65f, 2.15f}, 0xa49684);
  box(wm, {0, 0, 1.05f}, {2.85f, 2.25f, 2.10f}, 0x968876);
  // Cozy arched timber door & glowing golden cottage windows!
  mat = 1;
  box(wm, {0, -1.36f, .68f}, {.68f, .12f, 1.25f}, 0x6c4226);
  box(wm, {-.75f, -1.36f, 1.45f}, {.42f, .10f, .42f}, 0xffe27a, 1);
  box(wm, {.75f, -1.36f, 1.45f}, {.42f, .10f, .42f}, 0xffe27a, 1);
  // Wooden wrap-around balcony deck + timber railings (z = 2.18)!
  box(wm, {0, -.18f, 2.18f}, {3.55f, 3.55f, .16f}, 0x7c5032);
  for (int k = -4; k <= 4; k++) box(wm, {k * .40f, -1.86f, 2.58f}, {.09f, .09f, .72f}, 0x623c22);
  box(wm, {0, -1.86f, 2.92f}, {3.55f, .12f, .10f}, 0x8a5a38);
  // Wooden brake lever beside Old Miller on balcony!
  M lev = wm * at(.15f, -1.78f, 2.55f) * ry(-0.35f + leverPull * 0.75f);
  box(lev, {0, 0, .30f}, {.08f, .08f, .65f}, 0xc8482e);

  // Tapered cream-plaster upper windmill tower + dark oak corner beams (z = 2.25..4.95)!
  mat = 0;
  box(wm, {0, 0, 3.55f}, {2.25f, 2.25f, 2.65f}, 0xf2e4cc);
  box(wm, {0, 0, 4.75f}, {1.95f, 1.95f, .55f}, 0xe8d6ba);
  mat = 1;
  for (int sx : {-1, 1}) for (int sy : {-1, 1})
   box(wm, {sx * 1.12f, sy * 1.12f, 3.55f}, {.18f, .18f, 2.65f}, 0x5c3a22);
  box(wm, {0, -1.16f, 3.55f}, {.46f, .10f, .52f}, 0xffe27a, 1); // glowing upper window!
  // Stepped terracotta shingle dome cap!
  mat = 0;
  box(wm, {0, 0, 5.25f}, {2.28f, 2.28f, .58f}, 0xc8543a);
  box(wm, {0, 0, 5.72f}, {1.62f, 1.62f, .44f}, 0xb84830);
  box(wm, {0, 0, 6.08f}, {.82f, .82f, .32f}, 0xd66244);

  // Kindly Old Miller standing warmly on the wooden balcony (facing -Y toward An & Pip!)
  oldMiller(wm * at(0.62f, -1.52f, 2.26f) * rz(-pi * .5f), millerWave, leverPull);

  // 4 GIANT ROTATING WOODEN LATTICE WINDMILL SAILS centered at hub!
  M hub = wm * at(0.0f, -1.42f, 4.42f) * ry(sailAngle);
  mat = 1;
  box(hub, {0, 0, 0}, {.38f, .52f, .38f}, 0x4c2e1a); // central axle hub!
  for (int k = 0; k < 4; k++) {
   M arm = hub * ry(k * pi * .5f);
   box(arm, {1.25f, -.08f, 0}, {2.45f, .12f, .14f}, 0x623c22); // main timber spar
   // Stepped cream canvas & wooden lattice grid on each sail!
   for (int r = 1; r <= 5; r++) {
    float rxp = 0.55f + r * 0.36f;
    box(arm, {rxp, -.10f, .24f}, {.06f, .08f, .48f}, 0x7c4e2e);
    box(arm, {rxp - .16f, -.07f, .26f}, {.28f, .04f, .42f}, 0xfff2da); // sunlit cream sail cloth!
   }
   box(arm, {1.45f, -.10f, .48f}, {1.92f, .07f, .06f}, 0x623c22); // outer lattice rim
  }
  mat = 0;
  return hub;
 }

 void scene() {
  gen.seed(5010);
  // Smooth continuous sail angle: turning gently in Acts 1-2, braking smoothly so snagged sail parks clearly at upper-right (-0.52 rad) in Acts 3-4, then turning happily again in Acts 5-6!
  const float parkAng = 5.75f; // ~ -0.53 rad (upper-right sail clear of Old Miller!)
  float sailAngle = 0.f;
  if (t < 15.0f) sailAngle = 0.35f + t * 0.31f;
  else if (t < 20.0f) sailAngle = mixf(0.35f + 15.0f * 0.31f, parkAng, sm(15.0f, 20.0f, t));
  else if (t < 29.5f) sailAngle = parkAng;
  else sailAngle = parkAng + (t - 29.5f) * 0.34f;
  float leverPull = sm(15.5f, 19.0f, t) * (1.f - sm(29.0f, 31.0f, t));
  bool millerWave = (t >= 29.5f);
  M hub = windmillHill(sailAngle, millerWave, leverPull);
  V snagSpot = hub({2.05f, -0.24f, 0.16f});

  if (t < 7.0f) {
   // === ACT 1 (0..7.0s): GOLDEN WINDMILL MEADOW — An runs joyfully flying his rainbow kite with Pip leaping beside him! ===
   float runU = sm(0.f, 7.0f, t);
   float ax = mixf(-2.15f, 0.35f, runU);
   float px = ax + 0.92f;
   V spool = kid(at(ax, 0.35f, 0.f) * rz(-0.45f), -0.06f, 0.95f, 0.55f, t * 1.45f, true);
   float leap = 0.24f * max(0.f, sinf(t * 4.5f));
   puppy(at(px, 0.15f, 0.f) * rz(-0.55f), t * 2.1f, -0.18f, 0.f, 0.72f, 0.65f, 1.3f, leap);
   V kitePos(ax + 0.85f + 0.28f * sinf(t * 2.2f), 1.95f, 2.75f + 0.22f * cosf(t * 2.6f));
   rainbowKite(kitePos, 0.14f * sinf(t * 3.f), 0.12f, spool, true);
   view(mix(V(0.15f, -3.55f, 1.55f), V(0.55f, -3.15f, 1.65f), runU),
        V(ax + 0.45f, 1.85f, 1.95f), 0.74f, 0.66f);

  } else if (t < 15.0f) {
   // === ACT 2 (7.0..15.0s): SUDDEN GUST! Kite blows straight onto the turning windmill sail & gets snagged high up! ===
   float gust = sm(7.2f, 10.6f, t);
   bool snagged = (t >= 10.6f);
   V spool = kid(at(-0.55f, 0.35f, 0.f) * rz(0.85f), -0.18f, snagged ? -0.65f : 0.15f, snagged ? 0.15f : 0.75f, -1.f, true);
   puppy(at(0.55f, 0.15f, 0.f) * rz(1.75f), -1.f, -0.35f, 0.f, snagged ? 0.45f : 0.30f, 0.25f, snagged ? 0.35f : 0.8f);
   V kPos = snagged ? snagSpot : mix(V(0.85f, 1.95f, 2.85f), snagSpot, gust);
   rainbowKite(kPos, snagged ? sailAngle : 0.45f * sinf(t * 7.f), 0.15f, spool, !snagged);
   view(mix(V(0.35f, -3.25f, 1.65f), V(0.15f, -2.55f, 2.35f), sm(7.0f, 15.0f, t)),
        mix(V(0.25f, 2.0f, 2.15f), snagSpot, sm(8.5f, 12.0f, t)), 0.74f, 0.64f);

  } else if (t < 23.0f) {
   // === ACT 3 (15.0..23.0s): KINDLY OLD MILLER BRAKES THE SAILS & 4 SWALLOWS SWOOP IN TO HELP! ===
   float u = sm(15.0f, 23.0f, t);
   kid(at(-0.65f, 0.35f, 0.f) * rz(1.05f), -0.20f, 0.35f, 0.25f, -1.f, true);
   puppy(at(0.65f, 0.15f, 0.f) * rz(1.85f), -1.f, -0.35f, 0.f, 0.55f, 0.55f, 1.0f);
   rainbowKite(snagSpot, sailAngle, 0.12f, {}, false);
   // 4 navy-and-cream swallows swooping joyfully in from left sky toward the snagged kite!
   float swIn = sm(17.5f, 22.8f, t);
   for (int k = 0; k < 4; k++) {
    V startP(-5.5f - k * .65f, 2.4f + k * .35f, 5.2f + (k % 2) * .55f);
    V endP = snagSpot + V(-0.65f + (k % 2) * 1.25f, -0.55f, 0.35f + (k / 2) * 0.55f);
    swallow(mix(startP, endP, swIn) + V(0, 0, 0.18f * sinf(t * 5.f + k)), 0.15f, k * 1.4f);
   }
   view(mix(V(0.65f, -0.55f, 3.05f), V(-0.45f, -0.85f, 3.65f), u),
        mix(V(0.55f, 3.65f, 2.95f), snagSpot, sm(18.0f, 22.5f, t)), 0.80f, 0.60f);

  } else if (t < 29.0f) {
   // === ACT 4 (23.0..29.0s): TEAMWORK RESCUE! The 4 swallows untangle the rainbow kite & glide it back to An! ===
   float freeU = sm(25.2f, 28.8f, t);
   bool freed = (t >= 25.2f);
   V spool = kid(at(-0.55f, 0.45f, 0.f) * rz(-0.75f), -0.18f, 1.0f, 0.85f, -1.f, true);
   puppy(at(0.65f, 0.25f, 0.f) * rz(-1.35f), -1.f, -0.28f, 0.f, 0.78f, 0.65f, 1.4f, freed ? 0.18f * max(0.f, sinf(t * 9.f)) : 0.f);
   V targetKite(0.15f, 2.15f, 3.35f);
   V kPos = freed ? mix(snagSpot, targetKite, freeU) + V(0, 0, sinf(freeU * pi) * 0.55f) : snagSpot + V(0.06f * sinf(t * 14.f), 0, 0);
   rainbowKite(kPos, freed ? mixf(sailAngle, 0.08f, freeU) : sailAngle, 0.12f, spool, t >= 27.6f);
   for (int k = 0; k < 4; k++) {
    float ang = t * 3.8f + k * pi * .5f;
    V sp = kPos + V(cosf(ang) * 0.78f, -0.45f + sinf(ang) * 0.28f, 0.35f + 0.25f * sinf(ang * 2.f));
    swallow(sp, ang + pi * .5f, k * 1.5f);
   }
   view(mix(V(-0.35f, -0.95f, 3.65f), V(0.15f, -2.65f, 1.85f), freeU),
        mix(snagSpot, V(0.05f, 1.85f, 2.25f), freeU), 0.76f, 0.62f);

  } else if (t < 36.0f) {
   // === ACT 5 (29.0..36.0s): SOARING FREEDOM! Cover-matched joyful run across golden hilltop with kite & 4 swallows! ===
   float u = sm(29.0f, 36.0f, t);
   float ax = mixf(-1.05f, 0.35f, u);
   float px = ax + 0.92f;
   V spool = kid(at(ax, 0.25f, 0.f) * rz(-0.78f), -0.08f, 1.0f, 0.85f, t * 1.55f, true);
   float leap = 0.28f * max(0.f, sinf(t * 5.2f));
   puppy(at(px, 0.05f, 0.f) * rz(-0.95f), t * 2.2f, -0.22f, 0.12f, 0.80f, 0.75f, 1.5f, leap);
   V kPos(ax - 0.35f + 0.24f * sinf(t * 2.8f), 1.65f, 3.75f + 0.18f * cosf(t * 3.1f));
   rainbowKite(kPos, 0.12f * sinf(t * 3.f), 0.10f, spool, true);
   for (int k = 0; k < 4; k++) {
    float ang = t * 2.6f + k * pi * .5f;
    V sp = kPos + V(cosf(ang) * 0.95f, -0.35f + sinf(ang) * 0.32f, 0.38f + 0.24f * sinf(t * 4.f + k));
    swallow(sp, ang + pi * .5f, k * 1.3f);
   }
   view(mix(V(0.15f, -2.75f, 1.48f), V(0.35f, -3.05f, 1.58f), u),
        V(ax + 0.15f, 1.65f, 2.25f), 0.72f, 0.64f);

  } else {
   // === ACT 6 (36.0..42.0s): SWEEPING GOLDEN SUNSET WINDMILL HILL PULL-BACK — Old Miller waves from balcony! ===
   float u = sm(36.0f, 42.0f, t);
   float ax = 0.35f + u * 0.30f;
   V spool = kid(at(ax, 0.25f, 0.f) * rz(-1.15f), -0.10f, 1.0f, 0.92f, -1.f, true);
   puppy(at(ax + 0.92f, 0.05f, 0.f) * rz(-1.35f), -1.f, -0.25f, 0.12f, 0.82f, 0.72f, 1.5f, 0.22f * max(0.f, sinf(t * 6.f)));
   V kPos(ax - 0.85f + 0.25f * sinf(t * 2.5f), 1.95f, 4.45f + 0.18f * cosf(t * 2.9f));
   rainbowKite(kPos, 0.10f * sinf(t * 2.8f), 0.08f, spool, true);
   for (int k = 0; k < 4; k++) {
    float ang = t * 2.4f + k * pi * .5f;
    V sp = kPos + V(cosf(ang) * 1.15f, -0.35f + sinf(ang) * 0.35f, 0.42f + 0.22f * sinf(t * 3.5f + k));
    swallow(sp, ang + pi * .5f, k * 1.4f);
   }
   view(mix(V(0.35f, -3.05f, 1.58f), V(0.15f, -5.25f, 2.35f), u),
        mix(V(0.45f, 1.85f, 2.25f), V(-0.15f, 3.65f, 3.35f), u), 0.68f, 0.72f);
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
