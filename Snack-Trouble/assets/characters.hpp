#pragma once
#include "voxel_core.hpp"

struct CharAnchors {
	M head;
	M handL; // s = +1 (left side)
	M handR; // s = -1 (right side)
};

struct CharExpr {
	float mouthOpen = 0.f;  // 0..1 driven by real voice envelope
	float eyeX = 0.f;       // -1..+1 horizontal pupil gaze (+ = char's left / screen right when facing -Y)
	float eyeY = 0.f;       // -1..+1 vertical pupil gaze (+ = up, - = down)
	float blink = 0.f;      // 0..1 explicit eyelid close (auto-blinks added smoothly when 0)
	float browLift = 0.f;   // -1..+1 raise/lower brows
	float browAsym = 0.f;   // -1..+1 one-brow cocked smirk
	float headRoll = 0.f;   // radians head tilt side-to-side
	float squash = 0.f;     // -0.15..+0.15 subtle squash/stretch
	float shiver = 0.f;     // 0..1 high-freq terrified tremble
	float blushBoost = 0.f; // 0..1 extra rosy cheeks
	int messStyle = 0;      // 0 = whipped cream, 1 = white flour coating, 2 = pizza marinara/cheese/pepperoni
	float pepSlide = 0.f;   // 0..1 pepperoni sliding down over Jax's nose
	float heatRed = 0.f;    // 0..1 spicy red face glow
};

// Modern sunlit voxel kitchen with mint-green cabinets, quartz island (top z = 0.92), window & right doorway
inline void kitchen_set(Props& s, bool showSunParticles = true) {
	M I;
	int prevMat = s.mat;

	// 1. Light oak hardwood floor planks (top z = 0.0)
	s.mat = 1;
	for (int i = -6; i <= 6; i++) {
		for (int j = -4; j <= 5; j++) {
			int c = ((i + j) & 1) ? 0xd8a872 : 0xcf9b63;
			s.box(I, {i * .8f, j * .9f, -.08f}, {.794f, .894f, .16f}, c);
		}
	}

	// 2. White quartz kitchen island centered at (0, 0), top exact z = 0.86
	s.mat = 0;
	s.box(I, {0.f, 0.f, .39f}, {2.18f, .76f, .78f}, 0x8bc6b2);
	for (float dx : {-.68f, 0.f, .68f}) {
		s.box(I, {dx, -.385f, .40f}, {.58f, .025f, .64f}, 0x74b29d);
		s.box(I, {dx + .21f, -.402f, .52f}, {.03f, .025f, .14f}, 0xd2d8de);
	}
	// Thick crisp white quartz countertop (z: 0.78 -> 0.86)
	s.mat = 4;
	s.box(I, {0.f, 0.f, .82f}, {2.30f, .86f, .08f}, 0xfaf7f0);
	s.box(I, {0.f, -.43f, .82f}, {2.30f, .016f, .082f}, 0xebe6db);

	// 3. Back wall (y = +2.35) with bright window & open hallway on right (x = +2.25..3.45)
	s.mat = 0;
	// Left wall section (x: -4.2 .. -1.45)
	s.box(I, {-2.82f, 2.35f, 1.85f}, {2.75f, .20f, 3.70f}, 0xf4f0e6);
	// Under-window wall (x: -1.45 .. +0.35, z: 0 .. 1.28)
	s.box(I, {-.55f, 2.35f, .64f}, {1.80f, .20f, 1.28f}, 0xf4f0e6);
	// Above-window header (x: -1.45 .. +0.35, z: 2.84 .. 3.70)
	s.box(I, {-.55f, 2.35f, 3.27f}, {1.80f, .20f, .86f}, 0xf4f0e6);
	// Pillar between window and doorway (x: +0.35 .. +2.15)
	s.box(I, {1.25f, 2.35f, 1.85f}, {1.80f, .20f, 3.70f}, 0xf4f0e6);
	// Doorway header (x: +2.15 .. +3.45, z: 2.35 .. 3.70)
	s.box(I, {2.80f, 2.35f, 3.02f}, {1.30f, .20f, 1.35f}, 0xf4f0e6);
	// Far right wall (x: +3.45 .. +5.2)
	s.box(I, {4.32f, 2.35f, 1.85f}, {1.75f, .20f, 3.70f}, 0xf4f0e6);

	// Side walls & shaded non-shadow-casting ceiling (flag = 4)
	s.box(I, {-4.10f, .2f, 1.85f}, {.22f, 5.2f, 3.70f}, 0xeee9dc);
	s.box(I, {4.50f, .2f, 1.85f}, {.22f, 5.2f, 3.70f}, 0xeee9dc);
	s.box(I, {0.f, -.2f, 3.55f}, {9.2f, 6.2f, .20f}, 0xf5f1e8, 4);

	// Bright sunlit window frame + mullions (glass transparent = open to sky & voxel tree)
	s.mat = 1;
	s.box(I, {-.55f, 2.35f, 1.30f}, {1.84f, .24f, .06f}, 0xffffff);
	s.box(I, {-.55f, 2.35f, 2.82f}, {1.84f, .24f, .06f}, 0xffffff);
	s.box(I, {-1.45f, 2.35f, 2.06f}, {.07f, .24f, 1.56f}, 0xffffff);
	s.box(I, {.35f, 2.35f, 2.06f}, {.07f, .24f, 1.56f}, 0xffffff);
	s.box(I, {-.55f, 2.35f, 2.06f}, {.045f, .18f, 1.50f}, 0xfbfaf6);
	s.box(I, {-.55f, 2.35f, 2.10f}, {1.78f, .18f, .045f}, 0xfbfaf6);

	// Outdoor sunlit lawn & voxel tree moved well outside window sightlines (x = -2.35)
	s.mat = 5;
	s.box(I, {-3.5f, 6.5f, -.32f}, {10.f, 5.5f, .5f}, 0x7cb84b);
	s.box(I, {-2.35f, 4.6f, 1.6f}, {.32f, .32f, 2.4f}, 0x6b422a);
	for (int k = 0; k < 6; k++) {
		s.box(I, {-2.35f + (k % 3 - 1) * .48f, 4.6f + (k / 3) * .32f, 2.55f + (k % 2) * .38f}, {.95f, .92f, .92f}, k % 2 ? 0x69ad45 : 0x82c251);
	}
	// Soft leafy hedge peeking low along bottom edge of window (z ~ 1.38)
	for (int i = -3; i <= 1; i++) {
		s.box(I, {i * .42f, 3.2f, 1.25f}, {.46f, .42f, .36f}, (i & 1) ? 0x5ca444 : 0x72b94d);
	}

	// Mint-green upper & lower back wall cabinets + counter (x: -3.2 .. -1.65 & +0.48 .. +2.05)
	s.mat = 0;
	for (float cx : {-2.42f, 1.26f}) {
		s.box(I, {cx, 1.98f, .45f}, {1.50f, .56f, .90f}, 0x82bfa9);
		s.box(I, {cx, 1.98f, .92f}, {1.54f, .60f, .06f}, 0xf8f5ee);
		s.box(I, {cx, 2.06f, 2.55f}, {1.50f, .40f, 1.02f}, 0x8bc6b2);
		for (float dx : {-.36f, .36f}) {
			s.box(I, {cx + dx, 1.85f, 2.55f}, {.66f, .025f, .90f}, 0x71ae9a);
			s.box(I, {cx + dx - .24f, 1.83f, 2.24f}, {.028f, .025f, .12f}, 0xd2d8de);
		}
	}
	// Decorative potted plant + toaster on back counter for lived-in depth
	s.box(I, {1.55f, 1.94f, 1.04f}, {.18f, .18f, .18f}, 0xc86b42);
	s.mat = 5;
	s.box(I, {1.55f, 1.94f, 1.20f}, {.26f, .24f, .22f}, 0x529944);
	s.mat = 6;
	s.box(I, {-2.15f, 1.94f, 1.05f}, {.26f, .20f, .20f}, 0xd4dce2);

	// Hallway warm backdrop + indoor wood floor behind doorway (x: +2.0..+4.2, y: 2.3..4.2)
	s.mat = 1;
	s.box(I, {3.0f, 3.25f, -.08f}, {2.6f, 2.0f, .16f}, 0xcfa06b);
	s.mat = 0;
	s.box(I, {3.0f, 4.10f, 1.85f}, {2.8f, .2f, 3.7f}, 0xebd9be);
	s.box(I, {2.02f, 3.25f, 1.85f}, {.18f, 1.9f, 3.7f}, 0xe5d2b5);
	s.box(I, {3.52f, 3.25f, 1.85f}, {.18f, 1.9f, 3.7f}, 0xe5d2b5);
	s.box(I, {2.15f, 2.35f, 1.2f}, {.08f, .24f, 2.36f}, 0x8c5a3c);
	s.box(I, {3.42f, 2.35f, 1.2f}, {.08f, .24f, 2.36f}, 0x8c5a3c);
	s.box(I, {2.78f, 2.35f, 2.36f}, {1.36f, .24f, .08f}, 0x8c5a3c);

	// Soft warm floating dust motes confined near sunny window rays (never blocking character faces)
	if (showSunParticles) {
		for (int i = 0; i < 22; i++) {
			float x = -1.4f + (i % 6) * .36f + .12f * sinf(s.t * 1.2f + i);
			float y = 1.35f + (i / 6) * .22f;
			float z = 1.85f + .95f * fabsf(sinf(i * 1.7f + s.t * .45f));
			s.box(I, {x, y, z}, {.015f, .015f, .015f}, 0xffe89e, 1);
		}
	}
	s.mat = prevMat;
}

