#include "voxel_core.hpp"
#include "characters.hpp"
#include "sets_extra.hpp"
#include "props_extra.hpp"
#include "output/voice_envelope.h"

// EP011: The Laser Snack Vault (32.0s = 768 frames @ 24fps)
void Props::scene() {
	hazeStart = 12.0f;
	hazeRate = .0025f;
	vault_corridor_set(*this);

	const float T = t;
	const int fi = max(0, min(VOICE_FRAMES - 1, int(roundf(T * 24.0f))));
	const float jMouth = JAX_MOUTH[fi];
	const float bMouth = BRUNO_MOUTH[fi];

	// Trophy Cookie on center-back pedestal (0, 0.85, 0.87)
	bool brunoTrapped = T >= 19.25f;
	bool lasersOn = (T >= 2.85f && T < 23.10f);
	bool alarmOn = (T >= 12.60f && T < 23.10f);
	bool errorKeypad = (T >= 15.65f && T < 23.10f);
	float cageDrop = T >= 19.05f ? sat((T - 19.05f) / .24f) : 0.f;

	laser_grid_prop(*this, M(V(0.f, .12f, 0.f)), lasersOn, alarmOn, T);
	vault_keypad_prop(*this, M(V(.86f, -.45f, 0.f)), errorKeypad, T);
	trap_cage_prop(*this, M(V(0.f, .85f, 0.f)), cageDrop);

	if (T < 25.10f) {
		cookie_prop(*this, M(V(0.f, .85f, .89f)), 1.55f);
	}

	// 1. Bruno Choreography (Builds vault -> brags -> trips own beam -> trapped!)
	V bPos(.48f, -.52f, 0.f);
	float bYaw = -pi * .55f, bWalk = -1.f, bFeel = .95f, bArmL = .2f, bArmR = .2f, bPose = 0.f;
	CharExpr bExpr;
	bExpr.mouthOpen = bMouth;

	if (T < 11.4f) {
		bPos = V(.48f, -.52f, 0.f);
		bYaw = -pi * .65f;
		bFeel = 1.05f;
		bArmR = .75f + .15f * bMouth;
		bExpr.browAsym = .85f;
	} else if (T < 12.7f) {
		// Walks smugly right past pedestal edge and trips laser beam at y = 0.12!
		float w = sm(11.4f, 12.65f, T);
		bPos = mix(V(.48f, -.52f, 0.f), V(.18f, .16f, 0.f), w);
		bYaw = pi * .5f;
		bWalk = (T - 11.4f) * 1.8f;
		bFeel = .85f;
	} else if (T < 15.6f) {
		// Shocked!
		bPos = V(.18f, .16f, 0.f);
		bYaw = -pi * .5f;
		bFeel = -.85f;
		bArmL = 1.2f; bArmR = 1.2f;
		bExpr.shiver = .75f;
	} else if (T < 18.2f) {
		// Sprints to keypad and mashes buttons furiously with face clearly visible!
		float w = sm(15.6f, 16.3f, T);
		bPos = mix(V(.18f, .16f, 0.f), V(.62f, -.62f, 0.f), w);
		bYaw = w < .9f ? -pi * .35f : -pi * .25f;
		bWalk = w < .9f ? (T - 15.6f) * 2.4f : -1.f;
		bArmR = .92f + .18f * sinf(T * 18.f);
		bFeel = -.75f;
	} else if (T < 19.2f) {
		// Dashes blindly straight onto the center pedestal platform at (0, 0.85) trying to save cookie!
		float w = sm(18.2f, 19.0f, T);
		bPos = mix(V(.62f, -.62f, 0.f), V(.14f, .85f, 0.f), w);
		bYaw = pi * .68f;
		bWalk = (T - 18.2f) * 2.8f;
		bFeel = -.9f;
	} else {
		// TRAPPED inside steel cage around (0, 0.85) — kept right-side clear of Jax!
		bPos = V(.16f, .68f, 0.f);
		bYaw = -pi * .5f;
		bFeel = T >= 28.0f ? -1.25f : -.85f;
		bArmL = T < 24.0f ? .95f : .18f;
		bArmR = T < 24.0f ? .95f : .18f;
		bPose = T >= 28.0f ? .32f : 0.f;
	}
	bruno(*this, M(bPos) * rz(bYaw), bPose, bFeel, bArmL, bArmR, bWalk, 0.f, 0.f, false, 0.f, bExpr);

	// 2. Jax Choreography (Walks out uninterested -> returns smiling -> unlocks & grabs snack!)
	V jPos(-.52f, -.52f, 0.f);
	float jYaw = -pi * .4f, jWalk = -1.f, jFeel = .4f, jArmL = .1f, jArmR = .1f;
	CharExpr jExpr;
	jExpr.mouthOpen = jMouth;
	bool jaxHasCookie = false;

	if (T < 5.6f) {
		jPos = V(-.52f, -.52f, 0.f);
		jYaw = -pi * .35f;
		jFeel = .2f;
		jArmL = .45f; jArmR = .45f; // shrug!
	} else if (T < 8.8f) {
		// Calmly turns and walks off-screen left!
		float w = sm(5.6f, 8.6f, T);
		jPos = mix(V(-.52f, -.52f, 0.f), V(-2.25f, -.55f, 0.f), w);
		jYaw = pi;
		jWalk = (T - 5.6f) * 1.7f;
	} else if (T < 20.5f) {
		jPos = V(-2.55f, -.55f, 0.f); // offstage while Bruno self-destructs!
	} else if (T < 22.8f) {
		float w = sm(20.5f, 22.2f, T);
		jPos = mix(V(-2.25f, -.55f, 0.f), V(.56f, -.65f, 0.f), w);
		jYaw = 0.f;
		jWalk = w < .95f ? (T - 20.5f) * 1.8f : -1.f;
		jArmR = .85f;
	} else if (T < 25.4f) {
		float w = sm(23.2f, 25.0f, T);
		jPos = mix(V(.56f, -.65f, 0.f), V(-.74f, .22f, 0.f), w);
		jYaw = w < .8f ? pi * .7f : -pi * .35f;
		jWalk = w < .95f ? (T - 23.2f) * 1.6f : -1.f;
		jFeel = 1.15f;
		jExpr.browAsym = 1.0f;
	} else {
		jPos = V(-.74f, .22f, 0.f);
		jYaw = -pi * .38f;
		jFeel = 1.15f;
		jArmR = .75f;
		jExpr.browAsym = .95f;
		jaxHasCookie = true;
		emotion_sparkles(*this, V(-.74f, .22f, 1.62f), T - 25.4f, .8f);
	}
	CharAnchors ja = jax(*this, M(jPos) * rz(jYaw), 0.f, jFeel, jArmL, jArmR, jWalk, 0.f, 0.f, 0.f, jExpr);
	if (jaxHasCookie) {
		cookie_prop(*this, M(jPos + V(.24f, -.18f, .94f)), 1.75f);
	}

	// 3. Spy Corridor Camera Framing
	V eye, look;
	if (T < 7.5f) {
		eye = V(0.f, -2.55f, 1.18f);
		look = V(0.f, .25f, .92f);
	} else if (T < 15.6f) {
		eye = V(.22f, -2.25f, 1.12f);
		look = V(.10f, .22f, .88f);
	} else if (T < 18.2f) {
		// Dramatic tight angle on Bruno & glowing red keypad (awesome thumbnail moment!)
		eye = V(.15f, -2.05f, 1.15f);
		look = V(.68f, -.48f, 1.00f);
	} else if (T < 22.5f) {
		eye = V(0.f, -2.15f, 1.15f);
		look = V(-.08f, .78f, .90f);
	} else {
		eye = V(-.22f, -2.25f, 1.12f);
		look = V(-.22f, .48f, .90f);
	}
	view(eye, look, 1.14f, .20f);
}

int main(int argc, char** argv) {
	return run_voxel_cli(argc, argv);
}
