#include "voxel_core.hpp"
#include "characters.hpp"
#include "sets_extra.hpp"
#include "props_extra.hpp"
#include "output/voice_envelope.h"

// EP013: Don't Drop the Wedding Cake! (32.0s = 768 frames @ 24fps)
void Props::scene() {
	hazeStart = 12.0f;
	hazeRate = .0025f;
	courtyard_path_set(*this);

	const float T = t;
	const int fi = max(0, min(VOICE_FRAMES - 1, int(roundf(T * 24.0f))));
	const float jMouth = JAX_MOUTH[fi];
	const float bMouth = BRUNO_MOUTH[fi];
	const float mMouth = MARCO_MOUTH[fi];

	// Path delivery x: -2.1 -> +1.5 (courtyard stepping stones top z = 0.022)
	float carryU = sat((T - 2.6f) / 15.8f);
	float walkDist = mix(-2.15f, 1.50f, carryU);

	// Hazards on the path: Beach Ball (x = -1.05) + Crab in Puddle (x = 0.35)
	beach_ball_prop(*this, M(V(-1.05f, sinf(T * 1.8f) * .45f, .022f)) * ry(T * 2.5f));
	crab_prop(*this, M(V(.35f, -.12f + .16f * sinf(T * 2.4f), .024f)), false);

	// Hop over ball (~5.6s) + Slip on puddle (~13.8s)!
	float hopBall = .32f * sinf(sat((T - 5.2f) / 1.3f) * pi);
	float slipPuddle = (T >= 13.5f && T <= 15.0f) ? sinf((T - 13.5f) / 1.5f * pi) : 0.f;
	if (T >= 13.75f && T <= 15.50f) {
		water_splash_burst(*this, V(.35f, 0.f, .03f), T - 13.75f);
	}

	// 1. Jax (Lead Carrier) & Bruno (Rear Carrier) — widened spacing so 3-tier cake stands cleanly unobstructed!
	V jPos(walkDist + .44f, -.04f, .022f + hopBall);
	V bPos(walkDist - .44f,  .04f, .022f + hopBall);
	float jYaw = 0.f, bYaw = 0.f, jWalk = -1.f, bWalk = -1.f;
	float jFeel = .35f, bFeel = .35f, jArmL = .95f, jArmR = .95f, bArmL = .95f, bArmR = .95f;
	float jPose = 0.f, bPose = 0.f;
	CharExpr jExpr, bExpr;
	jExpr.mouthOpen = jMouth;
	bExpr.mouthOpen = bMouth;

	if (T < 2.6f) {
		jPos = V(-1.71f, -.04f, .022f);
		bPos = V(-2.59f,  .04f, .022f);
	} else if (T < 18.4f) {
		jWalk = (T - 2.6f) * 1.9f;
		bWalk = (T - 2.6f) * 1.9f;
		if (slipPuddle > .05f) {
			jFeel = -.85f; bFeel = -.85f;
			jPose = -.22f * slipPuddle;
			bPose =  .25f * slipPuddle;
		}
	} else if (T < 21.5f) {
		jPos = V(1.52f, -.32f, .022f);
		bPos = V(1.32f,  .36f, .022f);
		jYaw = pi * .15f; bYaw = -pi * .15f;
		jArmL = .3f; jArmR = .8f; bArmL = .8f; bArmR = .3f;
		jFeel = 1.0f; bFeel = 1.0f;
	} else if (T < 23.6f) {
		// Step toward each other for the MEGA HIGH FIVE at 23.15s!
		float hf = sm(21.5f, 23.15f, T);
		jPos = V(1.48f, mix(-.32f, -.18f, hf), .022f);
		bPos = V(1.48f, mix(.36f,  .18f, hf), .022f);
		jYaw = pi * .5f; bYaw = -pi * .5f;
		jArmL = 1.38f; bArmR = 1.38f;
		jFeel = 1.25f; bFeel = 1.25f;
	} else {
		jPos = V(1.45f, -.45f, .022f);
		bPos = V(1.35f,  .45f, .022f);
		jYaw = .2f; bYaw = -.2f;
		jFeel = T >= 28.5f ? 1.15f : -.7f;
		bFeel = T >= 28.5f ? 1.15f : -.7f;
		jArmR = T >= 28.5f ? 1.05f : .2f;
		bArmL = T >= 28.5f ? 1.05f : .2f;
		if (T >= 28.5f) { jExpr.browAsym = .85f; bExpr.browAsym = .85f; }
	}
	jax(*this, M(jPos) * rz(jYaw), jPose, jFeel, jArmL, jArmR, jWalk, 0.f, 0.f, 0.f, jExpr);
	bruno(*this, M(bPos) * rz(bYaw), bPose, bFeel, bArmL, bArmR, bWalk, 0.f, 0.f, false, 0.f, bExpr);

	// 2. Chef Marco waiting at Wedding Arch Reception Table (x = 2.55, y = -0.35)
	V mPos(2.52f, -.38f, .022f);
	float mFeel = T < 18.4f ? -.4f : (T < 24.4f ? 1.15f : -.55f);
	CharExpr mExpr;
	mExpr.mouthOpen = mMouth;
	if (T >= 24.45f) {
		emotion_sweatdrop(*this, M(mPos) * at(0, 0, 1.48f), 1.0f, fmodf(T * 1.4f, 1.f));
	}
	chef_marco(*this, M(mPos) * rz(-pi * .85f), 0.f, mFeel, .45f, T >= 18.6f && T < 24.4f ? 1.15f : .2f, -1.f, 0.f, 0.f, mExpr);

	// 3. The 3-Tier Wedding Cake Prop!
	V cakePos = V(walkDist, -.04f, .86f + hopBall);
	float cakeWobble = slipPuddle * 1.8f + (hopBall > .02f ? 1.1f * sinf(T * 14.f) : 0.f);
	if (T >= 18.4f && T < 23.2f) {
		cakePos = V(2.05f, .10f, .78f); // cleanly on banquet table!
		cakeWobble = 0.f;
	} else if (T >= 23.2f && T < 24.45f) {
		float arc = sat((T - 23.2f) / 1.25f);
		cakePos = mix(V(2.05f, .10f, .78f), V(2.52f, -.38f, 1.94f), arc);
		cakePos.z += .95f * sinf(arc * pi);
		cakeWobble = .35f * sinf(arc * tau * 2.f);
	} else if (T >= 24.45f) {
		// Balanced upright right on top of Chef Marco's chef hat!
		cakePos = V(2.52f, -.38f, 1.94f);
		cakeWobble = 0.f;
		confetti_burst(*this, V(2.52f, -.38f, 2.25f), T - 24.45f);
	}
	wedding_cake_prop(*this, M(cakePos), cakeWobble);

	// 4. Courtyard Tracking Camera -> Arch Reception Reveal
	V eye, look;
	if (T < 18.0f) {
		eye = V(walkDist + .15f, -2.55f, 1.15f);
		look = V(walkDist + .25f, .02f, .86f);
	} else if (T < 23.4f) {
		eye = V(1.85f, -2.45f, 1.18f);
		look = V(1.95f, .05f, .92f);
	} else {
		eye = V(2.05f, -2.55f, 1.38f);
		look = V(2.15f, -.10f, 1.22f);
	}
	view(eye, look, 1.15f, .20f);
}

int main(int argc, char** argv) {
	return run_voxel_cli(argc, argv);
}
