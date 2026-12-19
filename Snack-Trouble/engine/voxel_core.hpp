#pragma once
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <iostream>
#include <omp.h>
#include <random>
#include <string>
#include <vector>

using namespace std;

const float pi = float(M_PI), tau = pi * 2.f;
inline float sat(float a) { return max(0.f, min(1.f, a)); }
inline float sm(float a, float b, float x) {
	float y = sat((x - a) / max(1e-6f, b - a));
	return y * y * (3.f - 2.f * y);
}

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
	V unit() const { return *this * (1.f / max(.00001f, len())); }
};

inline float mix(float a, float b, float p) { return a + (b - a) * p; }
inline V mix(V a, V b, float p) { return a + (b - a) * p; }
inline V col(int h) { return V((h >> 16) & 255, (h >> 8) & 255, h & 255); }
inline V X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);

struct M {
	V p, x, y, z;
	M(V a = {}, V b = X, V c = Y, V d = Z) : p(a), x(b), y(c), z(d) {}
	V vec(V u) const { return x * u.x + y * u.y + z * u.z; }
	V operator()(V v) const { return p + vec(v); }
	M operator*(const M& b) const { return M((*this)(b.p), vec(b.x), vec(b.y), vec(b.z)); }
};

inline M at(float x, float y, float z) { return M(V(x, y, z)); }
inline M rz(float a) { return M({}, V(cosf(a), sinf(a), 0), V(-sinf(a), cosf(a), 0), Z); }
inline M ry(float a) { return M({}, V(cosf(a), 0, -sinf(a)), Y, V(sinf(a), 0, cosf(a))); }
inline M rx(float a) { return M({}, X, V(0, cosf(a), sinf(a)), V(0, -sinf(a), cosf(a))); }

struct Box {
	M m;
	V d, c;
	int flag, mat;
};

const int SH = 2048;

struct Cam {
	V p, l, r, u;
	float f;
	int w, h;
	void set(V eye, V look, float lens, int width, int height) {
		p = eye;
		l = (look - p).unit();
		r = l.cross(Z).unit();
		u = r.cross(l);
		f = width * lens;
		w = width;
		h = height;
	}
	V pr(V pos) const {
		V q = pos - p;
		return V(q.dot(r), -q.dot(u), q.dot(l));
	}
	V proj(V q) const {
		float z = 1.f / q.z;
		return V(w * .5f + q.x * f * z, h * .5f + q.y * f * z, z);
	}
	V ray(int x, int y) const {
		return l + r * ((x + .5f - w * .5f) / f) + u * ((h * .5f - y - .5f) / f);
	}
};

struct Pixel {
	float d = 0;
	int face = -1;
};

struct Face {
	V n, c;
	int flag, mat;
	V center, U, Vv;
	float du, dv;
};

inline float tile(float x, float y) {
	uint32_t h = (uint32_t)(int)floorf(x) * 0x9e3779b1u ^ (uint32_t)(int)floorf(y) * 0x85ebca77u;
	h ^= h >> 16;
	h *= 0x7feb352du;
	h ^= h >> 15;
	return float(h & 1023) / 511.5f - 1.f;
}

struct Props {
	vector<Box> boxes;
	vector<Face> faces;
	vector<Pixel> pix, ref, sh;
	vector<V> row, out;
	Cam cam, rc, sc;
	int W = 0, H = 0;
	float t = 0, focus = 3.f, ap = .6f;
	V target;
	V sun = V(-.48f, .52f, .78f).unit();
	bool useWater = false;
	float waterLevel = -10.f;
	float hazeStart = 6.5f;
	float hazeRate = .008f;
	float amberAmt = 0.f;
	mt19937 gen{916};
	int mat = 0;

	float rd(float a = 0, float b = 1) { return a + (b - a) * (gen() / 4294967296.f); }
	int pick(initializer_list<int> a) { return *(a.begin() + gen() % a.size()); }

	void box(M m, V p, V d, int c, int flag = 0, float k = 1.f) {
		boxes.push_back({m * M(p), d * .5f, col(c) * k, flag, mat});
	}

	void beam(M b, V p, V q, float w, float h, int c) {
		V a = (q - p).unit();
		V n = (fabsf(a.z) > .96f ? X : Z).cross(a).unit();
		box(b * M((p + q) * .5f, a, n, a.cross(n)), {}, V((q - p).len() + .006f, w, h), c);
	}

