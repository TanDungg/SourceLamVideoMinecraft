#include "voxel_core.hpp"
#include "characters.hpp"
#include "sets_extra.hpp"
#include "props_extra.hpp"
#include "output/voice_envelope.h"

// Episode #7 — "The Cinema Snack Ninja" (32.0s = 768 frames @ 24fps)
void Props::scene() {
	hazeStart = 9.0f;
	hazeRate = .004f;
	cinema_set(*this);

	const float T = t;
	const int fi = max(0, min(VOICE_FRAMES - 1, int(roundf(T * 24.0f))));
	const float jMouth = JAX_MOUTH[fi];
	const float bMouth = BRUNO_MOUTH[fi];
	const float yMouth = MAYA_MOUTH[fi];

	// Row 1 seat height puts characters neatly above backrest (y = -0.10, z = -0.16)
	const V trayHome(.18f, -.28f, .62f);
	const V tubHome = trayHome + V(.12f, 0.f, .032f);

	// 1. Burst & Nacho Cheese Mess on Jax (t >= 20.80s)
	if (T >= 20.80f) {
		cheese_burst(*this, V(.0f, 1.02f, 1.65f), T - 20.80f);
	}
	float cheeseOnJax = T >= 20.95f ? sat((T - 20.95f) / .18f) : 0.f;

	// 2. Front-Row Audience: Bruno (+0.48) & Maya (-0.48) in crimson seats facing movie screen (-Y)
	CharExpr bExpr, yExpr;
	bExpr.mouthOpen = bMouth;
	yExpr.mouthOpen = yMouth;

	float brunoHeadYaw = 0.f, brunoFeel = .55f, brunoArmL = .15f, brunoArmR = .25f;
	float mayaHeadYaw = 0.f, mayaFeel = .55f, mayaArmL = .15f, mayaArmR = .15f;

	if (T < 13.4f) {
		brunoArmL = .35f;
		brunoArmR = .35f;
		bExpr.browLift = .35f;
	} else if (T < 20.80f) {
		// Twist: Maya peeks back, taps Bruno, then yanks the orange cheese tub / claw!
		float s = T - 13.4f;
		mayaHeadYaw = .65f * sm(0.f, .6f, s) * (1.f - sm(2.2f, 3.0f, s));
		mayaFeel = s > 2.2f ? 1.05f : .55f;
		mayaArmL = s > 1.8f ? 1.05f * sm(1.8f, 2.5f, s) : .2f;
		brunoHeadYaw = -.55f * sm(.6f, 1.4f, s);
		brunoFeel = s > 2.2f ? 1.05f : .55f;
		yExpr.browAsym = .85f;
	} else {
		// Both turn & laugh heartily! Maya winks at 30.10s
		brunoHeadYaw = -.45f;
		brunoFeel = 1.05f;
		brunoArmL = .55f;
		mayaHeadYaw = .45f;
		mayaFeel = (T >= 30.05f && T <= 31.6f) ? 1.65f : 1.05f;
		mayaArmR = .65f;
		bExpr.headRoll = .08f * sinf(T * 5.f);
		yExpr.headRoll = -.08f * sinf(T * 5.f);
	}
	bruno(*this, M(V(.48f, -.12f, -.16f)) * rz(-pi * .5f), .08f, brunoFeel, brunoArmL, brunoArmR, -1.f, brunoHeadYaw, 0.f, false, false, bExpr);
	CharAnchors yA = maya(*this, M(V(-.48f, -.12f, -.16f)) * rz(-pi * .5f), .08f, mayaFeel, mayaArmL, mayaArmR, -1.f, 0.f, mayaHeadYaw, 0.f, yExpr);

	// 3. Elevated Back-Row Jax (platform z = 0.36, crouching/peeking at y = 1.05) + Glowing NVG Goggles!
	V jaxPos(0.f, 1.05f, .36f);
	float jaxYaw = -pi * .5f, jaxPose = .22f, jaxFeel = .55f, jaxArmL = .2f, jaxArmR = .2f;
	float jaxHeadYaw = 0.f, jaxHeadPitch = 0.f;
	CharExpr jExpr;
	jExpr.mouthOpen = jMouth;
	jExpr.messStyle = 6;
	jExpr.pepSlide = T >= 30.38f ? 1.0f : 0.f; // Mochi swipes tortilla chip off Jax's nose!
	bool nvgLowered = false;
	bool holdClaw = false;
	float clawLen = .35f;
	bool clawClosed = false;

	if (T < 4.5f) {
		jaxPose = .35f;
		jaxFeel = .55f;
		jExpr.eyeY = -.35f;
		nvgLowered = T >= 2.8f;
	} else if (T < 7.2f) {
		float s = T - 4.5f;
		jaxPose = .28f;
		if (s < 1.4f) {
			jaxFeel = -.80f;
			jExpr.browLift = .95f;
			nvgLowered = false;
		} else {
			jaxFeel = .55f;
			jExpr.browAsym = 1.0f;
			jExpr.headRoll = -.10f;
			nvgLowered = true;
		}
		jaxArmR = s > 1.4f ? .65f : .25f;
	} else if (T < 13.5f) {
		// Extends silver scissor grabber claw over Bruno & Maya to snag giant cheese tub!
		float s = T - 7.2f;
		jaxFeel = s > 3.8f ? 1.0f : .55f;
		jaxArmL = .45f;
		jaxArmR = .92f;
		nvgLowered = s < 4.0f;
		holdClaw = true;
		clawLen = s < 2.4f ? mix(.30f, 1.05f, sm(0.f, 2.4f, s)) : mix(1.05f, .42f, sm(3.0f, 5.2f, s));
		clawClosed = s >= 2.2f;
	} else if (T < 20.80f) {
		// Slingshot tug-of-war -> goggles flipped up so wide-eyed panic + sweat drop are 100% clear!
		float s = T - 13.5f;
		jaxFeel = s > 2.4f ? -.95f : .35f;
		jaxArmL = .95f;
		jaxArmR = 1.02f;
		nvgLowered = false;
		holdClaw = true;
		clawLen = .72f + .16f * sinf(s * 18.f);
		clawClosed = true;
		jExpr.browLift = 1.0f;
		jExpr.eyeY = -.45f;
		jExpr.shiver = s > 4.2f ? 1.0f : .35f;
		jExpr.headRoll = s > 4.2f ? .09f * sinf(s * 22.f) : 0.f;
	} else if (T < 23.8f) {
		float s = T - 20.80f;
		jaxPos = V(0.f, 1.05f + .18f * sm(0.f, .30f, s), .36f);
		jaxPose = -.22f * (1.f - sm(.4f, 1.3f, s));
		jaxFeel = -.95f;
		jaxArmL = .25f;
		jaxArmR = .25f;
		jExpr.browLift = .8f;
		jExpr.squash = s < .35f ? -.12f * sinf(s * pi / .35f) : 0.f;
	} else {
		float s = T - 23.8f;
		jaxPos = V(0.f, 1.15f, .36f);
		jaxPose = .05f;
		jaxFeel = 2.0f;
		jaxArmL = .12f;
		jaxArmR = .12f;
		jExpr.blink = (s > .10f && s < .38f) ? sinf((s - .10f) * pi / .28f) : 0.f;
		jExpr.headRoll = .06f;
		jExpr.eyeY = -.35f;
	}
	CharAnchors jA = jax(*this, M(jaxPos) * rz(jaxYaw), jaxPose, jaxFeel, jaxArmL, jaxArmR, -1.f, cheeseOnJax, jaxHeadYaw, jaxHeadPitch, jExpr);
	nvg_goggles_prop(*this, jA.head, .96f, nvgLowered);

	V clawTipW = tubHome;
	if (holdClaw) {
		M clawM = jA.handR * at(.02f, 0, .02f) * ry(.42f) * rz(-.08f);
		extender_claw_prop(*this, clawM, clawLen, clawClosed);
		clawTipW = clawM({.16f + clawLen, 0.f, .01f});
	}

	// Floating 3D Emotion Pops
	if (T >= 4.70f && T < 5.85f) {
		float pop = sm(4.70f, 4.86f, T) * (1.f - sm(5.65f, 5.85f, T));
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
		emotion_sparkles(*this, yA.head.p + V(-.24f, -.14f, .34f), T, spInt);
	}

	// 4. VIP Nacho Tray + Melted Cheese Tub State Machine
	nacho_tray_prop(*this, M(trayHome), T < 9.4f);
	if (T >= 9.4f && T < 16.2f) {
		cheese_tub_prop(*this, M(clawTipW - V(0, 0, .06f)));
	} else if (T >= 16.2f && T < 20.4f) {
		// Elastic tug between Maya & Jax's claw!
		V mid = mix(clawTipW, trayHome + V(-.35f, -.05f, .15f), .5f + .3f * sinf((T - 16.2f) * 10.f));
		cheese_tub_prop(*this, M(mid));
	} else if (T >= 20.4f && T < 20.80f) {
		float u = sm(20.4f, 20.80f, T);
		cheese_tub_prop(*this, M(mix(trayHome + V(-.25f, 0, .25f), jA.head.p, u)));
	}

	// 5. Mochi the Orange Tabby Cat on Row 2 Armrest -> Leaps to swipe chip off Jax's nose (30.38s)!
	V mochiWait(-.52f, 1.25f, .93f);
	if (T < 30.15f) {
		mochi_cat(*this, M(mochiWait) * rz(-pi * .35f), -1.f, 1.f, -.25f, -.05f, sinf(T * 4.f) * .3f);
	} else if (T < 30.40f) {
		float u = sm(30.15f, 30.40f, T);
		V p = mix(mochiWait, V(-.30f, .88f, 1.38f), u) + V(0, 0, .22f * sinf(pi * u));
		mochi_cat(*this, M(p) * rz(-pi * .18f), 2.5f, 1.f, 0.f, 0.f, .4f);
	} else {
		float u = sm(30.40f, 30.80f, T);
		V p = mix(V(-.30f, .88f, 1.38f), mochiWait, u) + V(0, 0, .14f * sinf(pi * u));
		mochi_cat(*this, M(p) * rz(-pi * .35f), -1.f, 1.f, -.2f, 0.f, sinf(T * 8.f) * .4f);
		// Captured tortilla chip held clearly above Mochi's front paws!
		mat = 0;
		box(M(p) * at(.10f, -.16f, .10f), {}, {.09f, .08f, .016f}, 0xf2c54b);
	}

	// 6. Cinematic Neon Theater Camera Choreography (12 shots)
	if (T < 2.4f) {
		float u = sm(0.f, 2.4f, T);
		view({-.18f + .36f * u, -1.65f, 1.38f}, {0.f, .25f, 1.08f}, 1.12f, .35f);
	} else if (T < 4.5f) {
		// Push slightly past Bruno/Maya onto elevated Row 2 Jax in green NVG!
		view({0.f, -1.78f, 1.66f}, {0.f, .55f, 1.42f}, 1.14f, .35f);
	} else if (T < 7.2f) {
		view({-.62f, -.65f, 1.68f}, {-.05f, .95f, 1.56f}, 1.18f, .40f);
	} else if (T < 13.5f) {
		// Medium overhead-front shot: Jax extending scissor claw down toward glowing cheese tub!
		view({.05f, -1.68f, 1.68f}, {.05f, .35f, 1.24f}, 1.08f, .34f);
	} else if (T < 16.0f) {
		// Twist cut: Maya & Bruno in Row 1 looking back with smug grins!
		view({-.18f, -1.52f, 1.38f}, {-.05f, .20f, 1.12f}, 1.16f, .38f);
	} else if (T < 18.4f) {
		// Tug-of-war battle
		view({.02f, -1.66f, 1.62f}, {.02f, .45f, 1.32f}, 1.10f, .34f);
	} else if (T < 20.80f) {
		// Peak panic close-up on Row 2 Jax with sweat drop & flipped-up NVG!
		view({0.f, -.52f, 1.88f}, {0.f, .98f, 1.68f}, 1.28f, .46f);
	} else if (T < 23.8f) {
		float sh = (T < 21.25f) ? .038f * sinf((T - 20.80f) * 58.f) * expf(-(T - 20.80f) * 7.f) : 0.f;
		view({0.f + sh, -1.68f, 1.66f + sh}, {0.f, .52f, 1.44f}, 1.10f, .30f);
	} else if (T < 26.8f) {
		view({0.f, -.72f, 1.84f}, {0.f, 1.05f, 1.64f}, 1.20f, .42f);
	} else if (T < 29.0f) {
		view({0.f, -1.78f, 1.64f}, {0.f, .45f, 1.34f}, 1.10f, .34f);
	} else {
		float pull = sm(29.0f, 32.0f, T);
		view({0.f, -1.74f - .32f * pull, 1.66f + .08f * pull}, {0.f, .48f, 1.36f}, 1.10f, .32f);
	}
}

int main(int argc, char** argv) {
	return run_voxel_cli(argc, argv);
}