// Chocolate layer cake with strawberries on a white plate (local z_bottom = 0, height = 0.25)
inline void cake_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 4;
	s.box(m, {0, 0, .012f}, {.38f, .38f, .024f}, 0xffffff);
	s.mat = 6; // glossy chocolate frosting
	s.box(m, {0, 0, .062f}, {.29f, .29f, .08f}, 0x4b2416);
	s.box(m, {0, 0, .122f}, {.27f, .27f, .065f}, 0x5d2e1c);
	s.box(m, {0, 0, .178f}, {.28f, .28f, .055f}, 0x4b2416);
	s.box(m, {0, 0, .208f}, {.24f, .24f, .020f}, 0x6c3520);
	// Bright red strawberries + cream dollops on top
	s.mat = 0;
	for (int i = 0; i < 5; i++) {
		float a = i * tau / 5.f;
		float sx = cosf(a) * .075f, sy = sinf(a) * .075f;
		s.box(m, {sx, sy, .225f}, {.046f, .046f, .022f}, 0xfff8eb);
		s.box(m, {sx, sy, .250f}, {.044f, .044f, .046f}, 0xea2538);
		s.box(m, {sx, sy, .277f}, {.024f, .024f, .012f}, 0x489a38);
	}
	s.box(m, {0, 0, .254f}, {.052f, .052f, .054f}, 0xeb283a);
	s.mat = prev;
}

// Original red-and-white prank box with top pressure plate (bottom z = 0, top plate z = 0.16)
inline float prank_box_prop(Props& s, M m, float flash = 0.f, float swell = 0.f) {
	int prev = s.mat;
	float sc = 1.f + .16f * swell;
	int cRed = flash > .5f ? 0xff4942 : 0xe33028;
	int cWht = flash > .5f ? 0xfff3b0 : 0xfff8ec;
	int flagGlow = flash > .5f ? 2 : 0;
	s.mat = 0;
	s.box(m, {0, 0, .068f * sc}, {.42f * sc, .42f * sc, .136f * sc}, cRed, flagGlow);
	s.box(m, {0, 0, .068f * sc}, {.426f * sc, .14f * sc, .130f * sc}, cWht, flagGlow);
	s.box(m, {0, 0, .068f * sc}, {.14f * sc, .426f * sc, .130f * sc}, cWht, flagGlow);
	// Front "!" exclamation emblem facing -Y (camera)
	s.box(m, {0, -.218f * sc, .082f * sc}, {.044f * sc, .014f, .066f * sc}, 0xffd21a, 2);
	s.box(m, {0, -.218f * sc, .030f * sc}, {.044f * sc, .014f, .024f * sc}, 0xffd21a, 2);
	// Metallic top pressure plate
	s.mat = 6;
	float topZ = .148f * sc;
	s.box(m, {0, 0, topZ}, {.34f * sc, .34f * sc, .024f}, flash > .5f ? 0xff6248 : 0xcfd7df, flagGlow);
	s.mat = prev;
	return topZ + .012f; // exact resting Z for props on top
}

// Heavy terracotta brick (bottom z = 0, height = 0.095)
inline void brick_prop(Props& s, M m) {
	int prev = s.mat;
	s.mat = 3;
	s.box(m, {0, 0, .0475f}, {.22f, .12f, .095f}, 0xb54830);
	for (float dx : {-.055f, 0.f, .055f}) {
		s.box(m, {dx, 0, .089f}, {.032f, .056f, .014f}, 0x7d2d1d);
	}
	s.mat = prev;
}

// Silver prank remote with glowing red trigger button (grip center near 0,0,0)
inline void remote_prop(Props& s, M m, bool pressed = false) {
	int prev = s.mat;
	s.mat = 6;
	s.box(m, {0, 0, 0}, {.18f, .085f, .034f}, 0xd0d8e0);
	s.box(m, {.055f, 0, .021f}, {.045f, .045f, pressed ? .010f : .024f}, 0xff2b3a, 2);
	s.box(m, {.098f, 0, 0}, {.034f, .020f, .020f}, 0xff424f, 1);
	s.mat = prev;
}

// Dramatic 3D voxel whipped-cream + confetti burst at origin when prank box pops
inline void cream_burst(Props& s, V origin, float dt) {
	if (dt < 0.f || dt > 1.8f) return;
	int prev = s.mat;
	s.mat = 0;
	for (int k = 0; k < 110; k++) {
		float ang = k * 2.39996f;
		float spd = .75f + .28f * (k % 7);
		float vz = 2.6f + .48f * (k % 6);
		float x = origin.x + cosf(ang) * spd * dt;
		float y = origin.y + sinf(ang) * spd * dt - .22f * dt;
		float z = origin.z + vz * dt - 4.9f * dt * dt;
		if (z < .02f) continue;
		float sz = (k % 4 == 0) ? .088f : .058f;
		int c = (k % 6 == 0) ? 0xffe44d : (k % 8 == 0) ? 0xff5e84 : (k % 10 == 0) ? 0x4de2ff : (k % 2 ? 0xfffdf7 : 0xf4eee2);
		s.box(at(x, y, z) * ry(dt * 4.5f + k) * rz(dt * 3.f + k), {}, {sz, sz, sz * .85f}, c, k % 6 == 0 ? 2 : 0);
	}
	s.mat = prev;
}