	void view(V c, V l, float f, float aperture = .55f, float dist = 0.f) {
		target = l;
		focus = dist > 0.f ? dist : (c - l).len();
		ap = aperture;
		cam.set(c, l, f, W, H);
		rc.set(c, l, f, max(1, W / 3), max(1, H / 3));
		sc.set(l + sun * 36.f, l, 1.f, SH, SH);
	}

	void tri(V a, V b, V c, Pixel* buf, int w, int h, int id) {
		int x0 = max(0, int(ceilf(min({a.x, b.x, c.x}) - .5f)));
		int x1 = min(w - 1, int(floorf(max({a.x, b.x, c.x}) - .5f)));
		int y0 = max(0, int(ceilf(min({a.y, b.y, c.y}) - .5f)));
		int y1 = min(h - 1, int(floorf(max({a.y, b.y, c.y}) - .5f)));
		if (x0 > x1 || y0 > y1) return;
		V e = b - a, g = c - a;
		float k = e.x * g.y - e.y * g.x;
		if (fabsf(k) < 1e-7f) return;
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
		Cam& a = pass == 0 ? cam : pass == 1 ? rc : sc;
		Pixel* buf = pass == 0 ? pix.data() : pass == 1 ? ref.data() : sh.data();
		for (const Box& b : boxes) {
			V p = b.m.p, d = b.d;
			float rad = d.x + d.y + d.z;
			if (pass == 1 && (!useWater || p.z + rad < waterLevel || b.flag == 3)) continue;
			if (pass == 2 && (b.flag > 0)) continue;
			V cv = a.pr(pass == 1 ? V(p.x, p.y, 2.f * waterLevel - p.z) : p);
			if (pass < 2 && (cv.z + rad < .02f || fabsf(cv.x) > a.w * .5f / a.f * (cv.z + rad) + rad || fabsf(cv.y) > a.h * .5f / a.f * (cv.z + rad) + rad)) continue;
			if (pass == 2 && (fabsf(cv.x) > 7.5f + rad || fabsf(cv.y) > 7.5f + rad)) continue;
			V eye = (pass == 2 ? sun : (pass == 1 ? V(a.p.x, a.p.y, 2.f * waterLevel - a.p.z) : a.p)) - p;
			V axes[3] = {b.m.x, b.m.y, b.m.z};
			V size[3] = {b.m.x * d.x, b.m.y * d.y, b.m.z * d.z};
			for (int i = 0; i < 3; i++) {
				float dp = eye.dot(axes[i]);
				if (pass != 2 && fabsf(dp) < (&d.x)[i]) continue;
				float dir = dp < 0 ? -1.f : 1.f;
				V norm = axes[i] * dir;
				V mid = p + size[i] * dir, u = size[(i + 1) % 3], v = size[(i + 2) % 3];
				V quad[4] = {mid - u - v, mid + u - v, mid + u + v, mid - u + v}, q[8];
				int m = 0;
				for (V& pt : quad) {
					if (pass == 1) pt.z = 2.f * waterLevel - pt.z;
					pt = a.pr(pt);
				}
				for (int j = 0; j < 4; j++) {
					V A = quad[j], B = quad[(j + 1) % 4];
					if (pass == 2) {
						q[m++] = V(SH * .5f + A.x * (SH / 14.f), SH * .5f + A.y * (SH / 14.f), 60.f - A.z);
						continue;
					}
					if (A.z >= .025f) q[m++] = a.proj(A);
					if ((A.z >= .025f) != (B.z >= .025f)) q[m++] = a.proj(mix(A, B, (.025f - A.z) / (B.z - A.z)));
				}
				if (m < 3) continue;
				int id = int(faces.size());
				if (pass != 2) faces.push_back({norm, b.c, b.flag, b.mat, mid, axes[(i + 1) % 3], axes[(i + 2) % 3], (&d.x)[(i + 1) % 3], (&d.x)[(i + 2) % 3]});
				for (int j = 2; j < m; j++) tri(q[0], q[j - 1], q[j], buf, a.w, a.h, id);
			}
		}
	}

