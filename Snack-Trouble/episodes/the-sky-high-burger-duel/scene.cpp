#include "voxel_core.hpp"
#include "characters.hpp"
#include "sets_extra.hpp"
#include "props_extra.hpp"
#include "output/voice_envelope.h"

// EP010: The Sky-High Burger Duel (32.0s = 768 frames @ 24fps)
void Props::scene() {
	hazeStart = 12.0f;
	hazeRate = .0025f;
	festival_arena_set(*this);

	const float T = t;
	const int fi = max(0, min(VOICE_FRAMES - 1, int(roundf(T * 24.0f))));
	const float jMouth = JAX_MOUTH[fi];
	const float mMouth = MARCO_MOUTH[fi];
	const float yMouth = MAYA_MOUTH[fi];

	const float tableTop = .78f;

	// Layer progress (grows rapidly 2.5 -> 16.0s; collapse at 19.25s!)
	float build = sat((T - 2.5f) / 13.5f);
	int marcoLayers = T < 20.6f ? 1 + int(floorf(build * 18.f)) : 1;
	int jaxLayers   = T < 19.8f ? 1 + int(floorf(build * 18.f)) : 1;
	float jaxSpring = T >= 6.4f ? sat((T - 6.4f) / 1.2f) : 0.f;

	// Wobble & Domino Collapse!
	float jaxTilt = 0.f, marcoTilt = 0.f;
	if (T >= 16.0f && T < 19.25f) {
		jaxTilt = .04f * sinf(T * 9.f);
		marcoTilt = -.03f * sinf(T * 8.f);
	} else if (T >= 19.25f && T < 20.0f) {
		float f = sm(19.25f, 19.95f, T);
		jaxTilt = mix(0.f, 1.35f, f); // tips RIGHT into Marco!
	} else if (T >= 19.85f && T < 20.65f) {
		float f = sm(19.85f, 20.60f, T);
		marcoTilt = mix(0.f, 1.40f, f);
	}

	if (T < 19.95f) {
		tall_burger_stack_prop(*this, M(V(-.68f, .02f, tableTop)), jaxLayers, T >= 14.f ? 1.4f : .4f, jaxSpring, T >= 18.85f, jaxTilt);
	} else {
		// Debris burst!
		confetti_burst(*this, V(-.20f, .02f, 2.15f), T - 19.85f);
	}
	if (T < 20.60f) {
		tall_burger_stack_prop(*this, M(V(.68f, .02f, tableTop)), marcoLayers, T >= 14.f ? .8f : .15f, 0.f, false, marcoTilt);
	} else {
		confetti_burst(*this, V(.72f, .02f, 1.95f), T - 20.55f);
	}

	// 1. Jax (Left Station x = -1.10)
	V jaxPos(-1.12f, .10f, 0.f);
	float jYaw = -.35f, jArmL = .2f, jArmR = .2f, jFeel = .5f;
	CharExpr jExpr;
	jExpr.mouthOpen = jMouth;
	if (T < 2.5f) {
		jFeel = .8f;
	} else if (T < 16.0f) {
		jArmR = .65f + .55f * fabsf(sinf(T * 10.f));
		jArmL = .60f + .45f * fabsf(cosf(T * 10.f));
		jFeel = T >= 6.4f ? 1.15f : .6f;
		if (T >= 6.4f && T <= 9.5f) jExpr.browAsym = .95f;
		if (T >= 13.0f) emotion_sweatdrop(*this, M(jaxPos) * at(0, 0, 1.38f), 1.0f, fmodf(T * 1.4f, 1.f));
	} else if (T < 19.25f) {
		jArmL = 1.0f; jArmR = 1.0f;
		jFeel = -.55f;
		jExpr.headRoll = .08f * sinf(T * 6.f);
	} else if (T < 24.5f) {
		jFeel = -.95f;
		jArmL = 1.4f; jArmR = 1.4f;
		jExpr.shiver = .7f;
	} else {
		jaxPos = V(-.95f, .10f, 0.f);
		jFeel = -1.2f;
		jArmL = .15f; jArmR = .15f;
	}
	jax(*this, M(jaxPos) * rz(jYaw), T >= 26.5f ? .35f : 0.f, jFeel, jArmL, jArmR, -1.f, 0.f, .25f, T >= 10.f && T < 21.f ? -.18f : 0.f, jExpr);

	// 2. Chef Marco (Right Station x = +1.10)
	V mPos(1.12f, .10f, 0.f);
	float mYaw = -pi + .35f, mArmL = .2f, mArmR = .2f, mFeel = .6f;
	CharExpr mExpr;
	mExpr.mouthOpen = mMouth;
	if (T < 2.5f) {
		mFeel = .85f;
	} else if (T < 16.0f) {
		mArmL = .65f + .55f * fabsf(sinf(T * 9.5f));
		mArmR = .65f + .55f * fabsf(cosf(T * 9.5f));
		mFeel = T >= 13.0f ? -.6f : .85f;
		if (T >= 13.0f) emotion_exclaim(*this, V(1.12f, .10f, 1.85f), sat((T - 13.0f) / .2f));
	} else if (T < 20.6f) {
		mFeel = -.7f;
		mArmL = 1.1f; mArmR = 1.1f;
	} else if (T < 24.5f) {
		mFeel = -.95f;
		mArmL = 1.35f; mArmR = 1.35f;
	} else {
		mFeel = -1.2f;
	}
	chef_marco(*this, M(mPos) * rz(mYaw), T >= 26.5f ? .35f : 0.f, mFeel, mArmL, mArmR, -1.f, -.25f, T >= 10.f && T < 21.f ? -.18f : 0.f, mExpr);

	// 3. Referee Maya (Center Stage) + Catching Surviving Mini-Burger!
	V yPos(0.f, -.28f, 0.f);
	float yFeel = .75f, yArmL = .3f, yArmR = .9f;
	CharExpr yExpr;
	yExpr.mouthOpen = yMouth;
	if (T >= 16.2f && T < 19.3f) {
		yArmR = 1.45f; // reaching high up to place the olive!
		yFeel = .15f;
		yExpr.browLift = .9f;
	} else if (T >= 19.3f && T < 23.0f) {
		yArmL = 1.25f; yArmR = 1.25f;
		yFeel = -.7f;
	} else if (T >= 23.5f) {
		yFeel = 1.25f;
		yArmL = .85f; yArmR = .85f;
		emotion_sparkles(*this, V(0.f, -.28f, 1.68f), T - 23.5f, .9f);
	}
	CharAnchors ya = maya(*this, M(yPos) * rz(-pi * .5f), 0.f, yFeel, yArmL, yArmR, -1.f, 0.f, 0.f, (T >= 11.f && T < 19.5f) ? -.28f : 0.f, yExpr);
	if (T < 16.2f || T >= 23.5f) {
		referee_flag_prop(*this, ya.handR, T >= 23.5f ? 0xffd433 : 0xf4f6f9);
	}
	if (T >= 23.6f) {
		// Surviving crispy mini burger held upright in world space cleanly!
		tall_burger_stack_prop(*this, M(V(0.f, -.52f, .92f)), 3, 0.f, 0.f, true, 0.f);
	}

	// 4. Camera Choreography — SMOOTH VERTICAL CRANE UPWARD & DRAMATIC TOP-TO-BOTTOM FALL!
	V eye, look;
	if (T < 3.2f) {
		eye = V(0.f, -2.95f, 1.25f);
		look = V(0.f, .08f, .98f);
	} else if (T < 16.2f) {
		float cr = sm(3.2f, 16.0f, T);
		eye = V(0.f, mix(-3.05f, -3.25f, cr), mix(1.25f, 2.05f, cr));
		look = V(0.f, .08f, mix(1.05f, 1.65f, cr));
	} else if (T < 19.5f) {
		// Tense closeup near the top of Jax's crooked spire!
		eye = V(-.25f, -2.35f, 1.98f);
		look = V(-.35f, .02f, 1.72f);
	} else if (T < 23.4f) {
		float drop = sm(19.6f, 21.8f, T);
		eye = V(0.f, -3.25f, mix(2.05f, 1.20f, drop));
		look = V(0.f, .05f, mix(1.65f, .92f, drop));
	} else {
		eye = V(0.f, -2.75f, 1.15f);
		look = V(0.f, -.05f, .88f);
	}
	view(eye, look, 1.12f, .20f);
}

int main(int argc, char** argv) {
	return run_voxel_cli(argc, argv);
}
