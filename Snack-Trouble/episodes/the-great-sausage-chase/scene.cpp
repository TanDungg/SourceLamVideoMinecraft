#include "voxel_core.hpp"
#include "characters.hpp"
#include "sets_extra.hpp"
#include "props_extra.hpp"
#include "output/voice_envelope.h"

// EP009: The Great Sausage Chase (32.0s = 768 frames @ 24fps)
inline void stray_puppy_prop(Props& s, M m, float tailWag, float sitShake) {
	int prev = s.mat;
	s.mat = 0;
	float wob = sitShake * .018f * sinf(s.t * 42.f);
	M bm = m * at(wob, 0, .14f);
	s.box(bm, {0, 0, 0}, {.26f, .16f, .15f}, 0xc7894e);      // warm caramel body
	s.box(bm, {.09f, 0, .02f}, {.10f, .17f, .11f}, 0xf7ebd2); // cream chest
	// Four stubby legs
	for (int sx : {-1, 1}) {
		for (int sy : {-1, 1}) {
			s.box(m * at(wob + sx * .09f, sy * .055f, .045f), {}, {.055f, .055f, .09f}, 0xba7a3e);
		}
	}
	// Cute oversized square puppy head + floppy ears + big pleading eyes
	M hd = bm * at(.12f, 0, .14f) * ry(.08f);
	s.box(hd, {0, 0, 0}, {.18f, .19f, .17f}, 0xd69658);
	s.box(hd, {.08f, 0, -.03f}, {.06f, .10f, .06f}, 0xfff3db);
	s.box(hd, {.115f, 0, -.02f}, {.025f, .034f, .028f}, 0x261a1d);
	for (int sy : {-1, 1}) {
		s.box(hd, {.095f, sy * .05f, .02f}, {.015f, .042f, .046f}, 0x1a1417);
		s.box(hd, {.104f, sy * .045f, .032f}, {.010f, .016f, .016f}, 0xffffff);
		s.box(hd, {-.01f, sy * .108f, -.01f}, {.06f, .04f, .12f}, 0x7d4822);
	}
	// Wagging tail!
	s.box(bm * at(-.14f, 0, .05f) * rz(sinf(s.t * 18.f) * tailWag) * ry(-.45f), {}, {.11f, .04f, .04f}, 0xc7894e);
	s.mat = prev;
}

inline float bridgeZ(float x) {
	if (x >= -.82f && x <= 1.12f) {
		float u = (x + .82f) / 1.94f;
		return .12f + .16f * sinf(u * pi);
	}
	return .06f;
}

