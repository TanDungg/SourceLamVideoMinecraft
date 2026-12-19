#include "voxel_core.hpp"
#include "characters.hpp"
#include "sets_extra.hpp"
#include "props_extra.hpp"
#include "output/voice_envelope.h"

// Episode #5 — "The Drone Burger Heist" (32.0s = 768 frames @ 24fps)
void Props::scene() {
	hazeStart = 9.0f;
	hazeRate = .0035f;
	useWater = false;
	patio_set(*this);

	const float T = t;
	const int fi = max(0, min(VOICE_FRAMES - 1, int(roundf(T * 24.0f))));
	const float jMouth = JAX_MOUTH[fi];
	const float bMouth = BRUNO_MOUTH[fi];

	const float tableTop = .84f;
	const V burgerHome(.06f, .02f, tableTop);
	const V burgerSafe(.62f, .02f, tableTop);

	// 1. Ketchup & Mustard squeeze bottles on picnic table (tipped over on crash at 20.80s)
	if (T < 20.80f) {
		condiment_bottle_prop(*this, M(V(-.58f, -.08f, tableTop)), false);
		condiment_bottle_prop(*this, M(V(-.74f, .08f, tableTop)), true);
	} else {
		condiment_bottle_prop(*this, M(V(-.62f, -.10f, tableTop + .055f)) * ry(1.57f) * rz(.45f), false);
		condiment_bottle_prop(*this, M(V(-.80f, .10f, tableTop + .055f)) * ry(1.57f) * rz(-.35f), true);
		ketchup_burst(*this, V(-.46f, .55f, 1.38f), T - 20.80f);
	}
	float ketchupOnJax = T >= 20.95f ? sat((T - 20.95f) / .18f) : 0.f;

	// 2. Bruno choreography
	V brunoPos(.68f, .76f, 0.f);
	float brunoYaw = -pi * .5f;
	float brunoWalk = -1.f;
	float brunoPose = 0.f, brunoFeel = .55f, brunoArmL = .1f, brunoArmR = .1f;
	float brunoHeadYaw = 0.f, brunoHeadPitch = 0.f;
	CharExpr bExpr;
	bExpr.mouthOpen = bMouth;
	bool holdBlaster = false;
	bool brunoHoldBurger = false;

	if (T < 2.2f) {
		brunoPos = V(.68f, .76f, 0.f);
		brunoYaw = -pi * .5f - .38f * (1.f - sm(1.0f, 1.9f, T));
		brunoFeel = .55f;
		brunoArmR = .55f + .12f * bMouth;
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
	} else if (T < 13.5f) {
		brunoPos = V(2.48f, 2.05f, 0.f);
		brunoYaw = -pi * .78f;
		brunoFeel = .55f;
	} else if (T < 17.8f) {
		// Twist: Bruno steps in patio doorway with bright orange-cyan water blaster!
		float s = T - 13.5f;
		brunoPos = V(2.74f, 1.98f, 0.f);
		brunoYaw = -pi * .62f;
		brunoFeel = s > 2.0f ? 1.05f : .55f;
		brunoArmR = 1.15f * sm(.15f, .90f, s);
		bExpr.browAsym = s < 2.0f ? -.90f : 0.f;
		bExpr.browLift = s >= 2.0f ? .55f : .15f;
		bExpr.eyeX = -.45f;
		holdBlaster = true;
	} else if (T < 25.0f) {
		brunoPos = V(2.75f, 2.05f, 0.f);
		brunoYaw = -pi * .78f;
		brunoFeel = 1.0f;
	} else if (T < 26.8f) {
		float walkU = sm(25.0f, 26.7f, T);
		brunoPos = mix(V(2.75f, 2.05f, 0.f), V(.54f, .76f, 0.f), walkU);
		brunoYaw = walkU < .92f ? atan2f(.76f - 2.05f, .54f - 2.75f) : mix(atan2f(.76f - 2.05f, .54f - 2.75f), -pi * .5f, (walkU - .92f) / .08f);
		brunoWalk = (T - 25.0f) * 1.6f;
		brunoFeel = 1.05f;
		bExpr.headRoll = .10f * sinf(T * 11.f);
	} else {
		float s = T - 26.8f;
		brunoPos = V(.54f, .76f, 0.f);
		brunoYaw = -pi * .5f - .32f * (1.f - sm(1.4f, 2.2f, s));
		brunoFeel = (T >= 30.05f && T <= 31.6f) ? 1.65f : 1.05f;
		float grab = sm(.2f, .95f, s);
		brunoArmL = mix(.2f, 1.08f, grab);
		brunoArmR = mix(.4f, 1.08f, grab);
		brunoHeadPitch = .06f * sinf(s * 6.f);
		bExpr.headRoll = .07f * sinf(s * 4.5f);
		bExpr.browLift = .55f;
		bExpr.eyeX = -.15f;
		brunoHoldBurger = T >= 27.6f;
	}
	CharAnchors bA = bruno(*this, M(brunoPos) * rz(brunoYaw), brunoPose, brunoFeel, brunoArmL, brunoArmR, brunoWalk, brunoHeadYaw, brunoHeadPitch, false, false, bExpr);
	if (holdBlaster) {
		water_blaster_prop(*this, bA.handR * at(.04f, 0, .02f) * ry(-.15f) * rz(.25f));
	}

	// 3. Jax choreography
	V jaxPos(-2.2f, .78f, 0.f);
	float jaxYaw = 0.f;
	float jaxWalk = -1.f;
	float jaxPose = 0.f, jaxFeel = 0.f, jaxArmL = .05f, jaxArmR = .05f;
	float jaxHeadYaw = 0.f, jaxHeadPitch = 0.f;
	CharExpr jExpr;
	jExpr.mouthOpen = jMouth;
	jExpr.messStyle = 4; // Ketchup + mustard + forehead lettuce!
	bool holdController = false;

	if (T < 2.2f) {
		jaxPos = V(-2.3f, .78f, 0.f);
	} else if (T < 4.5f) {
		float w = sm(2.3f, 3.8f, T);
		jaxPos = mix(V(-1.70f, .76f, 0.f), V(-.52f, .76f, 0.f), w);
		jaxYaw = w < .86f ? 0.f : mix(0.f, -pi * .5f + .36f, (w - .86f) / .14f);
		jaxWalk = w < .98f ? (T - 2.3f) * 1.5f : -1.f;
		jaxPose = .22f;
		jaxFeel = .52f;
		jExpr.browLift = .5f;
		jExpr.eyeX = .45f;
		jExpr.eyeY = -.18f;
	} else if (T < 7.2f) {
		float s = T - 4.5f;
		jaxPos = V(-.52f, .76f, 0.f);
		jaxYaw = -pi * .5f + .36f;
		jaxPose = .25f * (1.f - sm(1.2f, 2.0f, s));
		if (s < 1.25f) {
			jaxFeel = -.85f;
			jExpr.browLift = .95f;
			jExpr.eyeX = .45f;
		} else {
			jaxFeel = .55f;
			jExpr.browAsym = 1.0f;
			jExpr.headRoll = -.11f * sm(1.25f, 1.8f, s);
			jExpr.squash = (s > 1.25f && s < 1.65f) ? .08f * sinf((s - 1.25f) * pi / .4f) : 0.f;
		}
		jaxArmR = s > 1.3f ? .55f * sm(1.3f, 2.1f, s) : .15f;
	} else if (T < 10.8f) {
		// Pilots quadcopter cleanly via RC remote
		jaxPos = V(-.52f, .76f, 0.f);
		jaxYaw = -pi * .5f + .30f;
		jaxFeel = .55f;
		jaxArmL = .75f;
		jaxArmR = .75f;
		jExpr.browAsym = .8f;
		jExpr.eyeX = .35f;
		jExpr.eyeY = .25f;
		holdController = true;
	} else if (T < 13.5f) {
		float s = T - 10.8f;
		float hop = (s > .5f && s < 1.05f) ? .10f * sinf((s - .5f) * pi / .55f) : 0.f;
		jaxPos = V(-.52f, .76f, hop);
		jaxYaw = -pi * .5f + .15f;
		jaxFeel = 1.0f;
		jaxArmL = .85f;
		jaxArmR = .85f;
		jExpr.browLift = .65f;
		jExpr.headRoll = .10f * sinf(s * 6.f);
		holdController = true;
	} else if (T < 20.80f) {
		float s = T - 13.5f;
		jaxPos = V(-.52f, .76f, 0.f);
		jaxYaw = -pi * .5f + .15f;
		jaxFeel = s > 2.3f ? -.95f : .3f;
		jaxArmL = .95f + .15f * sinf(s * 24.f);
		jaxArmR = .95f + .15f * cosf(s * 22.f);
		jExpr.browLift = s > 2.3f ? 1.0f : .5f;
		jExpr.eyeX = .25f * sinf(s * 14.f);
		jExpr.eyeY = .45f;
		jExpr.shiver = s > 4.6f ? 1.0f : 0.f;
		jExpr.headRoll = s > 4.6f ? .08f * sinf(s * 22.f) : 0.f;
		holdController = true;
	} else if (T < 23.8f) {
		float s = T - 20.80f;
		float recoil = sm(0.f, .30f, s);
		jaxPos = V(-.52f, .76f + .22f * recoil, 0.f);
		jaxYaw = -pi * .5f;
		jaxPose = -.18f * (1.f - sm(.4f, 1.3f, s));
		jaxFeel = -.95f;
		jaxArmL = mix(.95f, .12f, sm(.5f, 1.6f, s));
		jaxArmR = mix(.95f, .12f, sm(.5f, 1.6f, s));
		jExpr.browLift = .8f;
		jExpr.squash = s < .35f ? -.12f * sinf(s * pi / .35f) : 0.f;
	} else {
		float s = T - 23.8f;
		jaxPos = V(-.52f, .92f, 0.f);
		jaxYaw = -pi * .5f;
		jaxFeel = 2.0f;
		jaxArmL = .08f;
		jaxArmR = .08f;
		jExpr.blink = (s > .10f && s < .38f) ? sinf((s - .10f) * pi / .28f) : 0.f;
		jExpr.headRoll = .06f;
		jExpr.eyeX = (T > 26.8f && T < 29.4f) ? .85f : .25f * (1.f - sm(29.4f, 30.0f, T));
	}
	CharAnchors jA = jax(*this, M(jaxPos) * rz(jaxYaw), jaxPose, jaxFeel, jaxArmL, jaxArmR, jaxWalk, ketchupOnJax, jaxHeadYaw, jaxHeadPitch, jExpr);
	if (holdController) {
		remote_prop(*this, jA.handR * at(.06f, 0, .02f) * ry(-.2f) * rz(.35f), true);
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

	// 4. Yellow Quadcopter State Machine: FLY_IN -> HOVER_GRAPPLE -> WATER_BLASTED_SPINOUT -> CRASH -> SPUTTER_BONK
	V dronePos(-1.6f, .05f, 2.35f);
	float dronePitch = 0.f, droneRoll = 0.f, droneYaw = 0.f;
	bool droneSpark = false;
	float clawDrop = 0.f;

	if (T < 7.0f) {
		dronePos = V(-2.4f, .05f, 2.35f);
	} else if (T < 8.6f) {
		float u = sm(7.0f, 8.6f, T);
		dronePos = mix(V(-1.45f, .05f, 2.05f), burgerHome + V(0, 0, .64f), u);
		droneRoll = .15f * sinf(pi * u);
	} else if (T < 10.2f) {
		dronePos = burgerHome + V(0, 0, .64f + .03f * sinf(T * 5.f));
		clawDrop = sm(8.6f, 9.5f, T);
	} else if (T < 15.8f) {
		// Lifts triple burger smoothly toward left!
		float u = sm(10.2f, 12.8f, T);
		dronePos = mix(burgerHome + V(0, 0, .64f), V(-.12f, .08f, 1.56f), u) + V(0, 0, .03f * sinf(T * 5.f));
		clawDrop = 1.0f;
	} else if (T < 20.80f) {
		// Blasted by super water stream! Drops burger & spirals crazily toward Jax!
		float s = T - 15.8f;
		float u = sm(0.f, 5.0f, s);
		droneSpark = true;
		clawDrop = max(0.f, 1.f - s * .8f);
		dronePos = mix(V(-.12f, .08f, 1.56f), V(-.46f, .52f, 1.44f), u)
			+ V(.16f * sinf(s * 14.f) * (1.f - u), .10f * cosf(s * 12.f), .18f * sinf(s * 10.f) * (1.f - u));
		droneYaw = s * 9.5f;
		dronePitch = .45f * sinf(s * 16.f);
		droneRoll = .45f * cosf(s * 14.f);
	} else if (T < 30.20f) {
		// Crashed on left picnic table smoking slightly
		dronePos = V(-.48f, .10f, tableTop + .04f);
		droneRoll = .35f;
		droneYaw = .8f;
	} else {
		// Delayed finale gag: battered drone sputters weakly upward & BONKS off Jax's head!
		V crashSpot(-.48f, .10f, tableTop + .04f);
		V headTop = jA.head({.02f, 0.f, .28f});
		if (T < 30.52f) {
			float u = sm(30.20f, 30.52f, T);
			dronePos = mix(crashSpot, headTop, u) + V(0, 0, .28f * sinf(pi * u));
			droneRoll = .45f * sinf(T * 24.f);
		} else {
			float u = sm(30.52f, 31.10f, T);
			dronePos = mix(headTop, V(-.76f, .22f, tableTop + .04f), u) + V(0, 0, .16f * sinf(pi * u));
			droneRoll = .40f;
		}
		droneYaw = .8f;
	}
	if (T >= 7.0f) {
		float rotorSpd = T < 20.80f ? T * 38.f : (T >= 30.20f && T < 30.7f ? T * 22.f : .8f);
		drone_prop(*this, M(dronePos) * rz(droneYaw) * ry(dronePitch) * rx(droneRoll), rotorSpd, droneSpark, clawDrop);
	}

	// Super water blaster stream hitting quadcopter at t = 15.6..17.6s!
	if (T >= 15.60f && T < 17.65f) {
		water_stream_prop(*this, bA.handR({.34f, .02f, .04f}), dronePos, T, 1.f);
	}

	// 5. Triple Cheeseburger State Machine: TABLE -> CARRIED_BY_DRONE -> DROPPED_SAFE -> BRUNO_HANDS
	V brunoBurgerHold = mix(bA.handL.p, bA.handR.p, .5f) + V(0, -.04f, .01f);
	if (T < 9.8f) {
		burger_prop(*this, M(burgerHome));
	} else if (T < 16.2f) {
		burger_prop(*this, M(dronePos - V(0, 0, .48f)));
	} else if (T < 18.0f) {
		float u = sm(16.2f, 18.0f, T);
		V p = mix(V(-.12f, .08f, 1.12f), burgerSafe, u) + V(0, 0, .20f * sinf(pi * u));
		burger_prop(*this, M(p));
	} else if (!brunoHoldBurger) {
		burger_prop(*this, M(burgerSafe));
	} else {
		burger_prop(*this, M(brunoBurgerHold));
	}

	// 6. Cinematic Camera Choreography (12 crisp outdoor shots)
	if (T < 2.2f) {
		float u = sm(0.f, 2.2f, T);
		view({-.22f + .24f * u, -1.32f, 1.46f}, {.20f, .10f, 1.14f}, 1.18f, .40f);
	} else if (T < 4.5f) {
		float u = sm(2.2f, 4.5f, T);
		view({.04f - .16f * u, -1.88f, 1.44f}, {0.f, .48f, 1.24f}, 1.16f, .35f);
	} else if (T < 7.2f) {
		view({-.94f, -.94f, 1.20f}, {-.36f, .38f, 1.16f}, 1.12f, .40f);
	} else if (T < 10.8f) {
		// Drone hovers over picnic table & lowers claw onto triple burger!
		view({-.12f, -1.74f, 1.48f}, {-.08f, .24f, 1.22f}, 1.10f, .34f);
	} else if (T < 13.5f) {
		// Jax celebrating air-mail burger!
		view({-.42f, -1.56f, 1.48f}, {-.36f, .45f, 1.32f}, 1.12f, .36f);
	} else if (T < 17.6f) {
		// Twist cut: Bruno in patio archway blasting drone with super water blaster!
		view({1.80f, .52f, 1.48f}, {2.60f, 1.80f, 1.34f}, 1.30f, .44f);
	} else if (T < 20.80f) {
		// Peak panic close-up with sweat drop & sparking yellow drone hurtling at Jax!
		view({-.50f, -.86f, 1.54f}, {-.48f, .64f, 1.38f}, 1.28f, .48f);
	} else if (T < 23.8f) {
		// KETCHUP + MUSTARD CRASH SPLAT!
		float sh = (T < 21.25f) ? .038f * sinf((T - 20.80f) * 58.f) * expf(-(T - 20.80f) * 7.f) : 0.f;
		view({-.18f + sh, -1.72f, 1.46f + sh}, {-.20f, .32f, 1.24f}, 1.10f, .30f);
	} else if (T < 26.8f) {
		view({-.10f, -1.56f, 1.46f}, {-.16f, .65f, 1.32f}, 1.18f, .40f);
	} else if (T < 29.0f) {
		view({.06f, -1.70f, 1.48f}, {.06f, .55f, 1.30f}, 1.16f, .35f);
	} else {
		float pull = sm(29.0f, 32.0f, T);
		view({.06f, -1.62f - .34f * pull, 1.50f + .08f * pull}, {.06f, .60f, 1.30f}, 1.16f, .32f);
	}
}

int main(int argc, char** argv) {
	return run_voxel_cli(argc, argv);
}
