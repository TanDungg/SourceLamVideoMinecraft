#include "voxel_core.hpp"
#include "characters.hpp"
#include "sets_extra.hpp"
#include "props_extra.hpp"
#include "output/voice_envelope.h"

// EP020: The Pool Floatie Snack Island (32.0s = 768 frames @ 24fps)
void Props::scene() {
	hazeStart = 12.0f;
	hazeRate = .0025f;
	pool_party_set(*this);

	const float T = t;
	const int fi = max(0, min(VOICE_FRAMES - 1, int(roundf(T * 24.0f))));
	const float jMouth = JAX_MOUTH[fi];
	const float bMouth = BRUNO_MOUTH[fi];
	const float yMouth = MAYA_MOUTH[fi];

	const float deckZ = .14f;

	// 1. Diving Board on Left Pool Deck (base x = -1.75, tip overhangs pool to x = -0.32!)
	float boardFlex = 0.f;
	if (T >= 10.2f && T < 15.65f) {
		boardFlex = .10f * sinf(T * 7.f);
	} else if (T >= 15.65f && T < 16.5f) {
		boardFlex = -.24f * sinf((T - 15.65f) / .85f * pi) * cosf((T - 15.65f) * 22.f);
	}
	diving_board_prop(*this, M(V(-1.45f, -.05f, deckZ)), boardFlex);

	// Mochi Cat hops onto back of diving board at 13.2s triggering the catapult!
	if (T >= 12.5f) {
		float w = sm(12.5f, 13.4f, T);
		V mPos = mix(V(-2.35f, .35f, deckZ), V(-1.55f, -.05f, deckZ + .34f), w);
		if (T >= 15.4f && T < 15.8f) mPos.z += .22f * sinf((T - 15.4f) / .4f * pi);
		mochi_cat(*this, M(mPos) * rz(0.f), w < .95f ? (T - 12.5f) * 2.5f : -1.f, 1.0f, 0.f, 0.f, 1.f);
	}

	// 2. Bruno Chilling on Giant Pink Donut Pool Floatie + Loaded Nachos!
	// Surfs Jax's cannonball tidal wave smoothly onto the dry right lounge deck at 18.0..20.5s!
	V floatPos(.42f, .18f, -.02f + .02f * sinf(T * 2.6f));
	if (T >= 17.90f) {
		float surf = sm(17.90f, 20.40f, T);
		floatPos = mix(V(.42f, .18f, -.01f), V(1.88f, .18f, deckZ + .02f), surf);
		floatPos.z += .24f * sinf(surf * pi);
	}
	pool_floatie_prop(*this, M(floatPos));

	CharExpr bExpr;
	bExpr.mouthOpen = bMouth;
	bExpr.browAsym = .85f;
	float bFeel = (T >= 17.8f && T < 19.8f) ? -.5f : 1.15f;
	bruno(*this, M(floatPos + V(0, .06f, .12f)) * rz(-pi * .55f), 0.f, bFeel, .45f, .75f, -1.f, 0.f, 0.f, false, 0.f, bExpr);
	nacho_tray_prop(*this, M(floatPos + V(-.05f, -.28f, .34f)), true);
	soda_cup_prop(*this, M(floatPos + V(.34f, -.22f, .28f)));

	// 3. Jax Dry-Land Extendo-Claw -> Diving Board Climb -> EPIC BELLY-FLOP -> Floating with Rubber Ducky!
	V jPos(-1.32f, -.05f, deckZ);
	float jYaw = 0.f, jPose = 0.f, jFeel = .75f, jArmL = .3f, jArmR = .95f, jWalk = -1.f;
	CharExpr jExpr;
	jExpr.mouthOpen = jMouth;
	bool useClaw = (T >= 2.8f && T < 7.6f);

	if (T < 7.8f) {
		jPos = V(-1.28f, -.05f, deckZ);
		jFeel = T >= 5.2f ? -.65f : .85f;
	} else if (T < 10.2f) {
		// Climbs onto the sky-blue diving board tip!
		float u = sm(7.8f, 10.0f, T);
		jPos = mix(V(-1.85f, -.05f, deckZ), V(-.42f, -.05f, deckZ + .34f), u);
		jWalk = (T - 7.8f) * 2.0f;
	} else if (T < 15.65f) {
		jPos = V(-.42f, -.05f, deckZ + .34f - boardFlex * .65f);
		jPose = .28f;
		jFeel = T >= 13.4f ? -.90f : .95f;
		jArmL = 1.05f; jArmR = 1.05f;
		if (T >= 13.4f) jYaw = -pi * .45f;
	} else if (T < 17.85f) {
		// EPIC HORIZONTAL BELLY-FLOP ARC HIGH OVER THE POOL (cleanly inside 9:16 sky)!
		float f = sat((T - 15.65f) / 2.20f);
		jPos = mix(V(-.42f, -.05f, deckZ + .36f), V(.35f, -.02f, .02f), f);
		jPos.z += 1.25f * sinf(f * pi);
		jYaw = -pi * .5f;
		jPose = .85f * sinf(f * pi); // full belly-flop tilt!
		jFeel = -1.0f;
		jArmL = 1.45f; jArmR = 1.45f;
	} else {
		// Bobbing in the pool up to shoulders next to a tiny yellow rubber ducky!
		jPos = V(.48f, -.05f, -.85f + .03f * sinf(T * 3.2f));
		jYaw = -pi * .5f;
		jFeel = 1.92f;
		jArmL = .85f; jArmR = .85f;
	}
	CharAnchors ja = jax(*this, M(jPos) * rz(jYaw), jPose, jFeel, jArmL, jArmR, jWalk, 0.f, 0.f, 0.f, jExpr);
	if (useClaw) {
		float ext = .35f + .68f * sinf(sat((T - 3.2f) / 3.2f) * pi);
		extender_claw_prop(*this, M(jPos + V(.25f, -.05f, .92f)), ext, T > 4.6f);
	}
	if (T >= 17.85f && T <= 20.2f) {
		water_splash_burst(*this, V(.35f, -.02f, .04f), T - 17.85f);
		water_splash_burst(*this, V(.55f, .10f, .12f), T - 17.92f);
	}
	if (T >= 19.5f) {
		squeaky_duck_prop(*this, M(V(.78f, -.12f, -.01f + .02f * cosf(T * 3.5f))) * rz(-pi * .65f), 0.f);
	}

	// 4. Maya cheering beside the right lounge umbrella (x = 2.48, y = 0.25)
	if (T >= 20.0f) {
		V yPos(2.50f, .25f, deckZ);
		CharExpr yExpr;
		yExpr.mouthOpen = yMouth;
		maya(*this, M(yPos) * rz(-pi * .68f), 0.f, 1.20f, .4f, .95f, -1.f, 0.f, 0.f, 0.f, yExpr);
		emotion_sparkles(*this, V(1.95f, .22f, 1.65f), T - 20.5f, .9f);
	}

	// 5. Poolside Wide & Mid-Air Belly-Flop Camera
	V eye, look;
	if (T < 8.0f) {
		eye = V(-.42f, -2.85f, 1.22f);
		look = V(-.35f, .10f, .82f);
	} else if (T < 15.6f) {
		eye = V(-.85f, -2.35f, 1.25f);
		look = V(-.75f, .05f, .92f);
	} else if (T < 18.8f) {
		eye = V(-.05f, -2.95f, 1.38f);
		look = V(.08f, .10f, .95f);
	} else {
		eye = V(1.42f, -3.10f, 1.22f);
		look = V(1.45f, .15f, .72f);
	}
	view(eye, look, 1.14f, .20f);
}

int main(int argc, char** argv) {
	return run_voxel_cli(argc, argv);
}