	float shadow(V p, float cosA = 1.f) const {
		V f = sc.pr(p);
		float x = SH * .5f + f.x * (SH / 14.f), y = SH * .5f + f.y * (SH / 14.f);
		int i = int(x), j = int(y);
		if (i < 2 || i >= SH - 2 || j < 2 || j >= SH - 2) return 1.f;
		float d = 60.f - f.z + .0158f / max(.13f, cosA);
		const Pixel* s = &sh[j * SH + i];
		float v = 0;
		for (int k = -1; k <= 1; k++)
			for (int l = -1; l <= 1; l++) v += s[k * SH + l].d <= d;
		return .111111f * v;
	}

	V sky(V r) const {
		float glow = sat((r.dot(sun) - .5f) * 2.f);
		V skycolor = mix({224, 240, 255}, {58, 168, 236}, sm(-.06f, .44f, r.z)) + V(95, 82, 48) * (glow * glow * glow * glow);
		if (r.z > .055f && r.z < .55f) {
			float v = 1.f / r.z;
			float u = (cam.p.x * .023f + r.x * v - .007f * t), w = (cam.p.y * .023f + r.y * v);
			float cloud = .71f * tile(u * .72f, w * 1.3f) + .28f * tile(u * 2.88f, w * 5.2f) + .16f * tile(u * 5.76f, w * 10.4f);
			skycolor = mix(skycolor, {254, 249, 238}, sm(.43f, .84f, cloud) * .62f * sm(.055f, .19f, r.z) * sm(.55f, .36f, r.z));
		}
		return skycolor;
	}

	V lit(const Face& f, V p, V r, float z, float ao = 1.f) const {
		float a = f.n.dot(sun);
		float b = a > 0 ? a * shadow(p, a) : 0;
		float top = f.n.z, side = f.n.x;
		V amb = V(.84f, .87f, .96f) + V(.11f, .12f, .12f) * top + V(.06f, .05f, .035f) * side;
		V c = f.c * (amb * ao + V(.52f, .41f, .24f) * b);
		if (f.flag == 1) {
			float elev = sat(.5f + (p.z - f.center.z) / (.01f + 2.f * (f.du * fabsf(f.U.z) + f.dv * fabsf(f.Vv.z))));
			c = f.c * V(1.19f, 1.17f + (1.f - elev) * .14f, 1.24f + (1.f - elev) * .48f);
		}
		if (f.flag == 2) c = f.c;
		if (f.flag == 0 || f.flag == 4) {
			float fres = 1.f - sat(fabsf(f.n.dot(r)));
			float edge = fres * fres * fres;
			V d = p - f.center;
			float u = d.dot(f.U), v = d.dot(f.Vv);
			float du = f.du - fabsf(u), dv = f.dv - fabsf(v);
			float fw = z / cam.f;
			float bev = min(f.mat == 0 ? .008f : .004f, .23f * min(f.du, f.dv));
			float el = 1.f - sm(bev * .16f, bev + fw * .7f, min(du, dv));
			V en = (du < dv ? f.U * (u > 0 ? 1.f : -1.f) : f.Vv * (v > 0 ? 1.f : -1.f));
			float light = en.dot(V(-.57f, -.43f, .87f));
			float amount = el * sat(bev / max(1e-5f, fw));
			float gx = (u + f.du), gy = (v + f.dv);
			float amp = 0;
			if (f.mat == 0) {
				float rep = (f.c.y > f.c.x * 1.05f) ? 11.f : 18.f;
				amp = .045f * tile(gx * rep, gy * rep) + .022f * tile(gx * rep * .5f, gy * rep * .5f);
			} else if (f.mat == 1) {
				amp = .062f * tile(gx * 62.f, gy * 7.f) + .024f * tile(gx * 84.f, gy * 20.f);
			} else if (f.mat == 2) {
				amp = .018f * tile(gx * 69.f, gy * 69.f) + .012f * tile(gx * 32.f, gy * 32.f);
			} else if (f.mat == 3) {
				amp = .068f * tile(gx * 58.f, gy * 23.f);
			} else if (f.mat == 4) {
				amp = .024f * tile(gx * 55.f, gy * 55.f) + .016f * tile(gx * 27.f, gy * 27.f);
			} else if (f.mat == 5) {
				amp = .078f * tile(gx * 7.8f, gy * 7.8f) + .040f * tile(gx * 17.f, gy * 17.f);
			}
			float up = sat(.5f + .5f * (u * f.U.z / (f.du + .00001f) + v * f.Vv.z / (f.dv + .00001f)));
			c = c * (1.f + amp * (1.f - sm(.009f, .034f, fw)) + .095f * (up - .5f) + amount * (.072f * light - .025f));
			c = c + V(30, 28, 25) * (edge * (.25f + b) + amount * (.33f + max(0.f, light) * .85f));
			if (f.mat == 2 || f.mat == 4) {
				float rim = sat(.21f + f.n.dot(V(.21f, -.43f, .85f)));
				c = c + V(11, 8, 5) * (rim * (.3f + .7f * up));
			}
			if (f.mat == 6) {
				float shine = sat(f.n.dot((V(-.24f, -.5f, .82f) - r).unit()));
				shine *= shine; shine *= shine; shine *= shine; shine *= shine;
				c = c + V(48, 48, 50) * (shine + edge * .89f + .29f * amount);
			}
		}
		float haze = 1.f - expf(-max(0.f, z - hazeStart) * hazeRate);
		float far = sm(4.5f, 12.f, z);
		return mix(c * V(1.f - .06f * far, 1.f - .06f * far, 1.f - .03f * far), V(215, 224, 232), haze);
	}

