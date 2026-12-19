#pragma once
#include "voxel_core.hpp"

// ==============================================================================
// EPISODE #2 PROPS: The Magnet Cookie Jar
// ==============================================================================

inline void cookie_prop(Props& s, M m, float scale = 1.f) {
	int prev = s.mat;
	s.mat = 1;
	float sc = scale;
	s.box(m, {0, 0, .016f * sc}, {.12f * sc, .12f * sc, .032f * sc}, 0xd6964e);
	s.box(m, {0, 0, .022f * sc}, {.10f * sc, .10f * sc, .026f * sc}, 0xe5a95e);
	s.mat = 0;
	for (auto p : {V(.028f, .022f, .034f), V(-.026f, -.018f, .034f), V(.012f, -.032f, .034f), V(-.018f, .030f, .034f)}) {
		s.box(m, p * sc, {.024f * sc, .024f * sc, .012f * sc}, 0x3b1f13);
	}
	s.mat = prev;
}

inline void cookie_tin_prop(Props& s, M m, bool hasCookies = true) {
	int prev = s.mat;
	s.mat = 6; // gleaming silver-blue steel tin
	s.box(m, {0, 0, .095f}, {.29f, .29f, .19f}, 0xa3c2d8);
	s.box(m, {0, 0, .185f}, {.31f, .31f, .028f}, 0xc7dfef);
	s.box(m, {0, -.148f, .095f}, {.20f, .015f, .085f}, 0xe8f3fa);
	if (hasCookies) {
		for (int i = 0; i < 4; i++) {
			cookie_prop(s, m * at((i % 2 - .5f) * .09f, (i / 2 - .5f) * .08f, .198f + (i % 2) * .018f) * rz(i * .5f), .88f);
		}
	}
	s.mat = prev;
}

inline void cookie_cage_prop(Props& s, M m, bool locked = true) {
	int prev = s.mat;
	s.mat = 6;
	// Base frame & top plate (z_bottom = 0, height = 0.44)
	s.box(m, {0, 0, .012f}, {.48f, .48f, .024f}, 0x3d4652);
	s.box(m, {0, 0, .435f}, {.50f, .50f, .032f}, 0x3d4652);
	// 4 sturdy steel corner pillars
	for (float sx : {-.22f, .22f}) {
		for (float sy : {-.22f, .22f}) {
			s.box(m, {sx, sy, .22f}, {.042f, .042f, .42f}, 0x525d6b);
		}
	}
	// Back & side bars
	for (float o : {-.11f, 0.f, .11f}) {
		s.box(m, {o, .22f, .22f}, {.024f, .024f, .41f}, 0x626f80);
		s.box(m, {-.22f, o, .22f}, {.024f, .024f, .41f}, 0x626f80);
		s.box(m, {.22f, o, .22f}, {.024f, .024f, .41f}, 0x626f80);
	}
	// Front side bars (wide central gap so tin slides cleanly through toward -Y)
	for (float sx : {-.18f, .18f}) {
		s.box(m, {sx, -.22f, .22f}, {.024f, .024f, .41f}, 0x626f80);
	}
	s.box(m, {0, -.22f, .385f}, {.46f, .028f, .028f}, 0x525d6b);
	if (locked) {
		// Bright yellow voxel padlock on top-front crossbar
		s.mat = 0;
		s.box(m, {0, -.245f, .385f}, {.064f, .024f, .064f}, 0xcfd7e0);
		s.box(m, {0, -.248f, .335f}, {.092f, .036f, .088f}, 0xffc820);
		s.box(m, {0, -.268f, .335f}, {.020f, .012f, .036f}, 0x262930);
	}
	s.mat = prev;
}

inline void magnet_prop(Props& s, M m, bool active = false, float overload = 0.f) {
	int prev = s.mat;
	float jig = overload > .05f ? sinf(s.t * 48.f) * .014f * overload : 0.f;
	M mm = m * at(jig, 0, jig * .6f);
	s.mat = 0;
	int cRed = active ? 0xff2b2b : 0xd92525;
	// Red U-body arms pointing along +X of mm (hand grips around back arch at -X)
	s.box(mm, {-.08f, 0, 0}, {.075f, .28f, .075f}, cRed);
	s.box(mm, {.04f, -.105f, 0}, {.22f, .075f, .075f}, cRed);
	s.box(mm, {.04f, .105f, 0}, {.22f, .075f, .075f}, cRed);
	// Silver magnetic tips
	s.mat = 6;
	s.box(mm, {.185f, -.105f, 0}, {.09f, .082f, .082f}, active ? 0xe5f4ff : 0xcbd5df, active ? 1 : 0);
	s.box(mm, {.185f, .105f, 0}, {.09f, .082f, .082f}, active ? 0xe5f4ff : 0xcbd5df, active ? 1 : 0);
	// Grip handle + glowing red/cyan toggle switch
	s.box(mm, {-.14f, 0, -.02f}, {.055f, .10f, .055f}, 0x2e343d);
	s.mat = 0;
	s.box(mm, {-.075f, 0, .052f}, {.05f, .05f, .032f}, active ? 0x2ce8ff : 0xff4242, 2);
	if (active) {
		for (int i = 0; i < 3; i++) {
			float ph = fmodf(s.t * 4.2f + i * .33f, 1.f);
			s.box(mm, {.25f + ph * .09f, 0, 0}, {.022f, .24f * (1.f - ph * .4f), .022f}, 0x4deeff, 2);
		}
	}
	s.mat = prev;
}

inline void magnetic_waves(Props& s, V from, V to, float t, float intensity) {
	if (intensity < .05f) return;
	int prev = s.mat;
	s.mat = 0;
	V dir = (to - from).unit();
	V side = dir.cross(Z).len() > .05f ? dir.cross(Z).unit() : X;
	V up = side.cross(dir);
	for (int k = 0; k < 5; k++) {
		float u = fmodf(t * 2.4f + k * .20f, 1.f);
		V p = mix(to, from, u);
		float r = .11f + .06f * sinf(u * pi);
		M ringM(p, dir, side, up);
		int c = (k % 2 == 0) ? 0x3ef0ff : 0x9cf7ff;
		s.box(ringM, {0, 0, r}, {.018f, r * 1.4f, .020f}, c, 2);
		s.box(ringM, {0, 0, -r}, {.018f, r * 1.4f, .020f}, c, 2);
		s.box(ringM, {0, r, 0}, {.018f, .020f, r * 1.4f}, c, 2);
		s.box(ringM, {0, -r, 0}, {.018f, .020f, r * 1.4f}, c, 2);
	}
	s.mat = prev;
}

inline void frying_pan_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 6;
	s.box(m, {0, 0, .026f}, {.34f, .34f, .052f}, 0x373e47);
	s.box(m, {0, 0, .018f}, {.28f, .28f, .038f}, 0x242930);
	s.box(m, {-.26f, 0, .042f}, {.24f, .048f, .028f}, 0xc7ced6);
	s.mat = 0;
	s.box(m, {-.33f, 0, .044f}, {.12f, .054f, .034f}, 0x22252b);
	s.mat = prev;
}

inline void kettle_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 6;
	s.box(m, {0, 0, .095f}, {.23f, .23f, .19f}, 0xc6d0da);
	s.box(m, {0, 0, .205f}, {.13f, .13f, .035f}, 0x9aa6b2);
	s.box(m, {.135f, 0, .13f}, {.08f, .048f, .048f}, 0xb5c0cb);
	s.mat = 0;
	s.box(m, {-.14f, 0, .12f}, {.06f, .038f, .13f}, 0x23272e);
	s.mat = prev;
}

inline void flour_can_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 6;
	s.box(m, {0, 0, .165f}, {.26f, .26f, .33f}, 0xb5c4d2);
	s.box(m, {0, 0, .34f}, {.28f, .28f, .038f}, 0xdbe5ef);
	s.mat = 0;
	s.box(m, {0, 0, .17f}, {.266f, .266f, .13f}, 0xf7f5ee);
	s.box(m, {0, -.138f, .17f}, {.14f, .012f, .06f}, 0x3b6fa0);
	s.mat = prev;
}

inline void silver_spoon_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 6;
	s.box(m, {0, 0, 0}, {.22f, .030f, .014f}, 0xdce4ec);
	s.box(m, {.135f, 0, -.004f}, {.085f, .062f, .020f}, 0xeef5fc);
	s.mat = prev;
}

inline void flour_burst(Props& s, V origin, float dt) {
	if (dt < 0.f || dt > 2.2f) return;
	int prev = s.mat;
	s.mat = 0;
	for (int k = 0; k < 120; k++) {
		float ang = k * 2.39996f;
		float spd = .60f + .26f * (k % 8);
		float vz = 2.0f + .44f * (k % 6);
		float x = origin.x + cosf(ang) * spd * dt;
		float y = origin.y + sinf(ang) * spd * dt - .18f * dt;
		float z = origin.z + vz * dt - 3.6f * dt * dt;
		if (z < .05f) continue;
		float sz = .075f + .032f * (k % 3);
		int c = (k % 4 == 0) ? 0xeaf0f6 : (k % 3 == 0) ? 0xf8f9fb : 0xffffff;
		s.box(at(x, y, z) * ry(dt * 3.f + k) * rz(dt * 2.4f + k), {}, {sz, sz, sz * .85f}, c);
	}
	s.mat = prev;
}

// ==============================================================================
// EPISODE #3 PROPS: The Spring Pizza Box
// ==============================================================================

inline void pizza_slice_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 1;
	// Golden crust at back (-Y), cheesy triangle toward +Y
	s.box(m, {0, -.11f, .022f}, {.24f, .055f, .044f}, 0xcf8236);
	s.box(m, {0, -.05f, .016f}, {.21f, .08f, .028f}, 0xffcf40);
	s.box(m, {0, .02f, .016f}, {.15f, .08f, .028f}, 0xffcf40);
	s.box(m, {0, .085f, .016f}, {.08f, .07f, .028f}, 0xffd754);
	s.mat = 0;
	for (auto p : {V(-.036f, -.045f, .033f), V(.042f, -.025f, .033f), V(0.f, .048f, .033f)}) {
		s.box(m, p, {.044f, .044f, .010f}, 0xd9252b);
	}
	s.mat = prev;
}

inline void pizza_box_prop(Props& s, M m, float lidOpen = 0.f) {
	int prev = s.mat;
	s.mat = 1;
	// Cardboard bottom tray (bottom z = 0, top tray z = 0.068)
	s.box(m, {0, 0, .032f}, {.48f, .48f, .064f}, 0xd9b382);
	s.box(m, {0, 0, .064f}, {.44f, .44f, .012f}, 0xf7ecd7);
	// Hinged cardboard lid rotating around back edge (+Y = +0.24, z = 0.068)
	M hinge = m * at(0, .24f, .068f) * rx(-max(0.f, min(1.8f, lidOpen)) * 1.65f);
	s.box(hinge, {0, -.24f, .012f}, {.49f, .49f, .024f}, 0xe3be8c);
	s.mat = 0;
	s.box(hinge, {0, -.24f, .026f}, {.34f, .10f, .008f}, 0xd92f2b);
	s.box(hinge, {0, -.24f, .026f}, {.10f, .34f, .008f}, 0xd92f2b);
	s.mat = prev;
}

inline void spring_prop(Props& s, M m, float extend = 0.f) {
	int prev = s.mat;
	float h = .075f + sat(extend) * 1.08f;
	s.mat = 0;
	s.box(m, {0, 0, .010f}, {.22f, .22f, .020f}, 0x626b75);
	for (int i = 0; i < 6; i++) {
		float z = .024f + (i / 5.f) * h;
		float wob = extend > .05f ? .025f * sinf(s.t * 32.f + i) : 0.f;
		s.box(m, {wob, wob * .6f, z}, {.17f, .17f, .026f}, (i % 2) ? 0xffd21a : 0xe0aa12);
	}
	s.mat = 6;
	s.box(m, {0, 0, h + .032f}, {.24f, .24f, .024f}, 0xc7d0d9);
	s.mat = prev;
}

inline void spatula_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 1;
	// Wooden handle near origin, extending along +X
	s.box(m, {.10f, 0, 0}, {.24f, .036f, .028f}, 0x9c6135);
	s.mat = 6;
	s.box(m, {.38f, 0, 0}, {.34f, .022f, .016f}, 0xc5ced8);
	s.box(m, {.60f, 0, 0}, {.15f, .11f, .014f}, 0xdce4ec);
	s.mat = prev;
}