// Generic stylized voxel person builder (charStyle: 0=Jax, 1=Bruno, 2=Maya, 3=Chef Marco)
inline CharAnchors voxel_guy(
	Props& s, M m,
	float heightScale,
	float pose,      // forward torso bend (+ leans forward)
	float feel,      // -1: terrified O-mouth, 0: neutral, +0.5: sneaky smirk, +1: big open laugh/grin, +2: deadpan flat glare
	float armL,      // left arm pitch (+ raises forward/up)
	float armR,      // right arm pitch (+ raises forward/up)
	float walk,      // <0 standing still, >=0 walk cycle
	float headYaw,
	float headPitch,
	float creamAmt,  // 0..1 face mess splats
	int charStyle,   // 0 = Jax, 1 = Bruno, 2 = Maya, 3 = Chef Marco
	CharExpr expr = {}
) {
	int prev = s.mat;
	s.mat = 2;
	float sc = heightScale;
	float sq = max(-.15f, min(.15f, expr.squash));
	float scZ = sc * (1.f + sq);
	float scW = sc * (1.f - .45f * sq);
	bool walking = walk >= 0.f;
	float cy = walk * tau;
	float bob = walking ? .024f * fabsf(cosf(cy)) : 0.f;
	float shiv = expr.shiver > .01f ? expr.shiver * .011f * sinf(s.t * 58.f) : 0.f;
	float shivA = expr.shiver > .01f ? expr.shiver * .06f * cosf(s.t * 52.f) : 0.f;

	// Character palette table (0=Jax, 1=Bruno, 2=Maya, 3=Chef Marco)
	auto mixHex = [](int a, int b, float k) {
		k = sat(k);
		int r = int(((a >> 16) & 255) * (1.f - k) + ((b >> 16) & 255) * k);
		int g = int(((a >> 8) & 255) * (1.f - k) + ((b >> 8) & 255) * k);
		int bl = int((a & 255) * (1.f - k) + (b & 255) * k);
		return (r << 16) | (g << 8) | bl;
	};
	int skin       = charStyle == 1 ? 0xd9966a : charStyle == 2 ? 0xffcaa0 : charStyle == 3 ? 0xe8a87c : 0xffbe8a;
	int blushBase  = charStyle == 1 ? 0xc27756 : charStyle == 2 ? 0xf78888 : charStyle == 3 ? 0xd6856e : 0xfb9074;
	int blush      = expr.blushBoost > .05f ? (charStyle == 1 ? 0xde6e58 : 0xff6b6b) : blushBase;
	if (expr.heatRed > .01f) {
		skin = mixHex(skin, 0xe82a20, expr.heatRed);
		blush = mixHex(blush, 0xff1111, expr.heatRed);
	}
	int topMain    = charStyle == 1 ? 0x157882 : charStyle == 2 ? 0xff5a79 : charStyle == 3 ? 0xf8f8f5 : 0xf4a924;
	int topDark    = charStyle == 1 ? 0x0e545c : charStyle == 2 ? 0xd93f5d : charStyle == 3 ? 0xdce2e8 : 0xd68814;
	int sleeveCol  = charStyle == 2 ? 0xfff6e8 : topMain;
	int pants      = charStyle == 1 ? 0x262b34 : charStyle == 2 ? 0x25344f : charStyle == 3 ? 0x232730 : 0x284162;
	int shoeMain   = charStyle == 1 ? 0x22262e : charStyle == 2 ? 0xfff2f6 : charStyle == 3 ? 0x1f232b : 0xf4f2ea;
	int shoeAccent = charStyle == 1 ? 0x157882 : charStyle == 2 ? 0xff5a79 : charStyle == 3 ? 0xdf2b2b : 0xff6a2b;
	int hairMain   = charStyle == 1 ? 0x221b20 : charStyle == 2 ? 0x2d1d29 : charStyle == 3 ? 0x3d2418 : 0x33221c;

	M h = m * at(shiv * .45f, shiv * .85f, (.68f + bob) * scZ);
	M torso = h * ry(pose * .42f + shiv * .8f);
	float wMult = charStyle == 1 ? 1.07f : charStyle == 2 ? 0.94f : charStyle == 3 ? 1.12f : 1.0f;

	auto B = [&](M a, float x, float y, float z, float sx, float sy, float sz, int c) {
		s.box(a, {x * scW, y * scW, z * scZ}, {sx * scW, sy * scW, sz * scZ}, c);
	};
	auto BF = [&](M a, float x, float y, float z, float sx, float sy, float sz, int c) {
		s.box(a, {x * scW, y * scW, z * scW}, {sx * scW, sy * scW, sz * scW}, c);
	};

	// Pelvis
	B(h, 0, 0, 0, .25f * wMult, .36f * wMult, .17f, pants);

	// Torso outfit per character
	B(torso, 0, 0, .24f, .27f * wMult, .40f * wMult, .42f, topMain);
	B(torso, 0, 0, .06f, .28f * wMult, .41f * wMult, .08f, topDark);
	if (charStyle == 0) {
		// Jax: hoodie pocket, hood collar behind neck, cream drawstrings
		B(torso, .14f, 0, .14f, .025f, .24f, .12f, topDark);
		B(torso, -.11f, 0, .40f, .19f, .43f, .17f, topDark);
		B(torso, .142f, -.07f, .33f, .02f, .02f, .14f, 0xfff0c8);
		B(torso, .142f, .07f, .33f, .02f, .02f, .14f, 0xfff0c8);
	} else if (charStyle == 1) {
		// Bruno: teal crewneck ribbed collar
		B(torso, 0, 0, .455f, .22f, .26f, .04f, topDark);
	} else if (charStyle == 2) {
		// Maya: coral varsity jacket with cream center snap placket & crisp collar
		B(torso, .142f, 0, .24f, .022f, .06f, .38f, 0xfff6e8);
		B(torso, 0, 0, .455f, .23f, .27f, .045f, 0xfff6e8);
	} else {
		// Chef Marco: double-breasted white chef coat + buttons + bright crimson neckerchief!
		for (int b = 0; b < 3; b++) {
			B(torso, .155f, -.065f, .14f + b * .09f, .020f, .024f, .024f, 0x2c333d);
			B(torso, .155f, .065f, .14f + b * .09f, .020f, .024f, .024f, 0x2c333d);
		}
		B(torso, .04f, 0, .452f, .26f, .32f, .055f, 0xdf2b2b);
		B(torso, .162f, .03f, .38f, .028f, .055f, .11f, 0xc92020);
	}

	// Legs + shoes (grounded accurately at z = 0 of m)
	for (int side : {-1, 1}) {
		float ph = walking ? fmodf(cy + (side == 1 ? pi : 0.f), tau) : 0.f;
		float footz = walking ? .085f * max(0.f, sinf(ph)) : 0.f;
		float footx = walking ? (ph < pi ? -.19f * cosf(ph) : .19f - .38f * (ph - pi) / pi) : 0.f;
		V hipLocal = {0, side * .105f * wMult * scW, 0};
		V ankleLocal = {footx * scW, side * .105f * wMult * scW, (.11f + footz) * sc - (.68f + bob) * scZ};
		V kneeLocal = (hipLocal + ankleLocal) * .5f + V((.03f + footz * .5f) * scW, 0, 0);
		s.beam(h, hipLocal, kneeLocal, .155f * scW, .155f * scW, pants);
		s.beam(h, kneeLocal, ankleLocal, .135f * scW, .135f * scW, pants);
		M foot = m * at(footx * scW, side * .105f * wMult * scW, footz * sc);
		s.box(foot, {.025f * scW, 0, .05f * sc}, {.26f * scW, .145f * scW, .10f * sc}, shoeMain);
		s.box(foot, {.025f * scW, 0, .016f * sc}, {.27f * scW, .152f * scW, .032f * sc}, 0xfaf8f2);
		s.box(foot, {-.02f * scW, 0, .065f * sc}, {.16f * scW, .15f * scW, .03f * sc}, shoeAccent);
	}

	// Arms + returned world hand transforms (inward hug when carrying prop cleanly)
	M handL, handR;
	for (int side : {-1, 1}) {
		float a = (side > 0 ? armL : armR) + (walking ? .45f * cosf(cy) * side : 0.f) + shivA * side;
		bool hugging = armL > .7f && armR > .7f;
		float inward = hugging ? -.22f * side : .10f * side;
		M shoulder = torso * at(0, side * (.245f * wMult * scW), .38f * scZ);
		M upper = shoulder * ry(-a) * rx(inward);
		BF(upper, 0, 0, -.10f, .13f, .13f, .23f, sleeveCol);
		float elbowBend = (side > 0 ? armL : armR) > .4f ? -.35f : -.18f;
		M fore = upper * at(0, 0, -.20f * scW) * ry(elbowBend);
		BF(fore, 0, 0, -.09f, .125f, .125f, .19f, sleeveCol);
		BF(fore, 0, 0, -.17f, .13f, .13f, .035f, topDark);
		BF(fore, 0, 0, -.22f, .112f, .112f, .10f, skin);
		M hand = fore * at(0, 0, -.24f * scW);
		if (side > 0) handL = hand;
		else handR = hand;
	}

	// Expressive voxel head (keeps proportional cube proportions via scW)
	M face = torso * at(.015f * scW, 0, .70f * scZ) * rz(headYaw) * ry(headPitch) * rx(expr.headRoll + shiv * 1.4f);
	BF(face, 0, 0, 0, .44f, .46f, .44f, skin);

	// Hair / Hats (0=Jax spikes, 1=Bruno buzz, 2=Maya twin pigtails, 3=Chef Marco puffy toque!)
	s.mat = 3;
	if (charStyle == 0) {
		BF(face, -.04f, 0, .17f, .46f, .50f, .17f, hairMain);
		BF(face, -.18f, 0, .01f, .13f, .47f, .28f, hairMain);
		for (int i = 0; i < 6; i++) {
			float yy = (i - 2.5f) * .076f;
			float hh = .075f + .028f * ((i * 3) % 3);
			BF(face, .16f, yy, .21f - hh * .22f, .14f, .078f, hh + .07f, i % 2 ? hairMain : 0x422b23);
		}
		BF(face, .22f, -.14f, .145f, .05f, .08f, .05f, hairMain);
	} else if (charStyle == 1) {
		BF(face, -.02f, 0, .20f, .448f, .468f, .08f, hairMain);
		BF(face, -.19f, 0, .06f, .085f, .465f, .24f, hairMain);
	} else if (charStyle == 2) {
		// Maya: parted dark espresso bangs + twin cute pigtails with pink hair ties!
		BF(face, -.02f, 0, .18f, .46f, .49f, .14f, hairMain);
		BF(face, -.19f, 0, .01f, .11f, .48f, .28f, hairMain);
		BF(face, .21f, -.12f, .16f, .06f, .18f, .08f, hairMain);
		BF(face, .21f, .12f, .16f, .06f, .18f, .08f, hairMain);
		for (int side : {-1, 1}) {
			s.mat = 0;
			BF(face, -.04f, side * .265f, .10f, .075f, .048f, .075f, 0xff6699); // pink hair tie
			s.mat = 3;
			BF(face, -.05f, side * .31f, -.04f, .11f, .10f, .26f, hairMain); // puffy pigtail
			BF(face, -.06f, side * .32f, -.19f, .09f, .085f, .10f, 0x3f2738);
		}
	} else {
		// Chef Marco: brown side hair + tall puffy pleated white voxel chef toque hat!
		BF(face, -.18f, 0, .05f, .10f, .468f, .22f, hairMain);
		s.mat = 0;
		BF(face, 0, 0, .235f, .46f, .48f, .10f, 0xf2f4f7);
		BF(face, -.01f, 0, .375f, .52f, .54f, .23f, 0xffffff);
		BF(face, -.01f, 0, .505f, .40f, .42f, .06f, 0xf4f6f9);
	}

	// Natural blinking unless shocked or happy curved eyes
	float blinkCyc = fmodf(s.t + charStyle * 0.95f + 0.3f, 3.4f);
	float autoBlink = (feel >= -.4f && (feel <= .9f || feel > 1.85f) && blinkCyc > 3.27f)
		? sinf((blinkCyc - 3.27f) / .13f * pi)
		: 0.f;
	float blinkAmt = sat(max(expr.blink, autoBlink));

	// Face features (nose, mustache for Marco, blush, eyes, lids, brows, lip-synced mouth)
	s.mat = 2;
	BF(face, .225f, 0, -.055f, .05f, .048f, .045f, charStyle == 1 ? 0xc07a52 : charStyle == 3 ? 0xd99266 : 0xf09a68);
	float gx = max(-1.f, min(1.f, expr.eyeX));
	float gy = max(-1.f, min(1.f, expr.eyeY));

	for (int side : {-1, 1}) {
		BF(face, .01f, side * .238f, -.04f, .07f, .045f, .10f, skin);
		float blSz = 1.f + .28f * sat(expr.blushBoost);
		BF(face, .223f, side * .15f, -.085f, .012f, .075f * blSz, .030f * blSz, blush);

		float y = side * .108f;
		bool happyEye = (feel > .9f && feel < 1.5f) || (feel >= 1.5f && feel <= 1.85f && side < 0);
		float eyeH = (feel < -.4f) ? .106f : .084f;

		if (happyEye) {
			BF(face, .227f, y, -.018f, .022f, .078f, .022f, 0x24171d);
		} else {
			BF(face, .224f, y, -.018f, .014f, .088f, eyeH, 0xfff8f0);
			bool panicked = feel < -.5f;
			float pupW = panicked ? .034f : .052f;
			float pupH = panicked ? .042f : eyeH * .82f;
			float py = gx * (panicked ? .022f : .015f);
			float pz = gy * (panicked ? .022f : .014f);
			BF(face, .232f, y + py, -.018f + pz, .014f, pupW, pupH, 0x23161c);
			BF(face, .240f, y + py - side * .010f, -.018f + pz + .016f, .009f, pupW * .42f, pupH * .38f, 0xffffff);
			if (charStyle == 2) {
				// Maya cute outer eyelash flick
				BF(face, .234f, y + side * .048f, .018f, .012f, .022f, .018f, 0x24171d);
			}

			float lidDrop = feel > 1.85f ? max(.46f, blinkAmt) : blinkAmt;
			if (lidDrop > .05f) {
				float lidH = eyeH * lidDrop;
				float lidZ = -.018f + eyeH * .5f - lidH * .5f;
				BF(face, .239f, y, lidZ, .016f, .092f, lidH, skin);
				BF(face, .245f, y, lidZ - lidH * .5f + .007f, .012f, .092f, .014f, 0x24171d);
			}
		}

		float browBaseTilt = (feel < -.4f) ? -.30f * side
			: (feel > 1.85f) ? .14f * side
			: (feel > .3f && feel < .85f) ? .25f * side
			: .0f;
		float browTilt = browBaseTilt + expr.browAsym * .18f;
		float browZ = ((feel < -.4f) ? .086f : (feel > 1.85f ? .048f : .064f))
			+ expr.browLift * .026f + side * expr.browAsym * .016f;
		s.box(face * at(.240f * scW, y * scW, browZ * scW) * rx(browTilt), {}, {.024f * scW, .088f * scW, .022f * scW}, hairMain);
	}

	// Chef Marco expressive curly brown mustache bouncing slightly with voice!
	if (charStyle == 3) {
		float mz = -.096f + sat(expr.mouthOpen) * .016f;
		BF(face, .238f, 0, mz, .034f, .195f, .040f, hairMain);
		BF(face, .238f, -.112f, mz + .018f, .030f, .046f, .034f, hairMain);
		BF(face, .238f, .112f, mz + .018f, .030f, .046f, .034f, hairMain);
	}

	// Real voice lip-synced mouth
	float mOpen = sat(expr.mouthOpen);
	if (feel < -.4f) {
		// Terrified wide O-mouth opening dynamically with voice
		float mh = .068f + .050f * mOpen;
		float mw = .088f + .024f * mOpen;
		BF(face, .225f, 0, -.144f - .006f * mOpen, .022f, mw, mh, 0x5c1a24);
		BF(face, .232f, 0, -.144f + mh * .36f, .014f, mw * .78f, .020f, 0xffffff);
		BF(face, .232f, 0, -.144f - mh * .28f, .014f, mw * .60f, .028f, 0xff707d);
	} else if (feel > 1.85f) {
		// Deadpan flat line glare opening narrowly when speaking
		if (mOpen > .08f) {
			float mh = .020f + .038f * mOpen;
			BF(face, .225f, 0, -.142f, .020f, .100f, mh, 0x591e27);
			BF(face, .231f, 0, -.142f + mh * .32f, .014f, .088f, .015f, 0xffffff);
		} else {
			BF(face, .225f, 0, -.142f, .018f, .098f, .018f, 0x59252a);
		}
	} else if (feel > .8f) {
		// Big happy grin / laugh expanding on syllables
		float mh = .054f + .054f * mOpen;
		float mw = .130f + .022f * mOpen;
		BF(face, .225f, 0, -.138f, .020f, mw, mh, 0x6b1d28);
		BF(face, .231f, 0, -.138f + mh * .34f, .014f, mw * .88f, .022f, 0xffffff);
		BF(face, .231f, 0, -.138f - mh * .28f, .014f, mw * .58f, .024f, 0xff707d);
	} else if (mOpen > .08f) {
		// Crisp talking mouth with teeth + tongue during neutral / plotting lines
		float mh = .024f + .062f * mOpen;
		float mw = .088f + .036f * mOpen;
		BF(face, .225f, 0, -.136f - .005f * mOpen, .020f, mw, mh, 0x661e28);
		BF(face, .231f, 0, -.136f + mh * .34f, .014f, mw * .84f, .019f, 0xffffff);
		if (mOpen > .32f) {
			BF(face, .231f, 0, -.136f - mh * .26f, .014f, mw * .58f, .022f, 0xff707d);
		}
	} else if (feel > .3f) {
		// Sneaky plotting closed smirk
		BF(face, .225f, .018f, -.134f, .018f, .095f, .024f, 0x6b252e);
		BF(face, .226f, .058f, -.120f, .018f, .032f, .022f, 0x6b252e);
	} else {
		// Calm slight smile
		BF(face, .225f, 0, -.136f, .018f, .080f, .020f, 0x732d33);
	}

	// Face mess splats glued cleanly in front of face layers! (0=cream, 1=flour, 2=pizza sauce)
	if (creamAmt > .05f) {
		s.mat = 0;
		float k = sat(creamAmt);
		if (expr.messStyle == 1) {
			// Ghostly white flour dusting across nose, cheeks, brows & messy puffs
			s.box(face, {.246f * scW, 0.f, -.04f * scW}, {.038f * k * scW, .30f * k * scW, .12f * k * scW}, 0xffffff);
			s.box(face, {.244f * scW, -.13f * scW, -.09f * scW}, {.038f * k * scW, .15f * k * scW, .12f * k * scW}, 0xf7f8fa);
			s.box(face, {.244f * scW, .13f * scW, -.09f * scW}, {.038f * k * scW, .15f * k * scW, .12f * k * scW}, 0xf7f8fa);
			s.box(face, {.244f * scW, 0.f, .105f * scW}, {.038f * k * scW, .28f * k * scW, .085f * k * scW}, 0xf2f4f7);
			s.box(face, {.02f * scW, 0.f, .245f * scW}, {.38f * k * scW, .40f * k * scW, .055f * k * scW}, 0xf7f8fa);
		} else if (expr.messStyle == 2) {
			// Thick red marinara cap + golden melted cheese ribbons + sliding crimson pepperoni!
			s.box(face, {.02f * scW, 0.f, .248f * scW}, {.42f * k * scW, .44f * k * scW, .062f * k * scW}, 0xe02624);
			s.box(face, {.246f * scW, -.10f * scW, .07f * scW}, {.036f * k * scW, .13f * k * scW, .11f * k * scW}, 0xe02624);
			s.box(face, {.246f * scW, .11f * scW, .08f * scW}, {.036f * k * scW, .12f * k * scW, .095f * k * scW}, 0xffcf33);
			s.box(face, {.244f * scW, -.13f * scW, -.09f * scW}, {.034f * k * scW, .10f * k * scW, .09f * k * scW}, 0xe02624);
			s.box(face, {.244f * scW, .13f * scW, -.10f * scW}, {.034f * k * scW, .09f * k * scW, .08f * k * scW}, 0xffcf33);
			float pepZ = (.095f - sat(expr.pepSlide) * .17f) * scW;
			s.box(face, {.252f * scW, 0.f, pepZ}, {.024f * k * scW, .095f * k * scW, .095f * k * scW}, 0xb5181c);
		} else if (expr.messStyle == 3) {
			// Buttery golden popcorn kernels in hair, cheeks & perched on nose tip!
			s.box(face, {.06f * scW, -.12f * scW, .248f * scW}, {.085f * k * scW, .085f * k * scW, .072f * k * scW}, 0xfff6cf);
			s.box(face, {.02f * scW, .11f * scW, .250f * scW}, {.075f * k * scW, .075f * k * scW, .068f * k * scW}, 0xffe26a);
			s.box(face, {.242f * scW, -.13f * scW, -.07f * scW}, {.046f * k * scW, .085f * k * scW, .075f * k * scW}, 0xfff8df);
			s.box(face, {.242f * scW, .13f * scW, -.05f * scW}, {.046f * k * scW, .075f * k * scW, .068f * k * scW}, 0xffe26a);
			s.box(face, {.258f * scW, 0.f, -.052f * scW}, {.054f * k * scW, .064f * k * scW, .062f * k * scW}, 0xfff7d4);
		} else if (expr.messStyle == 4) {
			// Red ketchup + yellow mustard streaks across cheeks/nose + green lettuce leaf on forehead!
			s.box(face, {.246f * scW, -.11f * scW, -.06f * scW}, {.038f * k * scW, .13f * k * scW, .09f * k * scW}, 0xde2424);
			s.box(face, {.246f * scW, .12f * scW, -.07f * scW}, {.038f * k * scW, .12f * k * scW, .085f * k * scW}, 0xffcc22);
			s.box(face, {.248f * scW, -.02f * scW, -.05f * scW}, {.040f * k * scW, .09f * k * scW, .055f * k * scW}, 0xde2424);
			s.box(face, {.246f * scW, .06f * scW, .12f * scW}, {.036f * k * scW, .22f * k * scW, .095f * k * scW}, 0x54b848);
		} else if (expr.messStyle == 5) {
			// Pastel rainbow ice cream splats + cherry perched on nose (hides if expr.pepSlide > .5f)
			s.box(face, {.02f * scW, 0.f, .248f * scW}, {.40f * k * scW, .42f * k * scW, .058f * k * scW}, 0xff7ba9);
			s.box(face, {.246f * scW, -.12f * scW, -.06f * scW}, {.038f * k * scW, .13f * k * scW, .095f * k * scW}, 0x7be8b8);
			s.box(face, {.246f * scW, .12f * scW, -.07f * scW}, {.038f * k * scW, .12f * k * scW, .090f * k * scW}, 0xffd04d);
			if (expr.pepSlide < .5f) {
				s.box(face, {.260f * scW, 0.f, -.045f * scW}, {.054f * k * scW, .054f * k * scW, .054f * k * scW}, 0xe01b24);
				s.box(face, {.262f * scW, 0.f, .005f * scW}, {.016f * k * scW, .016f * k * scW, .048f * k * scW}, 0x4ca63c);
			}
		} else if (expr.messStyle == 6) {
			// Gooey neon-orange nacho cheese drips + golden tortilla chip on nose (hides if expr.pepSlide > .5f)
			s.box(face, {.02f * scW, 0.f, .246f * scW}, {.40f * k * scW, .42f * k * scW, .055f * k * scW}, 0xff9c1a);
			s.box(face, {.246f * scW, -.11f * scW, -.06f * scW}, {.038f * k * scW, .14f * k * scW, .10f * k * scW}, 0xffa824);
			s.box(face, {.246f * scW, .12f * scW, -.07f * scW}, {.038f * k * scW, .13f * k * scW, .09f * k * scW}, 0xffb833);
			if (expr.pepSlide < .5f) {
				s.box(face, {.260f * scW, 0.f, -.048f * scW}, {.024f * k * scW, .095f * k * scW, .085f * k * scW}, 0xf2c54b);
			}
		} else if (expr.messStyle == 7) {
			// Melted white marshmallow splats + dark chocolate streaks + golden graham cracker on nose
			s.box(face, {.02f * scW, 0.f, .248f * scW}, {.38f * k * scW, .40f * k * scW, .056f * k * scW}, 0xfffaf2);
			s.box(face, {.246f * scW, -.12f * scW, -.06f * scW}, {.038f * k * scW, .13f * k * scW, .095f * k * scW}, 0x4e2616);
			s.box(face, {.246f * scW, .12f * scW, -.06f * scW}, {.038f * k * scW, .12f * k * scW, .090f * k * scW}, 0xfffaf2);
			s.box(face, {.244f * scW, .06f * scW, .11f * scW}, {.034f * k * scW, .14f * k * scW, .055f * k * scW}, 0x4e2616);
			if (expr.pepSlide < .5f) {
				s.box(face, {.260f * scW, 0.f, -.048f * scW}, {.024f * k * scW, .105f * k * scW, .105f * k * scW}, 0xd99b52);
			}
		} else if (expr.messStyle == 8) {
			// Pastel-pink bakery frosting splats + rainbow sprinkles + mini glazed donut ring on nose
			s.box(face, {.02f * scW, 0.f, .248f * scW}, {.40f * k * scW, .42f * k * scW, .058f * k * scW}, 0xff6fa8);
			s.box(face, {.246f * scW, -.12f * scW, -.06f * scW}, {.038f * k * scW, .13f * k * scW, .095f * k * scW}, 0xff6fa8);
			s.box(face, {.246f * scW, .12f * scW, -.06f * scW}, {.038f * k * scW, .13f * k * scW, .090f * k * scW}, 0xff8bb9);
			s.box(face, {.256f * scW, -.11f * scW, -.03f * scW}, {.022f * k * scW, .035f * k * scW, .022f * k * scW}, 0x44d8ff);
			s.box(face, {.256f * scW, .11f * scW, -.08f * scW}, {.022f * k * scW, .035f * k * scW, .022f * k * scW}, 0xffe14d);
			s.box(face, {.256f * scW, .04f * scW, .12f * scW}, {.022f * k * scW, .045f * k * scW, .022f * k * scW}, 0x68e38a);
			if (expr.pepSlide < .5f) {
				s.box(face, {.258f * scW, 0.f, -.048f * scW}, {.030f * k * scW, .115f * k * scW, .115f * k * scW}, 0xe8a054);
				s.box(face, {.266f * scW, 0.f, -.048f * scW}, {.020f * k * scW, .105f * k * scW, .105f * k * scW}, 0xff6fa8);
				s.box(face, {.272f * scW, 0.f, -.048f * scW}, {.018f * k * scW, .040f * k * scW, .040f * k * scW}, 0xffbe8a);
			}
		} else if (expr.messStyle == 9) {
			// Snowy whipped cream + cocoa drips + red/white candy cane perched across nose
			s.box(face, {.02f * scW, 0.f, .248f * scW}, {.40f * k * scW, .42f * k * scW, .058f * k * scW}, 0xfffdf8);
			s.box(face, {.246f * scW, -.12f * scW, -.06f * scW}, {.038f * k * scW, .13f * k * scW, .095f * k * scW}, 0xfffdf8);
			s.box(face, {.246f * scW, .12f * scW, -.06f * scW}, {.038f * k * scW, .12f * k * scW, .090f * k * scW}, 0x5c2f1b);
			s.box(face, {.244f * scW, -.05f * scW, .11f * scW}, {.034f * k * scW, .12f * k * scW, .052f * k * scW}, 0x5c2f1b);
			if (expr.pepSlide < .5f) {
				s.box(face, {.262f * scW, -.04f * scW, -.048f * scW}, {.026f * k * scW, .055f * k * scW, .032f * k * scW}, 0xe62828);
				s.box(face, {.262f * scW, .015f * scW, -.048f * scW}, {.026f * k * scW, .055f * k * scW, .032f * k * scW}, 0xffffff);
				s.box(face, {.262f * scW, .065f * scW, -.035f * scW}, {.026f * k * scW, .035f * k * scW, .055f * k * scW}, 0xe62828);
			}
		} else if (expr.messStyle == 10) {
			// Neon-green wasabi splats + rice grains + salmon nigiri slice across nose
			s.box(face, {.02f * scW, 0.f, .248f * scW}, {.38f * k * scW, .40f * k * scW, .055f * k * scW}, 0x76e043);
			s.box(face, {.246f * scW, -.12f * scW, -.06f * scW}, {.038f * k * scW, .13f * k * scW, .095f * k * scW}, 0x76e043);
			s.box(face, {.246f * scW, .12f * scW, -.06f * scW}, {.038f * k * scW, .11f * k * scW, .085f * k * scW}, 0xfffdf8);
			s.box(face, {.244f * scW, .04f * scW, .11f * scW}, {.034f * k * scW, .12f * k * scW, .055f * k * scW}, 0x76e043);
			if (expr.pepSlide < .5f) {
				s.box(face, {.260f * scW, 0.f, -.048f * scW}, {.028f * k * scW, .13f * k * scW, .058f * k * scW}, 0xff7a3d);
				s.box(face, {.266f * scW, -.025f * scW, -.048f * scW}, {.020f * k * scW, .016f * k * scW, .054f * k * scW}, 0xfff6ed);
				s.box(face, {.266f * scW, .025f * scW, -.048f * scW}, {.020f * k * scW, .016f * k * scW, .054f * k * scW}, 0xfff6ed);
			}
		} else if (expr.messStyle == 11) {
			// Colorful rainbow gummy splatters + bright red gummy bear on nose
			s.box(face, {.02f * scW, 0.f, .248f * scW}, {.40f * k * scW, .42f * k * scW, .058f * k * scW}, 0x38d9ff);
			s.box(face, {.246f * scW, -.12f * scW, -.06f * scW}, {.038f * k * scW, .12f * k * scW, .095f * k * scW}, 0xff476f);
			s.box(face, {.246f * scW, .12f * scW, -.06f * scW}, {.038f * k * scW, .12f * k * scW, .095f * k * scW}, 0xffd93d);
			s.box(face, {.244f * scW, .03f * scW, .11f * scW}, {.034f * k * scW, .13f * k * scW, .055f * k * scW}, 0x5ce06b);
			if (expr.pepSlide < .5f) {
				s.box(face, {.260f * scW, 0.f, -.048f * scW}, {.036f * k * scW, .085f * k * scW, .095f * k * scW}, 0xff385c);
				s.box(face, {.262f * scW, -.03f * scW, .005f * scW}, {.028f * k * scW, .026f * k * scW, .026f * k * scW}, 0xff385c);
				s.box(face, {.262f * scW, .03f * scW, .005f * scW}, {.028f * k * scW, .026f * k * scW, .026f * k * scW}, 0xff385c);
			}
		} else if (expr.messStyle == 12) {
			// White pizza flour dust + crimson marinara streaks + pepperoni on nose
			s.box(face, {.02f * scW, 0.f, .248f * scW}, {.42f * k * scW, .44f * k * scW, .060f * k * scW}, 0xfffdf6);
			s.box(face, {.246f * scW, -.11f * scW, -.06f * scW}, {.038f * k * scW, .14f * k * scW, .10f * k * scW}, 0xfffdf6);
			s.box(face, {.246f * scW, .11f * scW, -.06f * scW}, {.038f * k * scW, .13f * k * scW, .09f * k * scW}, 0xd92626);
			s.box(face, {.244f * scW, -.04f * scW, .11f * scW}, {.034f * k * scW, .13f * k * scW, .052f * k * scW}, 0xfffdf6);
			if (expr.pepSlide < .5f) {
				s.box(face, {.260f * scW, 0.f, -.048f * scW}, {.024f * k * scW, .098f * k * scW, .098f * k * scW}, 0xc92020);
				s.box(face, {.266f * scW, 0.f, -.048f * scW}, {.016f * k * scW, .048f * k * scW, .048f * k * scW}, 0xffe066);
			}
		} else if (expr.messStyle == 13) {
			// Amber maple syrup drips + golden pancake chunks + square butter pat on nose
			s.box(face, {.02f * scW, 0.f, .248f * scW}, {.40f * k * scW, .42f * k * scW, .056f * k * scW}, 0xc96b14);
			s.box(face, {.246f * scW, -.12f * scW, -.06f * scW}, {.038f * k * scW, .13f * k * scW, .10f * k * scW}, 0xe38620);
			s.box(face, {.246f * scW, .12f * scW, -.06f * scW}, {.038f * k * scW, .12f * k * scW, .09f * k * scW}, 0xe8a854);
			s.box(face, {.244f * scW, .06f * scW, .11f * scW}, {.034f * k * scW, .12f * k * scW, .055f * k * scW}, 0xc96b14);
			if (expr.pepSlide < .5f) {
				s.box(face, {.260f * scW, 0.f, -.048f * scW}, {.030f * k * scW, .095f * k * scW, .095f * k * scW}, 0xffe14d);
			}
		} else if (expr.messStyle == 14) {
			// Green guacamole splats + red salsa streaks + golden taco chip on nose
			s.box(face, {.02f * scW, 0.f, .248f * scW}, {.40f * k * scW, .42f * k * scW, .056f * k * scW}, 0x5ec942);
			s.box(face, {.246f * scW, -.11f * scW, -.06f * scW}, {.038f * k * scW, .14f * k * scW, .095f * k * scW}, 0x8be063);
			s.box(face, {.246f * scW, .12f * scW, -.06f * scW}, {.038f * k * scW, .12f * k * scW, .090f * k * scW}, 0xe62b2b);
			s.box(face, {.244f * scW, -.04f * scW, .11f * scW}, {.034f * k * scW, .13f * k * scW, .055f * k * scW}, 0x5ec942);
			if (expr.pepSlide < .5f) {
				s.box(face, {.260f * scW, 0.f, -.048f * scW}, {.024f * k * scW, .11f * k * scW, .09f * k * scW}, 0xf2bd46);
			}
		} else {
			// Whipped cream splats
			s.box(face, {.246f * scW, .02f * scW, -.05f * scW}, {.046f * k * scW, .18f * k * scW, .095f * k * scW}, 0xfffdf7);
			s.box(face, {.244f * scW, -.12f * scW, -.08f * scW}, {.042f * k * scW, .13f * k * scW, .10f * k * scW}, 0xf7f2e6);
			s.box(face, {.244f * scW, .13f * scW, -.08f * scW}, {.042f * k * scW, .12f * k * scW, .095f * k * scW}, 0xfffdf7);
			s.box(face, {.244f * scW, .05f * scW, .11f * scW}, {.038f * k * scW, .11f * k * scW, .06f * k * scW}, 0xfffdf7);
		}
	}

	s.mat = prev;
	return {face, handL, handR};
}