	float aoAt(int x, int y, V r, V n, float z) const {
		int base = y * W + x;
		float ao = 0;
		float rad = min(W * .055f, cam.f * .085f / z);
		for (int i = 0; i < 12; i++) {
			static const float ax[] = {1, 0, -1, 0, .7f, -.7f, -.7f, .7f, 1, 0, -1, 0};
			static const float ay[] = {0, 1, 0, -1, .7f, .7f, -.7f, -.7f, 0, 1, 0, -1};
			float rs = i < 4 ? max(1.f, rad * .12f) : i < 8 ? rad * .42f : rad;
			int dx = int(roundf(rs * ax[i])), dy = int(roundf(rs * ay[i]));
			if (x + dx < 0 || x + dx >= W || y + dy < 0 || y + dy >= H) continue;
			float dd = pix[base + dy * W + dx].d;
			if (!dd) continue;
			float oz = 1.f / dd;
			if (fabsf(oz - z) > .21f) continue;
			V delta = r * (oz - z) + (cam.r * dx - cam.u * dy) * (oz / cam.f);
			float dist = delta.len();
			if (dist < .0003f) continue;
			ao += max(0.f, n.dot(delta) / dist - .09f) * sat(1.f - dist / .21f);
		}
		return 1.f - min(.40f, ao * .095f);
	}

	V water(V p, int x, int y, V r, float z) const {
		float A = sinf(p.x * 10 + p.y * 19 - 2 * t) + .42f * sinf(p.x * 25 - p.y * 37 - 4 * t) + .32f * sinf(p.y * 75 + 4 * t);
		int u = clamp((int)(x / 3 + A * 1.35f), 0, rc.w - 1), v = clamp((int)(y / 3 + A * 2.2f), 0, rc.h - 1);
		auto a = ref[v * rc.w + u];
		V k = rc.ray(u, v);
		V reflect = sky(V(r.x, r.y, -r.z));
		if (a.d > 0) {
			V o = rc.p + k * (1.f / a.d);
			if (o.z <= waterLevel + .005f)
				reflect = lit(faces[a.face], V(o.x, o.y, 2.f * waterLevel - o.z), V(k.x, k.y, -k.z).unit(), 1.f / a.d);
		}
		float glint = powf(sat(.62f * A), 9);
		float streak = sm(.7f, .96f, tile((p.x - t * .47f) * 9.f, p.y * 54.f)) * sm(.18f, 1.f, A);
		glint += .36f * streak;
		float s = shadow(p);
		V lake = mix(V(10, 118, 147), V(40, 194, 174), sat(p.y + 1.15f)) * (.78f + .22f * s);
		return mix(lake, reflect, .23f + .57f * powf(1.f - sat(-r.z), 3)) + V(93, 109, 107) * (glint * s) + V(5, 6, 7) * A;
	}