inline void sauce_pie_prop(Props& s, M m, float stretch = 0.f) {
	int prev = s.mat;
	s.mat = 0;
	float sag = max(0.f, stretch);
	s.box(m, {0, 0, 0}, {.36f, .36f, .075f}, 0xe02624);
	s.box(m, {0, 0, -.016f}, {.29f, .29f, .055f}, 0xffcf33);
	s.box(m, {-.08f, -.07f, -.032f - sag * .08f}, {.06f, .06f, .055f + sag * .16f}, 0xe02624);
	s.box(m, {.07f, -.05f, -.032f - sag * .12f}, {.055f, .055f, .055f + sag * .22f}, 0xffcf33);
	s.box(m, {0, -.02f, -.042f}, {.075f, .075f, .016f}, 0xb5181c);
	s.mat = prev;
}

inline void sauce_burst(Props& s, V origin, float dt) {
	if (dt < 0.f || dt > 1.8f) return;
	int prev = s.mat;
	s.mat = 0;
	for (int k = 0; k < 95; k++) {
		float ang = k * 2.39996f;
		float spd = .65f + .26f * (k % 7);
		float vz = 1.6f + .40f * (k % 5);
		float x = origin.x + cosf(ang) * spd * dt;
		float y = origin.y + sinf(ang) * spd * dt - .20f * dt;
		float z = origin.z + vz * dt - 4.9f * dt * dt;
		if (z < .05f) continue;
		float sz = .058f + .022f * (k % 3);
		int c = (k % 3 == 0) ? 0xffcf33 : (k % 5 == 0) ? 0xb5181c : 0xe32624;
		s.box(at(x, y, z) * ry(dt * 4.f + k), {}, {sz, sz, sz * .85f}, c);
	}
	s.mat = prev;
}

// ==============================================================================
// EPISODE #4 PROPS: The Popcorn Volcano
// ==============================================================================

inline void popcorn_kernel_prop(Props& s, M m, float sc = 1.f) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {0, 0, 0}, {.072f * sc, .072f * sc, .068f * sc}, 0xfff8db);
	s.box(m, {.024f * sc, .020f * sc, .022f * sc}, {.046f * sc, .046f * sc, .046f * sc}, 0xffe26a);
	s.mat = prev;
}

inline void popcorn_bucket_prop(Props& s, M m, float fill = 1.f) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {0, 0, .13f}, {.26f, .26f, .26f}, 0xe62e2d);
	s.box(m, {-.07f, 0, .13f}, {.05f, .268f, .262f}, 0xffffff);
	s.box(m, {.07f, 0, .13f}, {.05f, .268f, .262f}, 0xffffff);
	s.box(m, {0, 0, .25f}, {.28f, .28f, .025f}, 0xffd21a);
	if (fill > .1f) {
		for (int i = 0; i < 6; i++) {
			float a = i * tau / 6.f;
			popcorn_kernel_prop(s, m * at(cosf(a) * .065f, sinf(a) * .065f, .26f + (i % 2) * .025f), 1.15f);
		}
		popcorn_kernel_prop(s, m * at(0, 0, .295f), 1.3f);
	}
	s.mat = prev;
}

inline void popcorn_maker_prop(Props& s, M m, float dialLevel = 0.f, float flash = 0.f, float lidPop = 0.f, bool dialBroken = false) {
	int prev = s.mat;
	s.mat = 0;
	int cRed = flash > .5f ? 0xff453a : 0xd92626;
	int gFlag = flash > .5f ? 2 : 0;
	// Red base pedestal + dial panel (z = 0..0.16)
	s.box(m, {0, 0, .08f}, {.42f, .40f, .16f}, cRed, gFlag);
	s.box(m, {0, -.205f, .08f}, {.34f, .016f, .10f}, 0x262c36);
	// Power / heat bar gauge
	int barCol = dialLevel > .7f ? (flash > .5f ? 0xffef4a : 0xff3b30) : 0x35d461;
	s.box(m, {-.07f, -.216f, .08f}, {.14f * max(.2f, dialLevel), .016f, .04f}, barCol, 2);
	if (!dialBroken) {
		// Rotatable crimson turbo dial knob on front-right
		M kn = m * at(.09f, -.218f, .08f) * ry(dialLevel * 2.2f);
		s.box(kn, {0, 0, 0}, {.062f, .034f, .062f}, 0xffd21a);
		s.box(kn, {0, -.016f, .02f}, {.018f, .014f, .032f}, 0xd92626);
	}
	// Glass-tinted popping chamber + golden corner pillars (z = 0.16..0.52)
	s.mat = 6;
	s.box(m, {0, 0, .34f}, {.35f, .33f, .34f}, 0xdff2ff);
	s.mat = 0;
	for (float sx : {-.18f, .18f}) {
		for (float sy : {-.17f, .17f}) {
			s.box(m, {sx, sy, .34f}, {.046f, .046f, .36f}, 0xffc627);
		}
	}
	// Internal popcorn mound inside chamber
	s.box(m, {0, 0, .24f + .08f * sat(dialLevel)}, {.29f, .27f, .14f + .16f * sat(dialLevel)}, 0xfff3c4);
	// Hinged top red dome lid (swings all the way back when lidPop > 1 so faces aren't blocked)
	M lid = m * at(0, .18f, .52f) * rx(-max(0.f, min(2.4f, lidPop)) * 1.15f);
	s.box(lid, {0, -.18f, .05f}, {.44f, .42f, .10f}, cRed, gFlag);
	s.box(lid, {0, -.18f, .115f}, {.30f, .28f, .045f}, 0xffd21a);
	s.mat = prev;
}

inline void popcorn_pile_prop(Props& s, V center, float grow) {
	float k = sat(grow);
	if (k < .05f) return;
	int prev = s.mat;
	s.mat = 0;
	float h = .24f * k;
	s.box(M(center), {0, 0, h * .5f}, {1.65f * k, 1.15f * k, h}, 0xfff2bf);
	s.box(M(center), {-.25f, .18f, h * .75f}, {.95f * k, .82f * k, h * .75f}, 0xfff8de);
	s.box(M(center), {.20f, -.10f, h * .68f}, {.85f * k, .74f * k, h * .68f}, 0xffe47a);
	s.mat = prev;
}

inline void popcorn_burst(Props& s, V origin, float dt) {
	if (dt < 0.f || dt > 2.4f) return;
	int prev = s.mat;
	s.mat = 0;
	for (int k = 0; k < 130; k++) {
		float ang = k * 2.39996f;
		float spd = .50f + .24f * (k % 8);
		float vz = 2.7f + .52f * (k % 6);
		float x = origin.x + cosf(ang) * spd * dt;
		float y = origin.y + sinf(ang) * spd * dt - .15f * dt;
		float z = origin.z + vz * dt - 4.4f * dt * dt;
		if (z < .05f) continue;
		float sz = .062f + .026f * (k % 3);
		int c = (k % 3 == 0) ? 0xffe166 : (k % 5 == 0) ? 0xfffdf2 : 0xfff4c8;
		s.box(at(x, y, z) * ry(dt * 5.f + k) * rz(dt * 3.5f + k), {}, {sz, sz, sz * .85f}, c);
	}
	s.mat = prev;
}

inline void soda_cup_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {0, 0, .105f}, {.13f, .13f, .21f}, 0x24b4d8);
	s.box(m, {0, 0, .215f}, {.146f, .146f, .026f}, 0xffffff);
	s.box(m, {.02f, 0, .28f}, {.018f, .018f, .12f}, 0xe62e2d);
	s.mat = prev;
}

// ==============================================================================
// EPISODE #5 PROPS: The Drone Burger Heist
// ==============================================================================

inline void burger_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 4;
	s.box(m, {0, 0, .012f}, {.38f, .38f, .024f}, 0xffffff);
	s.mat = 1;
	s.box(m, {0, 0, .048f}, {.25f, .25f, .048f}, 0xdc9344); // bottom bun
	s.mat = 0;
	s.box(m, {0, 0, .086f}, {.26f, .26f, .036f}, 0x5c2e1c); // patty 1
	s.box(m, {0, 0, .112f}, {.275f, .275f, .020f}, 0xffcc29); // cheddar 1
	s.box(m, {0, 0, .136f}, {.28f, .28f, .022f}, 0x54b848); // crisp lettuce
	s.box(m, {0, 0, .164f}, {.26f, .26f, .036f}, 0x5c2e1c); // patty 2
	s.box(m, {0, 0, .190f}, {.275f, .275f, .020f}, 0xffcc29); // cheddar 2
	s.box(m, {0, 0, .210f}, {.24f, .24f, .022f}, 0xe62e2d); // tomato
	s.mat = 1;
	s.box(m, {0, 0, .245f}, {.26f, .26f, .052f}, 0xe69f4c); // sesame top bun
	s.mat = 0;
	for (auto sp : {V(-.05f, -.04f, .274f), V(.05f, -.03f, .274f), V(0.f, .05f, .274f)}) {
		s.box(m, sp, {.024f, .024f, .010f}, 0xfff3d4);
	}
	s.mat = prev;
}

inline void drone_prop(Props& s, M m, float rotorPhase = 0.f, bool sparking = false, float clawDrop = 0.f) {
	int prev = s.mat;
	s.mat = 0;
	// Compact yellow-black quadcopter hub
	s.box(m, {0, 0, 0}, {.22f, .18f, .065f}, 0xffc81f);
	s.box(m, {0, 0, -.01f}, {.26f, .08f, .04f}, 0x22262e);
	s.box(m, {0, -.095f, 0}, {.07f, .016f, .032f}, sparking ? 0xff2e2e : 0x2ef0ff, 2);
	// 4 arms + fast spinning rotors
	for (float sx : {-1.f, 1.f}) {
		for (float sy : {-1.f, 1.f}) {
			V arm(sx * .18f, sy * .15f, .018f);
			s.box(m, arm * .55f, {.18f, .032f, .028f}, 0x282d36);
			M rotM = m * at(arm.x, arm.y, arm.z + .032f) * rz(rotorPhase + sx * sy);
			s.box(rotM, {}, {.18f, .026f, .010f}, 0xdce4ed);
			s.box(rotM, {}, {.026f, .18f, .010f}, 0xa7b3bf);
		}
	}
	// Spark flashes when shorted out by water!
	if (sparking && sinf(s.t * 48.f) > 0.f) {
		s.box(m, {.10f, -.08f, .06f}, {.06f, .06f, .06f}, 0x3ef0ff, 2);
		s.box(m, {-.10f, .06f, .05f}, {.05f, .05f, .05f}, 0xffe84d, 2);
	}
	// Lowering grappling cable + silver claw prongs
	if (clawDrop > .05f) {
		float cl = sat(clawDrop) * .36f;
		s.mat = 6;
		s.box(m, {0, 0, -cl * .5f}, {.020f, .020f, cl}, 0x9aa4b0);
		s.box(m, {-.09f, 0, -cl}, {.028f, .09f, .08f}, 0xd6dfe8);
		s.box(m, {.09f, 0, -cl}, {.028f, .09f, .08f}, 0xd6dfe8);
	}
	s.mat = prev;
}

inline void water_blaster_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {.12f, 0, .02f}, {.34f, .085f, .11f}, 0xff701f);
	s.box(m, {.10f, 0, .105f}, {.22f, .095f, .085f}, 0x24d4ff);
	s.box(m, {.32f, 0, .025f}, {.10f, .060f, .060f}, 0xffd21a);
	s.mat = prev;
}

inline void water_stream_prop(Props& s, V from, V to, float t, float intensity) {
	if (intensity < .05f) return;
	int prev = s.mat;
	s.mat = 0;
	for (int k = 0; k < 16; k++) {
		float u = fmodf(t * 3.8f + k * (1.f / 16.f), 1.f);
		V p = mix(from, to, u) + V(0, 0, .08f * sinf(u * pi) + .02f * sinf(k * 2.f + t * 20.f));
		float sz = .052f + .024f * sinf(u * pi);
		s.box(at(p.x, p.y, p.z), {}, {sz, sz, sz}, (k % 3 == 0) ? 0xeafaff : 0x38d9ff, 2);
	}
	s.mat = prev;
}

inline void condiment_bottle_prop(Props& s, M m, bool isMustard = false) {
	int prev = s.mat;
	s.mat = 0;
	int colBody = isMustard ? 0xffcb1f : 0xde2424;
	s.box(m, {0, 0, .10f}, {.11f, .11f, .20f}, colBody);
	s.box(m, {0, 0, .23f}, {.05f, .05f, .07f}, colBody);
	s.mat = prev;
}

