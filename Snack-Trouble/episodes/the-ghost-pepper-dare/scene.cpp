#include "voxel_core.hpp"
#include "characters.hpp"
#include "sets_extra.hpp"
#include "props_extra.hpp"
#include "output/voice_envelope.h"

// EP012: The Ghost Pepper Dare (32.0s = 768 frames @ 24fps)
void Props::scene() {
	hazeStart = 12.0f;
	hazeRate = .0025f;
	lakeside_park_set(*this);

	const float T = t;
	const int fi = max(0, min(VOICE_FRAMES - 1, int(roundf(T * 24.0f))));
	const float jMouth = JAX_MOUTH[fi];
	const float bMouth = BRUNO_MOUTH[fi];
	const float yMouth = MAYA_MOUTH[fi];

	// Picnic Table Props (x = 1.15, y = 0.22, top z = 0.78)
	chicken_bucket_prop(*this, M(V(1.30f, .26f, .78f)));
	if (T < 6.0f) {
		ghost_pepper_prop(*this, M(V(.96f, .18f, .80f)));
	}
	if (T >= 27.3f) {
		ghost_pepper_prop(*this, M(V(.98f, .18f, .80f)));
	}

	// Boiling Lake Geyser (19.3..24.0s at x = 0.0, y = 2.45, z = 0.0)
	if (T >= 19.30f && T <= 24.20f) {
		float gInt = sat((T - 19.30f) / .35f) * sat((24.20f - T) / .70f);
		boiling_lake_geyser(*this, V(0.f, 2.45f, -.02f), T, gInt);
	}
	if (T >= 18.60f && T <= 20.50f) {
		water_splash_burst(*this, V(0.f, 2.45f, .02f), T - 18.60f);
	}

	// 1. Jax Choreography (central open foreground grass shore at y = -0.22)
	V jPos(-.12f, -.22f, .08f);
	float jYaw = -.32f, jWalk = -1.f, jFeel = .6f, jArmL = .1f, jArmR = .1f, jPose = 0.f;
	CharExpr jExpr;
	jExpr.mouthOpen = jMouth;
	bool showPepperHand = (T >= 6.0f && T < 7.05f);

	if (T < 5.6f) {
		jPos = V(-.12f, -.22f, .08f);
		jYaw = -.22f;
		jExpr.browAsym = .8f;
	} else if (T < 7.2f) {
		jPos = V(.22f, -.12f, .08f);
		jYaw = .12f;
		jArmR = T < 6.4f ? 1.15f : 1.45f;
		jFeel = .95f;
	} else if (T < 9.5f) {
		jPos = V(-.12f, -.22f, .08f);
		jYaw = -pi * .45f;
		jFeel = 1.15f;
	} else if (T < 17.2f) {
		// TURNS FIERY RED + SHIVERS + DOUBLE EAR STEAM WHISTLE!
		jPos = V(-.12f, -.22f, .08f);
		jYaw = -pi * .50f;
		jExpr.heatRed = sat((T - 9.4f) / 3.0f);
		jExpr.shiver = sat((T - 10.0f) / 2.2f);
		jFeel = -.95f;
		jArmL = 1.18f; jArmR = 1.18f;
		jExpr.browLift = .95f;
	} else if (T < 18.75f) {
		// Rockets along the wooden jetty (top z = 0.14) straight into the lake!
		float w = sm(17.2f, 18.7f, T);
		float jY = mix(-.10f, 2.45f, w);
		float jZ = jY < .72f ? .08f : (jY < 2.05f ? .14f + .35f * sinf(sm(18.0f, 18.7f, T) * pi) : mix(.25f, -.65f, sm(18.3f, 18.7f, T)));
		jPos = V(0.f, jY, jZ);
		jYaw = pi * .5f;
		jWalk = (T - 17.2f) * 3.5f;
		jExpr.heatRed = 1.0f;
		jFeel = -1.0f;
		jArmL = 1.45f; jArmR = 1.45f;
	} else if (T < 23.6f) {
		jPos = V(0.f, 2.45f, -1.6f); // submerged under boiling geyser!
	} else if (T < 29.4f) {
		// Climbs back soaked onto jetty edge facing camera
		float climb = sm(23.6f, 24.4f, T);
		jPos = V(0.f, mix(2.15f, 1.35f, climb), .14f);
		jYaw = -pi * .5f;
		jExpr.heatRed = .32f;
		jFeel = 1.92f; // dizzy dazed half-lid eyes!
		jPose = .18f;
	} else {
		float bolt = sm(29.4f, 31.8f, T);
		jPos = mix(V(0.f, 1.35f, .14f), V(-2.45f, -.35f, .08f), bolt);
		jYaw = pi;
		jWalk = (T - 29.4f) * 3.6f;
		jFeel = -.95f;
		jArmL = 1.4f; jArmR = 1.4f;
	}
	CharAnchors ja = jax(*this, M(jPos) * rz(jYaw), jPose, jFeel, jArmL, jArmR, jWalk, 0.f, 0.f, 0.f, jExpr);
	if (showPepperHand) {
		ghost_pepper_prop(*this, ja.handR * at(.03f, 0, .02f));
	}
	if (T >= 12.2f && T <= 17.3f) {
		float sInt = sat((T - 12.2f) / .8f);
		steam_jet_prop(*this, ja.head, -1.f, T, sInt);
		steam_jet_prop(*this, ja.head,  1.f, T, sInt);
	}

	// 2. Bruno Choreography (completely unobstructed open shore x = 0.62, y = -0.18)
	V bPos(.62f, -.18f, .08f);
	float bYaw = -pi * .78f, bFeel = .85f, bArmL = .15f, bArmR = .55f;
	CharExpr bExpr;
	bExpr.mouthOpen = bMouth;
	if (T >= 18.6f && T < 25.0f) {
		bPos = V(.62f, -.18f, .08f);
		bYaw = pi * .68f;
		bFeel = -.75f;
		bArmL = 1.25f;
	} else if (T >= 27.3f) {
		bPos = V(.62f, -.18f, .08f);
		bYaw = pi * .72f;
		bFeel = 1.15f;
		bExpr.browAsym = .9f;
	}
	bruno(*this, M(bPos) * rz(bYaw), 0.f, bFeel, bArmL, bArmR, -1.f, 0.f, 0.f, false, 0.f, bExpr);

	// 3. Maya enters in surprise when lake erupts!
	V yPos(-2.25f, -.18f, .08f);
	float yWalk = -1.f, yYaw = 0.f, yFeel = -.7f;
	CharExpr yExpr;
	yExpr.mouthOpen = yMouth;
	if (T >= 18.2f && T < 20.0f) {
		float w = sm(18.2f, 19.8f, T);
		yPos = mix(V(-2.25f, -.18f, .08f), V(-.82f, -.18f, .08f), w);
		yWalk = (T - 18.2f) * 2.2f;
		yYaw = w < .8f ? 0.f : pi * .35f;
	} else if (T >= 20.0f) {
		yPos = V(-.82f, -.18f, .08f);
		yYaw = pi * .35f;
		yFeel = T >= 25.0f ? 1.0f : -.7f;
	}
	maya(*this, M(yPos) * rz(yYaw), 0.f, yFeel, .25f, 1.05f, yWalk, 0.f, 0.f, 0.f, yExpr);

	// 4. Camera Framing
	V eye, look;
	if (T < 9.5f) {
		eye = V(.25f, -2.20f, 1.12f);
		look = V(.25f, -.18f, .88f);
	} else if (T < 17.2f) {
		// Tight front closeup on bright-red steaming Jax!
		float push = sm(9.5f, 13.5f, T);
		eye = V(-.12f, mix(-1.95f, -1.65f, push), 1.16f);
		look = V(-.12f, -.22f, 1.02f);
	} else if (T < 24.0f) {
		// Pull back smoothly to show jetty dive & huge turquoise boiling lake geyser!
		eye = V(0.f, -2.45f, 1.32f);
		look = V(0.f, 1.45f, .92f);
	} else {
		eye = V(0.f, -2.35f, 1.15f);
		look = V(.0f, .55f, .82f);
	}
	view(eye, look, 1.15f, .20f);
}

int main(int argc, char** argv) {
	return run_voxel_cli(argc, argv);
}
