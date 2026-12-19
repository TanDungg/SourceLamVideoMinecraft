#include "voxel_core.hpp"
#include "characters.hpp"
#include "output/voice_envelope.h"

// Pilot #1 v2 — "The TNT Cake Trap" (32.0s = 768 frames @ 24fps)
void Props::scene() {
	hazeStart = 7.5f;
	hazeRate = .005f;
	useWater = false;
	kitchen_set(*this, true);

	const float T = t;
	const int fi = max(0, min(VOICE_FRAMES - 1, int(roundf(T * 24.0f))));
	const float jMouth = JAX_MOUTH[fi];
	const float bMouth = BRUNO_MOUTH[fi];

	const float islandTop = .86f;
	const V boxPos(0.f, .02f, islandTop);

	// 1. Prank Box State Machine: ARMED -> BLINKING -> BURST
	float flash = 0.f, swell = 0.f;
	bool exploded = T >= 21.20f;
	if (!exploded && T >= 17.60f) {
		float u = (T - 17.60f) / 3.60f;
		float freq = 3.5f + 13.f * u * u;
		flash = sinf((T - 17.60f) * tau * freq) > 0.f ? 1.f : 0.f;
		swell = sm(17.6f, 21.2f, T);
	}

	float plateTop = islandTop + .16f;
	if (!exploded) {
		plateTop = islandTop + prank_box_prop(*this, M(boxPos), flash, swell);
	} else {
		// Popped open prank box base stays on counter
		mat = 0;
		box(M(boxPos), {0, 0, .018f}, {.42f, .42f, .036f}, 0xc73028);
		box(M(boxPos), {0, 0, .040f}, {.32f, .32f, .014f}, 0xfff8ec);
		cream_burst(*this, boxPos + V(0, 0, .14f), T - 21.20f);
	}

	// Cream splat on Jax's face once burst hits (t >= 21.42s)
	float creamOnJax = T >= 21.42f ? sat((T - 21.42f) / .18f) : 0.f;

	// 2. Bruno choreography (screen-right host / mastermind)
	V brunoPos(.52f, .78f, 0.f);
	float brunoYaw = -pi * .5f;
	float brunoWalk = -1.f;
	float brunoPose = 0.f, brunoFeel = .55f, brunoArmL = .1f, brunoArmR = .1f;
	float brunoHeadYaw = 0.f, brunoHeadPitch = 0.f;
	bool holdRemote = true, pressRemote = false;
	CharExpr bExpr;
	bExpr.mouthOpen = bMouth;

	if (T < 2.2f) {
		// Setting the cake & arming the prank box while smirking & talking smugly
		brunoPos = V(.48f, .78f, 0.f);
		brunoYaw = -pi * .5f - .42f * (1.f - sm(1.2f, 2.0f, T));
		brunoPose = .35f * (1.f - sm(1.2f, 2.1f, T));
		brunoFeel = .55f;
		brunoArmL = .95f * (1.f - sm(1.1f, 2.0f, T));
		brunoArmR = .35f + .10f * bMouth;
		brunoHeadPitch = .22f * (1.f - sm(1.2f, 2.0f, T)) + .07f * sinf(T * 11.f) * bMouth;
		bExpr.browAsym = .85f;
		bExpr.headRoll = -.07f * sm(.8f, 1.8f, T);
		bExpr.eyeX = -.15f;
		bExpr.eyeY = .10f;
	} else if (T < 4.5f) {
		// Bruno smirks smugly then walks away through open right doorway
		float walkU = sm(2.6f, 4.4f, T);
		if (T < 2.6f) {
			brunoPos = V(.48f, .78f, 0.f);
			brunoYaw = -pi * .5f;
			brunoFeel = .55f;
			brunoHeadYaw = .15f;
			bExpr.browAsym = .7f;
		} else {
			brunoPos = mix(V(.48f, .78f, 0.f), V(2.42f, 1.98f, 0.f), walkU);
			brunoYaw = atan2f(1.98f - .78f, 2.42f - .48f);
			brunoWalk = (T - 2.6f) * 1.45f;
		}
	} else if (T < 15.0f) {
		// Off-screen peeking behind right doorway
		brunoPos = V(2.48f, 2.05f, 0.f);
		brunoYaw = -pi * .78f;
		brunoFeel = .55f;
		brunoArmR = .45f;
	} else if (T < 17.6f) {
		// Twist beat: Bruno smirks with cocked brow, speaks, slams red trigger & grins!
		float s = T - 15.0f;
		brunoPos = V(2.74f, 1.98f, 0.f);
		brunoYaw = -pi * .62f;
		brunoFeel = s > 1.25f ? 1.05f : .55f;
		brunoArmR = 1.18f * sm(.2f, 1.0f, s) + (s > 1.1f && s < 1.7f ? .16f * sinf((s - 1.1f) * pi / .6f) : 0.f);
		brunoHeadPitch = -.04f + .08f * sinf(T * 10.f) * bMouth;
		pressRemote = s > 1.12f && s < 1.85f;
		bExpr.browAsym = s < 1.25f ? -.90f : 0.f;
		bExpr.browLift = s >= 1.25f ? .55f : .15f;
		bExpr.headRoll = s >= 1.25f ? .10f * sinf(s * 6.f) : -.08f;
		bExpr.eyeX = -.45f;
		bExpr.squash = (s > 1.12f && s < 1.38f) ? -.08f * sinf((s - 1.12f) * pi / .26f) : 0.f;
	} else if (T < 24.5f) {
		// Watching from doorway laughing
		brunoPos = V(2.74f, 1.98f, 0.f);
		brunoYaw = -pi * .62f;
		brunoFeel = 1.05f;
		brunoArmR = .85f;
		bExpr.browLift = .5f;
	} else if (T < 26.6f) {
		// Bruno walks joyfully back to counter beside frosted Jax, visibly chuckling
		float walkU = sm(24.5f, 26.5f, T);
		brunoPos = mix(V(2.74f, 1.98f, 0.f), V(.46f, .76f, 0.f), walkU);
		brunoYaw = walkU < .92f ? atan2f(.76f - 1.98f, .46f - 2.74f) : mix(atan2f(.76f - 1.98f, .46f - 2.74f), -pi * .5f, (walkU - .92f) / .08f);
		brunoWalk = (T - 24.5f) * 1.6f;
		brunoFeel = 1.05f;
		bExpr.headRoll = .12f * sinf(T * 12.f);
		bExpr.browLift = .6f;
	} else if (T < 28.8f) {
		// Points at frosted Jax laughing, then reaches out both hands to claim the cake
		float s = T - 26.6f;
		brunoPos = V(.46f, .76f, 0.f);
		brunoYaw = -pi * .5f - .42f * (1.f - sm(27.5f, 28.3f, T));
		brunoFeel = 1.10f;
		float grab = sm(27.3f, 28.2f, T);
		float laughBob = T < 27.5f ? .06f * fabsf(sinf(T * 14.f)) : 0.f;
		brunoArmL = mix(.15f + laughBob * 1.5f, 1.08f, grab);
		brunoArmR = mix(1.08f, 1.08f, grab);
		brunoHeadPitch = laughBob * 1.2f;
		bExpr.headRoll = -.08f + .11f * sinf(s * 12.f) * (1.f - grab);
		bExpr.squash = -laughBob * .9f;
		bExpr.browLift = .65f;
		holdRemote = T < 27.2f;
	} else {
		// Holding cake victoriously & happy grin / cheeky wink toward camera
		brunoPos = V(.46f, .76f, 0.f);
		brunoYaw = -pi * .5f;
		brunoFeel = (T >= 30.0f && T <= 31.6f) ? 1.65f : 1.05f;
		brunoArmL = 1.08f;
		brunoArmR = 1.08f;
		brunoHeadPitch = .06f * sinf((T - 28.8f) * 6.f);
		bExpr.headRoll = .07f * sinf((T - 28.8f) * 4.5f);
		bExpr.browLift = .55f;
		bExpr.eyeX = -.15f;
		holdRemote = false;
	}
	CharAnchors bA = bruno(*this, M(brunoPos) * rz(brunoYaw), brunoPose, brunoFeel, brunoArmL, brunoArmR, brunoWalk, brunoHeadYaw, brunoHeadPitch, holdRemote, pressRemote, bExpr);

	// 3. Jax choreography (screen-left sneaky cake thief)
	V jaxPos(-2.2f, .78f, 0.f);
	float jaxYaw = 0.f;
	float jaxWalk = -1.f;
	float jaxPose = 0.f, jaxFeel = 0.f, jaxArmL = .05f, jaxArmR = .05f;
	float jaxHeadYaw = 0.f, jaxHeadPitch = 0.f;
	CharExpr jExpr;
	jExpr.mouthOpen = jMouth;

	if (T < 2.2f) {
		jaxPos = V(-2.3f, .78f, 0.f);
	} else if (T < 4.5f) {
		// Sneaks in from left toward island admiring the cake
		float w = sm(2.7f, 4.4f, T);
		jaxPos = mix(V(-1.75f, .78f, 0.f), V(-.46f, .78f, 0.f), w);
		jaxYaw = w < .88f ? 0.f : mix(0.f, -pi * .5f, (w - .88f) / .12f);
		jaxWalk = (T - 2.7f) * 1.4f;
		jaxPose = .22f;
		jaxFeel = .52f;
		jExpr.browLift = .45f;
		jExpr.eyeX = .65f * (1.f - w);
		jExpr.eyeY = -.25f;
		jExpr.blushBoost = .35f;
	} else if (T < 7.2f) {
		// Freezes in shock spotting red prank box (!), then gets 200-IQ lightbulb idea!
		float s = T - 4.5f;
		jaxPos = V(-.46f, .78f, 0.f);
		jaxYaw = -pi * .5f + .38f;
		jaxPose = .52f * sm(.1f, .9f, s);
		jaxHeadPitch = .22f * sm(.1f, .9f, s) - .18f * sm(1.35f, 2.15f, s);
		jaxHeadYaw = -.20f * sm(1.35f, 2.15f, s);
		if (s < 1.25f) {
			jaxFeel = -.85f;
			jExpr.browLift = .95f;
			jExpr.eyeY = -.75f;
			jExpr.eyeX = .35f;
			jExpr.squash = s < .35f ? -.10f * sinf(s * pi / .35f) : .06f;
		} else {
			jaxFeel = .55f;
			jExpr.browAsym = 1.0f;
			jExpr.headRoll = -.11f * sm(1.25f, 1.8f, s);
			jExpr.eyeX = -.65f * sm(1.4f, 2.3f, s);
			jExpr.eyeY = -.20f;
			jExpr.squash = (s > 1.3f && s < 1.7f) ? .08f * sinf((s - 1.3f) * pi / .4f) : 0.f;
		}
		jaxArmL = .2f;
		jaxArmR = .25f + (s > 1.35f ? .28f * sm(1.35f, 1.9f, s) : 0.f);
	} else if (T < 10.5f) {
		// Picks up cake & slams brick onto plate with crisp squash impact at 8.95s
		float s = T - 7.2f;
		jaxPos = V(-.42f, .78f, 0.f);
		jaxYaw = -pi * .5f + .32f;
		jaxPose = .35f * (1.f - sm(2.4f, 3.1f, s));
		jaxFeel = .55f;
		jaxArmL = mix(.3f, .98f, sm(.2f, 1.3f, s));
		jaxArmR = .85f * sinf(pi * sat(s / 2.2f)) + .35f * sm(2.2f, 3.0f, s);
		jaxHeadPitch = .12f * (1.f - sm(2.2f, 3.1f, s));
		jExpr.browAsym = .5f;
		jExpr.eyeY = -.45f;
		jExpr.eyeX = .35f * (1.f - sm(1.0f, 2.0f, s));
		if (T >= 8.90f && T < 9.25f) {
			jExpr.squash = -.12f * sinf((T - 8.90f) * pi / .35f);
		}
	} else if (T < 12.8f) {
		// Watches brick stay still on plate smugly
		jaxPos = V(-.42f, .78f, 0.f);
		jaxYaw = -pi * .5f + .22f;
		jaxFeel = .55f;
		jaxArmL = 1.08f;
		jaxArmR = 1.08f;
		jaxHeadPitch = .14f + .06f * jMouth;
		jExpr.browAsym = .75f;
		jExpr.eyeY = -.50f;
	} else if (T < 15.0f) {
		// Joyful cartoon mini-hops holding cake proudly!
		float s = T - 12.8f;
		float hop1 = (s > .30f && s < .82f) ? .11f * sinf((s - .30f) * pi / .52f) : 0.f;
		float hop2 = (s > 1.15f && s < 1.67f) ? .11f * sinf((s - 1.15f) * pi / .52f) : 0.f;
		float sq1 = (s >= .82f && s < 1.04f) ? -.10f * sinf((s - .82f) * pi / .22f) : 0.f;
		float sq2 = (s >= 1.67f && s < 1.90f) ? -.10f * sinf((s - 1.67f) * pi / .23f) : 0.f;
		jaxPos = V(-.44f, .78f, hop1 + hop2);
		jaxYaw = -pi * .5f;
		jaxFeel = 1.0f;
		jaxArmL = 1.08f;
		jaxArmR = 1.08f + .30f * fabsf(sinf(s * 6.f));
		jExpr.squash = sq1 + sq2 + (hop1 + hop2) * .7f;
		jExpr.headRoll = .12f * sinf(s * 7.f);
		jExpr.browLift = .65f;
		jExpr.blushBoost = .4f;
	} else if (T < 17.6f) {
		// Holding cake proudly in background during Bruno twist beat
		jaxPos = V(-.44f, .78f, 0.f);
		jaxYaw = -pi * .5f;
		jaxFeel = 1.0f;
		jaxArmL = 1.08f;
		jaxArmR = 1.08f;
	} else if (T < 21.2f) {
		// Alarm starts -> peak panic tremor, wide eyes, tiny pinprick pupils & sweat drop!
		float s = T - 17.6f;
		jaxPos = V(-.44f, .78f, 0.f);
		jaxYaw = -pi * .5f + .25f * sm(.2f, .9f, s);
		jaxFeel = s > 1.0f ? -.95f : .15f;
		jaxHeadPitch = .26f * sm(.2f, .9f, s);
		jaxArmL = 1.08f;
		jaxArmR = 1.08f;
		jExpr.browLift = s > .8f ? 1.0f : .4f;
		jExpr.eyeY = -.85f;
		jExpr.eyeX = .25f * sinf(s * 14.f);
		jExpr.shiver = s > 1.65f ? sat((s - 1.65f) / .5f) : 0.f;
		jExpr.headRoll = s > 1.65f ? .08f * sinf(s * 22.f) : 0.f;
		jExpr.squash = s > 1.65f ? -.05f : 0.f;
	} else if (T < 23.5f) {
		// KA-POOF explosive recoil & spluttering covered in whipped cream!
		float s = T - 21.2f;
		float recoil = sm(0.f, .32f, s);
		jaxPos = V(-.46f, .78f + .28f * recoil, 0.f);
		jaxYaw = -pi * .5f;
		jaxPose = -.22f * (1.f - sm(.4f, 1.3f, s));
		jaxFeel = -.95f;
		jaxArmL = 1.08f;
		jaxArmR = 1.08f;
		jExpr.browLift = .9f;
		jExpr.eyeY = -.3f;
		jExpr.squash = s < .35f ? -.12f * sinf(s * pi / .35f) : 0.f;
		jExpr.blushBoost = .6f;
		jExpr.headRoll = -.09f * (1.f - sm(.4f, 1.5f, s));
	} else if (T < 26.0f) {
		// Slow shell-shocked blink -> fierce half-lidded deadpan glare ("Ugh... seriously?!")
		float s = T - 23.5f;
		jaxPos = V(-.46f, .92f, 0.f);
		jaxYaw = -pi * .5f;
		jaxFeel = 2.0f;
		jaxArmL = 1.08f;
		jaxArmR = 1.08f;
		jExpr.blink = (s > .08f && s < .36f) ? sinf((s - .08f) * pi / .28f) : 0.f;
		jExpr.headRoll = .07f * sm(.35f, .95f, s);
		jExpr.eyeX = .10f;
		jExpr.blushBoost = .75f;
	} else if (T < 28.8f) {
		// Bruno takes cake; Jax glares hard side-eye at Bruno!
		jaxPos = V(-.46f, .92f, 0.f);
		jaxYaw = -pi * .5f;
		jaxFeel = 2.0f;
		float empty = sm(27.8f, 28.6f, T);
		jaxArmL = mix(1.08f, .10f, empty);
		jaxArmR = mix(1.08f, .10f, empty);
		jaxHeadYaw = -.26f * (1.f - sm(28.2f, 28.7f, T));
		jExpr.eyeX = .85f;
		jExpr.headRoll = .07f;
		jExpr.blushBoost = .7f;
	} else {
		// Defeated deadpan glare straight into lens + anger vein + final nose cream plop
		jaxPos = V(-.46f, .92f, 0.f);
		jaxYaw = -pi * .5f;
		jaxFeel = 2.0f;
		jaxArmL = .06f;
		jaxArmR = .06f;
		jExpr.headRoll = .06f;
		jExpr.eyeX = .45f * (1.f - sm(28.8f, 29.6f, T));
		jExpr.blushBoost = .75f;
	}
	CharAnchors jA = jax(*this, M(jaxPos) * rz(jaxYaw), jaxPose, jaxFeel, jaxArmL, jaxArmR, jaxWalk, creamOnJax, jaxHeadYaw, jaxHeadPitch, jExpr);

	// 3b. Floating 3D Voxel Emotion Pops (no text — pure expressive icons!)
	if (T >= 4.52f && T < 5.70f) {
		float pop = sm(4.52f, 4.70f, T) * (1.f - sm(5.50f, 5.70f, T));
		emotion_exclaim(*this, jA.head.p + V(-.34f, -.05f, .34f), pop);
	}
	if (T >= 5.78f && T < 7.15f) {
		float pop = sm(5.78f, 5.98f, T) * (1.f - sm(6.95f, 7.15f, T));
		emotion_lightbulb(*this, jA.head.p + V(-.34f, -.05f, .38f), pop, T);
	}
	if (T >= 19.60f && T < 21.15f) {
		float p = fmodf(T - 19.60f, 1.05f) / 1.05f;
		emotion_sweatdrop(*this, jA.head, .96f, p);
	}
	if (T >= 29.00f) {
		emotion_anger_vein(*this, jA.head, .96f, (T - 29.0f) * 9.f);
	}
	if (T >= 30.00f && T < 31.60f) {
		float spInt = sm(30.00f, 30.20f, T) * (1.f - sm(31.25f, 31.60f, T));
		emotion_sparkles(*this, bA.head.p + V(.16f, -.14f, .16f), T, spInt);
	}

	// Tiny comedic cream glob falling from Jax's nose at t = 29.8..31.2s
	if (T >= 29.8f && T < 31.2f) {
		float dt = T - 29.8f;
		V noseW = jA.head({.24f, 0.f, -.07f});
		float dropZ = max(islandTop + .02f, noseW.z - 4.9f * dt * dt);
		mat = 0;
		box(at(noseW.x, min(.36f, noseW.y), dropZ), {}, {.042f, .042f, .034f}, 0xfffdf7);
	}

	// 4. Terracotta Brick State Machine: SIDE_COUNTER -> CARRIED -> ON_PLATE -> KNOCKED_OFF
	V brickSide(-.72f, -.04f, islandTop);
	if (T < 8.0f) {
		brick_prop(*this, M(brickSide));
	} else if (T < 9.2f) {
		float u = sm(8.0f, 9.2f, T);
		V bp = mix(brickSide, boxPos + V(0, 0, plateTop - islandTop), u) + V(0, 0, .26f * sinf(pi * u));
		brick_prop(*this, M(bp));
	} else if (!exploded) {
		brick_prop(*this, M(boxPos + V(0, 0, plateTop - islandTop)));
	} else {
		float dt = T - 21.20f;
		if (dt < .85f) {
			V bp = boxPos + V(-.55f * dt, -.12f * dt, (plateTop - islandTop) + 3.2f * dt - 4.9f * dt * dt);
			bp.z = max(islandTop, bp.z);
			brick_prop(*this, M(bp) * ry(dt * 7.f));
		} else {
			brick_prop(*this, M(V(-.52f, -.08f, islandTop)) * rz(.42f));
		}
	}

	// 5. Cake State Machine: ON_PLATE -> JAX_HANDS -> BRUNO_HANDS
	V jaxCakeHold = mix(jA.handL.p, jA.handR.p, .5f) + V(0, -.04f, .01f);
	V brunoCakeHold = mix(bA.handL.p, bA.handR.p, .5f) + V(0, -.04f, .01f);
	if (T >= 12.8f && T < 15.0f) {
		float spInt = sm(12.8f, 13.1f, T) * (1.f - sm(14.6f, 15.0f, T));
		emotion_sparkles(*this, jaxCakeHold + V(0, 0, .22f), T, spInt);
	}
	if (T < 7.6f) {
		cake_prop(*this, M(boxPos + V(0, 0, plateTop - islandTop)));
	} else if (T < 8.6f) {
		float u = sm(7.6f, 8.6f, T);
		cake_prop(*this, M(mix(boxPos + V(0, 0, plateTop - islandTop), jaxCakeHold, u)));
	} else if (T < 27.6f) {
		cake_prop(*this, M(jaxCakeHold));
	} else if (T < 28.6f) {
		float u = sm(27.6f, 28.6f, T);
		cake_prop(*this, M(mix(jaxCakeHold, brunoCakeHold, u) + V(0, 0, .06f * sinf(pi * u))));
	} else {
		cake_prop(*this, M(brunoCakeHold));
	}

	// 6. Cinematic Camera Choreography (13 purposeful shots, tight phone-friendly framing, 0 text/HUD)
	if (T < 2.2f) {
		// Shot 1 (Hook): Low close-up on cake + red "!" prank box + Bruno clearly visible talking behind counter
		float u = sm(0.f, 2.2f, T);
		view({-.34f + .26f * u, -1.26f, 1.46f}, {.04f, .10f, 1.16f}, 1.18f, .40f);
	} else if (T < 4.5f) {
		// Shot 2 (Context): Tight medium two-shot across kitchen island — Bruno leaves, Jax sneaks in
		float u = sm(2.2f, 4.5f, T);
		view({.04f - .16f * u, -1.85f, 1.44f}, {0.f, .48f, 1.25f}, 1.16f, .35f);
	} else if (T < 7.2f) {
		// Shot 3 (Discovery): Close-up on crouching Jax spotting red box & getting 200-IQ lightbulb idea
		view({-.84f, -.92f, 1.18f}, {-.26f, .38f, 1.16f}, 1.14f, .42f);
	} else if (T < 10.5f) {
		// Shot 4 (First Action): Over-counter medium shot — Jax lifts cake & slams brick onto plate
		view({-.16f, -1.52f, 1.42f}, {-.16f, .24f, 1.14f}, 1.15f, .40f);
	} else if (T < 12.8f) {
		// Shot 5: Tight close-up confirming brick rests stably on plate
		view({.42f, -.94f, 1.24f}, {0.f, .02f, 1.06f}, 1.32f, .52f);
	} else if (T < 15.0f) {
		// Shot 6: Medium shot — Jax hops joyfully raising cake high + sparkles
		view({-.44f, -1.46f, 1.46f}, {-.44f, .55f, 1.32f}, 1.16f, .40f);
	} else if (T < 17.6f) {
		// Shot 7 (Twist): Cut to open right doorway — Bruno smirks, speaks & presses glowing silver remote!
		view({1.85f, .62f, 1.48f}, {2.68f, 1.88f, 1.36f}, 1.36f, .48f);
	} else if (T < 19.6f) {
		// Shot 8: Tight front close-up on prank box flashing neon red & swelling
		view({-.20f, -.94f, 1.16f}, {0.f, .02f, .98f}, 1.38f, .55f);
	} else if (T < 21.2f) {
		// Shot 9: Terrified O-mouth close-up on shivering Jax with sweat drop looking down
		view({-.44f, -.82f, 1.56f}, {-.44f, .68f, 1.42f}, 1.35f, .52f);
	} else if (T < 23.5f) {
		// Shot 10 (Explosion Climax): Dynamic close-medium island shot — KA-POOF cream & confetti explosion!
		float sh = (T < 21.55f) ? .035f * sinf((T - 21.2f) * 58.f) * expf(-(T - 21.2f) * 7.f) : 0.f;
		view({-.14f + sh, -1.68f, 1.42f + sh}, {-.16f, .28f, 1.22f}, 1.10f, .30f);
	} else if (T < 26.0f) {
		// Shot 11: Close-up on stunned cream-frosted Jax glaring
		view({-.46f, -.90f, 1.56f}, {-.46f, .86f, 1.42f}, 1.28f, .50f);
	} else if (T < 28.8f) {
		// Shot 12 (Resolution): Tight two-shot — Bruno walks in chuckling, takes cake cleanly from Jax
		view({.02f, -1.68f, 1.44f}, {.02f, .55f, 1.28f}, 1.18f, .35f);
	} else {
		// Shot 13 (Payoff Finale): Slow dolly-out two-shot — Bruno winks with cake, Jax glares + nose cream plop
		float pull = sm(28.8f, 32.0f, T);
		view({.02f, -1.58f - .38f * pull, 1.44f + .08f * pull}, {.02f, .60f, 1.28f}, 1.18f, .32f);
	}
}

int main(int argc, char** argv) {
	return run_voxel_cli(argc, argv);
}