inline void ketchup_burst(Props& s, V origin, float dt) {
	if (dt < 0.f || dt > 2.0f) return;
	int prev = s.mat;
	s.mat = 0;
	for (int k = 0; k < 105; k++) {
		float ang = k * 2.39996f;
		float spd = .60f + .26f * (k % 7);
		float vz = 1.9f + .45f * (k % 5);
		float x = origin.x + cosf(ang) * spd * dt;
		float y = origin.y + sinf(ang) * spd * dt - .18f * dt;
		float z = origin.z + vz * dt - 4.7f * dt * dt;
		if (z < .05f) continue;
		float sz = .056f + .024f * (k % 3);
		int c = (k % 4 == 0) ? 0xffcc22 : (k % 5 == 0) ? 0x45d6ff : 0xe32424;
		s.box(at(x, y, z) * ry(dt * 4.5f + k), {}, {sz, sz, sz * .85f}, c);
	}
	s.mat = prev;
}

// ==============================================================================
// EPISODE #6 PROPS: The Beach Ice Cream Heist
// ==============================================================================

inline void ice_cream_tower_prop(Props& s, M m, int scoops = 5) {
	int prev = s.mat;
	s.mat = 1;
	// Crispy golden waffle cone (local z = 0..0.20)
	s.box(m, {0, 0, .05f}, {.09f, .09f, .10f}, 0xd69648);
	s.box(m, {0, 0, .14f}, {.15f, .15f, .10f}, 0xe5a858);
	s.mat = 0;
	static const int scoopCols[] = {0xfff6dc, 0x62b6ff, 0xffcc42, 0xff7aa8, 0x7ee8ba};
	for (int i = 0; i < scoops && i < 5; i++) {
		float sz = .16f - i * .014f;
		s.box(m, {0, 0, .23f + i * .085f}, {sz, sz, .095f}, scoopCols[i]);
	}
	float topZ = .23f + (min(5, scoops) - .4f) * .085f;
	s.box(m, {0, 0, topZ}, {.054f, .054f, .054f}, 0xe01b24);
	s.box(m, {0, 0, topZ + .04f}, {.016f, .016f, .04f}, 0x4ca63c);
	s.mat = prev;
}

inline void sand_cone_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 1;
	s.box(m, {0, 0, .05f}, {.09f, .09f, .10f}, 0xd69648);
	s.box(m, {0, 0, .14f}, {.15f, .15f, .10f}, 0xe5a858);
	s.box(m, {0, 0, .23f}, {.15f, .15f, .11f}, 0xe0bd75); // sandy mound!
	s.mat = 0;
	s.box(m, {.02f, -.02f, .30f}, {.05f, .05f, .025f}, 0xffb3c9); // tiny pink shell
	s.mat = prev;
}

inline void beach_ball_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {0, 0, .17f}, {.34f, .34f, .34f}, 0xffffff);
	s.box(m, {0, .09f, .17f}, {.346f, .16f, .24f}, 0xff3b3b);
	s.box(m, {0, -.09f, .17f}, {.346f, .16f, .24f}, 0x249eff);
	s.box(m, {.09f, 0, .17f}, {.16f, .346f, .22f}, 0xffd21a);
	s.mat = prev;
}

inline void crab_prop(Props& s, M m, bool holdingCherry = false) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {0, 0, .055f}, {.22f, .16f, .07f}, 0xe63228);
	for (int side : {-1, 1}) {
		for (int l = -1; l <= 1; l++) {
			s.box(m, {side * .13f, l * .045f, .028f}, {.08f, .024f, .04f}, 0xc7221a);
		}
		// Eye stalks & big pincers
		s.box(m, {side * .06f, -.06f, .115f}, {.024f, .024f, .05f}, 0xe63228);
		s.box(m, {side * .06f, -.072f, .142f}, {.022f, .022f, .022f}, 0x1a1a1f);
		float pinch = sinf(s.t * 14.f) * .018f;
		s.box(m, {side * .12f, -.11f - pinch, .085f}, {.06f, .07f, .048f}, 0xff4538);
	}
	if (holdingCherry) {
		s.box(m, {0, -.12f, .105f}, {.054f, .054f, .054f}, 0xe01b24);
		s.box(m, {0, -.12f, .145f}, {.016f, .016f, .04f}, 0x4ca63c);
	}
	s.mat = prev;
}

inline void ice_cream_burst(Props& s, V origin, float dt) {
	if (dt < 0.f || dt > 2.2f) return;
	int prev = s.mat;
	s.mat = 0;
	static const int cols[] = {0xff7aa8, 0x7ee8ba, 0xffcc42, 0xfff6dc, 0x38d9ff};
	for (int k = 0; k < 110; k++) {
		float ang = k * 2.39996f;
		float spd = .58f + .26f * (k % 8);
		float vz = 2.2f + .48f * (k % 6);
		float x = origin.x + cosf(ang) * spd * dt;
		float y = origin.y + sinf(ang) * spd * dt - .18f * dt;
		float z = origin.z + vz * dt - 4.4f * dt * dt;
		if (z < .02f) continue;
		float sz = .062f + .026f * (k % 3);
		s.box(at(x, y, z) * ry(dt * 4.5f + k), {}, {sz, sz, sz * .85f}, cols[k % 5]);
	}
	s.mat = prev;
}

// ==============================================================================
// EPISODE #7 PROPS: The Cinema Snack Ninja
// ==============================================================================

inline void cheese_tub_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {0, 0, .05f}, {.20f, .20f, .10f}, 0xfff8eb);
	s.box(m, {0, 0, .092f}, {.175f, .175f, .028f}, 0xff9c1a, 2);
	s.mat = prev;
}

inline void nacho_tray_prop(Props& s, M m, bool hasCheeseTub = true) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {0, 0, .016f}, {.48f, .34f, .032f}, 0xd42228);
	// Golden crunchy tortilla chips piled left
	for (int i = 0; i < 6; i++) {
		float cx = -.12f + (i % 3) * .065f;
		float cy = -.04f + (i / 3) * .07f;
		s.box(m * at(cx, cy, .048f + (i % 2) * .018f) * rz(i * .6f) * ry(.25f), {}, {.11f, .09f, .016f}, (i & 1) ? 0xf2c54b : 0xffd666);
	}
	if (hasCheeseTub) {
		cheese_tub_prop(s, m * at(.12f, 0, .032f));
	}
	s.mat = prev;
}

inline void extender_claw_prop(Props& s, M m, float extLen = 0.5f, bool closed = false) {
	int prev = s.mat;
	float len = max(.22f, extLen);
	s.mat = 0;
	s.box(m, {.06f, 0, 0}, {.14f, .04f, .06f}, 0xe02828); // red squeeze grip
	s.mat = 6;
	s.box(m, {.12f + len * .5f, 0, .01f}, {len, .026f, .026f}, 0xcbd5df); // extendable steel pole
	// Scissor joints along shaft
	for (int k = 1; k <= 3; k++) {
		s.box(m * at(.10f + len * (k * .24f), 0, .01f) * rz(.55f), {}, {.09f, .018f, .032f}, 0x8d99a6);
	}
	float jawSpread = closed ? .035f : .085f;
	s.box(m, {.12f + len + .05f, -jawSpread, .01f}, {.11f, .024f, .032f}, 0xdde5ed);
	s.box(m, {.12f + len + .05f, jawSpread, .01f}, {.11f, .024f, .032f}, 0xdde5ed);
	s.mat = prev;
}

inline void cheese_burst(Props& s, V origin, float dt) {
	if (dt < 0.f || dt > 2.2f) return;
	int prev = s.mat;
	s.mat = 0;
	for (int k = 0; k < 105; k++) {
		float ang = k * 2.39996f;
		float spd = .58f + .26f * (k % 8);
		float vz = 2.0f + .45f * (k % 6);
		float x = origin.x + cosf(ang) * spd * dt;
		float y = origin.y + sinf(ang) * spd * dt - .18f * dt;
		float z = origin.z + vz * dt - 4.5f * dt * dt;
		if (z < .05f) continue;
		float sz = .058f + .024f * (k % 3);
		int c = (k % 3 == 0) ? 0xf2c54b : (k % 4 == 0) ? 0xffb833 : 0xff9c1a;
		s.box(at(x, y, z) * ry(dt * 4.5f + k), {}, {sz, sz, sz * .85f}, c);
	}
	s.mat = prev;
}

// ==============================================================================
// EPISODE #8 PROPS: The Campground Marshmallow Catapult
// ==============================================================================

inline void smore_tower_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 1;
	s.box(m, {0, 0, .016f}, {.34f, .34f, .032f}, 0xc7894c); // wooden plate
	// 3-tier golden graham crackers + dark chocolate + toasted marshmallow
	float zCur = .044f;
	for (int t = 0; t < 3; t++) {
		float w = .24f - t * .02f;
		s.mat = 1;
		s.box(m, {0, 0, zCur}, {w, w, .026f}, 0xd99b52);
		s.mat = 0;
		s.box(m, {0, 0, zCur + .025f}, {w * .94f, w * .94f, .024f}, 0x4a2315);
		s.box(m, {0, 0, zCur + .064f}, {w * .88f, w * .88f, .054f}, 0xfff6e5);
		s.box(m, {0, 0, zCur + .088f}, {w * .84f, w * .84f, .014f}, 0xdca25a);
		zCur += .105f;
	}
	s.mat = 1;
	s.box(m, {0, 0, zCur}, {.19f, .19f, .024f}, 0xd99b52);
	s.mat = 0;
	s.box(m, {0, 0, zCur + .055f}, {.018f, .018f, .09f}, 0xb57c45);
	s.box(m, {0, 0, zCur + .11f}, {.08f, .08f, .065f}, 0xfffaf2);
	s.mat = prev;
}

inline void camp_rock_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 1;
	s.box(m, {0, 0, .06f}, {.26f, .24f, .12f}, 0x7d848e);
	s.box(m, {.02f, -.01f, .15f}, {.19f, .18f, .08f}, 0x646b74);
	s.box(m, {-.01f, .01f, .21f}, {.12f, .11f, .06f}, 0x8d95a0);
	s.mat = prev;
}

inline void log_catapult_prop(Props& s, M m, float tilt = 0.f) {
	int prev = s.mat;
	s.mat = 1;
	// Wooden fulcrum base log
	s.box(m, {0, 0, .09f}, {.22f, .38f, .18f}, 0x7a4826);
	s.box(m, {0, -.19f, .09f}, {.16f, .02f, .12f}, 0xb8844c);
	// Pivoting plank + launch spoon (+X) + counterweight pad (-X)
	M beamM = m * at(0, 0, .20f) * ry(tilt);
	s.box(beamM, {0, 0, 0}, {1.06f, .22f, .055f}, 0xb87b42);
	s.box(beamM, {.42f, 0, .04f}, {.28f, .28f, .04f}, 0x996030);
	s.box(beamM, {-.42f, 0, .035f}, {.24f, .24f, .03f}, 0x825028);
	s.mat = prev;
}

inline void raccoon_prop(Props& s, M m, float walk = -1.f, bool holdCracker = false) {
	int prev = s.mat;
	s.mat = 2;
	bool w = walk >= 0.f;
	float cy = walk * tau;
	float bob = w ? .02f * fabsf(cosf(cy)) : 0.f;
	M b = m * at(0, 0, .14f + bob);
	// Grey body & dark chest
	s.box(b, {0, 0, 0}, {.34f, .22f, .18f}, 0x767d87);
	s.box(b, {.05f, 0, -.02f}, {.22f, .225f, .12f}, 0x4b515c);
	// Head + white muzzle + black bandit mask + bright eyes + pointy ears
	M hd = b * at(.16f, 0, .13f);
	s.box(hd, {0, 0, 0}, {.20f, .22f, .17f}, 0x767d87);
	s.box(hd, {.105f, 0, -.02f}, {.05f, .13f, .075f}, 0xf2f4f7);
	s.box(hd, {.13f, 0, -.005f}, {.024f, .038f, .030f}, 0x1d2026);
	s.box(hd, {.098f, 0, .025f}, {.022f, .224f, .062f}, 0x262930); // bandit mask
	for (float sy : {-.055f, .055f}) {
		s.box(hd, {.110f, sy, .028f}, {.016f, .034f, .034f}, 0xffffff);
		s.box(hd, {.114f, sy, .028f}, {.014f, .020f, .022f}, 0x121417);
		s.box(hd, {-.02f, sy * 1.35f, .105f}, {.045f, .055f, .065f}, 0x606670);
		s.box(hd, {-.01f, sy * 1.35f, .105f}, {.03f, .03f, .04f}, 0x262930);
	}
	// 4 paws
	for (int f = 0; f < 2; f++) {
		for (float sy : {-.07f, .07f}) {
			float st = w ? .045f * sinf(cy + (f ? pi : 0.f) + (sy > 0 ? 0.f : pi * .5f)) : 0.f;
			s.box(b, {(f ? .10f : -.10f) + st, sy, -.095f}, {.075f, .070f, .09f}, 0x262930);
		}
	}
	// Striped fluffy tail
	for (int t = 0; t < 4; t++) {
		s.box(b, {-.20f - t * .065f, 0, .03f + t * .025f}, {.08f, .09f, .085f}, (t & 1) ? 0x262930 : 0x8b929e);
	}
	if (holdCracker) {
		s.mat = 0;
		s.box(hd, {.16f, 0, -.04f}, {.03f, .11f, .11f}, 0xd99b52);
	}
	s.mat = prev;
}

