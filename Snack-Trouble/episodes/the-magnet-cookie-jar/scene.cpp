#include "voxel_core.hpp"
#include "characters.hpp"
#include "props_extra.hpp"
#include "output/voice_envelope.h"

// Episode #2 — "The Magnet Cookie Jar" (32.0s = 768 frames @ 24fps)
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
	const float backTop = .95f;
	const V cagePos(.18f, .02f, islandTop);

	// 1. Steel Cookie Cage (stays locked on island throughout!)
	cookie_cage_prop(*this, M(cagePos), true);

	// 2. Explosion Flour Burst & Jax Flour Coating State (t >= 20.65s)
	bool exploded = T >= 20.65f;
	if (exploded) {
		flour_burst(*this, V(-.28f, .42f, 1.38f), T - 20.65f);
	}
	float flourOnJax = T >= 20.80f ? sat((T - 20.80f) / .20f) : 0.f;

	// 3. Bruno choreography (screen-right host)
	V brunoPos(.72f, .78f, 0.f);
	float brunoYaw = -pi * .5f;
	float brunoWalk = -1.f;
	float brunoPose = 0.f, brunoFeel = .55f, brunoArmL = .1f, brunoArmR = .1f;
	float brunoHeadYaw = 0.f, brunoHeadPitch = 0.f;
	CharExpr bExpr;
	bExpr.mouthOpen = bMouth;
	bool brunoHasCookie = false;

	if (T < 2.2f) {
		brunoPos = V(.70f, .76f, 0.f);
		brunoYaw = -pi * .5f - .45f * (1.f - sm(1.1f, 2.0f, T));
		brunoPose = .22f * (1.f - sm(1.0f, 1.9f, T));
		brunoFeel = .55f;
		brunoArmL = .65f * (1.f - sm(.9f, 1.8f, T));
		brunoArmR = .25f + .12f * bMouth;
		brunoHeadPitch = .08f * sinf(T * 10.f) * bMouth;
		bExpr.browAsym = .85f;
		bExpr.eyeX = -.25f;
	} else if (T < 4.5f) {
		float walkU = sm(2.3f, 4.1f, T);
		if (T < 2.3f) {
			brunoPos = V(.70f, .76f, 0.f);
			brunoYaw = -pi * .5f;
			brunoFeel = .55f;
		} else {
			brunoPos = mix(V(.70f, .76f, 0.f), V(2.45f, 1.98f, 0.f), walkU);
			brunoYaw = atan2f(1.98f - .76f, 2.45f - .70f);
			brunoWalk = (T - 2.3f) * 1.5f;
		}
	} else if (T < 25.0f) {
		brunoPos = V(2.75f, 2.05f, 0.f);
		brunoYaw = -pi * .78f;
		brunoFeel = 1.0f;
	} else if (T < 26.8f) {
		float walkU = sm(25.0f, 26.7f, T);
		brunoPos = mix(V(2.75f, 2.05f, 0.f), V(.46f, .76f, 0.f), walkU);
		brunoYaw = walkU < .92f ? atan2f(.76f - 2.05f, .46f - 2.75f) : mix(atan2f(.76f - 2.05f, .46f - 2.75f), -pi * .5f, (walkU - .92f) / .08f);
		brunoWalk = (T - 25.0f) * 1.6f;
		brunoFeel = 1.05f;
		bExpr.headRoll = .10f * sinf(T * 11.f);
		bExpr.browLift = .55f;
	} else {
		// Laughs at flour-covered Jax, reaches into cookie tin, crunches cookie & winks!
		float s = T - 26.8f;
		brunoPos = V(.46f, .76f, 0.f);
		brunoYaw = -pi * .5f - .36f * (1.f - sm(1.5f, 2.3f, s));
		brunoFeel = (T >= 30.1f && T <= 31.6f) ? 1.65f : 1.05f;
		brunoArmL = .15f;
		brunoArmR = T < 28.6f ? 1.05f * sm(.2f, 1.0f, s) : .95f + .18f * fabsf(sinf(max(0.f, T - 29.0f) * 8.f));
		brunoHeadPitch = .06f * sinf(s * 6.f);
		bExpr.headRoll = .08f * sinf(s * 5.f);
		bExpr.browLift = .55f;
		bExpr.eyeX = -.15f;
		brunoHasCookie = T >= 28.3f;
	}
	CharAnchors bA = bruno(*this, M(brunoPos) * rz(brunoYaw), brunoPose, brunoFeel, brunoArmL, brunoArmR, brunoWalk, brunoHeadYaw, brunoHeadPitch, false, false, bExpr);
	if (brunoHasCookie) {
		cookie_prop(*this, bA.handR * at(.04f, 0, -.01f) * ry(.4f), .95f);
	}

	// 4. Jax choreography (screen-left science-prankster)
	V jaxPos(-2.2f, .78f, 0.f);
	float jaxYaw = 0.f;
	float jaxWalk = -1.f;
	float jaxPose = 0.f, jaxFeel = 0.f, jaxArmL = .05f, jaxArmR = .05f;
	float jaxHeadYaw = 0.f, jaxHeadPitch = 0.f;
	CharExpr jExpr;
	jExpr.mouthOpen = jMouth;
	jExpr.messStyle = 1; // White flour coating after 20.65s explosion

	if (T < 2.2f) {
		jaxPos = V(-2.3f, .78f, 0.f);
	} else if (T < 4.5f) {
		// Walks up & inspects locked cage
		float w = sm(2.3f, 3.6f, T);
		jaxPos = mix(V(-1.65f, .76f, 0.f), V(-.46f, .76f, 0.f), w);
		jaxYaw = w < .86f ? 0.f : mix(0.f, -pi * .5f + .38f, (w - .86f) / .14f);
		jaxWalk = w < .98f ? (T - 2.3f) * 1.5f : -1.f;
		jaxPose = .25f;
		jaxFeel = T > 3.5f ? -.65f : .3f;
		jaxArmL = T > 3.5f ? .75f * sinf((T - 3.5f) * 14.f) : .1f;
		jaxArmR = T > 3.5f ? .75f * cosf((T - 3.5f) * 14.f) : .1f;
		jExpr.browLift = .6f;
		jExpr.eyeX = .45f;
		jExpr.eyeY = -.25f;
	} else if (T < 7.2f) {
		// Spots shiny steel tin -> lightbulb 'Science time!'
		float s = T - 4.5f;
		jaxPos = V(-.46f, .76f, 0.f);
		jaxYaw = -pi * .5f + .38f;
		jaxPose = .42f * (1.f - sm(1.3f, 2.2f, s));
		jaxHeadPitch = .16f * (1.f - sm(1.3f, 2.2f, s));
		if (s < 1.35f) {
			jaxFeel = .15f;
			jExpr.eyeX = .55f;
			jExpr.eyeY = -.35f;
			jExpr.browAsym = .8f;
		} else {
			jaxFeel = .55f;
			jExpr.browAsym = 1.0f;
			jExpr.headRoll = -.11f * sm(1.35f, 1.9f, s);
			jExpr.squash = (s > 1.35f && s < 1.75f) ? .08f * sinf((s - 1.35f) * pi / .4f) : 0.f;
		}
		jaxArmR = s > 1.35f ? .45f * sm(1.35f, 2.0f, s) : .15f;
	} else if (T < 10.9f) {
		// Aims giant red horseshoe magnet & switches MAX POWER!
		float s = T - 7.2f;
		jaxPos = V(-.48f, .76f, 0.f);
		jaxYaw = -pi * .5f + .44f;
		jaxFeel = .55f;
		jaxArmL = .35f * sm(.8f, 1.5f, s);
		jaxArmR = 1.18f * sm(.2f, 1.1f, s);
		jExpr.browAsym = .85f;
		jExpr.eyeX = .50f;
		jExpr.eyeY = -.20f;
		if (T >= 8.80f && T < 9.15f) {
			jExpr.squash = -.10f * sinf((T - 8.80f) * pi / .35f);
		}
	} else if (T < 13.5f) {
		// Celebrates as steel cookie tin clicks onto magnet!
		float s = T - 10.9f;
		jaxPos = V(-.48f, .76f, (s > .4f && s < .9f) ? .09f * sinf((s - .4f) * pi / .5f) : 0.f);
		jaxYaw = -pi * .5f + .22f;
		jaxFeel = 1.0f;
		jaxArmL = .25f + .45f * fabsf(sinf(s * 6.f));
		jaxArmR = 1.10f;
		jExpr.browLift = .65f;
		jExpr.headRoll = .10f * sinf(s * 6.f);
	} else if (T < 16.0f) {
		// Confusion: magnet won't stop humming & pulling stronger!
		float s = T - 13.5f;
		jaxPos = V(-.48f, .76f, 0.f);
		jaxYaw = -pi * .5f + .20f;
		jaxFeel = -.65f;
		jaxArmR = 1.05f + .08f * sinf(s * 24.f);
		jaxArmL = .65f;
		jExpr.browLift = .85f;
		jExpr.eyeX = .25f * sinf(s * 9.f);
		jExpr.eyeY = -.35f;
		jExpr.shiver = .35f;
	} else if (T < 20.65f) {
		// Peak panic wrestling stuck switch as cookware rockets toward magnet!
		float s = T - 16.0f;
		jaxPos = V(-.48f, .76f, 0.f);
		jaxYaw = -pi * .5f + .18f;
		jaxFeel = -.95f;
		jaxArmR = 1.05f + .15f * sinf(s * 38.f);
		jaxArmL = .95f + .12f * cosf(s * 36.f);
		jExpr.browLift = 1.0f;
		jExpr.eyeX = .45f * sinf(s * 16.f);
		jExpr.eyeY = .25f * cosf(s * 14.f);
		jExpr.shiver = 1.0f;
		jExpr.headRoll = .09f * sinf(s * 26.f);
		jExpr.squash = -.06f;
	} else if (T < 23.6f) {
		// Knocked back into flour puff explosion!
		float s = T - 20.65f;
		float recoil = sm(0.f, .35f, s);
		jaxPos = V(-.50f, .76f + .28f * recoil, 0.f);
		jaxYaw = -pi * .5f;
		jaxPose = -.20f * (1.f - sm(.4f, 1.4f, s));
		jaxFeel = -.90f;
		jaxArmL = mix(.95f, .15f, sm(.5f, 1.8f, s));
		jaxArmR = mix(1.05f, .15f, sm(.5f, 1.8f, s));
		jExpr.browLift = .8f;
		jExpr.squash = s < .35f ? -.12f * sinf(s * pi / .35f) : 0.f;
		jExpr.headRoll = -.08f;
	} else if (T < 26.8f) {
		// Flour-ghost deadpan half-lidded glare ("I hate magnets...")
		float s = T - 23.6f;
		jaxPos = V(-.50f, .92f, 0.f);
		jaxYaw = -pi * .5f;
		jaxFeel = 2.0f;
		jaxArmL = .08f;
		jaxArmR = .08f;
		jExpr.blink = (s > .10f && s < .38f) ? sinf((s - .10f) * pi / .28f) : 0.f;
		jExpr.headRoll = .07f;
	} else {
		// Side-eye glare at Bruno, then stares straight at lens as spoon sticks to forehead!
		jaxPos = V(-.50f, .92f, 0.f);
		jaxYaw = -pi * .5f;
		jaxFeel = 2.0f;
		jaxArmL = .06f;
		jaxArmR = .06f;
		jExpr.headRoll = .06f;
		jExpr.eyeX = T < 29.2f ? .85f : .35f * (1.f - sm(29.2f, 30.0f, T));
	}
	CharAnchors jA = jax(*this, M(jaxPos) * rz(jaxYaw), jaxPose, jaxFeel, jaxArmL, jaxArmR, jaxWalk, flourOnJax, jaxHeadYaw, jaxHeadPitch, jExpr);

	// 4b. Floating 3D Voxel Emotion Pops
	if (T >= 4.65f && T < 5.75f) {
		float pop = sm(4.65f, 4.82f, T) * (1.f - sm(5.55f, 5.75f, T));
		emotion_exclaim(*this, jA.head.p + V(-.24f, -.05f, .36f), pop);
	}
	if (T >= 5.88f && T < 7.20f) {
		float pop = sm(5.88f, 6.08f, T) * (1.f - sm(7.00f, 7.20f, T));
		emotion_lightbulb(*this, jA.head.p + V(-.24f, -.05f, .39f), pop, T);
	}
	if (T >= 18.45f && T < 20.60f) {
		float p = fmodf(T - 18.45f, 1.05f) / 1.05f;
		emotion_sweatdrop(*this, jA.head, .96f, p);
	}
	if (T >= 29.20f) {
		emotion_anger_vein(*this, jA.head, .96f, (T - 29.2f) * 9.f);
	}
	if (T >= 30.10f && T < 31.65f) {
		float spInt = sm(30.10f, 30.30f, T) * (1.f - sm(31.25f, 31.65f, T));
		emotion_sparkles(*this, bA.head.p + V(.16f, -.14f, .16f), T, spInt);
	}

	// 5. Giant Horseshoe Magnet State Machine
	bool magActive = T >= 8.85f && T < 20.65f;
	float magOverload = T >= 13.5f && T < 20.65f ? sat((T - 13.5f) / 5.5f) : 0.f;
	M magM;
	if (T >= 7.3f && T < 20.65f) {
		magM = jA.handR * at(.08f, -.04f, -.02f) * rz(-.42f);
		magnet_prop(*this, magM, magActive, magOverload);
	} else if (T >= 20.65f) {
		// Knocked down onto counter beside Jax after triple impact
		float dt = T - 20.65f;
		V dropPos = dt < .5f
			? mix(jA.handR.p, V(-.48f, .16f, islandTop + .04f), sm(0.f, .5f, dt))
			: V(-.48f, .16f, islandTop + .04f);
		magM = M(dropPos) * rz(.55f);
		magnet_prop(*this, magM, false, 0.f);
	}

	// 6. Steel Cookie Tin State Machine: IN_CAGE -> PULLED_BY_MAGNET -> ON_COUNTER_RIGHT
	V tinStart = cagePos + V(0.f, 0.f, .024f);
	V magTarget = magM({.22f, 0.f, 0.f});
	V tinPos = tinStart;
	M tinM(tinPos);
	if (T >= 9.35f && T < 10.75f) {
		float u = sm(9.35f, 10.75f, T);
		// Slide straight out front opening of cage (-Y), then curve right onto magnet tip!
		V midOut = cagePos + V(0.f, -.34f, .04f);
		tinPos = u < .45f ? mix(tinStart, midOut, u / .45f) : mix(midOut, magTarget - V(0, 0, .09f), (u - .45f) / .55f);
		tinM = M(tinPos);
	} else if (T >= 10.75f && T < 20.65f) {
		tinM = M(magTarget - V(0, 0, .09f));
	} else if (T >= 20.65f && T < 27.0f) {
		float dt = T - 20.65f;
		V restPos(.68f, -.06f, islandTop);
		tinPos = dt < .6f ? mix(magTarget - V(0, 0, .09f), restPos, sm(0.f, .6f, dt)) : restPos;
		tinM = M(tinPos);
	} else if (T >= 27.0f) {
		tinM = M(V(.64f, -.04f, islandTop));
	}
	cookie_tin_prop(*this, tinM, true);

	if (T >= 8.95f && T < 10.70f) {
		magnetic_waves(*this, magTarget, tinPos + V(0, 0, .10f), T, 1.0f);
	}

	// 7. Back-Counter Cookware (Frying Pan, Kettle, Tall Flour Canister) pulled across room!
	V panHome(1.00f, 1.92f, backTop);
	V ketHome(.68f, 1.92f, backTop);
	V flrHome(-1.78f, 1.92f, backTop);
	auto rattle = [&](V base, float st) {
		if (T < st) return M(base);
		float s = T - st;
		float j = .016f * sat(s / 1.5f);
		return M(base + V(j * sinf(T * 44.f), j * cosf(T * 39.f), fabsf(j * sinf(T * 28.f)))) * rz(.08f * sinf(T * 35.f));
	};

	if (T < 15.80f) {
		frying_pan_prop(*this, rattle(panHome, 13.50f));
	} else if (T < 20.65f) {
		float u = sm(15.80f, 20.45f, T);
		V p = mix(panHome, magTarget + V(.08f, .10f, .06f), u) + V(0, 0, .35f * sinf(pi * u));
		frying_pan_prop(*this, M(p) * rz(u * 3.8f) * ry(.4f * u));
		if (T < 18.40f && u < .75f) magnetic_waves(*this, magTarget, p, T, .8f);
	} else {
		frying_pan_prop(*this, M(V(-.08f, .24f, islandTop + .01f)) * rz(.9f));
	}

	if (T < 17.20f) {
		kettle_prop(*this, rattle(ketHome, 13.75f));
	} else if (T < 20.65f) {
		float u = sm(17.20f, 20.55f, T);
		V p = mix(ketHome, magTarget + V(-.05f, .06f, .02f), u) + V(0, 0, .38f * sinf(pi * u));
		kettle_prop(*this, M(p) * rz(-u * 2.5f));
		if (T < 18.40f && u < .75f) magnetic_waves(*this, magTarget, p, T + .3f, .8f);
	} else {
		kettle_prop(*this, M(V(-.80f, -.08f, islandTop)) * rz(-.4f));
	}

	if (T < 18.60f) {
		flour_can_prop(*this, rattle(flrHome, 14.00f));
	} else if (T < 20.65f) {
		float u = sm(18.60f, 20.65f, T);
		V p = mix(flrHome, V(-.34f, .52f, 1.38f), u) + V(0, 0, .32f * sinf(pi * u));
		flour_can_prop(*this, M(p) * rx(-u * 1.4f) * ry(u * .8f));
	} else {
		// Tipped over canister rests on left corner of island
		flour_can_prop(*this, M(V(-.86f, .20f, islandTop + .13f)) * ry(1.57f) * rz(.55f));
	}

	// 8. Finale Gag: Silver Spoon zooms in & sticks onto Jax's forehead at 30.42s!
	if (T >= 30.20f) {
		V spoonStart(.62f, .08f, islandTop + .02f);
		V spoonHead = jA.head({.255f, .02f, .105f});
		if (T < 30.42f) {
			float u = sm(30.20f, 30.42f, T);
			V p = mix(spoonStart, spoonHead, u) + V(0, 0, .25f * sinf(pi * u));
			silver_spoon_prop(*this, M(p) * rz(pi * .4f * u));
		} else {
			silver_spoon_prop(*this, jA.head * at(.258f, .02f, .105f) * rz(-.35f) * ry(.15f));
		}
	}

	// 9. Cinematic Camera Choreography (12 purposeful shots)
	if (T < 2.2f) {
		float u = sm(0.f, 2.2f, T);
		view({-.22f + .24f * u, -1.32f, 1.46f}, {.22f, .10f, 1.16f}, 1.18f, .40f);
	} else if (T < 4.5f) {
		float u = sm(2.2f, 4.5f, T);
		view({.04f - .16f * u, -1.88f, 1.44f}, {0.f, .48f, 1.24f}, 1.16f, .35f);
	} else if (T < 7.2f) {
		// Close-up spotting steel tin + glowing lightbulb idea
		view({-.90f, -.94f, 1.20f}, {-.34f, .38f, 1.16f}, 1.12f, .40f);
	} else if (T < 10.9f) {
		// Medium shot over island: Jax flips switch on giant magnet -> pulls tin cleanly out of cage!
		view({-.18f, -1.62f, 1.42f}, {-.14f, .24f, 1.14f}, 1.14f, .36f);
	} else if (T < 13.5f) {
		// Joyful Jax close-medium celebrating with tin on magnet
		view({-.46f, -1.34f, 1.46f}, {-.44f, .52f, 1.28f}, 1.18f, .38f);
	} else if (T < 16.0f) {
		// Twist cut looking slightly back: pan, kettle & flour can rattling & lifting off!
		view({-.18f, -1.85f, 1.54f}, {-.18f, .95f, 1.24f}, 1.08f, .30f);
	} else if (T < 18.4f) {
		// Dynamic medium reaction: pan & kettle streaking across toward panicking Jax
		view({-.08f, -1.78f, 1.48f}, {-.22f, .55f, 1.24f}, 1.12f, .32f);
	} else if (T < 20.65f) {
		// Peak panic close-up with sweat drop & shivering Jax!
		view({-.46f, -.86f, 1.54f}, {-.46f, .68f, 1.38f}, 1.30f, .50f);
	} else if (T < 23.6f) {
		// Climax triple impact + white flour burst!
		float sh = (T < 21.05f) ? .038f * sinf((T - 20.65f) * 58.f) * expf(-(T - 20.65f) * 7.f) : 0.f;
		view({-.18f + sh, -1.72f, 1.44f + sh}, {-.20f, .32f, 1.22f}, 1.10f, .30f);
	} else if (T < 26.8f) {
		// Close-up on flour-coated deadpan Jax + Bruno returning laughing
		view({-.12f, -1.56f, 1.46f}, {-.18f, .65f, 1.32f}, 1.18f, .40f);
	} else if (T < 29.0f) {
		// Tight two-shot: Bruno chuckling & eating stolen cookie cleanly beside empty cage
		view({.06f, -1.70f, 1.48f}, {.06f, .55f, 1.30f}, 1.16f, .35f);
	} else {
		// Finale dolly-out: Bruno winks with sparkles while spoon snaps onto Jax's forehead!
		float pull = sm(29.0f, 32.0f, T);
		view({.06f, -1.62f - .34f * pull, 1.50f + .08f * pull}, {.06f, .60f, 1.30f}, 1.16f, .32f);
	}
}

int main(int argc, char** argv) {
	return run_voxel_cli(argc, argv);
}
