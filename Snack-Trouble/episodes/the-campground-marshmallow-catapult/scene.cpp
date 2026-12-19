#include "voxel_core.hpp"
#include "characters.hpp"
#include "sets_extra.hpp"
#include "props_extra.hpp"
#include "output/voice_envelope.h"

// Episode #8 — "The Campground Marshmallow Catapult" (32.0s = 768 frames @ 24fps)
void Props::scene() {
	hazeStart = 12.0f;
	hazeRate = .0025f;
	camp_set(*this);

	const float T = t;
	const int fi = max(0, min(VOICE_FRAMES - 1, int(roundf(T * 24.0f))));
	const float jMouth = JAX_MOUTH[fi];
	const float bMouth = BRUNO_MOUTH[fi];
	const float yMouth = MAYA_MOUTH[fi];

	const float stumpTop = .76f;
	const V smoreHome(-.18f, .02f, stumpTop);
	const V catapultBase(.28f, .08f, stumpTop);

	// 1. Marshmallow + Chocolate Burst & Mess on Jax (t >= 20.80s)
	if (T >= 20.80f) {
		smore_burst(*this, V(-.12f, .78f, 1.48f), T - 20.80f);
	}
	float smoreOnJax = T >= 20.95f ? sat((T - 20.95f) / .18f) : 0.f;

	// 2. Bruno choreography (presents triple s'more -> tent -> laughs)
	V brunoPos(.48f, .76f, 0.f);
	float brunoYaw = -pi * .5f, brunoWalk = -1.f, brunoFeel = .55f, brunoArmL = .12f, brunoArmR = .12f;
	CharExpr bExpr;
	bExpr.mouthOpen = bMouth;

	if (T < 2.4f) {
		brunoPos = V(.48f, .76f, 0.f);
		brunoYaw = -pi * .5f - .28f;
		brunoArmR = .68f + .12f * bMouth;
		bExpr.browLift = .5f;
	} else if (T < 4.5f) {
		float w = sm(2.4f, 4.2f, T);
		brunoPos = mix(V(.48f, .76f, 0.f), V(2.05f, 1.25f, 0.f), w);
		brunoYaw = 0.f;
		brunoWalk = (T - 2.4f) * 1.4f;
	} else if (T < 13.4f) {
		brunoPos = V(2.15f, 1.35f, 0.f);
		brunoYaw = -pi * .8f;
	} else if (T < 16.0f) {
		float w = sm(13.4f, 14.8f, T);
		brunoPos = mix(V(2.15f, 1.35f, 0.f), V(.62f, .82f, 0.f), w);
		brunoYaw = w < .9f ? pi : mix(pi, -pi * .5f - .26f, (w - .9f) / .1f);
		brunoWalk = w < .98f ? (T - 13.4f) * 1.5f : -1.f;
		brunoFeel = 1.0f;
		brunoArmR = .78f;
	} else {
		brunoPos = V(.62f, .82f, 0.f);
		brunoYaw = -pi * .5f - .24f;
		brunoFeel = 1.05f;
		brunoArmL = .35f;
		brunoArmR = .70f;
		bExpr.headRoll = .07f * sinf(T * 5.f);
	}
	bruno(*this, M(brunoPos) * rz(brunoYaw), 0.f, brunoFeel, brunoArmL, brunoArmR, brunoWalk, 0.f, 0.f, false, false, bExpr);

	// 3. Maya choreography
	V mayaPos(-.48f, .76f, 0.f);
	float mayaYaw = -pi * .5f, mayaWalk = -1.f, mayaFeel = .55f, mayaArmL = .12f, mayaArmR = .12f;
	CharExpr yExpr;
	yExpr.mouthOpen = yMouth;

	if (T < 2.5f) {
		mayaPos = V(-.48f, .76f, 0.f);
		mayaYaw = -pi * .5f + .26f;
		mayaFeel = 1.0f;
		mayaArmR = .52f;
	} else if (T < 4.5f) {
		float w = sm(2.5f, 4.2f, T);
		mayaPos = mix(V(-.48f, .76f, 0.f), V(1.95f, 1.48f, 0.f), w);
		mayaYaw = 0.f;
		mayaWalk = (T - 2.5f) * 1.5f;
		mayaFeel = .35f;
	} else if (T < 13.4f) {
		mayaPos = V(2.05f, 1.48f, 0.f);
		mayaYaw = pi;
	} else if (T < 16.0f) {
		float w = sm(13.4f, 14.8f, T);
		mayaPos = mix(V(2.05f, 1.48f, 0.f), V(.30f, .86f, 0.f), w);
		mayaYaw = w < .9f ? pi : mix(pi, -pi * .5f - .38f, (w - .9f) / .1f);
		mayaWalk = w < .98f ? (T - 13.4f) * 1.6f : -1.f;
		mayaFeel = -.70f;
		mayaArmR = 1.15f;
		yExpr.browLift = .9f;
	} else if (T < 22.0f) {
		mayaPos = V(.68f, .88f, 0.f);
		mayaYaw = -pi * .5f - .18f;
		mayaFeel = 1.05f;
		mayaArmL = .32f;
		mayaArmR = .68f;
		yExpr.headRoll = -.07f * sinf(T * 5.f);
	} else {
		mayaPos = V(.26f, .86f, 0.f);
		mayaYaw = -pi * .5f - .18f;
		mayaFeel = (T >= 30.05f && T <= 31.6f) ? 1.65f : 1.05f;
		mayaArmL = .32f;
		mayaArmR = .68f;
		yExpr.headRoll = -.07f * sinf(T * 5.f);
	}
	CharAnchors yA = maya(*this, M(mayaPos) * rz(mayaYaw), 0.f, mayaFeel, mayaArmL, mayaArmR, mayaWalk, 0.f, 0.f, 0.f, yExpr);

	// 4. Jax choreography (sneak -> rock decoy + catapult load -> panic -> splat -> deadpan)
	V jaxPos(-2.4f, .76f, 0.f);
	float jaxYaw = 0.f, jaxWalk = -1.f, jaxPose = 0.f, jaxFeel = 0.f, jaxArmL = .12f, jaxArmR = .12f;
	CharExpr jExpr;
	jExpr.mouthOpen = jMouth;
	jExpr.messStyle = 7;
	jExpr.pepSlide = T >= 29.95f ? 1.0f : 0.f;

	if (T < 4.4f) {
		jaxPos = V(-2.4f, .76f, 0.f);
	} else if (T < 7.2f) {
		float w = sm(4.4f, 5.4f, T);
		jaxPos = mix(V(-1.75f, .76f, 0.f), V(-.36f, .76f, 0.f), w);
		jaxYaw = w < .86f ? 0.f : mix(0.f, -pi * .5f + .26f, (w - .86f) / .14f);
		jaxWalk = w < .98f ? (T - 4.4f) * 1.5f : -1.f;
		float s = T - 4.5f;
		if (s < 1.45f) {
			jaxFeel = -.85f;
			jExpr.browLift = .95f;
			jExpr.eyeX = .45f;
		} else {
			jaxFeel = .55f;
			jExpr.browAsym = 1.0f;
			jExpr.headRoll = -.10f * sm(1.45f, 1.95f, s);
		}
		jaxArmL = .38f;
		jaxArmR = .32f;
	} else if (T < 10.6f) {
		float s = T - 7.2f;
		jaxPos = V(-.34f, .76f, 0.f);
		jaxYaw = -pi * .5f + .22f;
		jaxPose = .25f * (1.f - sm(2.2f, 3.0f, s));
		jaxFeel = .55f;
		jaxArmL = mix(.38f, .96f, sm(1.2f, 2.2f, s));
		jaxArmR = mix(.32f, .96f, sm(1.2f, 2.2f, s));
		jExpr.browAsym = .8f;
	} else if (T < 13.5f) {
		jaxPos = V(-.32f, .76f, 0.f);
		jaxYaw = -pi * .5f + .16f;
		jaxFeel = 1.0f;
		jaxArmL = .85f;
		jaxArmR = .85f;
		jExpr.headRoll = .09f * sinf(T * 5.f);
		jExpr.browLift = .65f;
	} else if (T < 20.80f) {
		float s = T - 13.5f;
		jaxPos = V(-.48f, .76f, 0.f);
		jaxYaw = -pi * .5f + .16f;
		jaxFeel = s > 2.2f ? -.95f : .35f;
		jaxArmL = 1.12f + .22f * sinf(s * 18.f);
		jaxArmR = 1.12f - .22f * sinf(s * 18.f);
		jExpr.browLift = 1.0f;
		jExpr.eyeX = .35f * sinf(s * 12.f);
		jExpr.shiver = s > 4.2f ? 1.0f : .25f;
		jExpr.headRoll = s > 4.2f ? .10f * sinf(s * 20.f) : 0.f;
	} else if (T < 23.8f) {
		float s = T - 20.80f;
		jaxPos = V(-.42f, .76f + .24f * sm(0.f, .30f, s), 0.f);
		jaxYaw = -pi * .5f;
		jaxPose = -.20f * (1.f - sm(.4f, 1.3f, s));
		jaxFeel = -.95f;
		jaxArmL = mix(.95f, .12f, sm(.5f, 1.6f, s));
		jaxArmR = mix(.95f, .12f, sm(.5f, 1.6f, s));
		jExpr.browLift = .8f;
		jExpr.squash = s < .35f ? -.12f * sinf(s * pi / .35f) : 0.f;
	} else {
		float s = T - 23.8f;
		jaxPos = V(-.42f, .90f, 0.f);
		jaxYaw = -pi * .5f;
		jaxFeel = 2.0f;
		jaxArmL = .08f;
		jaxArmR = .08f;
		jExpr.blink = (s > .10f && s < .38f) ? sinf((s - .10f) * pi / .28f) : 0.f;
		jExpr.headRoll = .06f;
	}
	CharAnchors jA = jax(*this, M(jaxPos) * rz(jaxYaw), jaxPose, jaxFeel, jaxArmL, jaxArmR, jaxWalk, smoreOnJax, 0.f, 0.f, jExpr);

	// 4b. Floating 3D Emotion Pops
	if (T >= 4.65f && T < 5.85f) {
		float pop = sm(4.65f, 4.82f, T) * (1.f - sm(5.65f, 5.85f, T));
		emotion_exclaim(*this, jA.head.p + V(-.24f, -.05f, .36f), pop);
	}
	if (T >= 6.00f && T < 7.25f) {
		float pop = sm(6.00f, 6.20f, T) * (1.f - sm(7.05f, 7.25f, T));
		emotion_lightbulb(*this, jA.head.p + V(-.24f, -.05f, .39f), pop, T);
	}
	if (T >= 18.45f && T < 20.75f) {
		float p = fmodf(T - 18.45f, 1.05f) / 1.05f;
		emotion_sweatdrop(*this, jA.head, .96f, p);
	}
	if (T >= 29.20f) {
		emotion_anger_vein(*this, jA.head, .96f, (T - 29.2f) * 9.f);
	}
	if (T >= 30.05f && T < 31.60f) {
		float spInt = sm(30.05f, 30.25f, T) * (1.f - sm(31.25f, 31.60f, T));
		emotion_sparkles(*this, yA.head.p + V(-.20f, -.14f, .32f), T, spInt);
	}

	// 5. Log Catapult, Rock Decoy & Mega S'more State Machines
	float catTilt = -.28f;
	if (T >= 16.2f && T < 20.4f) {
		catTilt = -.28f + .42f * sm(16.2f, 17.6f, T) + .10f * sinf(T * 18.f);
	} else if (T >= 20.4f) {
		catTilt = .48f * sm(20.4f, 20.65f, T) + .35f * (1.f - sm(20.4f, 20.65f, T));
	}
	if (T >= 7.6f) {
		log_catapult_prop(*this, M(catapultBase), catTilt);
	}
	// Rock decoy hidden until 6.95s so zero clipping at 6.2s!
	if (T >= 6.95f && T < 7.8f) {
		camp_rock_prop(*this, M(jA.handL.p + V(-.02f, -.08f, -.02f)));
	} else if (T >= 7.8f && T < 8.8f) {
		camp_rock_prop(*this, M(mix(jA.handL.p + V(-.02f, -.08f, -.02f), smoreHome, sm(7.8f, 8.8f, T))));
	} else if (T >= 8.8f) {
		camp_rock_prop(*this, M(smoreHome));
	}
	// S'more tower: stump (0..8.8) -> sits on left spoon of catapult aiming toward Jax!
	V launchCup = catapultBase + V(-.34f, 0.f, .24f + .22f * sinf(catTilt));
	if (T < 8.8f) {
		smore_tower_prop(*this, M(smoreHome));
	} else if (T < 10.0f) {
		smore_tower_prop(*this, M(mix(smoreHome, launchCup, sm(8.8f, 10.0f, T))));
	} else if (T < 20.4f) {
		V wob = T > 18.4f ? V(-.14f, -.14f, .20f + .06f * fabsf(sinf(T * 18.f))) : V(0, 0, 0);
		smore_tower_prop(*this, M(launchCup + wob) * ry(catTilt * .6f));
	} else if (T < 20.80f) {
		smore_tower_prop(*this, M(mix(launchCup, jA.head.p, sm(20.4f, 20.80f, T))));
	}

	// 6. Mochi & Masked Bandit Raccoon (counterweight is on +X so critters stay cleanly separated from Jax!)
	if (T >= 15.6f && T < 21.5f) {
		float u = sm(15.6f, 17.5f, T);
		V pCat = mix(V(1.15f, .95f, 0.f), catapultBase + V(.38f, -.08f, .30f), u);
		mochi_cat(*this, M(pCat) * rz(-pi * .65f), u < .95f ? T * 2.f : -1.f, 1.f, -.2f, 0.f, sinf(T * 9.f) * .4f);
	} else if (T >= 21.5f) {
		mochi_cat(*this, M(V(.56f, -.24f, stumpTop)) * rz(-pi * .78f), -1.f, 1.f, -.2f, 0.f, sinf(T * 5.f) * .35f);
	}

	V racStump(-.54f, -.22f, stumpTop);
	if (T >= 15.8f && T < 22.0f) {
		float u = sm(15.8f, 17.8f, T);
		V pR = mix(V(1.25f, 1.15f, 0.f), catapultBase + V(.38f, .12f, .30f), u);
		raccoon_prop(*this, M(pR) * rz(-pi * .75f), T * 2.f, false);
	} else if (T >= 22.0f && T < 29.4f) {
		raccoon_prop(*this, M(racStump) * rz(.25f), -1.f, false);
	} else if (T >= 29.4f && T < 29.95f) {
		float u = sm(29.4f, 29.95f, T);
		V p = mix(racStump, jA.head({.28f, -.12f, -.08f}), u) + V(0, 0, .24f * sinf(pi * u));
		raccoon_prop(*this, M(p) * rz(.35f), T * 2.5f, false);
	} else if (T >= 29.95f) {
		float u = sm(29.95f, 30.40f, T);
		V p = mix(jA.head({.28f, -.12f, -.08f}), racStump, u) + V(0, 0, .20f * sinf(pi * u));
		raccoon_prop(*this, M(p) * rz(.10f), u < .95f ? T * 2.f : -1.f, true);
	}

	// 7. Cinematic 12-Shot Camera Choreography
	if (T < 2.4f) {
		float u = sm(0.f, 2.4f, T);
		view({-.16f + .26f * u, -1.62f, 1.44f}, {0.f, .22f, 1.14f}, 1.14f, .35f);
	} else if (T < 4.5f) {
		float u = sm(2.4f, 4.5f, T);
		view({.06f - .18f * u, -1.88f, 1.46f}, {0.f, .46f, 1.22f}, 1.16f, .35f);
	} else if (T < 7.2f) {
		view({-.84f, -.92f, 1.30f}, {-.26f, .46f, 1.24f}, 1.14f, .40f);
	} else if (T < 10.6f) {
		view({-.06f, -1.64f, 1.42f}, {.04f, .22f, 1.12f}, 1.12f, .35f);
	} else if (T < 13.5f) {
		view({-.36f, -1.42f, 1.44f}, {-.28f, .46f, 1.24f}, 1.16f, .38f);
	} else if (T < 16.0f) {
		view({.10f, -1.74f, 1.46f}, {.18f, .42f, 1.24f}, 1.14f, .35f);
	} else if (T < 18.4f) {
		view({.12f, -1.72f, 1.38f}, {.16f, .38f, 1.16f}, 1.10f, .34f);
	} else if (T < 20.80f) {
		// Peak panic close-up with sweat drop & wobbling Mega S'more! ("TOO LATE!" thumbnail)
		view({-.24f, -.90f, 1.56f}, {-.24f, .62f, 1.38f}, 1.22f, .44f);
	} else if (T < 23.8f) {
		float sh = (T < 21.25f) ? .038f * sinf((T - 20.80f) * 58.f) * expf(-(T - 20.80f) * 7.f) : 0.f;
		view({-.08f + sh, -1.72f, 1.46f + sh}, {-.08f, .36f, 1.24f}, 1.10f, .30f);
	} else if (T < 26.8f) {
		view({-.10f, -1.56f, 1.46f}, {-.12f, .65f, 1.32f}, 1.18f, .40f);
	} else if (T < 29.0f) {
		view({.08f, -1.86f, 1.48f}, {.10f, .52f, 1.28f}, 1.12f, .34f);
	} else {
		float pull = sm(29.0f, 32.0f, T);
		view({.06f, -1.80f - .34f * pull, 1.50f + .08f * pull}, {.08f, .52f, 1.26f}, 1.12f, .32f);
	}
}

int main(int argc, char** argv) {
	return run_voxel_cli(argc, argv);
}