inline void smore_burst(Props& s, V origin, float dt) {
	if (dt < 0.f || dt > 2.2f) return;
	int prev = s.mat;
	s.mat = 0;
	for (int k = 0; k < 100; k++) {
		float ang = k * 2.39996f;
		float spd = .58f + .26f * (k % 8);
		float vz = 2.0f + .45f * (k % 6);
		float x = origin.x + cosf(ang) * spd * dt;
		float y = origin.y + sinf(ang) * spd * dt - .18f * dt;
		float z = origin.z + vz * dt - 4.5f * dt * dt;
		if (z < .05f) continue;
		float sz = .058f + .024f * (k % 3);
		int c = (k % 3 == 0) ? 0xfffaf0 : (k % 4 == 0) ? 0x4e2616 : 0xd99b52;
		s.box(at(x, y, z) * ry(dt * 4.5f + k), {}, {sz, sz, sz * .85f}, c);
	}
	s.mat = prev;
}

// ==============================================================================
// EPISODE #9 PROPS: The Bakery Donut Conveyor
// ==============================================================================

inline void mega_donut_prop(Props& s, M m, float sc = 1.f) {
	int prev = s.mat;
	s.mat = 0;
	auto D = [&](float x, float y, float z, float sx, float sy, float sz, int c) {
		s.box(m, {x * sc, y * sc, z * sc}, {sx * sc, sy * sc, sz * sc}, c);
	};
	// Ring dough segments leaving an unmistakable hollow center!
	D(0, -.16f, .07f, .24f, .12f, .13f, 0xe69f4c);
	D(0, .16f, .07f, .24f, .12f, .13f, 0xe69f4c);
	D(-.16f, 0, .07f, .12f, .44f, .13f, 0xe69f4c);
	D(.16f, 0, .07f, .12f, .44f, .13f, 0xe69f4c);
	// Thick glossy pink frosting ring
	D(0, -.16f, .125f, .23f, .11f, .05f, 0xff6ea8);
	D(0, .16f, .125f, .23f, .11f, .05f, 0xff6ea8);
	D(-.16f, 0, .125f, .11f, .42f, .05f, 0xff6ea8);
	D(.16f, 0, .125f, .11f, .42f, .05f, 0xff6ea8);
	// Colorful sprinkles
	int spCols[4] = {0xffe14d, 0x3cd6ff, 0xffffff, 0x6ae682};
	float spPos[8][2] = {{-.16f, -.10f}, {-.15f, .12f}, {.16f, -.11f}, {.15f, .11f}, {-.05f, -.16f}, {.06f, -.15f}, {-.05f, .16f}, {.05f, .15f}};
	for (int i = 0; i < 8; i++) {
		D(spPos[i][0], spPos[i][1], .155f, .045f, .022f, .016f, spCols[i % 4]);
	}
	s.mat = prev;
}

inline void conveyor_belt_prop(Props& s, M m, float beltPhase, float leverAngle, bool turboGlow = false) {
	int prev = s.mat;
	s.mat = 6;
	s.box(m, {0, 0, .055f}, {1.62f, .44f, .11f}, 0xcbd5df);
	s.mat = 0;
	s.box(m, {0, 0, .102f}, {1.54f, .36f, .032f}, 0x272c36);
	// Animated slats along belt top
	float shift = fmodf(beltPhase, .22f);
	if (shift < 0.f) shift += .22f;
	for (int i = -3; i <= 3; i++) {
		float sx = i * .22f + shift - .11f;
		if (fabsf(sx) < .72f) s.box(m, {sx, 0, .118f}, {.03f, .34f, .014f}, turboGlow ? 0xff9bc2 : 0x454d5c);
	}
	// Side speed control box + neon indicator + pivoting crimson lever
	M cb = m * at(.55f, -.25f, .08f);
	s.mat = 6;
	s.box(cb, {0, 0, 0}, {.18f, .12f, .16f}, 0x9aa5b1);
	s.mat = 0;
	s.box(cb, {0, -.064f, .02f}, {.06f, .016f, .045f}, turboGlow ? 0xff2e3a : 0x35d461, 2);
	M lv = cb * at(0, -.02f, .08f) * ry(leverAngle);
	s.box(lv, {0, 0, .07f}, {.024f, .024f, .14f}, 0xdfe6ee);
	s.box(lv, {0, 0, .145f}, {.052f, .052f, .052f}, 0xe62828);
	s.mat = prev;
}

inline void frosting_burst(Props& s, V origin, float dt) {
	if (dt < 0.f || dt > 2.2f) return;
	int prev = s.mat;
	s.mat = 0;
	for (int k = 0; k < 105; k++) {
		float ang = k * 2.39996f;
		float spd = .58f + .26f * (k % 8);
		float vz = 2.0f + .45f * (k % 6);
		float x = origin.x + cosf(ang) * spd * dt;
		float y = origin.y + sinf(ang) * spd * dt - .18f * dt;
		float z = origin.z + vz * dt - 4.5f * dt * dt;
		if (z < .05f) continue;
		float sz = .058f + .024f * (k % 3);
		int c = (k % 5 == 0) ? 0x3cd6ff : (k % 4 == 0) ? 0xffe14d : (k % 3 == 0) ? 0xe69f4c : 0xff6ea8;
		s.box(at(x, y, z) * ry(dt * 4.5f + k), {}, {sz, sz, sz * .85f}, c);
	}
	s.mat = prev;
}

// ==============================================================================
// EPISODE #10 PROPS: The Snow Lodge Hot Cocoa Heist
// ==============================================================================

inline void mega_cocoa_mug_prop(Props& s, M m, bool steam = true) {
	int prev = s.mat;
	s.mat = 0;
	// Oversized crimson ceramic mug + cream trim + side handle
	s.box(m, {0, 0, .14f}, {.28f, .28f, .28f}, 0xd92b2b);
	s.box(m, {0, 0, .265f}, {.295f, .295f, .032f}, 0xfff8f0);
	s.box(m, {.17f, 0, .14f}, {.07f, .04f, .16f}, 0xd92b2b);
	// Hot chocolate surface
	s.box(m, {0, 0, .276f}, {.24f, .24f, .02f}, 0x4e2514);
	// Towering 3-layer whipped cream swirl + mini marshmallows
	s.box(m, {0, 0, .31f}, {.21f, .21f, .06f}, 0xfffdf8);
	s.box(m, {0, 0, .365f}, {.15f, .15f, .055f}, 0xfffdf8);
	s.box(m, {0, 0, .41f}, {.09f, .09f, .045f}, 0xfffdf8);
	s.box(m, {-.07f, -.06f, .30f}, {.042f, .042f, .036f}, 0xfff3de);
	s.box(m, {.06f, -.07f, .30f}, {.042f, .042f, .036f}, 0xfff3de);
	// Diagonal red/white candy cane sticking out top-left
	M cane = m * at(-.06f, 0, .39f) * ry(-.32f);
	s.box(cane, {0, 0, .05f}, {.034f, .034f, .12f}, 0xffffff);
	s.box(cane, {0, 0, .09f}, {.036f, .036f, .035f}, 0xe62828);
	s.box(cane, {0, 0, .15f}, {.036f, .036f, .035f}, 0xe62828);
	s.box(cane, {-.03f, 0, .175f}, {.07f, .034f, .032f}, 0xffffff);
	if (steam) {
		for (int i = 0; i < 3; i++) {
			float cyc = fmodf(s.t * .9f + i * .33f, 1.f);
			s.box(m, {-.03f + .04f * sinf(s.t * 3.f + i), 0, .48f + cyc * .24f}, {.05f, .05f, .05f}, 0xf2f7ff, 1);
		}
	}
	s.mat = prev;
}

inline void snow_mug_decoy_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 6;
	s.box(m, {0, 0, .11f}, {.22f, .22f, .22f}, 0x7d92a8);
	s.mat = 0;
	s.box(m, {0, 0, .24f}, {.19f, .19f, .11f}, 0xedf6ff);
	s.box(m, {.02f, 0, .31f}, {.11f, .11f, .07f}, 0xdcebf7);
	s.mat = prev;
}

inline void penguin_prop(Props& s, M m, float waddle = -1.f, bool bellySlide = false, bool holdCane = false) {
	int prev = s.mat;
	s.mat = 2;
	float tilt = waddle >= 0.f ? .08f * sinf(waddle * tau) : 0.f;
	M root = bellySlide ? (m * at(0, 0, .14f) * ry(pi * .46f)) : (m * at(0, 0, .22f) * rx(tilt));
	// Glossy navy-black torso + crisp white belly + orange feet & beak
	s.box(root, {0, 0, 0}, {.22f, .24f, .28f}, 0x1f2636);
	s.box(root, {.05f, 0, -.01f}, {.15f, .18f, .23f}, 0xf8fbff);
	M hd = root * at(.02f, 0, .21f);
	s.box(hd, {0, 0, 0}, {.21f, .21f, .18f}, 0x1f2636);
	s.box(hd, {.05f, 0, -.01f}, {.13f, .16f, .13f}, 0xf8fbff);
	s.box(hd, {.125f, 0, -.025f}, {.06f, .07f, .04f}, 0xff8b1f); // beak
	for (float sy : {-.052f, .052f}) {
		s.box(hd, {.110f, sy, .022f}, {.016f, .036f, .036f}, 0xffffff);
		s.box(hd, {.114f, sy, .022f}, {.014f, .020f, .022f}, 0x121417);
		s.box(root, {0, sy * 2.7f, .02f}, {.09f, .04f, .18f}, 0x1f2636); // flippers
	}
	if (!bellySlide) {
		for (float sy : {-.065f, .065f}) {
			s.box(m, {.04f, sy, .022f}, {.12f, .08f, .044f}, 0xff8b1f);
		}
	}
	if (holdCane) {
		s.mat = 0;
		s.box(hd, {.16f, 0, -.04f}, {.032f, .14f, .038f}, 0xe62828);
		s.box(hd, {.165f, .02f, -.04f}, {.034f, .05f, .040f}, 0xffffff);
	}
	s.mat = prev;
}

inline void cocoa_burst(Props& s, V origin, float dt) {
	if (dt < 0.f || dt > 2.2f) return;
	int prev = s.mat;
	s.mat = 0;
	for (int k = 0; k < 105; k++) {
		float ang = k * 2.39996f;
		float spd = .58f + .26f * (k % 8);
		float vz = 2.0f + .45f * (k % 6);
		float x = origin.x + cosf(ang) * spd * dt;
		float y = origin.y + sinf(ang) * spd * dt - .18f * dt;
		float z = origin.z + vz * dt - 4.5f * dt * dt;
		if (z < .05f) continue;
		float sz = .058f + .024f * (k % 3);
		int c = (k % 3 == 0) ? 0x542917 : (k % 5 == 0) ? 0xe62828 : 0xfffdf8;
		s.box(at(x, y, z) * ry(dt * 4.5f + k), {}, {sz, sz, sz * .85f}, c);
	}
	s.mat = prev;
}

// ==============================================================================
// EPISODE #11 PROPS: The Sushi Train Chopstick Heist
// ==============================================================================

inline void mega_sushi_boat_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 1;
	s.box(m, {0, 0, .035f}, {.48f, .28f, .07f}, 0xc48647);
	s.box(m, {.26f, 0, .06f}, {.10f, .20f, .08f}, 0xa46d3a);
	s.box(m, {-.26f, 0, .06f}, {.10f, .20f, .08f}, 0xa46d3a);
	s.mat = 0;
	// 2 glowing orange salmon nigiri pieces on crisp white rice
	for (float sx : {-.11f, .03f}) {
		s.box(m, {sx, -.04f, .095f}, {.11f, .09f, .055f}, 0xfffdf8);
		s.box(m, {sx, -.04f, .132f}, {.125f, .096f, .028f}, 0xff7a3d);
		s.box(m, {sx, -.04f, .142f}, {.018f, .098f, .014f}, 0xfff6ed);
	}
	// Nori avocado maki rolls + prominent neon-green wasabi mountain!
	for (float mx : {-.08f, .06f}) {
		s.box(m, {mx, .07f, .105f}, {.09f, .09f, .07f}, 0x212926);
		s.box(m, {mx, .07f, .142f}, {.06f, .06f, .014f}, 0xfffdf8);
		s.box(m, {mx, .07f, .146f}, {.03f, .03f, .014f}, 0x6cd44a);
	}
	s.box(m, {.16f, .01f, .115f}, {.11f, .11f, .09f}, 0x76e043);
	s.box(m, {.16f, .01f, .175f}, {.065f, .065f, .05f}, 0x8df257);
	s.mat = prev;
}

