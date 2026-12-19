#include "voxel_core.hpp"
#include "characters.hpp"
#include "sets_extra.hpp"
#include "props_extra.hpp"
#include "output/voice_envelope.h"

// EP017: The Midnight Fridge Raid (32.0s = 768 frames @ 24fps)
void Props::scene() {
	hazeStart = 12.0f;
	hazeRate = .0025f;
	const float T = t;
	bool lightsOn = (T >= 21.80f);
	moonlit_kitchen_set(*this, lightsOn);

	const int fi = max(0, min(VOICE_FRAMES - 1, int(roundf(T * 24.0f))));
	const float jMouth = JAX_MOUTH[fi];
	const float bMouth = BRUNO_MOUTH[fi];
	const float mMouth = MARCO_MOUTH[fi];

	// 1. Towering Stainless Fridge at right-center (x = 0.72, y = 0.95)
	float doorAng = 0.f;
	if (T >= 12.6f && T < 30.2f) {
		doorAng = 1.95f * sm(12.6f, 13.8f, T);
	} else if (T >= 30.2f) {
		doorAng = 1.95f * (1.f - sm(30.2f, 30.75f, T));
	}
	fridge_prop(*this, M(V(.72f, .95f, 0.f)), doorAng);

	// Three Squeaky Yellow Rubber Ducks guarding the floor in front of the fridge!
	V duckPos[3] = {V(-.48f, .18f, 0.f), V(-.12f, .26f, 0.f), V(.20f, .16f, 0.f)};
	for (int d = 0; d < 3; d++) {
		float sq = (T >= 19.65f + d * .25f && T <= 20.9f) ? sinf(sat((T - (19.65f + d * .25f)) / .45f) * pi) : 0.f;
		squeaky_duck_prop(*this, M(duckPos[d]) * rz(-.35f + d * .3f), sq);
	}

	// 2. Bruno ALREADY chillin' INSIDE the open Refrigerator holding the Triple-Decker Sandwich!
	if (doorAng > .08f) {
		V bPos(.68f, .88f, .10f);
		CharExpr bExpr;
		bExpr.mouthOpen = bMouth;
		bExpr.browAsym = .90f;
		float bArmL = .75f, bArmR = T >= 29.8f ? 1.05f : .75f;
		bruno(*this, M(bPos) * rz(-pi * .55f), 0.f, 1.15f, bArmL, bArmR, -1.f, 0.f, 0.f, false, 0.f, bExpr);
		midnight_sandwich_prop(*this, M(bPos + V(-.12f, -.32f, .86f)));
	}

	// 3. Stealth Ninja Jax in Night-Vision Goggles!
	V jPos(-1.35f, .18f, 0.f);
	float jYaw = 0.f, jPose = .18f, jFeel = .55f, jArmL = .65f, jArmR = .65f, jWalk = -1.f;
	CharExpr jExpr;
	jExpr.mouthOpen = jMouth;

	if (T < 4.5f) {
		float w = sm(.4f, 4.2f, T);
		jPos = mix(V(-1.55f, .18f, 0.f), V(-.82f, .18f, 0.f), w);
		jWalk = w < .95f ? T * 1.1f : -1.f;
		jExpr.browAsym = .85f;
	} else if (T < 6.8f) {
		// Freezes spotting the yellow rubber ducks!
		jPos = V(-.82f, .18f, 0.f);
		jFeel = -.65f;
		emotion_exclaim(*this, V(-.82f, .18f, 1.72f), sat((T - 4.6f) / .2f));
	} else if (T < 10.2f) {
		// High exaggerated tiptoe hop over all 3 squeaky ducks!
		float u = sm(6.8f, 9.8f, T);
		jPos = mix(V(-.82f, .18f, 0.f), V(.32f, .32f, 0.f), u);
		jPos.z = .34f * fabsf(sinf(u * pi * 2.f));
		jArmL = 1.05f; jArmR = 1.05f;
		jWalk = (T - 6.8f) * 1.4f;
	} else if (T < 14.4f) {
		// Reaches for fridge door handle & steps slightly left so Bruno inside is 100% visible!
		float openStep = sm(12.6f, 13.6f, T);
		jPos = V(mix(.24f, -.08f, openStep), .30f, 0.f);
		jYaw = pi * .18f;
		jArmR = 1.02f;
		jFeel = T < 13.4f ? .95f : -.85f;
	} else if (T < 19.55f) {
		// Stares shocked at Bruno ALREADY inside the fridge!
		jPos = V(-.08f, .28f, 0.f);
		jYaw = pi * .18f;
		jFeel = -.95f;
		jArmL = 1.25f; jArmR = 1.25f;
		jExpr.shiver = .65f;
	} else if (T < 21.6f) {
		// Jumps backward right onto ALL THREE squeaky ducks!
		float b = sm(19.55f, 20.6f, T);
		jPos = mix(V(-.08f, .28f, 0.f), V(-.48f, .18f, 0.f), b);
		jPos.z = .18f * fabsf(sinf((T - 19.55f) * 12.f));
		jYaw = 0.f;
		jFeel = -1.0f;
		jArmL = 1.45f; jArmR = 1.45f;
	} else {
		// Caught red-handed under bright kitchen lights pretending to sleepwalk with arms straight out!
		jPos = V(-.35f, .15f, 0.f);
		jYaw = -pi * .55f;
		jFeel = 1.92f; // half-closed "sleepwalking" eyes!
		jArmL = 1.05f; jArmR = 1.05f;
		emotion_sweatdrop(*this, M(jPos) * at(0, 0, 1.45f), 1.0f, fmodf(T * 1.5f, 1.f));
	}
	CharAnchors ja = jax(*this, M(jPos) * rz(jYaw), jPose, jFeel, jArmL, jArmR, jWalk, 0.f, 0.f, 0.f, jExpr);
	nvg_goggles_prop(*this, ja.head, 1.0f, !lightsOn);

	// 4. Chef Marco rushes in on the left when the lights snap ON at 21.8s!
	if (T >= 21.6f) {
		float w = sm(21.6f, 22.8f, T);
		V mPos = mix(V(-2.15f, .22f, 0.f), V(-1.22f, .22f, 0.f), w);
		CharExpr mExpr;
		mExpr.mouthOpen = mMouth;
		chef_marco(*this, M(mPos) * rz(-.18f), 0.f, -.85f, .45f, 1.15f, w < .95f ? (T - 21.6f) * 2.2f : -1.f, 0.f, 0.f, mExpr);
	}

	// 5. Suspenseful Stealth Camera Framing
	V eye, look;
	if (T < 10.2f) {
		eye = V(-.35f, -2.05f, .92f);
		look = V(-.25f, .22f, .62f);
	} else if (T < 19.5f) {
		eye = V(.25f, -1.95f, 1.15f);
		look = V(.48f, .65f, .96f);
	} else {
		eye = V(-.20f, -2.45f, 1.16f);
		look = V(-.15f, .45f, .92f);
	}
	view(eye, look, 1.14f, .20f);
}

int main(int argc, char** argv) {
	return run_voxel_cli(argc, argv);
}
