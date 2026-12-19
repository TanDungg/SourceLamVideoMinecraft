#include "voxel_core.hpp"
#include "characters.hpp"
#include "sets_extra.hpp"
#include "props_extra.hpp"
#include "output/voice_envelope.h"

// EP014: The Fishing Dock Lunch Tug (32.0s = 768 frames @ 24fps)
void Props::scene() {
	hazeStart = 12.0f;
	hazeRate = .0025f;
	fishing_pier_set(*this);

	const float T = t;
	const int fi = max(0, min(VOICE_FRAMES - 1, int(roundf(T * 24.0f))));
	const float jMouth = JAX_MOUTH[fi];
	const float bMouth = BRUNO_MOUTH[fi];

	const float deckZ = .24f;
	V lurePos(2.65f, .95f, -.01f);
	if (T >= 7.1f && T <= 9.0f) {
		water_splash_burst(*this, V(2.65f, .95f, .02f), T - 7.1f);
	}
	if (T >= 9.6f && T < 18.0f) {
		float tug = sinf(T * 11.f) * .18f;
		lurePos = V(2.55f + tug, .95f, -.02f);
		if (int(T * 3.f) % 2 == 0) {
			water_splash_burst(*this, V(2.55f, .95f, .02f), fmodf(T, .65f));
		}
	} else if (T >= 18.0f && T < 19.5f) {
		float u = sm(18.0f, 19.45f, T);
		lurePos = mix(V(2.55f, .95f, .05f), V(.35f, .08f, deckZ + .08f), u);
		lurePos.z += 1.45f * sinf(u * pi);
		water_splash_burst(*this, V(2.45f, .95f, .04f), T - 18.0f);
	} else if (T >= 19.5f) {
		lurePos = V(.22f, -.12f, deckZ + .08f);
	}

	// Giant Salmon erupts from water (18.0..32.0s) & Soggy Boot appears on hook at 19.5s!
	if (T >= 18.0f && T < 19.5f) {
		float u = sm(18.0f, 19.45f, T);
		V fp = mix(V(2.55f, .95f, .10f), V(.72f, -.08f, deckZ + .22f), u);
		fp.z += 1.55f * sinf(u * pi);
		giant_fish_prop(*this, M(fp) * rz(pi * .75f) * ry(.4f * cosf(u * pi)), T);
	} else if (T >= 19.5f) {
		giant_fish_prop(*this, M(V(.72f, -.08f, deckZ + .18f)) * rz(-pi * .65f), T < 24.f ? T : 0.f);
	}
	if (T >= 19.5f) {
		soggy_boot_prop(*this, M(V(-.05f, -.22f, deckZ)));
	}

	// Baby Penguin sneaks out from behind cooler, steals loose burger at 21.4s & belly-slides!
	V pengPos(-1.15f, .52f, deckZ);
	float pengYaw = 0.f, pengWalk = -1.f;
	bool pengSlide = false, pengHasBurger = false;
	if (T >= 19.6f && T < 21.5f) {
		float u = sm(19.6f, 21.4f, T);
		pengPos = mix(V(-1.15f, .52f, deckZ), V(.10f, .28f, deckZ), u);
		pengYaw = -.25f;
		pengWalk = (T - 19.6f) * 3.0f;
	} else if (T >= 21.5f) {
		float u = sm(21.5f, 26.5f, T);
		pengPos = mix(V(.10f, .28f, deckZ), V(-2.05f, .22f, deckZ), u);
		pengYaw = pi;
		pengSlide = true;
		pengHasBurger = true;
	}
	penguin_prop(*this, M(pengPos) * rz(pengYaw), pengWalk, pengSlide, false);
	if (pengHasBurger) {
		burger_prop(*this, M(pengPos) * rz(pengYaw) * at(.18f, 0, .20f));
	}

	// 1. Bruno Choreography
	V bPos(-.55f, -.08f, deckZ);
	float bYaw = -.25f, bWalk = -1.f, bFeel = .95f, bArmL = .2f, bArmR = .65f, bPose = 0.f;
	CharExpr bExpr;
	bExpr.mouthOpen = bMouth;
	bool brunoHasBurger = (T < 5.95f);

	if (T < 3.4f) {
		bPos = V(-.55f, -.08f, deckZ);
		bYaw = -pi * .45f;
	} else if (T < 6.2f) {
		bYaw = mix(-pi * .45f, pi * .85f, sm(3.4f, 4.4f, T)); // fooled looking left!
		bFeel = .55f;
	} else if (T < 12.2f) {
		bPos = V(-.48f, -.08f, deckZ);
		bYaw = 0.f;
		bFeel = -.8f;
		bArmR = 1.15f;
	} else if (T < 18.0f) {
		// Grabs Jax's waist & pulls HARD backward in tug of war!
		float tug = sinf(T * 8.f) * .06f;
		bPos = V(-.20f + tug, -.02f, deckZ);
		bYaw = 0.f;
		bPose = -.38f;
		bArmL = .95f; bArmR = .95f;
		bFeel = -.75f;
	} else if (T < 20.5f) {
		// Knocked down backward by giant flying salmon!
		bPos = V(-.75f, -.05f, deckZ + .08f * sinf(sat((T - 18.0f) / 1.5f) * pi));
		bYaw = 0.f;
		bPose = -.75f;
		bFeel = -.95f;
	} else {
		bPos = V(-.68f, -.08f, deckZ);
		bYaw = -pi * .35f;
		bFeel = -1.2f;
		bArmL = .45f; bArmR = .85f;
	}
	CharAnchors ba = bruno(*this, M(bPos) * rz(bYaw), bPose, bFeel, bArmL, bArmR, bWalk, 0.f, 0.f, false, 0.f, bExpr);
	if (brunoHasBurger) {
		burger_prop(*this, M(bPos + V(.22f, -.24f, .86f)));
	}

	// 2. Jax Choreography (casts burger -> epic fishing tug-of-war!)
	V jPos(.45f, -.05f, deckZ);
	float jYaw = .05f, jWalk = -1.f, jFeel = .75f, jArmL = .55f, jArmR = .85f, jPose = 0.f;
	CharExpr jExpr;
	jExpr.mouthOpen = jMouth;
	float rodBend = 0.f;

	if (T < 5.8f) {
		jPos = V(.22f, .10f, deckZ);
		jYaw = -pi * .5f;
		if (T >= 5.5f) { jPos = V(-.10f, .05f, deckZ); jYaw = pi; jArmR = 1.05f; }
	} else if (T < 9.6f) {
		jPos = V(.75f, .05f, deckZ);
		jYaw = .15f;
		jArmR = T < 7.2f ? 1.25f : .85f;
	} else if (T < 18.0f) {
		float tug = sinf(T * 8.f) * .08f;
		jPos = V(.68f + tug, .02f, deckZ);
		jYaw = .12f;
		jPose = -.42f; // leaning WAY back pulling hard!
		jArmL = .98f; jArmR = .98f;
		jFeel = -.85f;
		rodBend = .82f + .16f * sinf(T * 12.f);
		emotion_sweatdrop(*this, M(jPos) * at(0, 0, 1.45f), 1.0f, fmodf(T * 1.6f, 1.f));
	} else if (T < 20.5f) {
		jPos = V(.15f, .08f, deckZ);
		jPose = -.75f;
		jFeel = -.95f;
		rodBend = .25f;
	} else {
		jPos = V(.25f, .15f, deckZ);
		jYaw = -pi * .45f;
		jFeel = 1.15f;
		jExpr.browAsym = .85f;
		jArmR = .75f;
	}
	CharAnchors ja = jax(*this, M(jPos) * rz(jYaw), jPose, jFeel, jArmL, jArmR, jWalk, 0.f, 0.f, 0.f, jExpr);
	fishing_rod_prop(*this, ja.handR, rodBend, lurePos, T >= 6.4f);
	if (T >= 5.95f && T < 7.1f) {
		burger_prop(*this, M(mix(V(-.25f, 0, 1.05f), lurePos, sm(6.2f, 7.1f, T))));
	} else if (T >= 18.0f && T < 21.4f) {
		// Burger bounces onto the pier next to fish before penguin grabs it!
		burger_prop(*this, M(V(.18f, .28f, deckZ + .02f)));
	}

	// 3. Harbor Pier Camera
	V eye, look;
	if (T < 6.4f) {
		eye = V(-.10f, -2.25f, 1.25f);
		look = V(-.10f, .05f, .95f);
	} else if (T < 17.8f) {
		// Epic harbor angle capturing strained fishermen + bent fishing line + ocean!
		eye = V(-.45f, -2.55f, 1.48f);
		look = V(.75f, .35f, .82f);
	} else if (T < 22.5f) {
		eye = V(.10f, -2.35f, 1.32f);
		look = V(.15f, .10f, .78f);
	} else {
		eye = V(-.55f, -2.55f, 1.28f);
		look = V(-.35f, .10f, .82f);
	}
	view(eye, look, 1.15f, .20f);
}

int main(int argc, char** argv) {
	return run_voxel_cli(argc, argv);
}
