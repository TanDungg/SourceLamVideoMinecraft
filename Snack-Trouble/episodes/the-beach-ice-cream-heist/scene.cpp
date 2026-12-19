#include "voxel_core.hpp"
#include "characters.hpp"
#include "sets_extra.hpp"
#include "props_extra.hpp"
#include "output/voice_envelope.h"

// Episode #6 — "The Beach Ice Cream Heist" (32.0s = 768 frames @ 24fps)
void Props::scene() {
	hazeStart = 10.0f;
	hazeRate = .0030f;
	beach_set(*this);

	const float T = t;
	const int fi = max(0, min(VOICE_FRAMES - 1, int(roundf(T * 24.0f))));
	const float jMouth = JAX_MOUTH[fi];
	const float yMouth = MAYA_MOUTH[fi];
	const float mMouth = MARCO_MOUTH[fi];

	const float tableTop = .78f;
	const V coneSpot(.04f, .02f, tableTop);

	// 1. Burst & Rainbow Ice Cream Mess on Jax (t >= 20.80s)
	if (T >= 20.80f) {
		ice_cream_burst(*this, V(-.38f, .72f, 1.48f), T - 20.80f);
	}
	float iceOnJax = T >= 20.95f ? sat((T - 20.95f) / .18f) : 0.f;

	// 2. Chef Marco choreography (proud toque + bouncing mustache!)
	V marcoPos(.54f, .74f, 0.f);
	float marcoYaw = -pi * .5f, marcoWalk = -1.f, marcoArmL = .1f, marcoArmR = .1f;
	CharExpr mExpr;
	mExpr.mouthOpen = mMouth;

	if (T < 2.4f) {
		marcoPos = V(.54f, .74f, 0.f);
		marcoYaw = -pi * .5f - .30f;
		marcoArmR = .72f + .15f * mMouth;
		mExpr.browLift = .55f;
	} else if (T < 4.5f) {
		float w = sm(2.4f, 4.2f, T);
		marcoPos = mix(V(.54f, .74f, 0.f), V(2.45f, 1.10f, 0.f), w);
		marcoYaw = 0.f;
		marcoWalk = (T - 2.4f) * 1.4f;
	} else if (T < 25.4f) {
		marcoPos = V(2.55f, 1.10f, 0.f);
		marcoYaw = -pi * .8f;
	} else if (T < 27.2f) {
		float w = sm(25.4f, 27.1f, T);
		marcoPos = mix(V(2.55f, 1.10f, 0.f), V(1.06f, .86f, 0.f), w);
		marcoYaw = w < .9f ? pi : mix(pi, -pi * .5f - .25f, (w - .9f) / .1f);
		marcoWalk = (T - 25.4f) * 1.5f;
	} else {
		marcoPos = V(1.06f, .86f, 0.f);
		marcoYaw = -pi * .5f - .25f;
		marcoArmL = .35f;
		marcoArmR = .85f + .12f * fabsf(sinf(T * 6.f));
		mExpr.headRoll = .07f * sinf(T * 5.f);
		mExpr.browLift = .55f;
	}
	chef_marco(*this, M(marcoPos) * rz(marcoYaw), 0.f, T < 25.4f ? .55f : 1.05f, marcoArmL, marcoArmR, marcoWalk, 0.f, .05f * sinf(T * 6.f) * mMouth, mExpr);

	// 3. Maya choreography (coral jacket + twin pigtails!)
	V mayaPos(-.52f, .74f, 0.f);
	float mayaYaw = -pi * .5f, mayaWalk = -1.f, mayaFeel = .55f, mayaArmL = .1f, mayaArmR = .1f;
	CharExpr yExpr;
	yExpr.mouthOpen = yMouth;

	if (T < 2.6f) {
		mayaPos = V(-.52f, .74f, 0.f);
		mayaYaw = -pi * .5f + .28f;
		mayaFeel = 1.0f;
		mayaArmR = .55f;
		yExpr.browLift = .5f;
	} else if (T < 4.5f) {
		float w = sm(2.6f, 4.3f, T);
		mayaPos = mix(V(-.52f, .74f, 0.f), V(2.40f, 1.35f, 0.f), w);
		mayaYaw = 0.f;
		mayaWalk = (T - 2.6f) * 1.6f;
		mayaFeel = .3f;
	} else if (T < 13.4f) {
		mayaPos = V(2.45f, 1.35f, 0.f);
		mayaYaw = pi;
	} else if (T < 16.0f) {
		// Twist: Maya rushes back pointing furiously at thief Jax!
		float w = sm(13.4f, 14.8f, T);
		mayaPos = mix(V(2.25f, .95f, 0.f), V(.56f, .78f, 0.f), w);
		mayaYaw = w < .9f ? pi : mix(pi, -pi * .5f - .42f, (w - .9f) / .1f);
		mayaWalk = w < .98f ? (T - 13.4f) * 1.7f : -1.f;
		mayaFeel = -.75f;
		mayaArmR = 1.18f;
		yExpr.browLift = .9f;
	} else if (T < 25.0f) {
		mayaPos = V(.56f, .78f, 0.f);
		mayaYaw = -pi * .5f - .35f;
		mayaFeel = T >= 20.8f ? 1.05f : -.65f;
		mayaArmR = .65f;
	} else {
		mayaPos = V(.44f, .78f, 0.f);
		mayaYaw = -pi * .5f - .20f;
		mayaFeel = (T >= 30.05f && T <= 31.6f) ? 1.65f : 1.05f;
		mayaArmL = .35f;
		mayaArmR = .75f;
		yExpr.headRoll = .08f * sinf(T * 5.f);
		yExpr.browLift = .55f;
	}
	CharAnchors yA = maya(*this, M(mayaPos) * rz(mayaYaw), 0.f, mayaFeel, mayaArmL, mayaArmR, mayaWalk, 0.f, 0.f, .05f * sinf(T * 6.f) * yMouth, yExpr);

	// 4. Jax choreography (sneak -> decoy swap -> run into Mochi & beach ball -> splash!)
	V jaxPos(-2.4f, .76f, 0.f);
	float jaxYaw = 0.f, jaxWalk = -1.f, jaxPose = 0.f, jaxFeel = .0f, jaxArmL = .1f, jaxArmR = .1f;
	float jaxHeadYaw = 0.f, jaxHeadPitch = 0.f;
	CharExpr jExpr;
	jExpr.mouthOpen = jMouth;
	jExpr.messStyle = 5;
	jExpr.pepSlide = T >= 30.40f ? 1.0f : 0.f; // Cherry pinched off Jax's nose by crab at 30.40s!

	if (T < 4.4f) {
		jaxPos = V(-2.4f, .76f, 0.f);
	} else if (T < 7.2f) {
		// Sneaks in from left surfboard, spots 5-scoop tower (! -> lightbulb)
		float w = sm(4.4f, 5.4f, T);
		jaxPos = mix(V(-1.75f, .76f, 0.f), V(-.52f, .76f, 0.f), w);
		jaxYaw = w < .86f ? 0.f : mix(0.f, -pi * .5f + .36f, (w - .86f) / .14f);
		jaxWalk = w < .98f ? (T - 4.4f) * 1.5f : -1.f;
		float s = T - 4.5f;
		if (s < 1.5f) {
			jaxFeel = -.85f;
			jExpr.browLift = .95f;
			jExpr.eyeX = .45f;
		} else {
			jaxFeel = .55f;
			jExpr.browAsym = 1.0f;
			jExpr.headRoll = -.11f * sm(1.5f, 2.0f, s);
		}
		jaxArmL = .45f;
		jaxArmR = .35f;
	} else if (T < 10.6f) {
		// Swaps sandy cone decoy onto table & grabs 5-scoop mega cone!
		float s = T - 7.2f;
		jaxPos = V(-.48f, .76f, 0.f);
		jaxYaw = -pi * .5f + .30f;
		jaxPose = .30f * (1.f - sm(2.2f, 3.0f, s));
		jaxFeel = .55f;
		jaxArmL = mix(.45f, 1.08f, sm(1.4f, 2.4f, s));
		jaxArmR = mix(.45f, 1.08f, sm(1.4f, 2.4f, s));
		jExpr.browAsym = .8f;
	} else if (T < 13.5f) {
		float s = T - 10.6f;
		float hop = (s > .5f && s < 1.05f) ? .10f * sinf((s - .5f) * pi / .55f) : 0.f;
		jaxPos = V(-.48f, .76f, hop);
		jaxYaw = -pi * .5f + .16f;
		jaxFeel = 1.0f;
		jaxArmL = 1.08f;
		jaxArmR = 1.08f;
		jExpr.headRoll = .10f * sinf(s * 6.f);
		jExpr.browLift = .65f;
	} else if (T < 20.80f) {
		// Starts backing up dodging Mochi -> slips wildly on beach ball!
		float s = T - 13.5f;
		jaxPos = V(-.42f, .76f, s > 4.6f ? .16f + .06f * sinf(s * 18.f) : 0.f);
		jaxYaw = -pi * .5f + .15f;
		jaxFeel = s > 2.3f ? -.95f : .4f;
		jaxArmL = s > 4.6f ? 1.15f + .35f * sinf(s * 24.f) : 1.08f;
		jaxArmR = s > 4.6f ? 1.15f - .35f * sinf(s * 24.f) : 1.08f;
		jExpr.browLift = 1.0f;
		jExpr.eyeX = .35f * sinf(s * 14.f);
		jExpr.eyeY = s > 4.6f ? -.45f : 0.f;
		jExpr.shiver = s > 4.6f ? 1.0f : 0.f;
		jExpr.headRoll = s > 4.6f ? .14f * sinf(s * 18.f) : 0.f;
	} else if (T < 23.8f) {
		float s = T - 20.80f;
		float recoil = sm(0.f, .30f, s);
		jaxPos = V(-.44f, .76f + .26f * recoil, 0.f);
		jaxYaw = -pi * .5f;
		jaxPose = -.18f * (1.f - sm(.4f, 1.3f, s));
		jaxFeel = -.95f;
		jaxArmL = mix(.95f, .12f, sm(.5f, 1.6f, s));
		jaxArmR = mix(.95f, .12f, sm(.5f, 1.6f, s));
		jExpr.browLift = .8f;
		jExpr.squash = s < .35f ? -.12f * sinf(s * pi / .35f) : 0.f;
	} else {
		float s = T - 23.8f;
		jaxPos = V(-.44f, .92f, 0.f);
		jaxYaw = -pi * .5f;
		jaxFeel = 2.0f;
		jaxArmL = .08f;
		jaxArmR = .08f;
		jExpr.blink = (s > .10f && s < .38f) ? sinf((s - .10f) * pi / .28f) : 0.f;
		jExpr.headRoll = .06f;
		jExpr.eyeX = (T > 26.8f && T < 29.4f) ? .85f : .25f * (1.f - sm(29.4f, 30.0f, T));
	}
	CharAnchors jA = jax(*this, M(jaxPos) * rz(jaxYaw), jaxPose, jaxFeel, jaxArmL, jaxArmR, jaxWalk, iceOnJax, jaxHeadYaw, jaxHeadPitch, jExpr);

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

	// 5. Mochi the Orange Tabby Cat & Colorful Beach Ball chasing across sand!
	if (T >= 15.6f && T < 22.0f) {
		float u = sm(15.6f, 18.0f, T);
		V catP = mix(V(-1.75f, .52f, 0.f), V(.35f, .46f, 0.f), u);
		mochi_cat(*this, M(catP) * rz(0.f), (T - 15.6f) * 2.2f, 1.f, 0.f, -.1f, sinf(T * 10.f) * .4f);
	} else if (T >= 22.0f) {
		mochi_cat(*this, M(V(.64f, -.20f, tableTop)) * rz(-pi * .78f), -1.f, 1.f, -.22f, 0.f, sinf(T * 5.f) * .35f);
	}

	if (T < 18.0f) {
		beach_ball_prop(*this, M(V(-.92f, .52f, 0.f)));
	} else if (T < 20.80f) {
		V bPos = mix(V(-.92f, .52f, 0.f), V(-.42f, .72f, 0.f), sm(18.0f, 18.7f, T));
		beach_ball_prop(*this, M(bPos) * ry((T - 18.0f) * 6.f));
	} else {
		beach_ball_prop(*this, M(V(-.95f, .35f, 0.f)) * rz(.8f));
	}

	// 6. Five-Scoop Mega Cone & Sand Decoy Cone State Machines
	V jaxConeHold = mix(jA.handL.p, jA.handR.p, .5f) + V(0, -.04f, -.04f);
	if (T < 8.4f) {
		ice_cream_tower_prop(*this, M(coneSpot), 5);
	} else if (T < 9.2f) {
		ice_cream_tower_prop(*this, M(mix(coneSpot, jaxConeHold, sm(8.4f, 9.2f, T))), 5);
	} else if (T < 20.80f) {
		float tilt = T > 18.4f ? .45f * sinf(T * 20.f) : 0.f;
		ice_cream_tower_prop(*this, M(jaxConeHold) * ry(tilt), 5);
	}
	if (T >= 6.85f && T < 7.8f) {
		sand_cone_prop(*this, M(jA.handL.p + V(-.02f, -.08f, -.02f)));
	} else if (T >= 7.8f && T < 8.8f) {
		sand_cone_prop(*this, M(mix(jA.handL.p + V(-.02f, -.08f, -.02f), coneSpot, sm(7.8f, 8.8f, T))));
	} else if (T >= 8.8f) {
		sand_cone_prop(*this, M(coneSpot));
	}

	// 7. Finale Gag: Bright Red Sand Crab scuttles up and pinches cherry off Jax's nose (30.35s)!
	if (T < 29.8f) {
		crab_prop(*this, M(V(-.68f, -.25f, tableTop + .01f)), false);
	} else if (T < 30.40f) {
		float u = sm(29.8f, 30.40f, T);
		V p = mix(V(-.68f, -.25f, tableTop + .01f), jA.head({.28f, -.12f, -.08f}), u) + V(0, 0, .28f * sinf(pi * u));
		crab_prop(*this, M(p), false);
	} else {
		float u = sm(30.40f, 31.10f, T);
		V p = mix(jA.head({.28f, -.12f, -.08f}), V(-.68f, -.22f, tableTop + .01f), u) + V(0, 0, .24f * sinf(pi * u));
		crab_prop(*this, M(p), true);
	}

	// 8. Cinematic Beach Camera Choreography (12 shots framing characters + sparkling ocean!)
	if (T < 2.4f) {
		float u = sm(0.f, 2.4f, T);
		view({-.16f + .26f * u, -1.56f, 1.48f}, {0.f, .25f, 1.16f}, 1.14f, .36f);
	} else if (T < 4.5f) {
		float u = sm(2.4f, 4.5f, T);
		view({.04f - .16f * u, -1.88f, 1.44f}, {0.f, .48f, 1.24f}, 1.16f, .35f);
	} else if (T < 7.2f) {
		view({-.92f, -.94f, 1.20f}, {-.34f, .38f, 1.16f}, 1.12f, .40f);
	} else if (T < 10.6f) {
		view({-.14f, -1.58f, 1.40f}, {-.10f, .24f, 1.14f}, 1.14f, .36f);
	} else if (T < 13.5f) {
		view({-.46f, -1.38f, 1.46f}, {-.44f, .52f, 1.28f}, 1.18f, .38f);
	} else if (T < 16.0f) {
		// Twist cut: Maya rushes in pointing!
		view({.10f, -1.72f, 1.46f}, {.20f, .45f, 1.26f}, 1.16f, .36f);
	} else if (T < 18.4f) {
		// Low angle showing Mochi dashing in beside beach ball & shocked Jax!
		view({-.22f, -1.66f, 1.26f}, {-.28f, .48f, 1.14f}, 1.12f, .36f);
	} else if (T < 20.80f) {
		// Peak panic close-up with sweat drop & wildly tilting 5-scoop cone!
		view({-.42f, -.86f, 1.56f}, {-.42f, .68f, 1.40f}, 1.28f, .48f);
	} else if (T < 23.8f) {
		float sh = (T < 21.25f) ? .038f * sinf((T - 20.80f) * 58.f) * expf(-(T - 20.80f) * 7.f) : 0.f;
		view({-.16f + sh, -1.72f, 1.46f + sh}, {-.18f, .32f, 1.24f}, 1.10f, .30f);
	} else if (T < 26.8f) {
		view({-.10f, -1.56f, 1.46f}, {-.16f, .65f, 1.32f}, 1.18f, .40f);
	} else if (T < 29.0f) {
		view({.12f, -1.86f, 1.50f}, {.18f, .55f, 1.30f}, 1.14f, .34f);
	} else {
		float pull = sm(29.0f, 32.0f, T);
		view({.14f, -1.78f - .34f * pull, 1.52f + .08f * pull}, {.20f, .60f, 1.30f}, 1.14f, .32f);
	}
}

int main(int argc, char** argv) {
	return run_voxel_cli(argc, argv);
}
