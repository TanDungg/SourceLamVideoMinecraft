#include "voxel_core.hpp"
#include "characters.hpp"
#include "sets_extra.hpp"
#include "props_extra.hpp"
#include "output/voice_envelope.h"

// EP018: The Conveyor Sushi Roulette (32.0s = 768 frames @ 24fps)
void Props::scene() {
	hazeStart = 12.0f;
	hazeRate = .0025f;
	const float T = t;
	kaiten_bar_set(*this, T * 2.2f);

	const int fi = max(0, min(VOICE_FRAMES - 1, int(roundf(T * 24.0f))));
	const float jMouth = JAX_MOUTH[fi];
	const float bMouth = BRUNO_MOUTH[fi];
	const float yMouth = MAYA_MOUTH[fi];

	const float beltY = -.22f, beltZ = .79f;
	teapot_prop(*this, M(V(-1.18f, -.02f, .76f)));

	// 1. Moving Conveyor Sushi Plates gliding Left -> Right!
	// Early Shrimp Plates snatched greedily by Jax at t=2.95s and t=4.15s
	if (T < 2.95f) {
		sushi_plate_prop(*this, M(V(-1.6f + T * .42f, beltY, beltZ)), 0xffca2b, false);
	} else {
		// Empty stacked plates piling up beside greedy Jax!
		sushi_plate_prop(*this, M(V(-.92f, .02f, .76f)), 0xffca2b, false);
	}
	if (T < 4.15f) {
		sushi_plate_prop(*this, M(V(-2.15f + T * .42f, beltY, beltZ)), 0xe6352b, false);
	} else {
		sushi_plate_prop(*this, M(V(-.92f, .02f, .80f)), 0xe6352b, false);
	}

	// THE BAIT PLATE: Royal Gold Cloche Dome hiding a Nuclear Green WASABI VOLCANO!
	if (T >= 7.5f && T < 15.45f) {
		float px = T < 13.4f ? mix(-2.25f, -.45f, (T - 7.5f) / 5.9f) : -.45f;
		float lift = T < 14.3f ? 0.f : sm(14.3f, 14.9f, T) * .42f;
		sushi_plate_prop(*this, M(V(px, T < 13.4f ? beltY : -.04f, beltZ)), 0x262d38, true, lift);
	}
	if (T >= 16.10f) {
		wasabi_burst(*this, V(-.52f, .25f, 1.32f), T - 16.10f);
	}

	// THE REAL EMPEROR PLATE arriving cleanly for Bruno & Maya at 21.5..32.0s!
	if (T >= 20.0f) {
		float px = T < 23.8f ? mix(-2.05f, .42f, (T - 20.0f) / 3.8f) : .42f;
		float lift = T < 24.2f ? 0.f : sm(24.2f, 24.8f, T) * .48f;
		sushi_plate_prop(*this, M(V(px, T < 23.8f ? beltY : -.04f, beltZ)), 0xffca2b, false, lift < .46f ? lift : -1.f);
		if (T >= 24.4f) emotion_sparkles(*this, V(.42f, .15f, 1.45f), T - 24.4f, .9f);
	}

	// 2. Greedy Jax on Left Seat (x = -0.52, y = 0.36)
	V jPos(-.52f, .36f, 0.f);
	float jYaw = -pi * .5f, jFeel = .95f, jArmL = .3f, jArmR = .3f;
	CharExpr jExpr;
	jExpr.mouthOpen = jMouth;

	if (T < 8.5f) {
		jArmR = (T >= 2.6f && T <= 4.6f) ? 1.05f : .45f;
		jArmL = (T >= 5.2f && T <= 7.5f) ? .95f : .3f; // body-blocking Bruno!
		jExpr.browAsym = .95f;
	} else if (T < 15.4f) {
		jFeel = 1.15f;
		jArmR = T >= 13.0f ? 1.08f : .4f;
		jArmL = T >= 14.3f ? 1.18f : .3f;
	} else if (T < 25.5f) {
		// GULPS WASABI VOLCANO -> FACE RED/SHOCKED + DOUBLE STEAM JETS!
		jFeel = -.95f;
		jExpr.heatRed = sat((T - 15.5f) / .75f);
		jExpr.shiver = .85f;
		jArmL = 1.30f; jArmR = 1.30f;
	} else {
		// Frantically chugging the jade green teapot!
		jFeel = 1.92f;
		jExpr.heatRed = .42f;
		jArmL = 1.15f; jArmR = .4f;
	}
	CharAnchors ja = jax(*this, M(jPos) * rz(jYaw), 0.f, jFeel, jArmL, jArmR, -1.f, 0.f, 0.f, 0.f, jExpr);
	if (T >= 16.15f && T <= 21.5f) {
		steam_jet_prop(*this, ja.head, -1.f, T, 1.0f);
		steam_jet_prop(*this, ja.head,  1.f, T, 1.0f);
	}

	// 3. Clever Bruno on Right Seat (x = +0.48, y = 0.36) & Maya joining on Far Right (x = +1.15)
	V bPos(.48f, .36f, 0.f);
	float bFeel = T < 8.5f ? -.6f : (T < 13.0f ? .3f : 1.20f);
	CharExpr bExpr;
	bExpr.mouthOpen = bMouth;
	if (T >= 9.0f && T < 15.5f) bExpr.browAsym = 1.0f; // sly reverse-psychology bait!
	bruno(*this, M(bPos) * rz(-pi * .5f), 0.f, bFeel, T >= 9.2f && T < 12.0f ? 1.0f : .25f, T >= 23.8f ? .95f : .25f, -1.f, 0.f, 0.f, false, 0.f, bExpr);

	if (T >= 22.0f) {
		float w = sm(22.0f, 23.6f, T);
		V yPos = mix(V(1.95f, .38f, 0.f), V(1.12f, .38f, 0.f), w);
		CharExpr yExpr;
		yExpr.mouthOpen = yMouth;
		maya(*this, M(yPos) * rz(-pi * .58f), 0.f, 1.15f, .35f, .85f, w < .95f ? (T - 22.0f) * 1.8f : -1.f, 0.f, 0.f, 0.f, yExpr);
	}

	// 4. Crisp Front-Counter Arcade Framing + Cloche Reveal Close-Up
	V eye, look;
	if (T < 13.2f) {
		eye = V(-.02f, -2.15f, 1.22f);
		look = V(-.02f, .15f, .96f);
	} else if (T < 19.8f) {
		eye = V(-.45f, -1.75f, 1.20f);
		look = V(-.48f, .15f, .98f);
	} else {
		eye = V(.22f, -2.30f, 1.22f);
		look = V(.22f, .18f, .96f);
	}
	view(eye, look, 1.14f, .20f);
}

int main(int argc, char** argv) {
	return run_voxel_cli(argc, argv);
}
