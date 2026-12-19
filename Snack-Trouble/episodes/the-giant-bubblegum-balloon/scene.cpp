#include "voxel_core.hpp"
#include "characters.hpp"
#include "sets_extra.hpp"
#include "props_extra.hpp"
#include "output/voice_envelope.h"

// EP019: The Giant Bubblegum Balloon (32.0s = 768 frames @ 24fps)
void Props::scene() {
	hazeStart = 12.0f;
	hazeRate = .0025f;
	const float T = t;
	float awBounce = (T >= 19.25f && T <= 20.1f) ? sinf((T - 19.25f) / .85f * pi) : 0.f;
	city_park_plaza_set(*this, awBounce);

	const int fi = max(0, min(VOICE_FRAMES - 1, int(roundf(T * 24.0f))));
	const float jMouth = JAX_MOUTH[fi];
	const float bMouth = BRUNO_MOUTH[fi];
	const float yMouth = MAYA_MOUTH[fi];

	// 1. Jax Chews Whole Pack -> Blows Giant Bubblegum Sphere -> Floats 2.4m into Sky -> Popped -> Bounces off Awning onto Bench!
	V jPos(-.20f, -.05f, 0.f);
	float jYaw = -pi * .5f, jPose = 0.f, jFeel = .85f, jArmL = .3f, jArmR = .3f;
	float bubRad = 0.f, pinkMess = 0.f;
	CharExpr jExpr;
	jExpr.mouthOpen = jMouth;

	if (T < 5.2f) {
		jArmR = T >= 2.8f ? 1.15f : .5f;
		jExpr.browAsym = .9f;
	} else if (T < 7.8f) {
		// Inflates glossy pink bubble rising cleanly above mouth so face stays visible!
		bubRad = mix(.06f, .38f, sm(5.2f, 7.8f, T));
		jFeel = .35f;
		jExpr.blushBoost = 1.0f;
	} else if (T < 17.80f) {
		// LIFTS OFF INTO THE SKY dangling clearly UNDERNEATH a 0.54m pink bubble!
		float rise = sm(7.8f, 14.5f, T);
		bubRad = mix(.38f, .54f, sat((T - 7.8f) / 3.5f)) + .02f * sinf(T * 8.f);
		jPos = V(mix(-.20f, -.85f, rise), mix(-.05f, .25f, rise), mix(0.f, 1.75f, rise) + .05f * sinf(T * 4.f));
		jFeel = -.95f;
		jArmL = 1.35f; jArmR = 1.35f;
		jExpr.shiver = .55f;
	} else if (T < 19.35f) {
		// POP!! Plummets straight toward the red-white striped shop awning at (-1.15, 0.35, 1.32)!
		float f = sat((T - 17.80f) / 1.55f);
		jPos = mix(V(-.85f, .25f, 1.75f), V(-1.15f, .35f, 1.25f), f * f);
		jFeel = -1.0f;
		jArmL = 1.45f; jArmR = 1.45f;
		pinkMess = 1.0f;
	} else if (T < 20.80f) {
		// BOING!! Bounces high in an arc off the striped awning right onto the park bench at (0.55, 0.35)!
		float f = sat((T - 19.35f) / 1.45f);
		jPos = mix(V(-1.15f, .35f, 1.25f), V(.45f, .28f, .14f), f);
		jPos.z += 1.05f * sinf(f * pi);
		jPose = .45f * sinf(f * pi);
		jFeel = -.85f;
		jArmL = 1.35f; jArmR = 1.35f;
		pinkMess = 1.0f;
	} else {
		// Seated neatly at park bench height wrapped in pink bubblegum frosting!
		jPos = V(.45f, .28f, .10f);
		jPose = .22f;
		jFeel = 1.92f;
		pinkMess = 1.0f;
		jArmL = .35f; jArmR = .35f;
	}
	CharAnchors ja = jax(*this, M(jPos) * rz(jYaw), jPose, jFeel, jArmL, jArmR, -1.f, pinkMess, 0.f, 0.f, jExpr);
	if (T < 5.1f) {
		bubblegum_pack_prop(*this, M(jPos + V(.24f, -.22f, .92f)));
	}
	if (bubRad > .02f) {
		V bubCenter = jPos + V(0.f, -.12f, 1.46f + bubRad * .82f);
		pink_bubble_prop(*this, bubCenter, bubRad);
	}
	if (T >= 17.80f) {
		frosting_burst(*this, V(-.85f, .05f, 3.15f), T - 17.80f);
	}

	// 2. Curious Voxel Pigeon flies in, pecks the giant bubble at 17.80s, and wears a pink gum crown!
	if (T >= 13.5f) {
		V pPos;
		float pYaw = pi;
		if (T < 17.80f) {
			float u = sm(13.5f, 17.75f, T);
			pPos = mix(V(1.45f, -.15f, 3.45f), V(-.22f, -.12f, 3.25f), u);
		} else {
			float u = sm(17.80f, 23.5f, T);
			pPos = mix(V(-.22f, -.12f, 3.25f), V(.92f, .32f, .46f), u);
			pYaw = -pi * .5f;
		}
		pigeon_prop(*this, M(pPos) * rz(pYaw), T < 23.5f ? T * 3.5f : -1.f, false);
		if (T >= 17.85f) {
			pink_bubble_prop(*this, pPos + V(0, 0, .34f), .075f); // cute tiny pink gum crown on pigeon!
		}
	}

	// 3. Maya & Bruno reacting on the Plaza below (clear left/right of bench!)
	V yPos(-.72f, -.15f, 0.f);
	CharExpr yExpr;
	yExpr.mouthOpen = yMouth;
	float yFeel = T < 7.8f ? .65f : (T < 19.5f ? -.75f : 1.15f);
	maya(*this, M(yPos) * rz(-pi * .42f), 0.f, yFeel, .3f, (T >= 8.0f && T < 18.0f) ? 1.35f : .65f, -1.f, 0.f, (T >= 9.0f && T < 18.5f) ? -.32f : 0.f, 0.f, yExpr);

	V bPos(1.18f, -.08f, 0.f);
	CharExpr bExpr;
	bExpr.mouthOpen = bMouth;
	float bFeel = T < 8.0f ? .5f : (T < 20.5f ? -.8f : 1.20f);
	bruno(*this, M(bPos) * rz(-pi * .65f), 0.f, bFeel, (T >= 9.5f && T < 18.0f) ? 1.38f : .35f, .65f, -1.f, 0.f, (T >= 9.0f && T < 18.5f) ? -.32f : 0.f, false, 0.f, bExpr);

	// 4. Ground-to-Sky Vertical Camera Rise -> Awning Bounce Tracking!
	V eye, look;
	if (T < 7.8f) {
		eye = V(.15f, -2.55f, 1.18f);
		look = V(.15f, -.05f, .92f);
	} else if (T < 17.85f) {
		float cr = sm(7.8f, 14.5f, T);
		eye = V(mix(.15f, -.45f, cr), mix(-2.55f, -3.55f, cr), mix(1.18f, 2.55f, cr));
		look = V(mix(.15f, -.55f, cr), .05f, mix(.95f, 2.45f, cr));
	} else if (T < 21.2f) {
		float d = sm(17.85f, 20.8f, T);
		eye = V(mix(-.45f, .32f, d), -2.85f, mix(2.45f, 1.15f, d));
		look = V(mix(-.85f, .35f, d), .22f, mix(2.05f, .85f, d));
	} else {
		eye = V(.35f, -2.75f, 1.15f);
		look = V(.35f, .18f, .85f);
	}
	view(eye, look, 1.14f, .20f);
}

int main(int argc, char** argv) {
	return run_voxel_cli(argc, argv);
}