inline void giant_chopsticks_prop(Props& s, M m, float openAmt = .22f) {
	int prev = s.mat;
	s.mat = 1;
	for (int side : {-1, 1}) {
		M st = m * at(0, side * .02f, 0) * rz(side * openAmt * .5f);
		s.box(st, {.34f, 0, 0}, {.68f, .026f, .026f}, 0xdca25a);
		s.box(st, {.04f, 0, 0}, {.10f, .032f, .032f}, 0xc92b2b);
	}
	s.mat = prev;
}

inline void shiba_prop(Props& s, M m, float walk = -1.f, bool holdSalmon = false) {
	int prev = s.mat;
	s.mat = 2;
	bool w = walk >= 0.f;
	float cy = walk * tau;
	float bob = w ? .022f * fabsf(cosf(cy)) : 0.f;
	M b = m * at(0, 0, .16f + bob);
	s.box(b, {0, 0, 0}, {.34f, .21f, .19f}, 0xe09848); // tan back
	s.box(b, {.04f, 0, -.035f}, {.24f, .215f, .11f}, 0xfff3de); // cream belly
	M hd = b * at(.16f, 0, .15f);
	s.box(hd, {0, 0, 0}, {.21f, .22f, .18f}, 0xe09848);
	s.box(hd, {.085f, 0, -.03f}, {.09f, .16f, .095f}, 0xfff3de);
	s.box(hd, {.135f, 0, -.01f}, {.024f, .042f, .032f}, 0x1e2126); // nose
	for (float sy : {-.055f, .055f}) {
		s.box(hd, {.110f, sy, .028f}, {.016f, .034f, .036f}, 0xffffff);
		s.box(hd, {.114f, sy, .028f}, {.014f, .022f, .024f}, 0x16181c);
		s.box(hd, {-.02f, sy * 1.3f, .115f}, {.05f, .06f, .085f}, 0xe09848); // perky ears
		s.box(hd, {.00f, sy * 1.3f, .110f}, {.02f, .035f, .055f}, 0xfff3de);
	}
	for (int f = 0; f < 2; f++) {
		for (float sy : {-.07f, .07f}) {
			float st = w ? .045f * sinf(cy + (f ? pi : 0.f) + (sy > 0 ? 0.f : pi * .5f)) : 0.f;
			s.box(b, {(f ? .10f : -.10f) + st, sy, -.105f}, {.068f, .065f, .105f}, 0xfff3de);
		}
	}
	s.box(b, {-.20f, 0, .09f}, {.095f, .085f, .11f}, 0xe09848); // curled Shiba tail
	if (holdSalmon) {
		s.mat = 0;
		s.box(hd, {.16f, 0, -.045f}, {.03f, .13f, .065f}, 0xff7a3d);
	}
	s.mat = prev;
}

inline void wasabi_burst(Props& s, V origin, float dt) {
	if (dt < 0.f || dt > 2.2f) return;
	int prev = s.mat;
	s.mat = 0;
	for (int k = 0; k < 105; k++) {
		float ang = k * 2.39996f;
		float spd = .58f + .26f * (k % 8);
		float vz = 2.0f + .45f * (k % 6);
		float x = origin.x + cosf(ang) * spd * dt;
		float y = origin.y + sinf(ang) * spd * dt - .18f * dt;
		float z = origin.z + vz * dt - 4.5f * dt * dt;
		if (z < .05f) continue;
		float sz = .058f + .024f * (k % 3);
		int c = (k % 4 == 0) ? 0xff7a3d : (k % 3 == 0) ? 0xfffdf8 : 0x76e043;
		s.box(at(x, y, z) * ry(dt * 4.5f + k), {}, {sz, sz, sz * .85f}, c);
	}
	s.mat = prev;
}

// ==============================================================================
// EPISODE #12 PROPS: The Arcade Claw Candy Heist
// ==============================================================================

inline void arcade_claw_rig_prop(Props& s, M m, float clawX, float dropZ, bool closed, bool turboFlash = false) {
	int prev = s.mat;
	s.mat = 6;
	// Overhead metallic gantry rail & vertical support posts outside frame edges
	s.box(m, {0, 0, .92f}, {1.88f, .14f, .08f}, 0xcbd5df);
	s.box(m, {-.88f, 0, .46f}, {.08f, .12f, .92f}, 0x8d99a6);
	s.box(m, {.88f, 0, .46f}, {.08f, .12f, .92f}, 0x8d99a6);
	// Sliding trolley carriage at clawX + vertical cable + 3 silver claw prongs
	s.box(m, {clawX, 0, .86f}, {.22f, .18f, .09f}, 0xff2eb3);
	float len = max(.12f, dropZ);
	s.box(m, {clawX, 0, .82f - len * .5f}, {.03f, .03f, len}, 0xe2e8f0);
	float jaw = closed ? .045f : .115f;
	float cz = .82f - len;
	s.box(m, {clawX - jaw, 0, cz - .05f}, {.03f, .04f, .12f}, 0xe2e8f0);
	s.box(m, {clawX + jaw, 0, cz - .05f}, {.03f, .04f, .12f}, 0xe2e8f0);
	// Arcade joystick console on right edge of counter
	M cb = m * at(.56f, -.25f, .08f);
	s.mat = 0;
	s.box(cb, {0, 0, 0}, {.22f, .15f, .16f}, 0x1e2238);
	s.box(cb, {0, -.078f, 0}, {.14f, .016f, .08f}, turboFlash ? 0xff2e43 : 0x2ae8ff, 2);
	s.box(cb, {-.04f, 0, .11f}, {.024f, .024f, .07f}, 0xdce4ed);
	s.box(cb, {-.04f, 0, .15f}, {.05f, .05f, .05f}, 0xff2e43);
	s.box(cb, {.05f, 0, .09f}, {.048f, .048f, .024f}, turboFlash ? 0xffd62e : 0x3bff6f, 2);
	s.mat = prev;
}

inline void gummy_jar_prop(Props& s, M m, bool lidOn = true) {
	int prev = s.mat;
	s.mat = 6;
	s.box(m, {0, 0, .16f}, {.28f, .28f, .32f}, 0xdbf4ff);
	s.mat = 0;
	int gCols[4] = {0xff385c, 0x38d9ff, 0xffd93d, 0x5ce06b};
	for (int k = 0; k < 8; k++) {
		float gx = (k & 1 ? .045f : -.045f);
		float gy = ((k >> 1) & 1 ? .045f : -.045f);
		float gz = .065f + (k >> 2) * .095f;
		s.box(m, {gx, gy, gz}, {.085f, .085f, .085f}, gCols[k % 4]);
	}
	if (lidOn) {
		s.mat = 6;
		s.box(m, {0, 0, .335f}, {.26f, .26f, .045f}, 0xffc824);
	}
	s.mat = prev;
}

inline void gummy_burst(Props& s, V origin, float dt) {
	if (dt < 0.f || dt > 2.2f) return;
	int prev = s.mat;
	s.mat = 0;
	int cols[5] = {0xff385c, 0x38d9ff, 0xffd93d, 0x5ce06b, 0xc76bff};
	for (int k = 0; k < 105; k++) {
		float ang = k * 2.39996f;
		float spd = .58f + .26f * (k % 8);
		float vz = 2.0f + .45f * (k % 6);
		float x = origin.x + cosf(ang) * spd * dt;
		float y = origin.y + sinf(ang) * spd * dt - .18f * dt;
		float z = origin.z + vz * dt - 4.5f * dt * dt;
		if (z < .05f) continue;
		float sz = .062f + .022f * (k % 3);
		s.box(at(x, y, z) * ry(dt * 4.5f + k), {}, {sz, sz, sz * .85f}, cols[k % 5]);
	}
	s.mat = prev;
}

// ==============================================================================
// EPISODE #13 PROPS: The Pizzeria Dough Tornado
// ==============================================================================

inline void giant_calzone_dough_prop(Props& s, M m, float spin = 0.f) {
	int prev = s.mat;
	s.mat = 0;
	M dm = m * rz(spin);
	s.box(dm, {0, 0, .03f}, {.48f, .48f, .06f}, 0xf2d194);
	s.box(dm, {0, 0, .062f}, {.40f, .40f, .02f}, 0xd92626);
	s.box(dm, {0, 0, .072f}, {.34f, .34f, .016f}, 0xfff7d6);
	for (auto sp : {V(-.10f, -.09f, .084f), V(.11f, -.08f, .084f), V(0.f, .10f, .084f), V(-.09f, .09f, .084f)}) {
		s.box(dm, sp, {.08f, .08f, .016f}, 0xb81d1d);
	}
	s.mat = prev;
}

inline void dough_mixer_prop(Props& s, M m, float spinPhase = 0.f, bool turbo = false) {
	int prev = s.mat;
	s.mat = 6;
	// Steel mixing bowl + red retro stand arm + dial glow
	s.box(m, {0, 0, .11f}, {.34f, .34f, .22f}, 0xcbd5df);
	s.mat = 0;
	s.box(m, {-.22f, 0, .20f}, {.14f, .22f, .40f}, 0xd92626);
	s.box(m, {-.06f, 0, .38f}, {.42f, .20f, .12f}, 0xd92626);
	s.box(m, {-.15f, -.105f, .38f}, {.06f, .02f, .05f}, turbo ? 0xff2e3a : 0x35d461, 2);
	s.mat = 6;
	M hk = m * at(0, 0, .24f) * rz(spinPhase);
	s.box(hk, {.04f, 0, -.04f}, {.03f, .12f, .14f}, 0xe2e8f0);
	s.mat = prev;
}

inline void pigeon_prop(Props& s, M m, float flap = -1.f, bool holdSlice = false) {
	int prev = s.mat;
	s.mat = 2;
	float bob = flap >= 0.f ? .03f * fabsf(sinf(flap * tau)) : 0.f;
	M b = m * at(0, 0, .14f + bob);
	s.box(b, {0, 0, 0}, {.22f, .17f, .16f}, 0x7c8a9e);
	s.box(b, {.08f, 0, .11f}, {.12f, .12f, .11f}, 0x28b89b); // iridescent teal neck
	s.box(b, {.10f, 0, .19f}, {.13f, .12f, .11f}, 0x6c798c); // head
	s.box(b, {.18f, 0, .18f}, {.05f, .04f, .032f}, 0xffcc29); // yellow beak
	for (float sy : {-.048f, .048f}) {
		s.box(b, {.165f, sy, .205f}, {.016f, .028f, .028f}, 0xffffff);
		s.box(b, {.168f, sy, .205f}, {.014f, .016f, .016f}, 0x121417);
		float wa = flap >= 0.f ? .55f * sinf(flap * tau) : 0.f;
		s.box(b * at(0, sy * 2.1f, .02f) * rx(sy > 0 ? wa : -wa), {}, {.16f, .032f, .11f}, 0x5c6778);
		s.box(m, {.02f, sy, .02f}, {.08f, .045f, .04f}, 0xff851b);
	}
	if (holdSlice) {
		s.mat = 0;
		s.box(b, {.21f, 0, .16f}, {.08f, .11f, .02f}, 0xffe066);
		s.box(b, {.21f, 0, .165f}, {.045f, .05f, .024f}, 0xc92020);
	}
	s.mat = prev;
}

inline void dough_burst(Props& s, V origin, float dt) {
	if (dt < 0.f || dt > 2.2f) return;
	int prev = s.mat;
	s.mat = 0;
	for (int k = 0; k < 105; k++) {
		float ang = k * 2.39996f;
		float spd = .58f + .26f * (k % 8);
		float vz = 2.0f + .45f * (k % 6);
		float x = origin.x + cosf(ang) * spd * dt;
		float y = origin.y + sinf(ang) * spd * dt - .18f * dt;
		float z = origin.z + vz * dt - 4.5f * dt * dt;
		if (z < .05f) continue;
		float sz = .058f + .024f * (k % 3);
		int c = (k % 4 == 0) ? 0xd92626 : (k % 3 == 0) ? 0xf2d194 : 0xfffdf6;
		s.box(at(x, y, z) * ry(dt * 4.5f + k), {}, {sz, sz, sz * .85f}, c);
	}
	s.mat = prev;
}

