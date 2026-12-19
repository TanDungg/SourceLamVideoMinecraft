#include "voxel_core.hpp"
#include "characters.hpp"
#include "sets_extra.hpp"
#include "props_extra.hpp"
#include "output/voice_envelope.h"

// Episode #4 — "The Popcorn Volcano" (32.0s = 768 frames @ 24fps)
void Props::scene() {
	hazeStart = 7.5f;
	hazeRate = .005f;
	useWater = false;
	living_room_set(*this, true);

	const float T = t;
	const int fi = max(0, min(VOICE_FRAMES - 1, int(roundf(T * 24.0f))));
	const float jMouth = JAX_MOUTH[fi];
	const float bMouth = BRUNO_MOUTH[fi];

	const float tableTop = .84f;
	const V makerPos(.04f, .02f, tableTop);

	// 1. Movie-night soda cup & Popcorn Machine State Machine
	soda_cup_prop(*this, M(V(.74f, -.12f, tableTop)));

	float dialLevel = 0.25f;
	if (T >= 8.2f && T < 9.2f) dialLevel = mix(.25f, 1.0f, sm(8.2f, 9.2f, T));
	else if (T >= 9.2f && T < 20.8f) dialLevel = 1.0f;

	float machineFlash = (T >= 13.5f && T < 20.8f && sinf((T - 13.5f) * 18.f) > 0.f) ? 1.f : 0.f;
	float lidPop = T >= 13.5f ? (T < 20.8f ? .35f * fabsf(sinf(T * 24.f)) : 2.30f) : 0.f;
	bool dialBroken = T >= 16.20f;
	V shakeOff(0, 0, 0);
	if (T >= 13.5f && T < 20.8f) {
		float amp = .018f * sat((T - 13.5f) / 5.f);
		shakeOff = V(amp * sinf(T * 52.f), amp * cosf(T * 46.f), fabsf(amp * sinf(T * 38.f)));
	}
	popcorn_maker_prop(*this, M(makerPos + shakeOff), dialLevel, machineFlash, lidPop, dialBroken);

	// 2. Popcorn Volcano Mound & Burst (t >= 20.80s)
	bool erupted = T >= 20.80f;
	if (erupted) {
		popcorn_burst(*this, makerPos + V(0, 0, .52f), T - 20.80f);
		float grow = sm(20.80f, 21.85f, T);
		popcorn_pile_prop(*this, V(-.20f, .20f, tableTop), grow);
		popcorn_pile_prop(*this, V(-.46f, .76f, .46f), grow * .95f); // rises chest-high around Jax without blocking face!
	}
	float popcornOnJax = T >= 21.05f ? sat((T - 21.05f) / .20f) : 0.f;

	// 3. Bruno choreography
	V brunoPos(.68f, .76f, 0.f);
	float brunoYaw = -pi * .5f;
	float brunoWalk = -1.f;
	float brunoPose = 0.f, brunoFeel = .55f, brunoArmL = .1f, brunoArmR = .1f;
	float brunoHeadYaw = 0.f, brunoHeadPitch = 0.f;
	CharExpr bExpr;
	bExpr.mouthOpen = bMouth;
	bool brunoHoldKernel = false;

	if (T < 2.2f) {
		brunoPos = V(.68f, .76f, 0.f);
		brunoYaw = -pi * .5f - .38f * (1.f - sm(1.0f, 1.9f, T));
		brunoFeel = .55f;
		brunoArmR = .65f + .14f * bMouth;
		brunoHeadPitch = .08f * sinf(T * 10.f) * bMouth;
		bExpr.browAsym = .85f;
		bExpr.eyeX = -.25f;
	} else if (T < 4.5f) {
		float walkU = sm(2.3f, 4.1f, T);
		if (T < 2.3f) {
			brunoPos = V(.68f, .76f, 0.f);
			brunoYaw = -pi * .5f;
		} else {
			brunoPos = mix(V(.68f, .76f, 0.f), V(2.45f, 1.98f, 0.f), walkU);
			brunoYaw = atan2f(1.98f - .76f, 2.45f - .68f);
			brunoWalk = (T - 2.3f) * 1.5f;
		}
	} else if (T < 25.0f) {
		brunoPos = V(2.75f, 2.05f, 0.f);
		brunoYaw = -pi * .78f;
		brunoFeel = 1.0f;
	} else if (T < 26.8f) {
		float walkU = sm(25.0f, 26.7f, T);
		brunoPos = mix(V(2.75f, 2.05f, 0.f), V(.56f, .76f, 0.f), walkU);
		brunoYaw = walkU < .92f ? atan2f(.76f - 2.05f, .56f - 2.75f) : mix(atan2f(.76f - 2.05f, .56f - 2.75f), -pi * .5f, (walkU - .92f) / .08f);
		brunoWalk = (T - 25.0f) * 1.6f;
		brunoFeel = 1.05f;
		bExpr.headRoll = .10f * sinf(T * 11.f);
	} else {
		float s = T - 26.8f;
		brunoPos = V(.56f, .76f, 0.f);
		brunoYaw = -pi * .5f - .32f * (1.f - sm(1.5f, 2.3f, s));
		brunoFeel = (T >= 30.05f && T <= 31.6f) ? 1.65f : 1.05f;
		brunoArmL = .18f;
		brunoArmR = .92f + .16f * fabsf(sinf(max(0.f, T - 28.0f) * 8.f));
		brunoHeadPitch = .06f * sinf(s * 6.f);
		bExpr.headRoll = .07f * sinf(s * 4.5f);
		bExpr.browLift = .55f;
		bExpr.eyeX = -.15f;
		brunoHoldKernel = T >= 27.6f;
	}
	CharAnchors bA = bruno(*this, M(brunoPos) * rz(brunoYaw), brunoPose, brunoFeel, brunoArmL, brunoArmR, brunoWalk, brunoHeadYaw, brunoHeadPitch, false, false, bExpr);
	if (brunoHoldKernel) {
		popcorn_kernel_prop(*this, bA.handR * at(.04f, 0, .01f), 1.35f);
	}

	// 4. Jax choreography
	V jaxPos(-2.2f, .78f, 0.f);
	float jaxYaw = 0.f;
	float jaxWalk = -1.f;
	float jaxPose = 0.f, jaxFeel = 0.f, jaxArmL = .05f, jaxArmR = .05f;
	float jaxHeadYaw = 0.f, jaxHeadPitch = 0.f;
	CharExpr jExpr;
	jExpr.mouthOpen = jMouth;
	jExpr.messStyle = 3; // Buttery golden popcorn kernels + nose kernel

	if (T < 2.2f) {
		jaxPos = V(-2.3f, .78f, 0.f);
	} else if (T < 4.5f) {
		float w = sm(2.3f, 3.8f, T);
		jaxPos = mix(V(-1.68f, .76f, 0.f), V(-.46f, .76f, 0.f), w);
		jaxYaw = w < .86f ? 0.f : mix(0.f, -pi * .5f + .38f, (w - .86f) / .14f);
		jaxWalk = w < .98f ? (T - 2.3f) * 1.5f : -1.f;
		jaxPose = .22f;
		jaxFeel = .52f;
		jExpr.browLift = .5f;
		jExpr.eyeX = .45f;
		jExpr.eyeY = -.18f;
	} else if (T < 7.2f) {
		float s = T - 4.5f;
		jaxPos = V(-.46f, .76f, 0.f);
		jaxYaw = -pi * .5f + .38f;
		jaxPose = .35f * (1.f - sm(1.3f, 2.1f, s));
		if (s < 1.30f) {
			jaxFeel = -.85f;
			jExpr.browLift = .95f;
			jExpr.eyeX = .45f;
			jExpr.eyeY = -.35f;
		} else {
			jaxFeel = .55f;
			jExpr.browAsym = 1.0f;
			jExpr.headRoll = -.11f * sm(1.30f, 1.85f, s);
			jExpr.squash = (s > 1.30f && s < 1.70f) ? .08f * sinf((s - 1.30f) * pi / .4f) : 0.f;
		}
		jaxArmR = s > 1.35f ? .55f * sm(1.35f, 2.1f, s) : .15f;
	} else if (T < 10.6f) {
		// Cranks crimson turbo dial ALL the way to MAX!
		float s = T - 7.2f;
		jaxPos = V(-.44f, .76f, 0.f);
		jaxYaw = -pi * .5f + .44f;
		jaxFeel = .55f;
		jaxArmL = .2f;
		jaxArmR = 1.02f * sm(.2f, 1.0f, s) + (s > 1.1f && s < 2.1f ? .18f * sinf((s - 1.1f) * 14.f) : 0.f);
		jExpr.browAsym = .85f;
		jExpr.eyeX = .45f;
		jExpr.eyeY = -.25f;
	} else if (T < 13.5f) {
		// Happy hops holding filling popcorn bucket!
		float s = T - 10.6f;
		float hop = (s > .55f && s < 1.10f) ? .10f * sinf((s - .55f) * pi / .55f) : 0.f;
		jaxPos = V(-.46f, .76f, hop);
		jaxYaw = -pi * .5f + .16f;
		jaxFeel = 1.0f;
		jaxArmL = 1.08f;
		jaxArmR = 1.08f;
		jExpr.browLift = .65f;
		jExpr.headRoll = .10f * sinf(s * 6.f);
		jExpr.squash = hop * .7f;
	} else if (T < 16.0f) {
		// Machine shakes wildly — bucket overflows, Jax reaches to turn dial down!
		float s = T - 13.5f;
		jaxPos = V(-.46f, .76f, 0.f);
		jaxYaw = -pi * .5f + .30f;
		jaxFeel = -.75f;
		jaxArmL = .45f;
		jaxArmR = .92f;
		jExpr.browLift = .90f;
		jExpr.eyeX = .40f;
		jExpr.eyeY = -.20f;
		jExpr.shiver = .45f;
	} else if (T < 20.80f) {
		// Dial snaps off in hand -> peak panic shiver + sweat drop!
		float s = T - 16.0f;
		jaxPos = V(-.46f, .76f, 0.f);
		jaxYaw = -pi * .5f + .18f;
		jaxFeel = -.95f;
		jaxArmL = .85f;
		jaxArmR = 1.15f + .12f * sinf(s * 30.f); // waving detached red dial!
		jExpr.browLift = 1.0f;
		jExpr.eyeX = .40f * sinf(s * 14.f);
		jExpr.eyeY = -.15f;
		jExpr.shiver = s > 2.0f ? 1.0f : .6f;
		jExpr.headRoll = .09f * sinf(s * 24.f);
	} else if (T < 23.8f) {
		// Buried knockback as popcorn volcano erupts!
		float s = T - 20.80f;
		float recoil = sm(0.f, .30f, s);
		jaxPos = V(-.46f, .76f + .18f * recoil, 0.f);
		jaxYaw = -pi * .5f;
		jaxPose = -.16f * (1.f - sm(.4f, 1.3f, s));
		jaxFeel = -.95f;
		jaxArmL = mix(.85f, .25f, sm(.5f, 1.6f, s));
		jaxArmR = mix(1.05f, .25f, sm(.5f, 1.6f, s));
		jExpr.browLift = .8f;
		jExpr.squash = s < .35f ? -.12f * sinf(s * pi / .35f) : 0.f;
	} else {
		float s = T - 23.8f;
		jaxPos = V(-.46f, .90f, 0.f);
		jaxYaw = -pi * .5f;
		jaxFeel = 2.0f;
		jaxArmL = .20f;
		jaxArmR = .20f;
		jExpr.blink = (s > .10f && s < .38f) ? sinf((s - .10f) * pi / .28f) : 0.f;
		jExpr.headRoll = .06f;
		jExpr.eyeX = (T > 26.8f && T < 29.4f) ? .85f : .25f * (1.f - sm(29.4f, 30.0f, T));
	}
	CharAnchors jA = jax(*this, M(jaxPos) * rz(jaxYaw), jaxPose, jaxFeel, jaxArmL, jaxArmR, jaxWalk, popcornOnJax, jaxHeadYaw, jaxHeadPitch, jExpr);

	// Broken crimson turbo dial gripped in Jax's right hand (16.2..20.8s), then dropped on pile
	if (T >= 16.20f && T < 20.80f) {
		mat = 0;
		M dM = jA.handR * at(.04f, 0, .02f);
		box(dM, {}, {.065f, .04f, .065f}, 0xffd21a);
		box(dM, {.02f, 0, .02f}, {.024f, .024f, .035f}, 0xd92626);
	} else if (T >= 20.80f) {
		mat = 0;
		box(at(-.48f, -.08f, tableTop + .24f), {}, {.065f, .04f, .065f}, 0xffd21a);
	}

	// Floating 3D emotion pops
	if (T >= 4.65f && T < 5.75f) {
		float pop = sm(4.65f, 4.82f, T) * (1.f - sm(5.55f, 5.75f, T));
		emotion_exclaim(*this, jA.head.p + V(-.24f, -.05f, .36f), pop);
	}
	if (T >= 5.88f && T < 7.20f) {
		float pop = sm(5.88f, 6.08f, T) * (1.f - sm(7.00f, 7.20f, T));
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
		emotion_sparkles(*this, bA.head.p + V(.16f, -.14f, .16f), T, spInt);
	}

	// 5. Movie Bucket State Machine: COUNTER -> JAX_HANDS -> TOSSED_SIDE
	V buckStart(-.55f, -.04f, tableTop);
	V jaxBuckHold = mix(jA.handL.p, jA.handR.p, .5f) + V(0, -.04f, -.06f);
	if (T < 10.2f) {
		popcorn_bucket_prop(*this, M(buckStart), sm(9.0f, 10.2f, T));
	} else if (T < 10.8f) {
		popcorn_bucket_prop(*this, M(mix(buckStart, jaxBuckHold, sm(10.2f, 10.8f, T))), 1.f);
	} else if (T < 13.6f) {
		popcorn_bucket_prop(*this, M(jaxBuckHold), 1.f);
	} else {
		popcorn_bucket_prop(*this, M(V(-.72f, -.08f, tableTop + (erupted ? .24f : 0.f))), 1.f);
	}

	// 6. Delayed Finale Gag: Stray Popcorn Kernel shoots out & BONKS off Jax's head at 30.52s!
	if (T >= 30.25f && T < 31.4f) {
		V src = makerPos + V(0, 0, .54f);
		V headTop = jA.head({.02f, 0.f, .26f});
		if (T < 30.52f) {
			float u = sm(30.25f, 30.52f, T);
			V p = mix(src, headTop, u) + V(0, 0, .42f * sinf(pi * u));
			popcorn_kernel_prop(*this, M(p) * ry(u * 5.f), 1.45f);
		} else {
			float dt = T - 30.52f;
			V p = mix(headTop, V(-.38f, .18f, tableTop + .42f), sat(dt / .45f)) + V(0, 0, .20f * sinf(pi * sat(dt / .45f)));
			popcorn_kernel_prop(*this, M(p) * rz(dt * 4.f), 1.45f);
		}
	}

	// 7. Cinematic Camera Choreography (12 purposeful shots)
	if (T < 2.2f) {
		float u = sm(0.f, 2.2f, T);
		view({-.10f + .22f * u, -1.36f, 1.50f}, {.24f, .10f, 1.18f}, 1.16f, .40f);
	} else if (T < 4.5f) {
		float u = sm(2.2f, 4.5f, T);
		view({.04f - .16f * u, -1.88f, 1.44f}, {0.f, .48f, 1.24f}, 1.16f, .35f);
	} else if (T < 7.2f) {
		view({-.90f, -.94f, 1.20f}, {-.34f, .38f, 1.16f}, 1.12f, .40f);
	} else if (T < 10.6f) {
		view({-.16f, -1.58f, 1.40f}, {-.10f, .24f, 1.14f}, 1.14f, .36f);
	} else if (T < 13.5f) {
		view({-.46f, -1.38f, 1.46f}, {-.44f, .52f, 1.28f}, 1.18f, .38f);
	} else if (T < 16.0f) {
		// Twist cut: Popcorn maker flashes neon red & shakes violently!
		view({-.12f, -1.48f, 1.38f}, {-.08f, .30f, 1.18f}, 1.16f, .36f);
	} else if (T < 18.4f) {
		// Dial snaps off cleanly in Jax's right hand!
		view({-.24f, -1.34f, 1.46f}, {-.28f, .48f, 1.26f}, 1.20f, .40f);
	} else if (T < 20.80f) {
		// Peak panic close-up with sweat drop & broken red dial!
		view({-.46f, -.86f, 1.54f}, {-.44f, .66f, 1.38f}, 1.28f, .48f);
	} else if (T < 23.8f) {
		// POPCORN VOLCANO ERUPTION!
		float sh = (T < 21.25f) ? .038f * sinf((T - 20.80f) * 58.f) * expf(-(T - 20.80f) * 7.f) : 0.f;
		view({-.16f + sh, -1.72f, 1.46f + sh}, {-.18f, .32f, 1.24f}, 1.10f, .30f);
	} else if (T < 26.8f) {
		view({-.10f, -1.56f, 1.46f}, {-.16f, .65f, 1.32f}, 1.18f, .40f);
	} else if (T < 29.0f) {
		view({.06f, -1.70f, 1.52f}, {.06f, .55f, 1.32f}, 1.16f, .35f);
	} else {
		float pull = sm(29.0f, 32.0f, T);
		view({.06f, -1.62f - .34f * pull, 1.54f + .08f * pull}, {.06f, .60f, 1.32f}, 1.16f, .32f);
	}
}

int main(int argc, char** argv) {
	return run_voxel_cli(argc, argv);
}
