#include "voxel_core.hpp"
#include "characters.hpp"
#include "sets_extra.hpp"
#include "props_extra.hpp"
#include "output/voice_envelope.h"

// EP016: The Runaway Ice Cream Cart (32.0s = 768 frames @ 24fps)
void Props::scene() {
	hazeStart = 12.0f;
	hazeRate = .0025f;
	downhill_street_set(*this);

	const float T = t;
	const int fi = max(0, min(VOICE_FRAMES - 1, int(roundf(T * 24.0f))));
	const float jMouth = JAX_MOUTH[fi];
	const float bMouth = BRUNO_MOUTH[fi];
	const float yMouth = MAYA_MOUTH[fi];
	const float mMouth = MARCO_MOUTH[fi];

	// 1. Ice Cream Cart & Yellow Wheel Chock downhill roll!
	float cartX = -2.05f;
	float wheelSpin = 0.f, lidOpen = .35f, cartPitch = .195f;
	if (T >= 5.0f && T < 17.55f) {
		float u = sat((T - 5.0f) / 12.55f);
		float acc = u * u * (.65f + .35f * u);
		cartX = mix(-2.05f, 1.52f, acc);
		wheelSpin = (cartX + 2.05f) * 5.2f;
		lidOpen = .85f;
	} else if (T >= 17.55f) {
		cartX = 1.62f;
		cartPitch = T < 18.2f ? -.18f * sinf((T - 17.55f) / .65f * pi) : 0.f;
		lidOpen = 1.35f;
	}
	float cartZ = downhillZ(cartX);
	if (cartX >= 1.48f) cartPitch = (T >= 17.55f && T < 18.2f) ? cartPitch : 0.f;
	M cartM = M(V(cartX, -.05f, cartZ)) * ry(cartPitch);
	ice_cream_cart_prop(*this, cartM, wheelSpin, lidOpen);

	// Kicked Yellow Wheel Chock
	V chockPos(-1.82f, -.32f, downhillZ(-1.82f));
	if (T >= 4.85f) {
		float dt = min(1.2f, T - 4.85f);
		chockPos = V(-1.82f - .55f * dt, -.32f - .65f * dt, max(0.f, downhillZ(-1.82f) + .65f * dt - 2.2f * dt * dt));
	}
	wheel_chock_prop(*this, M(chockPos) * rz(T >= 4.85f ? (T - 4.85f) * 5.f : 0.f));

	// 2. Jax Choreography (sneaks up -> kicks chock -> dragged hanging onto handlebar -> crashes into shaved-ice bin!)
	V jPos(-2.65f, -.05f, downhillZ(-2.65f));
	float jYaw = 0.f, jPose = 0.f, jFeel = .75f, jArmL = .3f, jArmR = .3f, jWalk = -1.f, snowCream = 0.f;
	CharExpr jExpr;
	jExpr.mouthOpen = jMouth;

	if (T < 2.6f) {
		jPos = V(-2.95f, -.25f, downhillZ(-2.95f));
	} else if (T < 5.0f) {
		float w = sm(2.6f, 4.5f, T);
		float jx = mix(-2.95f, -2.58f, w);
		jPos = V(jx, -.05f, downhillZ(jx));
		jWalk = w < .95f ? (T - 2.6f) * 1.8f : -1.f;
		jArmR = .95f;
		jExpr.browAsym = .85f;
	} else if (T < 17.55f) {
		// Dragged fast downhill holding cart handlebar!
		float jx = cartX - .72f;
		jPos = V(jx, -.05f, downhillZ(jx) + .05f * fabsf(sinf(T * 18.f)));
		jPose = .42f;
		jArmL = 1.15f; jArmR = 1.15f;
		jFeel = -.95f;
		jWalk = (T - 5.0f) * 3.8f;
		jExpr.shiver = .55f;
	} else if (T < 18.85f) {
		// Launched up over handlebar right into the cart's snow-cone ice bin!
		float f = sat((T - 17.55f) / 1.25f);
		jPos = mix(V(cartX - .70f, -.05f, .10f), V(cartX + .06f, -.05f, .38f), f);
		jPos.z += .95f * sinf(f * pi);
		jPose = .55f * sinf(f * pi);
		jFeel = -1.0f;
		jArmL = 1.45f; jArmR = 1.45f;
		if (T >= 17.65f) ice_cream_burst(*this, V(cartX + .10f, -.05f, .95f), T - 17.65f);
	} else {
		// Pops head & shoulders out of the shaved-ice cart covered in frosty snow cream!
		jPos = V(cartX + .05f, -.05f, .18f);
		jYaw = -pi * .5f;
		jFeel = 1.92f;
		jExpr.shiver = .75f;
		snowCream = 1.0f;
		jArmL = .75f; jArmR = .75f;
	}
	jax(*this, M(jPos) * rz(jYaw), jPose, jFeel, jArmL, jArmR, jWalk, snowCream, 0.f, 0.f, jExpr);

	// 3. Chef Marco chases down the hill behind Jax!
	V mPos(-2.15f, .55f, downhillZ(-2.15f));
	float mYaw = -pi * .5f, mWalk = -1.f, mFeel = .8f, mArmL = .2f, mArmR = .75f;
	CharExpr mExpr;
	mExpr.mouthOpen = mMouth;
	if (T >= 5.2f && T < 19.5f) {
		float u = sm(5.2f, 19.2f, T);
		float mx = mix(-2.15f, .85f, u);
		mPos = V(mx, .48f, downhillZ(mx));
		mYaw = 0.f;
		mWalk = (T - 5.2f) * 2.5f;
		mFeel = -.8f;
		mArmL = 1.15f; mArmR = 1.15f;
	} else if (T >= 19.5f) {
		mPos = V(.88f, .38f, 0.f);
		mYaw = -pi * .35f;
		mFeel = T >= 26.5f ? 1.15f : -.4f;
		mArmR = .85f;
	}
	chef_marco(*this, M(mPos) * rz(mYaw), 0.f, mFeel, mArmL, mArmR, mWalk, 0.f, 0.f, mExpr);

	// 4. Bruno, Maya & Mochi at bottom Café Plaza (catching 3 flying popsicles!)
	V bPos(2.32f, .38f, 0.f);
	float bYaw = pi, bFeel = .7f, bArmR = .3f;
	CharExpr bExpr;
	bExpr.mouthOpen = bMouth;
	if (T >= 11.2f && T < 14.5f) {
		// Steps out, sees speeding cart, immediately steps back out of the way waving!
		float dodge = sm(12.2f, 13.4f, T);
		bPos = V(1.35f, mix(-.05f, .62f, dodge), 0.f);
		bYaw = dodge < .5f ? pi : -pi * .5f;
		bFeel = 1.05f;
		bArmR = 1.10f;
	} else if (T >= 14.5f) {
		bPos = V(2.35f, .42f, 0.f);
		bYaw = -pi * .55f;
		bFeel = T >= 19.4f ? 1.20f : .5f;
		bArmR = T >= 19.4f ? .85f : .3f;
	}
	bruno(*this, M(bPos) * rz(bYaw), 0.f, bFeel, .25f, bArmR, -1.f, 0.f, 0.f, false, 0.f, bExpr);

	V yPos(3.08f, .42f, 0.f);
	CharExpr yExpr;
	yExpr.mouthOpen = yMouth;
	float yFeel = T >= 19.6f ? 1.25f : .65f;
	maya(*this, M(yPos) * rz(-pi * .60f), 0.f, yFeel, .3f, T >= 19.6f ? .85f : .25f, -1.f, 0.f, 0.f, 0.f, yExpr);
	mochi_cat(*this, M(V(2.75f, .68f, .76f)) * rz(-pi * .5f), -1.f, 1.0f, 0.f, 0.f, 1.f);

	// Flying / Caught Popsicles (3 flavors: Strawberry, Mango, Mint!)
	int pCols[3] = {0xff4d79, 0xffb82b, 0x3be0b5};
	V targets[3] = {bPos + V(-.05f, -.25f, .88f), V(2.75f, .50f, .82f), yPos + V(-.05f, -.25f, .86f)};
	if (T >= 17.60f) {
		for (int k = 0; k < 3; k++) {
			float f = sat((T - 17.60f - k * .15f) / 1.85f);
			V p = mix(V(cartX + .12f, -.05f, .88f), targets[k], f);
			p.z += 1.05f * sinf(f * pi);
			popsicle_prop(*this, M(p) * ry(f < 1.f ? f * tau : 0.f), pCols[k]);
		}
		if (T >= 19.6f) emotion_sparkles(*this, V(2.75f, .45f, 1.65f), T - 19.6f, .9f);
	}

	// 5. Diagonal Downhill Tracking Camera -> Bottom Café Payoff
	V eye, look;
	if (T < 5.0f) {
		eye = V(-2.35f, -2.15f, 1.85f);
		look = V(-2.30f, .05f, 1.48f);
	} else if (T < 17.4f) {
		eye = V(cartX - .35f, -2.45f, cartZ + 1.15f);
		look = V(cartX - .10f, .05f, cartZ + .78f);
	} else {
		eye = V(2.05f, -2.65f, 1.18f);
		look = V(2.08f, .25f, .88f);
	}
	view(eye, look, 1.14f, .20f);
}

int main(int argc, char** argv) {
	return run_voxel_cli(argc, argv);
}