	void render(int w, int h, float time) {
		W = w;
		H = h;
		t = time;
		pix.assign(W * H, Pixel{});
		ref.assign(max(1, W / 3) * max(1, H / 3), Pixel{});
		sh.assign(SH * SH, Pixel{});
		faces.clear();
		boxes.clear();
		faces.reserve(120000);
		boxes.reserve(30000);
		scene();
		if (useWater) draw(1);
		draw(2);
		draw(0);
		row.resize(W * H);
		out.resize(W * H);
		for (int y = 0; y < H; y++) {
			for (int x = 0; x < W; x++) {
				int i = y * W + x;
				V r = cam.ray(x, y);
				auto px = pix[i];
				float z = px.d ? 1.f / px.d : 150.f;
				V p = cam.p + r * z;
				if (useWater && r.z < 0 && p.z < waterLevel && cam.p.z > waterLevel) {
					z = (waterLevel - cam.p.z) / r.z;
					p = cam.p + r * z;
					row[i] = water(p, x, y, r.unit(), z);
					pix[i].d = 1.f / z;
				} else if (px.face < 0) {
					row[i] = sky(r.unit());
				} else {
					auto f = faces[px.face];
					row[i] = lit(f, p, r.unit(), z, aoAt(x, y, r, f.n, z));
				}
			}
		}
		for (int y = 0; y < H; y++) {
			for (int x = 0; x < W; x++) {
				int i = y * W + x;
				V c = row[i];
				float d = pix[i].d;
				float a = sat((fabsf(1.f - focus * d) - .32f) * 1.05f) * ap * W * .0016f;
				if (a > .90f) {
					V sum = c;
					float weight = 1.f;
					for (int j = 0; j < 12; j++) {
						static const auto disk = []() {
							array<V, 12> m;
							for (int k = 0; k < 12; k++) m[k] = V(cosf(k * 2.4f), sinf(k * 2.4f)) * sqrtf((k + .5f) / 12.f);
							return m;
						}();
						int l = clamp(int(x + disk[j].x * a + .5f), 0, W - 1);
						int b = clamp(int(y + disk[j].y * a + .5f), 0, H - 1);
						int idx = b * W + l;
						if (d < 1.f / focus && pix[idx].d > d + .16f / focus) continue;
						sum = sum + row[idx];
						weight += 1.f;
					}
					c = sum * (1.f / weight);
				}
				float U = (x - W * .5f) / W, v = (y - H * .5f) / H;
				c = c * (1.f - .16f * (U * U + v * v));
				if (amberAmt > .001f) {
					float amber = amberAmt * (.073f + .31f * sat(.86f - v * 1.83f - U * U * 3.f));
					c = c * V(1.f + amber * .323f, 1.f + amber * .055f, 1.f - amber * .22f) + V(32, 7, 0) * amber;
				}
				for (int l = 0; l < 3; l++) {
					float& q = (&c.x)[l];
					if (q > 225.f) q = 225.f + (q - 225.f) * 31.f / (31.f + q - 225.f);
				}
				out[i] = c;
			}
		}
	}

	void scene();
};

inline int run_voxel_cli(int argc, char** argv) {
#ifdef _WIN32
	_setmode(_fileno(stdout), _O_BINARY);
#endif
	if (argc < 3 || (argv[2][0] == 'a' && argc < 5)) return 2;
	int w = atoi(argv[1]), h = w * 16 / 9;
	vector<float> times;
	if (argv[2][0] == 'a') {
		for (int i = atoi(argv[3]); i < atoi(argv[4]); i++) times.push_back(i / 24.f);
	} else {
		for (int j = 2; j < argc; j++) times.push_back(float(atof(argv[j])));
	}
	double start = omp_get_wtime();
	#pragma omp parallel for schedule(dynamic, 1) ordered
	for (int i = 0; i < (int)times.size(); i++) {
		Props sc;
		sc.render(w, h, times[i]);
		vector<unsigned char> b(w * h * 3);
		for (int k = 0; k < w * h; k++) {
			V v = sc.out[k];
			for (int l = 0; l < 3; l++) {
				float a = (&v.x)[l];
				b[3 * k + l] = (unsigned char)clamp(int(a + .5f), 0, 255);
			}
		}
		#pragma omp ordered
		{
			fwrite(b.data(), 1, b.size(), stdout);
			if (i % 48 == 0) cerr << i << " " << (omp_get_wtime() - start) << "s\n";
		}
	}
	cerr << (omp_get_wtime() - start) << " sec\n";
	return 0;
}