inline CharAnchors jax(Props& s, M m, float pose = 0, float feel = 0, float armL = 0, float armR = 0, float walk = -1.f, float creamAmt = 0.f, float headYaw = 0, float headPitch = 0, CharExpr expr = {}) {
	return voxel_guy(s, m, .96f, pose, feel, armL, armR, walk, headYaw, headPitch, creamAmt, 0, expr);
}

inline CharAnchors bruno(Props& s, M m, float pose = 0, float feel = 0, float armL = 0, float armR = 0, float walk = -1.f, float headYaw = 0, float headPitch = 0, bool holdRemote = false, bool pressRemote = false, CharExpr expr = {}) {
	CharAnchors a = voxel_guy(s, m, 1.0f, pose, feel, armL, armR, walk, headYaw, headPitch, 0.f, 1, expr);
	if (holdRemote) {
		remote_prop(s, a.handR * at(.06f, 0, .02f) * ry(-.22f) * rz(.35f), pressRemote);
	}
	return a;
}

inline CharAnchors maya(Props& s, M m, float pose = 0, float feel = 0, float armL = 0, float armR = 0, float walk = -1.f, float creamAmt = 0.f, float headYaw = 0, float headPitch = 0, CharExpr expr = {}) {
	return voxel_guy(s, m, .94f, pose, feel, armL, armR, walk, headYaw, headPitch, creamAmt, 2, expr);
}