// ==============================================================================
// EPISODE #14 PROPS: The Farm Pancake Tractor
// ==============================================================================

inline void pancake_stack_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 4;
	s.box(m, {0, 0, .016f}, {.38f, .38f, .032f}, 0xffffff);
	s.mat = 0;
	for (int i = 0; i < 6; i++) {
		float r = .29f - i * .012f;
		s.box(m, {0, 0, .048f + i * .038f}, {r, r, .032f}, (i & 1) ? 0xe8a854 : 0xd18836);
	}
	// Glossy amber maple syrup drips & golden butter pat
	s.box(m, {0, 0, .275f}, {.22f, .22f, .022f}, 0xc96b14);
	s.box(m, {-.11f, -.11f, .18f}, {.042f, .042f, .16f}, 0xe38620);
	s.box(m, {.11f, -.10f, .20f}, {.042f, .042f, .12f}, 0xc96b14);
	s.box(m, {0, 0, .305f}, {.095f, .095f, .042f}, 0xffe14d);
	s.mat = prev;
}

inline void mini_tractor_prop(Props& s, M m, float wheelSpin = 0.f) {
	int prev = s.mat;
	s.mat = 0;
	// Bright green voxel tractor body + yellow grille + exhaust pipe
	s.box(m, {0, 0, .18f}, {.42f, .24f, .18f}, 0x38a832);
	s.box(m, {-.14f, 0, .30f}, {.16f, .22f, .12f}, 0x262930); // seat
	s.box(m, {.215f, 0, .18f}, {.02f, .18f, .13f}, 0xffd62e);
	s.box(m, {.12f, -.07f, .34f}, {.035f, .035f, .16f}, 0x262930);
	// 4 wheels
	M wrF = rx(wheelSpin), wrB = ry(wheelSpin);
	for (float sy : {-.15f, .15f}) {
		s.box(m * at(-.14f, sy, .11f) * wrB, {}, {.18f, .06f, .18f}, 0x22252b);
		s.box(m * at(-.14f, sy * 1.1f, .11f) * wrB, {}, {.08f, .03f, .08f}, 0xffd62e);
		s.box(m * at(.14f, sy, .08f) * wrF, {}, {.13f, .05f, .13f}, 0x22252b);
	}
	s.mat = prev;
}

inline void chicken_prop(Props& s, M m, float flap = -1.f, bool holdButter = false) {
	int prev = s.mat;
	s.mat = 2;
	float bob = flap >= 0.f ? .03f * fabsf(sinf(flap * tau)) : 0.f;
	M b = m * at(0, 0, .15f + bob);
	s.box(b, {0, 0, 0}, {.24f, .19f, .17f}, 0xfffdf7);
	s.box(b, {.10f, 0, .13f}, {.14f, .13f, .13f}, 0xfffdf7);
	s.box(b, {.11f, 0, .215f}, {.08f, .04f, .055f}, 0xe62828); // red comb
	s.box(b, {.185f, 0, .12f}, {.05f, .05f, .035f}, 0xffb824); // yellow beak
	s.box(b, {.175f, 0, .085f}, {.03f, .04f, .04f}, 0xe62828); // red wattle
	for (float sy : {-.052f, .052f}) {
		s.box(b, {.168f, sy, .145f}, {.016f, .028f, .028f}, 0x121417);
		float wa = flap >= 0.f ? .55f * sinf(flap * tau) : 0.f;
		s.box(b * at(0, sy * 2.1f, .02f) * rx(sy > 0 ? wa : -wa), {}, {.14f, .03f, .10f}, 0xf2ece1);
		s.box(m, {.02f, sy, .02f}, {.09f, .045f, .04f}, 0xffb824);
	}
	if (holdButter) {
		s.mat = 0;
		s.box(b, {.21f, 0, .12f}, {.05f, .08f, .05f}, 0xffe14d);
	}
	s.mat = prev;
}

inline void syrup_burst(Props& s, V origin, float dt) {
	if (dt < 0.f || dt > 2.2f) return;
	int prev = s.mat;
	s.mat = 0;
	for (int k = 0; k < 105; k++) {
		float ang = k * 2.39996f;
		float spd = .58f + .26f * (k % 8);
		float vz = 2.0f + .45f * (k % 6);
		float x = origin.x + cosf(ang) * spd * dt;
		float y = origin.y + sinf(ang) * spd * dt - .18f * dt;
		float z = origin.z + vz * dt - 4.5f * dt * dt;
		if (z < .05f) continue;
		float sz = .058f + .024f * (k % 3);
		int c = (k % 4 == 0) ? 0xffe14d : (k % 3 == 0) ? 0xe8a854 : 0xc96b14;
		s.box(at(x, y, z) * ry(dt * 4.5f + k), {}, {sz, sz, sz * .85f}, c);
	}
	s.mat = prev;
}

// ==============================================================================
// EPISODE #15 PROPS: The Rooftop Taco Zipline
// ==============================================================================

inline void mega_taco_platter_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {0, 0, .016f}, {.44f, .32f, .032f}, 0x22c4d4); // turquoise fiesta platter
	// Crunchy golden taco shell U-walls
	s.box(m, {0, 0, .05f}, {.34f, .16f, .04f}, 0xf2bd46);
	s.box(m, {0, -.085f, .11f}, {.34f, .032f, .13f}, 0xf2bd46);
	s.box(m, {0, .085f, .11f}, {.34f, .032f, .13f}, 0xf2bd46);
	// Spiced beef, vibrant guacamole, salsa & cheddar!
	s.box(m, {0, 0, .10f}, {.31f, .12f, .07f}, 0x6b341a);
	s.box(m, {-.06f, 0, .155f}, {.15f, .11f, .05f}, 0x5ec942);
	s.box(m, {.08f, -.02f, .160f}, {.13f, .09f, .05f}, 0xe62b2b);
	s.box(m, {0, .02f, .178f}, {.22f, .08f, .024f}, 0xffd433);
	s.mat = prev;
}

inline void zipline_pulley_prop(Props& s, M m, float trolleyU) {
	int prev = s.mat;
	s.mat = 6;
	// Angled overhead steel wire well above character heads (z + 1.18) with taller side pylons
	M cable = m * at(0, 0, 1.18f) * ry(.10f);
	s.box(cable, {0, 0, 0}, {2.05f, .022f, .022f}, 0xcbd5df);
	s.box(m, {-.98f, 0, .64f}, {.06f, .06f, 1.28f}, 0x6e7885);
	s.box(m, {.98f, 0, .54f}, {.06f, .06f, 1.08f}, 0x6e7885);
	float u = clamp(trolleyU, .08f, .92f);
	float lx = mix(.82f, -.82f, u);
	M tr = cable * at(lx, 0, -.03f);
	s.mat = 0;
	s.box(tr, {0, 0, 0}, {.14f, .08f, .09f}, 0xe62b2b);
	s.mat = 6;
	s.box(tr, {0, 0, -.36f}, {.022f, .022f, .64f}, 0xdce4ed);
	s.mat = prev;
}

inline void guac_burst(Props& s, V origin, float dt) {
	if (dt < 0.f || dt > 2.2f) return;
	int prev = s.mat;
	s.mat = 0;
	for (int k = 0; k < 105; k++) {
		float ang = k * 2.39996f;
		float spd = .58f + .26f * (k % 8);
		float vz = 2.0f + .45f * (k % 6);
		float x = origin.x + cosf(ang) * spd * dt;
		float y = origin.y + sinf(ang) * spd * dt - .18f * dt;
		float z = origin.z + vz * dt - 4.5f * dt * dt;
		if (z < .05f) continue;
		float sz = .058f + .024f * (k % 3);
		int c = (k % 5 == 0) ? 0xffd433 : (k % 4 == 0) ? 0xe62b2b : (k % 3 == 0) ? 0xf2bd46 : 0x5ec942;
		s.box(at(x, y, z) * ry(dt * 4.5f + k), {}, {sz, sz, sz * .85f}, c);
	}
	s.mat = prev;
}

// ==============================================================================
// NEW EP009-EP015 PROPS
// ==============================================================================

inline void sausage_chain_prop(Props& s, M m, int links = 5, float swingT = 0.f) {
	int prev = s.mat;
	s.mat = 0;
	for (int i = 0; i < links; i++) {
		float fi = float(i);
		float x = (fi - (links - 1) * .5f) * .135f;
		float z = -.06f * i + .025f * sinf(swingT * 7.f + fi * 1.1f);
		M lm = m * at(x, 0, z) * ry(.28f * sinf(fi * 1.4f + swingT * 4.f));
		s.box(lm, {}, {.115f, .058f, .058f}, (i % 2 == 0) ? 0xc93b2b : 0xb83022);
		s.box(lm, {0, 0, .022f}, {.075f, .035f, .016f}, 0xe65c47); // glossy highlight
		if (i + 1 < links) {
			s.box(lm, {.066f, 0, 0}, {.024f, .022f, .022f}, 0xf4ead2); // string twist tie
		}
	}
	s.mat = prev;
}

inline void water_splash_burst(Props& s, V origin, float dt) {
	if (dt < 0.f || dt > 1.8f) return;
	int prev = s.mat;
	s.mat = 0;
	for (int k = 0; k < 64; k++) {
		float ang = k * 2.39996f;
		float spd = .42f + .18f * (k % 6);
		float vz = 1.65f + .38f * (k % 5);
		float x = origin.x + cosf(ang) * spd * dt;
		float y = origin.y + sinf(ang) * spd * dt;
		float z = origin.z + vz * dt - 4.8f * dt * dt;
		if (z < -.01f) continue;
		float sz = .045f + .020f * (k % 3);
		int c = (k % 3 == 0) ? 0xf5fbff : (k % 2 == 0) ? 0x62d9ff : 0x35b3eb;
		s.box(at(x, y, z) * rz(dt * 4.f + k), {}, {sz, sz, sz}, c);
	}
	s.mat = prev;
}

inline void tall_burger_stack_prop(Props& s, M m, int layers, float wobble, float springGap, bool oliveTop, float topTilt = 0.f) {
	int prev = s.mat;
	s.mat = 0;
	// Bottom plate
	s.box(m, {0, 0, .015f}, {.42f, .42f, .03f}, 0xf7f8fa);
	s.box(m, {0, 0, .062f}, {.30f, .30f, .065f}, 0xdca053); // bottom bun
	float z = .095f;
	for (int i = 0; i < layers; i++) {
		float dx = sinf(i * 1.3f + wobble * 3.1f) * .018f * wobble;
		float dy = cosf(i * 1.1f + wobble * 2.5f) * .015f * wobble;
		M lm = m * at(dx, dy, z) * ry(topTilt * (float(i) / max(1, layers)));
		if (springGap > .01f && (i % 3 == 1)) {
			// Sneaky yellow coil spring & cardboard box cheat layer!
			s.box(lm, {0, 0, .06f * springGap}, {.26f, .26f, .09f * springGap}, 0xc99c6b);
			s.box(lm, {0, 0, .03f * springGap}, {.10f, .10f, .08f * springGap}, 0xffcc29);
			z += .11f * springGap;
			continue;
		}
		int kind = i % 4;
		if (kind == 0) {
			s.box(lm, {0, 0, .032f}, {.31f, .31f, .064f}, 0x5c2e1c); // juicy beef patty
			z += .064f;
		} else if (kind == 1) {
			s.box(lm * rz(.18f), {0, 0, .012f}, {.32f, .32f, .024f}, 0xffc62b); // melted cheddar
			z += .024f;
		} else if (kind == 2) {
			s.box(lm * rz(-.14f), {0, 0, .015f}, {.33f, .33f, .030f}, 0x52c443); // crisp lettuce
			z += .030f;
		} else {
			s.box(lm, {0, 0, .016f}, {.28f, .28f, .032f}, 0xe6352b); // red tomato
			z += .032f;
		}
	}
	M topM = m * at(sinf(wobble * 3.1f) * .02f * wobble, 0, z) * ry(topTilt);
	s.box(topM, {0, 0, .048f}, {.32f, .32f, .095f}, 0xd9994a);
	s.box(topM, {0, 0, .098f}, {.26f, .26f, .025f}, 0xe5ab5e);
	// Sesame seeds
	s.box(topM, {-.06f, .05f, .112f}, {.025f, .018f, .012f}, 0xfff5d6);
	s.box(topM, {.06f, -.04f, .112f}, {.025f, .018f, .012f}, 0xfff5d6);
	if (oliveTop) {
		s.box(topM, {0, 0, .145f}, {.018f, .018f, .09f}, 0xd9b37c);
		s.box(topM, {0, 0, .175f}, {.062f, .062f, .055f}, 0x8cc63f);
		s.box(topM, {0, 0, .185f}, {.026f, .026f, .026f}, 0xe8382c);
	}
	s.mat = prev;
}

