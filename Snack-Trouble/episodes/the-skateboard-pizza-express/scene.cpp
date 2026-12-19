#include "voxel_core.hpp"
#include "characters.hpp"
#include "sets_extra.hpp"
#include "props_extra.hpp"
#include "output/voice_envelope.h"

// EP015: The Skateboard Pizza Express (32.0s = 768 frames @ 24fps)
inline float rampZ(float x) {
	if (x >= -.10f && x <= 1.25f) {
		float u = (x + .10f) / 1.35f;
		return .64f * u * u;
	}
	return 0.f;
}

void Props::scene() {
	hazeStart = 12.0f;
	hazeRate = .0025f;
	skatepark_set(*this);

	const float T = t;
	const int fi = max(0, min(VOICE_FRAMES - 1, int(roundf(T * 24.0f))));
	const float jMouth = JAX_MOUTH[fi];
	const float yMouth = MAYA_MOUTH[fi];
	const float mMouth = MARCO_MOUTH[fi];

	// Bright Neon Foam Crash Pit at x = 2.65, y = 0.0
	foam_pit_prop(*this, M(V(2.65f, 0.f, 0.f)));

	// 1. Jax + Skateboard Flight Choreography
	V jPos(-2.45f, 0.f, .10f);
	float jYaw = 0.f, jPose = 0.f, jFeel = .85f, jArmL = .55f, jArmR = .55f;
	float skatePitch = 0.f, wheelSpin = T * 10.f;
	V boardPos = jPos - V(0, 0, .09f);
	bool jaxHasBox = (T < 11.4f);
	CharExpr jExpr;
	jExpr.mouthOpen = jMouth;

	if (T < 5.2f) {
		jPos = V(-2.45f, 0.f, .10f);
		boardPos = V(-2.45f, 0.f, 0.f);
		jFeel = .95f;
		jArmR = .85f;
		wheelSpin = 0.f;
	} else if (T < 11.2f) {
		float u = sm(5.2f, 11.15f, T);
		float jx = mix(-2.45f, 1.24f, u);
		float jz = rampZ(jx);
		skatePitch = jx >= -.1f ? -.42f * ((jx + .1f) / 1.35f) : 0.f;
		boardPos = V(jx, 0.f, jz);
		jPos = V(jx, 0.f, jz + .10f);
		jPose = skatePitch * .45f;
		jArmL = .75f; jArmR = .75f;
	} else if (T < 16.0f) {
		// MID-AIR LAUNCH OVER FOAM PIT!
		float f = sat((T - 11.2f) / 4.75f);
		float jx = mix(1.24f, 2.65f, f);
		float jz = mix(.64f, .24f, f) + 1.35f * sinf(f * pi);
		jPos = V(jx, 0.f, jz);
		boardPos = V(jx - .55f * f, .35f * f, jz - .28f);
		skatePitch = -.35f + f * .8f;
		jFeel = -.95f;
		jArmL = 1.45f; jArmR = 1.45f;
		jPose = -.35f * sinf(f * pi);
		if (T >= 15.85f) confetti_burst(*this, V(2.65f, 0.f, .48f), T - 15.85f);
	} else {
		// Buried happily upright up to chest in colorful neon foam cubes!
		jPos = V(2.65f, 0.f, -.25f);
		boardPos = V(1.65f, .62f, .02f);
		skatePitch = 0.f;
		wheelSpin = 0.f;
		jYaw = -pi * .5f;
		jFeel = T >= 28.0f ? 1.92f : -.65f;
		jArmL = .85f; jArmR = .85f;
	}
	skateboard_prop(*this, M(boardPos) * ry(skatePitch), wheelSpin);
	CharAnchors ja = jax(*this, M(jPos) * rz(jYaw), jPose, jFeel, jArmL, jArmR, -1.f, 0.f, 0.f, 0.f, jExpr);

	// 2. Maya catches the flying Pizza Box upright without spilling!
	V yPos(2.35f, .98f, 0.f);
	float yYaw = -pi * .65f, yWalk = -1.f, yFeel = .75f, yArmL = .2f, yArmR = .85f;
	CharExpr yExpr;
	yExpr.mouthOpen = yMouth;
	bool mayaCaughtBox = (T >= 17.4f);

	if (T >= 15.5f && T < 17.5f) {
		float w = sm(15.5f, 17.3f, T);
		yPos = mix(V(2.35f, .98f, 0.f), V(1.55f, .52f, 0.f), w);
		yYaw = -pi * .75f;
		yWalk = (T - 15.5f) * 2.0f;
		yArmL = 1.1f; yArmR = 1.1f;
	} else if (T >= 17.5f) {
		yPos = V(1.55f, .52f, 0.f);
		yYaw = -pi * .45f;
		yFeel = 1.25f;
		yArmL = .82f; yArmR = .82f;
		emotion_sparkles(*this, V(1.55f, .52f, 1.65f), T - 17.5f, .9f);
	}
	CharAnchors ya = maya(*this, M(yPos) * rz(yYaw), 0.f, yFeel, yArmL, yArmR, yWalk, 0.f, 0.f, 0.f, yExpr);

	// Flying / Delivered Hot Pepperoni Pizza Box (upright horizontal hold!)
	if (jaxHasBox) {
		delivery_pizza_box_prop(*this, M(jPos + V(.24f, 0.f, .82f)), 0.f);
	} else if (!mayaCaughtBox) {
		float u = sat((T - 11.4f) / 6.0f);
		V pPos = mix(V(1.30f, .05f, 1.35f), V(1.55f, .42f, 1.18f), u);
		pPos.z += 1.05f * sinf(u * pi);
		delivery_pizza_box_prop(*this, M(pPos) * rz(u * tau), .15f * sinf(u * pi));
	} else {
		float lid = T >= 21.45f ? sat((T - 21.45f) / .35f) * 1.18f : 0.f;
		delivery_pizza_box_prop(*this, M(V(1.55f, .16f, .96f)) * rz(-pi * .5f), lid);
	}

	// 3. Chef Marco walks into right mid-ground laughing (never blocking foreground!)
	V mPos(3.65f, .62f, 0.f);
	float mWalk = -1.f, mFeel = 1.0f;
	CharExpr mExpr;
	mExpr.mouthOpen = mMouth;
	if (T >= 24.5f && T < 26.2f) {
		float w = sm(24.5f, 26.0f, T);
		mPos = mix(V(3.65f, .62f, 0.f), V(3.15f, .52f, 0.f), w);
		mWalk = (T - 24.5f) * 1.8f;
	} else if (T >= 26.2f) {
		mPos = V(3.15f, .52f, 0.f);
	}
	chef_marco(*this, M(mPos) * rz(-pi * .72f), 0.f, mFeel, .35f, .85f, mWalk, 0.f, 0.f, mExpr);

	// 4. Low-Angle Sunset Skatepark Tracking Camera
	V eye, look;
	if (T < 5.2f) {
		eye = V(-2.25f, -2.05f, 1.05f);
		look = V(-2.25f, .05f, .80f);
	} else if (T < 11.2f) {
		float u = sm(5.2f, 11.2f, T);
		float fx = mix(-2.25f, 1.25f, u);
		eye = V(fx - .45f, -2.25f, .95f);
		look = V(fx + .25f, .05f, .72f);
	} else if (T < 16.5f) {
		// Dramatic heroic upward launch silhouette pulled back cleanly so head never crops!
		float f = sat((T - 11.2f) / 5.0f);
		eye = V(mix(1.35f, 1.95f, f), -3.05f, 1.08f);
		look = V(mix(1.45f, 2.25f, f), .05f, mix(1.25f, 1.00f, f));
	} else {
		eye = V(2.05f, -2.25f, 1.08f);
		look = V(2.05f, .15f, .82f);
	}
	view(eye, look, 1.15f, .20f);
}

int main(int argc, char** argv) {
	return run_voxel_cli(argc, argv);
}