inline CharAnchors chef_marco(Props& s, M m, float pose = 0, float feel = 0, float armL = 0, float armR = 0, float walk = -1.f, float headYaw = 0, float headPitch = 0, CharExpr expr = {}) {
	return voxel_guy(s, m, 1.04f, pose, feel, armL, armR, walk, headYaw, headPitch, 0.f, 3, expr);
}

// Spy night-vision goggles on headband (pushed up on forehead or lowered over eyes)
inline void nvg_goggles_prop(Props& s, M headM, float sc, bool lowered = false) {
	int prev = s.mat;
	s.mat = 6;
	float zOff = lowered ? -.012f * sc : .155f * sc;
	s.box(headM, {0.f, 0.f, zOff}, {.465f * sc, .485f * sc, .048f * sc}, 0x22262e);
	for (float sy : {-.102f, .102f}) {
		s.box(headM, {.242f * sc, sy * sc, zOff}, {.055f * sc, .095f * sc, .078f * sc}, 0x2b313b);
		s.mat = 0;
		s.box(headM, {.272f * sc, sy * sc, zOff}, {.016f * sc, .068f * sc, .054f * sc}, 0x3bff6f, 2);
		s.mat = 6;
	}
	s.mat = prev;
}

// Chubby orange-and-cream tabby voxel cat ("Mochi") grounded at z = 0 of m
inline void mochi_cat(Props& s, M m, float walk = -1.f, float feel = 0.f, float headYaw = 0.f, float headPitch = 0.f, float tailWag = 0.f) {
	int prev = s.mat;
	s.mat = 2;
	bool walking = walk >= 0.f;
	float cy = walk * tau;
	float bob = walking ? .018f * fabsf(cosf(cy)) : 0.f;
	int orange = 0xf59332, cream = 0xfff0cc, stripe = 0xc96418;

	M body = m * at(0, 0, .20f + bob);
	s.box(body, {0, 0, 0}, {.44f, .24f, .22f}, orange);
	s.box(body, {.03f, 0, -.06f}, {.38f, .20f, .10f}, cream);
	for (float sx : {-.12f, 0.f, .12f}) {
		s.box(body, {sx, 0, .09f}, {.045f, .246f, .05f}, stripe);
	}
	// 4 paws grounded nicely at z = 0
	for (int ix : {-1, 1}) {
		for (int iy : {-1, 1}) {
			float ph = walking ? cy + ((ix * iy > 0) ? 0.f : pi) : 0.f;
			float lz = walking ? .05f * max(0.f, sinf(ph)) : 0.f;
			float lx = walking ? .06f * cosf(ph) : 0.f;
			s.box(m, {ix * .14f + lx, iy * .075f, .085f + lz}, {.085f, .085f, .17f}, orange);
			s.box(m, {ix * .14f + lx, iy * .075f, .025f + lz}, {.092f, .090f, .05f}, cream);
		}
	}
	// Expressive curling orange-and-cream tail
	M tail = body * at(-.22f, 0, .05f) * ry(-.65f + .20f * sinf(s.t * 3.f)) * rz(tailWag);
	s.box(tail, {-.12f, 0, .06f}, {.24f, .065f, .065f}, orange);
	s.box(tail, {-.22f, 0, .09f}, {.08f, .068f, .068f}, cream);

	// Head
	M hd = body * at(.24f, 0, .14f) * rz(headYaw) * ry(headPitch);
	s.box(hd, {0, 0, 0}, {.26f, .28f, .24f}, orange);
	s.box(hd, {.02f, 0, .105f}, {.045f, .12f, .035f}, stripe);
	s.box(hd, {.12f, 0, -.055f}, {.04f, .15f, .09f}, cream);
	s.box(hd, {.142f, 0, -.040f}, {.022f, .042f, .032f}, 0xff7b93); // pink nose
	for (int side : {-1, 1}) {
		s.box(hd, {0, side * .095f, .145f}, {.06f, .075f, .085f}, orange);
		s.box(hd, {.022f, side * .095f, .140f}, {.028f, .042f, .052f}, 0xff9fb2);
		float y = side * .072f;
		s.box(hd, {.132f, y, .015f}, {.014f, .062f, .062f}, 0xfff8f0);
		s.box(hd, {.138f, y, .015f}, {.012f, .038f, .052f}, feel > .5f ? 0x24171d : 0x2b6e3f);
		s.box(hd, {.143f, y - side * .008f, .028f}, {.008f, .016f, .018f}, 0xffffff);
	}
	s.mat = prev;
}

