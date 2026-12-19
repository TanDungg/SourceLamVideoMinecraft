#include "voxel_core.hpp"
#include "characters.hpp"
#include "props_extra.hpp"
#include "output/voice_envelope.h"

// Episode #3 — "The Spring Pizza Box" (32.0s = 768 frames @ 24fps)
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
	const float ceilBottom = 3.44f;
	const V boxPos(.16f, .02f, islandTop);
	const V ceilPiePos(-.38f, .58f, ceilBottom - .04f);

	// 1. Pizza Box & Spring State Machine (lid swings open cleanly past vertical after 11.4s so view is unobstructed)
	float lidOpen = 0.f;
	if (T < 1.15f) {
		lidOpen = 1.f - sm(.70f, 1.15f, T);
	} else if (T >= 10.60f) {
		lidOpen = sm(10.60f, 10.82f, T) + .62f * sm(11.35f, 11.95f, T);
	}
	pizza_box_prop(*this, M(boxPos), lidOpen);

	float springExt = 0.f;
	if (T >= 10.60f) {
		float s = T - 10.60f;
		springExt = s < .55f
			? sm(0.f, .20f, s) * .85f + .15f * sinf(s * 24.f)
			: mix(.45f, .09f, sm(.55f, 1.20f, s)) + .04f * sinf(s * 12.f) * expf(-(s - .55f) * 3.f);
	}
	if (lidOpen > .06f || T < 1.15f) {
		spring_prop(*this, M(boxPos + V(-.04f, 0.f, .068f)), springExt);
	}

	// 2. Sauce Burst & Jax Pizza Mess Coating State (t >= 21.20s)
	bool pieSplatted = T >= 21.20f;
	if (pieSplatted) {
		sauce_burst(*this, V(-.38f, .64f, 1.56f), T - 21.20f);
	}
	float sauceOnJax = T >= 21.22f ? sat((T - 21.22f) / .14f) : 0.f;

	// 3. Bruno choreography
	V brunoPos(.70f, .78f, 0.f);
	float brunoYaw = -pi * .5f;
	float brunoWalk = -1.f;
	float brunoPose = 0.f, brunoFeel = .55f, brunoArmL = .1f, brunoArmR = .1f;
	float brunoHeadYaw = 0.f, brunoHeadPitch = 0.f;
	CharExpr bExpr;
	bExpr.mouthOpen = bMouth;
	bool brunoHasPizza = false;

	if (T < 2.2f) {
		brunoPos = V(.66f, .76f, 0.f);
		brunoYaw = -pi * .5f - .44f * (1.f - sm(.9f, 1.8f, T));
		brunoPose = .30f * (1.f - sm(.8f, 1.7f, T));
		brunoFeel = .55f;
		brunoArmL = .85f * (1.f - sm(.7f, 1.5f, T));
		brunoArmR = .30f + .10f * bMouth;
		brunoHeadPitch = .16f * (1.f - sm(.8f, 1.6f, T)) + .07f * sinf(T * 10.f) * bMouth;
		bExpr.browAsym = .85f;
		bExpr.eyeX = -.25f;
	} else if (T < 4.5f) {
		float walkU = sm(2.25f, 4.0f, T);
		if (T < 2.25f) {
			brunoPos = V(.66f, .76f, 0.f);
			brunoYaw = -pi * .5f;
			brunoFeel = .55f;
		} else {
			brunoPos = mix(V(.66f, .76f, 0.f), V(2.45f, 1.98f, 0.f), walkU);
			brunoYaw = atan2f(1.98f - .76f, 2.45f - .66f);
			brunoWalk = (T - 2.25f) * 1.5f;
		}
	} else if (T < 15.5f) {
		brunoPos = V(2.48f, 2.05f, 0.f);
		brunoYaw = -pi * .78f;
		brunoFeel = .55f;
	} else if (T < 24.8f) {
		// Twist: Bruno leans in doorway pointing UP with smug cocked brow!
		float s = T - 15.5f;
		brunoPos = V(2.74f, 1.98f, 0.f);
		brunoYaw = -pi * .62f;
		brunoFeel = T >= 21.2f ? 1.05f : .55f;
		brunoArmR = T < 18.2f ? 2.15f * sm(.15f, .75f, s) : .65f; // points high upward!
		brunoHeadPitch = T < 18.0f ? -.14f : -.04f;
		bExpr.browAsym = T < 21.2f ? -.90f : 0.f;
		bExpr.browLift = T >= 21.2f ? .6f : .2f;
		bExpr.eyeX = -.45f;
		bExpr.eyeY = T < 18.0f ? .45f : 0.f;
	} else if (T < 26.8f) {
		// Walks in laughing while holding the real pizza slice!
		float walkU = sm(24.8f, 26.7f, T);
		brunoPos = mix(V(2.74f, 1.98f, 0.f), V(.52f, .76f, 0.f), walkU);
		brunoYaw = walkU < .92f ? atan2f(.76f - 1.98f, .52f - 2.74f) : mix(atan2f(.76f - 1.98f, .52f - 2.74f), -pi * .5f, (walkU - .92f) / .08f);
		brunoWalk = (T - 24.8f) * 1.6f;
		brunoFeel = 1.05f;
		brunoArmL = 1.12f;
		brunoArmR = 1.12f;
		bExpr.headRoll = .10f * sinf(T * 11.f);
		bExpr.browLift = .55f;
		brunoHasPizza = true;
	} else {
		// Stands beside saucy Jax, laughs, holds real pizza slice cleanly & winks!
		float s = T - 26.8f;
		brunoPos = V(.52f, .76f, 0.f);
		brunoYaw = -pi * .5f - .34f * (1.f - sm(1.6f, 2.4f, s));
		brunoFeel = (T >= 30.0f && T <= 31.6f) ? 1.65f : 1.05f;
		brunoArmL = 1.12f;
		brunoArmR = 1.12f;
		brunoHeadPitch = .06f * sinf(s * 6.f);
		bExpr.headRoll = .07f * sinf(s * 4.5f);
		bExpr.browLift = .55f;
		bExpr.eyeX = -.15f;
		brunoHasPizza = true;
	}
	CharAnchors bA = bruno(*this, M(brunoPos) * rz(brunoYaw), brunoPose, brunoFeel, brunoArmL, brunoArmR, brunoWalk, brunoHeadYaw, brunoHeadPitch, false, false, bExpr);
	if (brunoHasPizza) {
		M plateM(mix(bA.handL.p, bA.handR.p, .5f) + V(0, -.04f, .02f));
		mat = 4;
		box(plateM, {0, 0, -.01f}, {.30f, .30f, .022f}, 0xffffff);
		pizza_slice_prop(*this, plateM * at(0, 0, .005f) * rz(-.25f));
	}

	// 4. Jax choreography
	V jaxPos(-2.2f, .78f, 0.f);
	float jaxYaw = 0.f;
	float jaxWalk = -1.f;
	float jaxPose = 0.f, jaxFeel = 0.f, jaxArmL = .05f, jaxArmR = .05f;
	float jaxHeadYaw = 0.f, jaxHeadPitch = 0.f;
	CharExpr jExpr;
	jExpr.mouthOpen = jMouth;
	jExpr.messStyle = 2; // Marinara + cheese + pepperoni
	jExpr.pepSlide = T >= 30.0f ? sm(30.0f, 30.48f, T) : 0.f;
	bool jaxHoldSpatula = false;

	if (T < 2.2f) {
		jaxPos = V(-2.3f, .78f, 0.f);
	} else if (T < 4.5f) {
		float w = sm(2.3f, 3.8f, T);
		jaxPos = mix(V(-1.70f, .76f, 0.f), V(-.56f, .76f, 0.f), w);
		jaxYaw = w < .86f ? 0.f : mix(0.f, -pi * .5f + .38f, (w - .86f) / .14f);
		jaxWalk = w < .98f ? (T - 2.3f) * 1.5f : -1.f;
		jaxPose = .20f;
		jaxFeel = .52f;
		jExpr.browLift = .5f;
		jExpr.eyeX = .45f;
		jExpr.eyeY = -.25f;
	} else if (T < 7.2f) {
		// Spots yellow spring peeking out (!) -> lightbulb idea!
		float s = T - 4.5f;
		jaxPos = V(-.56f, .76f, 0.f);
		jaxYaw = -pi * .5f + .38f;
		jaxPose = .45f * (1.f - sm(1.3f, 2.2f, s));
		jaxHeadPitch = .20f * (1.f - sm(1.3f, 2.2f, s));
		if (s < 1.35f) {
			jaxFeel = -.85f;
			jExpr.browLift = .95f;
			jExpr.eyeY = -.65f;
			jExpr.eyeX = .35f;
		} else {
			jaxFeel = .55f;
			jExpr.browAsym = 1.0f;
			jExpr.headRoll = -.11f * sm(1.35f, 1.85f, s);
			jExpr.squash = (s > 1.35f && s < 1.75f) ? .08f * sinf((s - 1.35f) * pi / .4f) : 0.f;
		}
		jaxArmR = s > 1.4f ? .50f * sm(1.4f, 2.2f, s) : .15f;
	} else if (T < 11.1f) {
		// Uses long wooden spatula safely from left to flip pizza box open!
		float s = T - 7.2f;
		jaxPos = V(-.60f, .76f, 0.f);
		jaxYaw = -pi * .5f + .44f;
		jaxFeel = .55f;
		jaxArmL = .2f;
		jaxArmR = .92f + .32f * (s > 3.1f && s < 3.6f ? sinf((s - 3.1f) * pi / .5f) : 0.f);
		jExpr.browAsym = .8f;
		jExpr.eyeX = .45f;
		jExpr.eyeY = -.30f;
		jaxHoldSpatula = true;
	} else if (T < 13.5f) {
		// Laughs untouched as spring shoots pie to ceiling! Drops spatula and hops joyfully
		float s = T - 11.1f;
		float hop = (s > .35f && s < .90f) ? .11f * sinf((s - .35f) * pi / .55f) : 0.f;
		jaxPos = V(-.56f, .76f, hop);
		jaxYaw = -pi * .5f + .20f;
		jaxFeel = 1.0f;
		jaxArmL = .25f + .45f * fabsf(sinf(s * 6.f));
		jaxArmR = .25f + .45f * fabsf(cosf(s * 6.f));
		jExpr.browLift = .65f;
		jExpr.headRoll = .12f * sinf(s * 7.f);
		jExpr.squash = hop * .7f;
	} else if (T < 17.6f) {
		// Steps right under ceiling pie spot (-0.38, 0.76) reaching eagerly toward box!
		float s = T - 13.5f;
		float w = sm(0.f, 1.3f, s);
		jaxPos = mix(V(-.56f, .76f, 0.f), V(-.38f, .76f, 0.f), w);
		jaxWalk = w < .98f ? s * 1.4f : -1.f;
		jaxYaw = -pi * .5f + .18f;
		jaxFeel = s > 2.2f ? .1f : .55f;
		jaxArmL = .65f * sm(.6f, 1.4f, s);
		jaxArmR = .75f * sm(.6f, 1.4f, s);
		jaxHeadYaw = s > 2.1f ? -.35f * sm(2.1f, 2.7f, s) : 0.f;
		jExpr.eyeX = s > 2.1f ? -.65f : .30f;
	} else if (T < 21.20f) {
		// Stares straight UP at sagging pie -> panic shiver + tiny pupils + sweat drop!
		float s = T - 17.6f;
		jaxPos = V(-.38f, .76f, 0.f);
		jaxYaw = -pi * .5f;
		jaxFeel = s > 1.3f ? -.95f : .1f;
		jaxHeadPitch = -.46f * sm(.1f, .7f, s); // tilting head UP!
		jaxArmL = .75f;
		jaxArmR = .75f;
		jExpr.browLift = s > 1.0f ? 1.0f : .5f;
		jExpr.eyeY = .90f; // looking straight up!
		jExpr.shiver = s > 1.85f ? sat((s - 1.85f) / .5f) : 0.f;
		jExpr.headRoll = s > 1.85f ? .08f * sinf(s * 24.f) : 0.f;
	} else if (T < 23.6f) {
		// SPLAT recoil as giant sauce pie slams onto Jax's head!
		float s = T - 21.20f;
		float recoil = sm(0.f, .30f, s);
		jaxPos = V(-.38f, .76f + .22f * recoil, 0.f);
		jaxYaw = -pi * .5f;
		jaxPose = -.16f * (1.f - sm(.4f, 1.3f, s));
		jaxFeel = -.95f;
		jaxArmL = mix(.75f, .15f, sm(.5f, 1.6f, s));
		jaxArmR = mix(.75f, .15f, sm(.5f, 1.6f, s));
		jExpr.browLift = .8f;
		jExpr.squash = s < .35f ? -.13f * sinf(s * pi / .35f) : 0.f;
		jExpr.headRoll = -.09f;
	} else {
		// Deadpan saucy glare + Bruno takes pizza + forehead pepperoni slides down nose!
		float s = T - 23.6f;
		jaxPos = V(-.38f, .92f, 0.f);
		jaxYaw = -pi * .5f;
		jaxFeel = 2.0f;
		jaxArmL = .06f;
		jaxArmR = .06f;
		jExpr.blink = (s > .10f && s < .38f) ? sinf((s - .10f) * pi / .28f) : 0.f;
		jExpr.headRoll = .07f;
		jExpr.eyeX = (T > 26.8f && T < 29.4f) ? .85f : .25f * (1.f - sm(29.4f, 30.0f, T));
	}
	CharAnchors jA = jax(*this, M(jaxPos) * rz(jaxYaw), jaxPose, jaxFeel, jaxArmL, jaxArmR, jaxWalk, sauceOnJax, jaxHeadYaw, jaxHeadPitch, jExpr);
	if (jaxHoldSpatula) {
		spatula_prop(*this, jA.handR * at(.02f, 0, -.02f) * rz(-.42f) * ry(.28f));
	} else if (T >= 11.1f) {
		// Dropped spatula rests on left island counter
		spatula_prop(*this, M(V(-.78f, -.08f, islandTop + .02f)) * rz(.35f));
	}

	// 4b. Floating 3D Voxel Emotion Pops
	if (T >= 4.58f && T < 5.75f) {
		float pop = sm(4.58f, 4.76f, T) * (1.f - sm(5.55f, 5.75f, T));
		emotion_exclaim(*this, jA.head.p + V(-.24f, -.05f, .36f), pop);
	}
	if (T >= 5.85f && T < 7.15f) {
		float pop = sm(5.85f, 6.05f, T) * (1.f - sm(6.95f, 7.15f, T));
		emotion_lightbulb(*this, jA.head.p + V(-.24f, -.05f, .39f), pop, T);
	}
	if (T >= 19.55f && T < 21.15f) {
		float p = fmodf(T - 19.55f, 1.05f) / 1.05f;
		emotion_sweatdrop(*this, jA.head, .96f, p);
	}
	if (T >= 29.20f) {
		emotion_anger_vein(*this, jA.head, .96f, (T - 29.2f) * 9.f);
	}
	if (T >= 30.00f && T < 31.60f) {
		float spInt = sm(30.00f, 30.20f, T) * (1.f - sm(31.25f, 31.60f, T));
		emotion_sparkles(*this, bA.head.p + V(.16f, -.14f, .16f), T, spInt);
	}

	// 5. Real pepperoni pizza slice inside box (picked up by Bruno before walking back)
	if (T < 24.5f) {
		pizza_slice_prop(*this, M(boxPos + V(.10f, .04f, .072f)) * rz(.25f));
	}

	// 6. Sauce Pie State Machine: IN_BOX -> SHOT_TO_CEILING -> SAGGING -> DROP_ON_JAX
	if (T < 1.10f) {
		sauce_pie_prop(*this, M(boxPos + V(-.04f, 0.f, mix(.24f, .09f, sm(.2f, .8f, T)))), 0.f);
	} else if (T >= 10.60f && T < 11.02f) {
		float u = sm(10.60f, 11.02f, T);
		V p = mix(boxPos + V(-.04f, 0.f, .12f), ceilPiePos, u);
		sauce_pie_prop(*this, M(p) * ry(.2f * sinf(u * pi)), 0.f);
	} else if (T >= 11.02f && T < 20.75f) {
		float stretch = T >= 17.80f ? sm(17.80f, 20.75f, T) : .15f;
		float wob = .012f * sinf(T * 10.f) * stretch;
		sauce_pie_prop(*this, M(ceilPiePos + V(wob, 0, 0)), stretch);
		// Single red sauce drip falling onto Jax's face at t = 18.9..19.3s
		if (T >= 18.85f && T < 19.30f) {
			float dt = T - 18.85f;
			float dz = max(1.42f, (ceilPiePos.z - .14f) - 4.9f * dt * dt);
			mat = 0;
			box(at(ceilPiePos.x, ceilPiePos.y, dz), {}, {.042f, .042f, .055f}, 0xe02624);
		}
	} else if (T >= 20.75f && T < 21.20f) {
		float u = sm(20.75f, 21.20f, T);
		V p = mix(ceilPiePos, V(-.38f, .64f, 1.56f), u * u);
		sauce_pie_prop(*this, M(p), .5f);
	}

	// 7. Cinematic Camera Choreography (13 purposeful shots)
	if (T < 2.2f) {
		float u = sm(0.f, 2.2f, T);
		view({-.22f + .24f * u, -1.26f, 1.46f}, {.16f, .10f, 1.14f}, 1.18f, .40f);
	} else if (T < 4.5f) {
		float u = sm(2.2f, 4.5f, T);
		view({.04f - .16f * u, -1.85f, 1.44f}, {0.f, .48f, 1.24f}, 1.16f, .35f);
	} else if (T < 7.2f) {
		view({-.96f, -.94f, 1.20f}, {-.36f, .38f, 1.16f}, 1.12f, .40f);
	} else if (T < 10.6f) {
		// Spatula safely poking box open from left side
		view({-.18f, -1.62f, 1.42f}, {-.16f, .24f, 1.12f}, 1.14f, .38f);
	} else if (T < 13.5f) {
		// Spring shoots sauce pie UP out of frame while Jax hops laughing!
		view({-.18f, -1.78f, 1.44f}, {-.24f, .44f, 1.38f}, 1.05f, .32f);
	} else if (T < 15.5f) {
		// Jax steps right under pie spot reaching for box
		view({-.14f, -1.52f, 1.42f}, {-.14f, .35f, 1.22f}, 1.15f, .36f);
	} else if (T < 17.6f) {
		// Twist cut: Bruno in doorway pointing straight UP!
		view({1.85f, .62f, 1.48f}, {2.68f, 1.88f, 1.36f}, 1.34f, .45f);
	} else if (T < 19.5f) {
		// Dramatic upward shot: sagging cheesy marinara pie clinging to ceiling & dripping!
		view({-.38f, -1.05f, 1.68f}, {-.38f, .58f, 3.12f}, 1.08f, .28f);
	} else if (T < 21.20f) {
		// Peak panic close-up staring straight UP cleanly beside box with blue sweat drop!
		view({-.42f, -.84f, 1.56f}, {-.38f, .66f, 1.44f}, 1.32f, .50f);
	} else if (T < 23.6f) {
		// Climax SPLAT impact on Jax's head!
		float sh = (T < 21.60f) ? .038f * sinf((T - 21.20f) * 58.f) * expf(-(T - 21.20f) * 7.f) : 0.f;
		view({-.22f + sh, -1.66f, 1.44f + sh}, {-.32f, .42f, 1.32f}, 1.14f, .32f);
	} else if (T < 26.8f) {
		// Deadpan saucy Jax glare cleanly framed + Bruno walking in with real pizza
		view({-.18f, -1.54f, 1.48f}, {-.24f, .68f, 1.34f}, 1.20f, .42f);
	} else if (T < 29.0f) {
		// Two-shot: Bruno laughing with pizza beside saucy Jax
		view({.06f, -1.72f, 1.50f}, {.08f, .55f, 1.30f}, 1.16f, .35f);
	} else {
		// Finale dolly-out: Bruno winks with sparkles while Jax's forehead pepperoni slides down nose + '#' vein!
		float pull = sm(29.0f, 32.0f, T);
		view({.06f, -1.62f - .34f * pull, 1.52f + .08f * pull}, {.08f, .60f, 1.30f}, 1.16f, .32f);
	}
}

int main(int argc, char** argv) {
	return run_voxel_cli(argc, argv);
}