inline void referee_flag_prop(Props& s, M handM, int col = 0xf4f6f9) {
	int prev = s.mat;
	s.mat = 0;
	s.box(handM, {.03f, 0, .18f}, {.026f, .026f, .42f}, 0x2a2e38);
	s.box(handM, {.03f, .11f, .30f}, {.020f, .20f, .16f}, col);
	s.box(handM, {.03f, .06f, .34f}, {.024f, .08f, .07f}, 0x1d2028);
	s.box(handM, {.03f, .16f, .26f}, {.024f, .08f, .07f}, 0x1d2028);
	s.mat = prev;
}

inline void confetti_burst(Props& s, V origin, float dt) {
	if (dt < 0.f || dt > 2.5f) return;
	int prev = s.mat;
	s.mat = 0;
	int cols[5] = {0xff4a6a, 0xffd433, 0x3be881, 0x38d9ff, 0xc964ff};
	for (int k = 0; k < 72; k++) {
		float ang = k * 2.39996f;
		float spd = .52f + .22f * (k % 7);
		float vz = 1.95f + .35f * (k % 5);
		float x = origin.x + cosf(ang) * spd * dt;
		float y = origin.y + sinf(ang) * spd * dt;
		float z = origin.z + vz * dt - 3.6f * dt * dt;
		if (z < .04f) continue;
		s.box(at(x, y, z) * ry(dt * 6.f + k) * rz(dt * 4.f), {}, {.048f, .036f, .016f}, cols[k % 5]);
	}
	s.mat = prev;
}

inline void laser_grid_prop(Props& s, M m, bool active, bool alarmFlash, float t) {
	int prev = s.mat;
	s.mat = 6;
	// Four corner security emitters
	for (int sx : {-1, 1}) {
		s.box(m * at(sx * 1.15f, 0, .80f), {}, {.10f, .10f, 1.60f}, 0x2a313d);
		s.box(m * at(sx * 1.15f, -.05f, 1.56f), {}, {.12f, .12f, .10f}, alarmFlash ? ((int(t * 8.f) % 2) ? 0xff2424 : 0x450d0d) : 0x1ee6b5, 2);
	}
	if (active) {
		int beamCol = alarmFlash ? 0xff2424 : 0xff3b3b;
		float zs[4] = {.28f, .62f, .96f, 1.32f};
		for (int i = 0; i < 4; i++) {
			float pulse = .020f + .006f * sinf(t * 14.f + i);
			s.box(m * at(0, 0, zs[i]), {}, {2.22f, pulse, pulse}, beamCol, 2);
		}
	}
	s.mat = prev;
}

inline void trap_cage_prop(Props& s, M m, float dropProg) {
	int prev = s.mat;
	s.mat = 6;
	float zOff = mix(2.35f, 0.f, clamp(dropProg, 0.f, 1.f));
	M cm = m * at(0, 0, zOff);
	// Top & bottom square steel rings
	for (float rzPos : {0.06f, 1.56f}) {
		s.box(cm, {0, -.46f, rzPos}, {.96f, .05f, .06f}, 0x8f99a8);
		s.box(cm, {0, .46f, rzPos}, {.96f, .05f, .06f}, 0x8f99a8);
		s.box(cm, {-.46f, 0, rzPos}, {.05f, .96f, .06f}, 0x8f99a8);
		s.box(cm, {.46f, 0, rzPos}, {.05f, .96f, .06f}, 0x8f99a8);
	}
	// Vertical cage bars
	for (int i = -2; i <= 2; i++) {
		float p = i * .22f;
		s.box(cm, {p, -.46f, .81f}, {.032f, .032f, 1.48f}, 0xb5bec9);
		s.box(cm, {p, .46f, .81f}, {.032f, .032f, 1.48f}, 0xb5bec9);
		s.box(cm, {-.46f, p, .81f}, {.032f, .032f, 1.48f}, 0xb5bec9);
		s.box(cm, {.46f, p, .81f}, {.032f, .032f, 1.48f}, 0xb5bec9);
	}
	s.mat = prev;
}

inline void vault_keypad_prop(Props& s, M m, bool errorRed, float t) {
	int prev = s.mat;
	s.mat = 6;
	s.box(m, {0, 0, .52f}, {.14f, .14f, 1.04f}, 0x394250);
	s.box(m, {0, -.04f, 1.06f}, {.24f, .20f, .26f}, 0x1e242d);
	s.box(m, {0, -.14f, 1.12f}, {.16f, .03f, .07f}, errorRed ? ((int(t * 10.f) % 2) ? 0xff2222 : 0x550808) : 0x22f09a, 2);
	for (int r = 0; r < 2; r++) {
		for (int c = 0; c < 3; c++) {
			s.box(m, {-.05f + c * .05f, -.14f, 1.03f - r * .05f}, {.035f, .03f, .035f}, 0xc7d2de);
		}
	}
	s.mat = prev;
}

inline void ghost_pepper_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {0, 0, .05f}, {.06f, .06f, .11f}, 0xe61c1c);
	s.box(m * ry(.28f), {.02f, 0, -.02f}, {.04f, .04f, .07f}, 0xc41212);
	s.box(m, {0, 0, .12f}, {.022f, .022f, .05f}, 0x2fa63a);
	s.mat = prev;
}

inline void chicken_bucket_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {0, 0, .12f}, {.26f, .26f, .24f}, 0xf7f5f0);
	s.box(m, {0, 0, .12f}, {.27f, .12f, .20f}, 0xe02828);
	s.box(m, {0, 0, .12f}, {.12f, .27f, .20f}, 0xe02828);
	s.box(m, {0, 0, .25f}, {.22f, .22f, .07f}, 0xd68528);
	s.box(m, {-.05f, .04f, .28f}, {.10f, .08f, .06f}, 0xe69835);
	s.mat = prev;
}

inline void steam_jet_prop(Props& s, M headM, float sideSign, float t, float intensity) {
	if (intensity < .02f) return;
	int prev = s.mat;
	s.mat = 0;
	for (int k = 0; k < 10; k++) {
		float cyc = fmodf(t * 2.6f + k * 0.10f, 1.f);
		float d = (.14f + cyc * .95f) * intensity;
		float puff = (.075f + cyc * .14f) * intensity;
		float rise = cyc * .30f;
		M pm = headM * at(0, sideSign * (.24f + d), .02f + rise + .05f * sinf(k * 2.1f + t * 12.f));
		s.box(pm * ry(t * 4.f + k), {}, {puff, puff, puff}, (k % 2 == 0) ? 0xffffff : 0xb8ebff);
	}
	s.mat = prev;
}

inline void boiling_lake_geyser(Props& s, V origin, float t, float intensity) {
	if (intensity < .02f) return;
	int prev = s.mat;
	s.mat = 0;
	for (int k = 0; k < 28; k++) {
		float ang = k * 2.39996f + t * 3.f;
		float cyc = fmodf(t * 1.9f + (k % 7) * 0.14f, 1.f);
		float h = cyc * 2.55f * intensity;
		float spread = .12f + cyc * .34f;
		float sz = .09f + .08f * sinf(cyc * 3.14f);
		int c = (k % 4 == 0) ? 0xffa833 : (k % 3 == 0) ? 0xffffff : 0x7ae2ff;
		s.box(at(origin.x + cosf(ang) * spread, origin.y + sinf(ang) * spread, origin.z + h) * rz(t * 4.f), {}, {sz, sz, sz * 1.3f}, c);
	}
	s.mat = prev;
}

inline void wedding_cake_prop(Props& s, M m, float wobble = 0.f) {
	int prev = s.mat;
	s.mat = 0;
	// Silver cake board
	s.box(m, {0, 0, .016f}, {.48f, .48f, .032f}, 0xdce4ed);
	M t1 = m * ry(wobble * .08f);
	s.box(t1, {0, 0, .095f}, {.40f, .40f, .13f}, 0xfff8f0);
	s.box(t1, {0, 0, .045f}, {.42f, .42f, .025f}, 0xff80a8); // pink ribbon
	M t2 = m * at(0, 0, .16f) * ry(wobble * .14f);
	s.box(t2, {0, 0, .075f}, {.30f, .30f, .13f}, 0xfffaf4);
	s.box(t2, {0, 0, .025f}, {.32f, .32f, .024f}, 0xff80a8);
	M t3 = m * at(0, 0, .29f) * ry(wobble * .22f);
	s.box(t3, {0, 0, .065f}, {.20f, .20f, .11f}, 0xffffff);
	s.box(t3, {0, 0, .022f}, {.22f, .22f, .022f}, 0xff80a8);
	s.box(t3, {0, 0, .155f}, {.045f, .045f, .065f}, 0xffd433); // gold topper
	s.mat = prev;
}

inline void fishing_rod_prop(Props& s, M handM, float bendAngle, V lureWorld, bool drawLine) {
	int prev = s.mat;
	s.mat = 0;
	M rodBase = handM * ry(.65f + bendAngle * .55f);
	s.box(rodBase, {0, 0, .28f}, {.038f, .038f, .56f}, 0x2a313b);
	s.box(rodBase, {.04f, 0, .14f}, {.055f, .055f, .07f}, 0xd6b038); // gold reel
	M tipM = rodBase * at(0, 0, .56f) * ry(bendAngle * .65f);
	s.box(tipM, {0, 0, .22f}, {.022f, .022f, .44f}, 0xe64833);
	V tipW = tipM.p + tipM.z * .44f;
	if (drawLine) {
		M id;
		s.beam(id, tipW, lureWorld, .010f, .010f, 0xf2f7ff);
	}
	s.mat = prev;
}

inline void giant_fish_prop(Props& s, M m, float flopPhase) {
	int prev = s.mat;
	s.mat = 0;
	M fm = m * ry(.15f * sinf(flopPhase * 12.f));
	s.box(fm, {0, 0, 0}, {.54f, .22f, .32f}, 0xff7b2b); // vivid giant salmon body
	s.box(fm, {.04f, 0, -.06f}, {.42f, .20f, .12f}, 0xffe8c2); // belly
	s.box(fm, {0, 0, .19f}, {.18f, .04f, .12f}, 0x2bb8a8); // dorsal fin
	s.box(fm * rz(.25f * sinf(flopPhase * 14.f)), {-.34f, 0, 0}, {.18f, .04f, .28f}, 0x2bb8a8); // tail
	for (int sy : {-1, 1}) {
		s.box(fm, {.20f, sy * .115f, .06f}, {.07f, .025f, .07f}, 0xffffff);
		s.box(fm, {.21f, sy * .128f, .06f}, {.038f, .016f, .038f}, 0x161922);
	}
	s.mat = prev;
}

inline void soggy_boot_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {.04f, 0, .06f}, {.28f, .16f, .12f}, 0x4b6e3c);
	s.box(m, {-.04f, 0, .19f}, {.16f, .15f, .24f}, 0x5c824a);
	s.box(m, {.04f, 0, .01f}, {.29f, .17f, .03f}, 0x2b3626);
	s.mat = prev;
}

inline void skateboard_prop(Props& s, M m, float spin = 0.f) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {0, 0, .085f}, {.66f, .22f, .035f}, 0x1f2630);
	s.box(m, {0, 0, .068f}, {.62f, .21f, .022f}, 0xff5a2b);
	for (int sx : {-1, 1}) {
		s.box(m, {sx * .20f, 0, .048f}, {.045f, .18f, .035f}, 0xa7b3c2);
		for (int sy : {-1, 1}) {
			s.box(m * at(sx * .20f, sy * .10f, .032f) * ry(spin), {}, {.065f, .040f, .065f}, 0x35e3cf);
		}
	}
	s.mat = prev;
}

inline void delivery_pizza_box_prop(Props& s, M m, float openAng = 0.f) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {0, 0, .025f}, {.42f, .42f, .05f}, 0xead6b3); // bottom box
	// Hot pepperoni pizza inside
	s.box(m, {0, 0, .055f}, {.35f, .35f, .022f}, 0xffc633);
	s.box(m, {-.08f, .06f, .070f}, {.07f, .07f, .014f}, 0xd62424);
	s.box(m, {.08f, -.05f, .070f}, {.07f, .07f, .014f}, 0xd62424);
	s.box(m, {.04f, .08f, .070f}, {.06f, .06f, .014f}, 0xd62424);
	// Hinged lid
	M lid = m * at(-.21f, 0, .052f) * ry(-openAng) * at(.21f, 0, .012f);
	s.box(lid, {0, 0, 0}, {.43f, .43f, .024f}, 0xf4e3c5);
	s.box(lid, {0, 0, .014f}, {.26f, .26f, .012f}, 0xe6352b);
	s.mat = prev;
}