// ==============================================================================
// 3D VOXEL EMOTION POP HELPERS (kept crisp, bright & camera-friendly)
// ==============================================================================

// Shocked golden-red 3D voxel '!' icon
inline void emotion_exclaim(Props& s, V pos, float pop) {
	float k = sat(pop);
	if (k < .05f) return;
	float sc = k * (1.f + .22f * sinf(k * pi));
	int prev = s.mat;
	s.mat = 0;
	M m = at(pos.x, pos.y, pos.z);
	s.box(m, {0, 0, .075f * sc}, {.062f * sc, .062f * sc, .145f * sc}, 0xffd21a, 2);
	s.box(m, {0, 0, -.035f * sc}, {.060f * sc, .060f * sc, .052f * sc}, 0xff4238, 2);
	s.mat = prev;
}

// Bright glowing 3D voxel lightbulb ('idea!') with animated rays
inline void emotion_lightbulb(Props& s, V pos, float pop, float t) {
	float k = sat(pop);
	if (k < .05f) return;
	float sc = k * (1.f + .18f * sinf(k * pi));
	int prev = s.mat;
	s.mat = 6;
	M m = at(pos.x, pos.y, pos.z);
	s.box(m, {0, 0, -.058f * sc}, {.068f * sc, .068f * sc, .048f * sc}, 0x7b8591);
	s.mat = 0;
	s.box(m, {0, 0, .022f * sc}, {.120f * sc, .120f * sc, .120f * sc}, 0xffe44a, 2);
	s.box(m, {0, 0, .022f * sc}, {.134f * sc, .090f * sc, .090f * sc}, 0xfff8b5, 2);
	float pulse = 1.f + .18f * sinf(t * 14.f);
	for (int i = 0; i < 4; i++) {
		float ang = (i - 1.5f) * .72f;
		V rp(0, sinf(ang) * .135f * sc * pulse, .03f * sc + cosf(ang) * .135f * sc * pulse);
		s.box(m * at(rp.x, rp.y, rp.z) * rx(ang), {}, {.024f * sc, .024f * sc, .050f * sc}, 0xffd21a, 2);
	}
	s.mat = prev;
}