void Props::scene() {
	hazeStart = 12.0f;
	hazeRate = .0025f;
	village_bridge_set(*this);

	const float T = t;
	const int fi = max(0, min(VOICE_FRAMES - 1, int(roundf(T * 24.0f))));
	const float jMouth = JAX_MOUTH[fi];
	const float mMouth = MARCO_MOUTH[fi];

	// Hungry Stray Puppy waiting beside right abutment of the bridge (x = 2.52, y = -0.22, z = 0.06)
	V pupPos(2.52f, -.22f, .06f);
	float pupWag = T >= 17.0f ? .85f : .08f;
	float pupShake = T < 16.5f ? 1.0f : 0.f;
	float pupYaw = T >= 22.0f ? mix(-pi * .95f, pi * .72f, sm(22.0f, 23.0f, T)) : -pi * .95f;
	if (T >= 22.2f && T < 24.5f) {
		pupPos = mix(V(2.52f, -.22f, .06f), V(2.18f, .06f, .06f), sm(22.2f, 23.6f, T));
	} else if (T >= 24.5f) {
		pupPos = V(2.18f, .06f, .06f + .06f * fabsf(sinf(T * 10.f)));
	}
	stray_puppy_prop(*this, M(pupPos) * rz(pupYaw), pupWag, pupShake);

	// 1. Mochi Cat + Stolen Sausage Chain choreography
	V mochiPos(-2.22f, .35f, .86f);
	float mochiYaw = -pi * .45f, mochiWalk = -1.f, mochiFeel = .3f;
	bool carrySausages = (T >= 3.85f && T < 16.40f) || (T >= 28.05f);
	V sausPos(-1.90f, .25f, .86f);
	float sausYaw = 0.f;

	if (T < 3.6f) {
		mochiPos = V(-2.22f, .35f, .86f);
		mochiYaw = .05f;
	} else if (T < 4.5f) {
		float w = sm(3.6f, 4.4f, T);
		mochiPos = mix(V(-2.22f, .35f, .86f), V(-1.45f, .12f, .06f + .28f * sinf(w * pi)), w);
		mochiYaw = 0.f;
		mochiWalk = (T - 3.6f) * 3.0f;
	} else if (T < 15.8f) {
		float u = sm(4.5f, 15.2f, T);
		float mx = mix(-1.45f, 1.78f, u);
		mochiPos = V(mx, mix(.12f, -.18f, u), bridgeZ(mx));
		mochiYaw = -.1f;
		mochiWalk = (T - 4.5f) * 3.2f;
	} else if (T < 27.6f) {
		mochiPos = V(1.78f, -.18f, .06f);
		mochiYaw = -.12f;
		mochiFeel = 1.0f;
		sausPos = V(2.14f, -.20f, .10f);
	} else {
		float w = sm(27.6f, 31.8f, T);
		mochiPos = mix(V(1.78f, -.18f, .06f), V(3.35f, -.35f, .06f), w);
		mochiYaw = -.1f;
		mochiWalk = (T - 27.6f) * 3.4f;
	}
	mochi_cat(*this, M(mochiPos) * rz(mochiYaw), mochiWalk, mochiFeel, .12f * sinf(T * 4.f), 0.f, 1.f);
	if (carrySausages) {
		sausPos = (M(mochiPos) * rz(mochiYaw) * at(.18f, 0.f, .24f)).p;
		sausYaw = mochiYaw;
	}
	sausage_chain_prop(*this, M(sausPos) * rz(sausYaw), T >= 16.4f && T < 28.05f ? 3 : 5, T);

	// 2. Chef Marco Choreography
	V marcoPos(-2.15f, .02f, .06f);
	float marcoYaw = -pi * .5f, marcoWalk = -1.f, marcoFeel = .8f, mArmL = .1f, mArmR = .1f;
	CharExpr mExpr;
	mExpr.mouthOpen = mMouth;

	if (T < 4.2f) {
		marcoPos = V(-2.15f, .95f, .06f);
		marcoYaw = -pi * .45f;
		mArmR = .55f + .15f * mMouth;
		if (T >= 3.85f) marcoFeel = -.7f;
	} else if (T < 17.8f) {
		float u = sm(4.5f, 17.4f, T);
		float mx = mix(-2.15f, 1.45f, u);
		marcoPos = V(mx, mix(.10f, .05f, u), bridgeZ(mx));
		marcoYaw = 0.f;
		marcoWalk = (T - 4.5f) * 2.3f;
		marcoFeel = -.65f;
		mArmL = .85f;
		mArmR = .95f;
	} else if (T < 22.0f) {
		marcoPos = V(1.45f, .05f, .06f);
		marcoYaw = -.15f;
		marcoFeel = .2f;
		mExpr.browLift = .7f;
	} else if (T < 28.0f) {
		marcoPos = V(1.52f, .05f, .06f);
		marcoYaw = -.15f;
		marcoFeel = 1.15f;
		mArmR = .65f;
		emotion_sparkles(*this, V(2.15f, -.05f, .55f), T - 22.0f, .8f);
	} else {
		marcoPos = V(1.52f, .05f, .06f);
		marcoYaw = -.05f;
		marcoFeel = -.8f;
		mArmR = 1.15f;
		emotion_exclaim(*this, V(1.52f, .05f, 1.75f), sat((T - 28.0f) / .2f));
	}
	chef_marco(*this, M(marcoPos) * rz(marcoYaw), 0.f, marcoFeel, mArmL, mArmR, marcoWalk, 0.f, 0.f, mExpr);

	// 3. Jax Choreography (Slips & splashes at bridge rail at 11.75s!)
	V jaxPos(-1.45f, .10f, .06f);
	float jaxYaw = -pi * .55f, jaxWalk = -1.f, jaxFeel = .5f, jArmL = .1f, jArmR = .1f, jPose = 0.f;
	CharExpr jExpr;
	jExpr.mouthOpen = jMouth;

	if (T < 4.8f) {
		jaxPos = V(-1.45f, .08f, .06f);
		jaxYaw = -pi * .65f;
	} else if (T < 11.0f) {
		float u = sm(4.8f, 11.0f, T);
		float jx = mix(-1.45f, .18f, u);
		jaxPos = V(jx, -.18f, bridgeZ(jx));
		jaxYaw = 0.f;
		jaxWalk = (T - 4.8f) * 2.4f;
		jArmL = .7f; jArmR = .7f;
	} else if (T < 12.6f) {
		float sp = sm(11.0f, 11.8f, T);
		jaxPos = V(.18f, mix(-.18f, -.52f, sp), bridgeZ(.18f) - .06f * sinf(sp * pi));
		jaxYaw = -pi * .45f;
		jPose = .72f * sinf(sp * pi);
		jaxFeel = -.85f;
		jArmL = 1.35f; jArmR = 1.35f;
		if (T >= 11.70f) water_splash_burst(*this, V(.18f, -.65f, .24f), T - 11.70f);
	} else if (T < 18.6f) {
		float u = sm(12.6f, 18.2f, T);
		float jx = mix(.18f, 1.38f, u);
		jaxPos = V(jx, -.42f, bridgeZ(jx));
		jaxYaw = 0.f;
		jaxWalk = (T - 12.6f) * 2.1f;
	} else {
		jaxPos = V(1.38f, -.42f, .06f);
		jaxYaw = .10f;
		jaxFeel = T >= 25.5f ? 1.15f : .35f;
		if (T >= 25.5f) { jExpr.browAsym = .85f; jArmR = .7f; }
	}
	jax(*this, M(jaxPos) * rz(jaxYaw), jPose, jaxFeel, jArmL, jArmR, jaxWalk, 0.f, 0.f, 0.f, jExpr);

	// 4. Camera Choreography (Dynamic stall -> chasing side-track -> bridge splash -> emotional reveal!)
	V eye, look;
	float focus = 2.6f, ap = .012f;
	if (T < 4.5f) {
		eye = V(-1.85f, -2.05f, 1.05f);
		look = V(-1.85f, .25f, .78f);
	} else if (T < 10.8f) {
		float u = sm(4.5f, 10.8f, T);
		float fx = mix(-1.75f, .30f, u);
		eye = V(fx - .55f, -2.35f, .96f);
		look = V(fx + .30f, .02f, .64f);
	} else if (T < 13.4f) {
		eye = V(.18f, -2.25f, .88f);
		look = V(.18f, -.35f, .52f);
	} else if (T < 16.5f) {
		float u = sm(13.4f, 16.4f, T);
		float fx = mix(.30f, 1.85f, u);
		eye = V(fx - .45f, -2.20f, .88f);
		look = V(fx + .25f, -.08f, .55f);
	} else if (T < 22.0f) {
		// Low intimate close-up on Mochi & hungry puppy!
		eye = V(2.15f, -1.65f, .52f);
		look = V(2.18f, -.18f, .28f);
	} else {
		eye = V(1.85f, -2.35f, .98f);
		look = V(1.85f, -.05f, .62f);
	}
	view(eye, look, 1.15f, .20f);
}

int main(int argc, char** argv) {
	return run_voxel_cli(argc, argv);
}