inline void foam_pit_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 0;
	// Surrounding safety rim
	s.box(m, {0, 0, .18f}, {1.65f, 1.45f, .36f}, 0x263242);
	int fCols[4] = {0x38d9ff, 0xffd433, 0xff5a79, 0x3be881};
	for (int x = -3; x <= 3; x++) {
		for (int y = -2; y <= 2; y++) {
			int idx = (x * 7 + y * 3 + 40) % 4;
			float jz = .36f + .04f * float((x + y + 10) % 3);
			s.box(m * at(x * .20f, y * .22f, jz) * rz(.25f * x + .3f * y), {}, {.19f, .19f, .19f}, fCols[idx]);
		}
	}
	s.mat = prev;
}

// ==============================================================================
// NEW EP016-EP020 PROPS
// ==============================================================================

inline void ice_cream_cart_prop(Props& s, M m, float wheelSpin, float lidOpen = 0.f) {
	int prev = s.mat;
	s.mat = 0;
	// Pastel mint & strawberry voxel cart body
	s.box(m, {0, 0, .44f}, {.86f, .58f, .52f}, 0xfff5f8);
	s.box(m, {0, 0, .28f}, {.88f, .60f, .16f}, 0xff6b95);
	s.box(m, {0, 0, .68f}, {.90f, .62f, .06f}, 0x5ce0c8);
	// Shaved-ice snow bin inside top + hinged silver freezer lid
	s.box(m, {.08f, 0, .71f}, {.56f, .46f, .06f}, 0xdff7ff);
	M lid = m * at(-.20f, 0, .72f) * ry(-lidOpen) * at(.22f, 0, .015f);
	s.box(lid, {}, {.46f, .48f, .03f}, 0xd5dee8);
	// Push handlebar on -X side
	s.box(m, {-.52f, -.22f, .66f}, {.18f, .04f, .04f}, 0x8a95a3);
	s.box(m, {-.52f,  .22f, .66f}, {.18f, .04f, .04f}, 0x8a95a3);
	s.box(m, {-.60f, 0, .66f}, {.045f, .48f, .045f}, 0xe6352b);
	// Big spoked cart wheels
	for (int sy : {-1, 1}) {
		M wm = m * at(.10f, sy * .33f, .20f) * ry(wheelSpin);
		s.box(wm, {}, {.36f, .05f, .36f}, 0x303640);
		s.box(wm, {}, {.24f, .06f, .24f}, 0xfff2d6);
		s.box(wm, {}, {.08f, .07f, .38f}, 0xff6b95);
	}
	s.box(m, {-.34f, 0, .10f}, {.08f, .08f, .20f}, 0x5c6470); // rear caster leg
	// Tall cheerful umbrella well above character heads (z = 1.98)
	s.box(m, {.22f, .20f, 1.32f}, {.038f, .038f, 1.28f}, 0xd9e1eb);
	for (int k = -2; k <= 2; k++) {
		s.box(m, {.22f + k * .22f, .20f, 1.98f}, {.22f, .96f, .10f}, (k % 2 == 0) ? 0xff4d79 : 0xffffff);
	}
	s.mat = prev;
}

inline void popsicle_prop(Props& s, M m, int col = 0xff4d79) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {0, 0, .04f}, {.03f, .018f, .09f}, 0xd9a76a); // wood stick
	s.box(m, {0, 0, .15f}, {.095f, .048f, .16f}, col);
	s.box(m, {0, 0, .22f}, {.097f, .050f, .035f}, 0xfff7fa);
	s.mat = prev;
}

inline void wheel_chock_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {0, 0, .035f}, {.16f, .14f, .07f}, 0xffcc1a);
	s.box(m, {-.03f, 0, .085f}, {.09f, .14f, .05f}, 0xe6b000);
	s.mat = prev;
}

inline void fridge_prop(Props& s, M m, float doorAng) {
	int prev = s.mat;
	s.mat = 6;
	// Outer stainless cabinet (hollow front so Bruno fits inside!)
	s.box(m, {0, .38f, 1.04f}, {1.06f, .10f, 2.08f}, 0xc8d2de);  // back wall
	s.box(m, {-.49f, 0, 1.04f}, {.08f, .84f, 2.08f}, 0xb6c1cf); // left wall
	s.box(m, { .49f, 0, 1.04f}, {.08f, .84f, 2.08f}, 0xb6c1cf); // right wall
	s.box(m, {0, 0, 2.03f}, {1.06f, .84f, .10f}, 0xc8d2de);     // top
	s.box(m, {0, 0, .05f}, {1.06f, .84f, .10f}, 0x8f9aa8);      // base
	// Warm golden glowing interior back panel when open!
	if (doorAng > .05f) {
		s.box(m, {0, .31f, 1.05f}, {.88f, .03f, 1.84f}, 0xffe484, 2);
		s.box(m, {0, .05f, 1.38f}, {.88f, .62f, .04f}, 0xe6f4ff); // upper glass shelf
	}
	// Hinged heavy fridge door swinging open around right front corner (+0.48, -0.40)
	M dm = m * at(.48f, -.40f, 0.f) * rz(doorAng) * at(-.48f, 0.f, 0.f);
	s.box(dm, {0, 0, 1.04f}, {1.02f, .08f, 2.04f}, 0xdce4ee);
	s.box(dm, {-.38f, -.06f, 1.10f}, {.045f, .05f, .68f}, 0x8d99a8); // door handle
	s.mat = prev;
}

inline void midnight_sandwich_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {0, 0, .012f}, {.32f, .32f, .024f}, 0xf5f7fa); // plate
	float z = .025f;
	int layers[7] = {0xdba25a, 0x52c443, 0xe85a70, 0xffcc29, 0xdba25a, 0x52c443, 0xdba25a};
	for (int i = 0; i < 7; i++) {
		float h = (i % 4 == 0 || i == 6) ? .034f : .022f;
		s.box(m, {0, 0, z + h * .5f}, {.24f, .24f, h}, layers[i]);
		z += h;
	}
	s.box(m, {0, 0, z + .04f}, {.016f, .016f, .08f}, 0xd9b37c);
	s.box(m, {0, 0, z + .07f}, {.048f, .048f, .045f}, 0x7ac43b);
	s.mat = prev;
}

inline void squeaky_duck_prop(Props& s, M m, float squish = 0.f) {
	int prev = s.mat;
	s.mat = 0;
	float szZ = max(.35f, 1.f - squish * .52f);
	float szW = 1.f + squish * .28f;
	s.box(m, {0, 0, .065f * szZ}, {.17f * szW, .14f * szW, .12f * szZ}, 0xffd61a);
	s.box(m, {.05f, 0, .145f * szZ}, {.10f * szW, .10f * szW, .095f * szZ}, 0xffe033);
	s.box(m, {.115f * szW, 0, .135f * szZ}, {.05f, .06f, .032f}, 0xff6e1a); // orange bill
	for (int sy : {-1, 1}) {
		s.box(m, {.08f, sy * .052f * szW, .158f * szZ}, {.018f, .016f, .020f}, 0x181820);
	}
	s.mat = prev;
}

inline void sushi_plate_prop(Props& s, M m, int plateCol, bool isWasabiBomb, float clocheLift = -1.f) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {0, 0, .018f}, {.28f, .28f, .036f}, plateCol);
	s.box(m, {0, 0, .038f}, {.22f, .22f, .014f}, 0xf7f8fa);
	if (!isWasabiBomb) {
		// Twin Golden Shrimp / Salmon Nigiri
		for (int sy : {-1, 1}) {
			s.box(m, {0, sy * .055f, .065f}, {.15f, .065f, .048f}, 0xffffff);
			s.box(m, {0, sy * .055f, .100f}, {.17f, .072f, .032f}, 0xff7038);
			s.box(m, {0, sy * .055f, .085f}, {.04f, .076f, .072f}, 0x1d2b22); // nori band
		}
	} else {
		// Radioactive Neon Green Wasabi Volcano Cone!
		s.box(m, {0, 0, .085f}, {.18f, .18f, .09f}, 0x5cd63a);
		s.box(m, {0, 0, .155f}, {.13f, .13f, .07f}, 0x76ed4e);
		s.box(m, {0, 0, .205f}, {.07f, .07f, .05f}, 0x9eff6e, 2);
	}
	if (clocheLift >= 0.f) {
		s.mat = 6;
		M cm = m * at(0, 0, .045f + clocheLift);
		s.box(cm, {0, 0, .08f}, {.26f, .26f, .16f}, 0xffca2b);
		s.box(cm, {0, 0, .175f}, {.18f, .18f, .04f}, 0xffe066);
		s.box(cm, {0, 0, .215f}, {.05f, .05f, .045f}, 0xfff2a6);
	}
	s.mat = prev;
}

inline void teapot_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {0, 0, .09f}, {.18f, .18f, .17f}, 0x266e57);
	s.box(m, {0, 0, .185f}, {.11f, .11f, .03f}, 0x1c5240);
	s.box(m * ry(.45f), {.11f, 0, .07f}, {.08f, .04f, .04f}, 0x266e57); // spout
	s.box(m, {-.11f, 0, .10f}, {.05f, .035f, .11f}, 0x1c5240);          // handle
	s.mat = prev;
}

inline void bubblegum_pack_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {0, 0, .07f}, {.12f, .06f, .16f}, 0xff3d8b);
	s.box(m, {0, 0, .09f}, {.125f, .064f, .05f}, 0xffe033);
	s.box(m, {0, 0, .165f}, {.09f, .04f, .04f}, 0xff9ec7);
	s.mat = prev;
}

inline void pink_bubble_prop(Props& s, V center, float radius) {
	if (radius < .02f) return;
	int prev = s.mat;
	s.mat = 0;
	float d = radius * 2.f;
	s.box(M(center), {}, {d, d * .74f, d * .74f}, 0xff5e9e);
	s.box(M(center), {}, {d * .74f, d, d * .74f}, 0xff5e9e);
	s.box(M(center), {}, {d * .74f, d * .74f, d}, 0xff5e9e);
	s.box(M(center), {}, {d * .88f, d * .88f, d * .88f}, 0xff70ac);
	// Glossy white highlight voxel facing camera (-Y, +Z)
	s.box(M(center), {-.26f * radius, -.78f * radius, .38f * radius}, {radius * .26f, radius * .12f, radius * .26f}, 0xfff5fa, 2);
	s.mat = prev;
}

inline void pool_floatie_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 0;
	// Giant sunny pink-frosted donut pool ring (1.18m outer)
	s.box(m, {0, -.42f, .10f}, {1.08f, .28f, .22f}, 0xf2ad5e);
	s.box(m, {0,  .42f, .10f}, {1.08f, .28f, .22f}, 0xf2ad5e);
	s.box(m, {-.42f, 0, .10f}, {.28f, 1.08f, .22f}, 0xf2ad5e);
	s.box(m, { .42f, 0, .10f}, {.28f, 1.08f, .22f}, 0xf2ad5e);
	// Pink icing top + sprinkles!
	s.box(m, {0, -.42f, .21f}, {1.10f, .30f, .06f}, 0xff5a92);
	s.box(m, {0,  .42f, .21f}, {1.10f, .30f, .06f}, 0xff5a92);
	s.box(m, {-.42f, 0, .21f}, {.30f, 1.10f, .06f}, 0xff5a92);
	s.box(m, { .42f, 0, .21f}, {.30f, 1.10f, .06f}, 0xff5a92);
	s.box(m, {0, 0, .06f}, {.62f, .62f, .08f}, 0xe69c4c); // inner seat floor
	s.mat = prev;
}

inline void diving_board_prop(Props& s, M m, float flexAng = 0.f) {
	int prev = s.mat;
	s.mat = 0;
	s.box(m, {-.45f, 0, .14f}, {.42f, .54f, .28f}, 0xe8eef5); // concrete stand
	s.box(m, {.02f, 0, .14f}, {.16f, .36f, .26f}, 0xffcc1a);  // yellow coil spring fulcrum
	M plank = m * at(-.35f, 0, .29f) * ry(flexAng) * at(.68f, 0, 0);
	s.box(plank, {}, {1.45f, .48f, .065f}, 0x29b6f6);
	s.box(plank, {.64f, 0, .036f}, {.14f, .49f, .016f}, 0xffffff); // tip grip stripe
	s.mat = prev;
}