// Glossy cyan-blue 3D voxel sweat drop sliding smoothly down character's forehead/temple
inline void emotion_sweatdrop(Props& s, M headM, float sc, float progress) {
	float u = sat(progress);
	if (u <= 0.f || u >= 1.f) return;
	int prev = s.mat;
	s.mat = 4;
	float zOff = (.13f - .16f * u) * sc;
	s.box(headM, {.222f * sc, -.175f * sc, zOff}, {.038f * sc, .048f * sc, .072f * sc}, 0x3ec8ff, 2);
	s.box(headM, {.236f * sc, -.182f * sc, zOff + .014f * sc}, {.018f * sc, .018f * sc, .024f * sc}, 0xffffff, 2);
	s.mat = prev;
}

// Classic comic pulsing crimson anger vein '#' on upper temple
inline void emotion_anger_vein(Props& s, M headM, float sc, float pulse) {
	int prev = s.mat;
	s.mat = 0;
	float k = (1.f + .16f * sinf(pulse)) * sc;
	M anchor = headM * at(.246f * sc, -.145f * sc, .125f * sc);
	for (int sx : {-1, 1}) {
		for (int sz : {-1, 1}) {
			s.box(anchor, {0, sx * .022f * k, sz * .022f * k}, {.018f * k, .018f * k, .028f * k}, 0xef293b, 2);
			s.box(anchor, {0, sx * .026f * k, sz * .018f * k}, {.018f * k, .028f * k, .018f * k}, 0xef293b, 2);
		}
	}
	s.mat = prev;
}

// Orbiting golden-white voxel star cross sparkles
inline void emotion_sparkles(Props& s, V center, float t, float intensity) {
	float k = sat(intensity);
	if (k < .05f) return;
	int prev = s.mat;
	s.mat = 0;
	for (int i = 0; i < 4; i++) {
		float ang = i * 1.5708f + t * 2.6f;
		float rad = .28f + .06f * sinf(t * 5.f + i);
		V sp = center + V(cosf(ang) * rad, -.08f, .10f + sinf(ang * 1.3f) * .16f);
		float sz = (.035f + .018f * fabsf(sinf(t * 7.f + i * 1.2f))) * k;
		M m = at(sp.x, sp.y, sp.z);
		s.box(m, {}, {sz * 2.2f, sz * .65f, sz * .65f}, 0xffe44d, 2);
		s.box(m, {}, {sz * .65f, sz * .65f, sz * 2.2f}, 0xfffdf0, 2);
	}
	s.mat = prev;
}
