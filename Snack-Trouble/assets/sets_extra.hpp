#pragma once
#include "voxel_core.hpp"

// ==============================================================================
// EPISODE #4 SET: Cozy Sunlit Living Room (oak table top z = 0.84, rug, wall TV)
// ==============================================================================
inline void living_room_set(Props& s, bool showDust = true) {
	M I;
	int prevMat = s.mat;

	// 1. Warm honey hardwood floor planks (top z = 0.0)
	s.mat = 1;
	for (int i = -6; i <= 6; i++) {
		for (int j = -4; j <= 5; j++) {
			int c = ((i + j) & 1) ? 0xc9925a : 0xbd844e;
			s.box(I, {i * .8f, j * .9f, -.08f}, {.794f, .894f, .16f}, c);
		}
	}
	// Cozy teal-and-cream woven rug under center (z_top = 0.014)
	s.mat = 0;
	s.box(I, {0.f, .15f, .007f}, {3.2f, 2.2f, .014f}, 0x2a7a85);
	s.box(I, {0.f, .15f, .009f}, {2.75f, 1.80f, .014f}, 0xf2eadc);
	s.box(I, {0.f, .15f, .011f}, {2.25f, 1.35f, .014f}, 0xe59c4a);

	// 2. Sturdy oak coffee/snack table centered at (0, 0), top exact z = 0.84
	s.mat = 1;
	s.box(I, {0.f, 0.f, .80f}, {2.32f, .88f, .08f}, 0x9c6234);
	s.box(I, {0.f, -.435f, .80f}, {2.32f, .018f, .082f}, 0xb57745);
	s.box(I, {0.f, 0.f, .38f}, {2.12f, .72f, .76f}, 0x3b4859);
	for (float dx : {-.98f, .98f}) {
		for (float dy : {-.34f, .34f}) {
			s.box(I, {dx, dy, .38f}, {.10f, .10f, .76f}, 0x7c4a24);
		}
	}

	// 3. Back wall (y = +2.35) warm cream drywall + window + right hallway doorway
	s.mat = 0;
	s.box(I, {-2.82f, 2.35f, 1.85f}, {2.75f, .20f, 3.70f}, 0xf5ebd8);
	s.box(I, {-.55f, 2.35f, .64f}, {1.80f, .20f, 1.28f}, 0xf5ebd8);
	s.box(I, {-.55f, 2.35f, 3.27f}, {1.80f, .20f, .86f}, 0xf5ebd8);
	s.box(I, {1.25f, 2.35f, 1.85f}, {1.80f, .20f, 3.70f}, 0xf5ebd8);
	s.box(I, {2.80f, 2.35f, 3.02f}, {1.30f, .20f, 1.35f}, 0xf5ebd8);
	s.box(I, {4.32f, 2.35f, 1.85f}, {1.75f, .20f, 3.70f}, 0xf5ebd8);

	// Side walls & shaded non-shadow-casting ceiling (flag = 4)
	s.box(I, {-4.10f, .2f, 1.85f}, {.22f, 5.2f, 3.70f}, 0xede2ce);
	s.box(I, {4.50f, .2f, 1.85f}, {.22f, 5.2f, 3.70f}, 0xede2ce);
	s.box(I, {0.f, -.2f, 3.55f}, {9.2f, 6.2f, .20f}, 0xf5f0e6, 4);

	// Sunlit living room window frame
	s.mat = 1;
	s.box(I, {-.55f, 2.35f, 1.30f}, {1.84f, .24f, .06f}, 0xffffff);
	s.box(I, {-.55f, 2.35f, 2.82f}, {1.84f, .24f, .06f}, 0xffffff);
	s.box(I, {-1.45f, 2.35f, 2.06f}, {.07f, .24f, 1.56f}, 0xffffff);
	s.box(I, {.35f, 2.35f, 2.06f}, {.07f, .24f, 1.56f}, 0xffffff);
	s.box(I, {-.55f, 2.35f, 2.06f}, {.045f, .18f, 1.50f}, 0xfbfaf6);
	s.box(I, {-.55f, 2.35f, 2.10f}, {1.78f, .18f, .045f}, 0xfbfaf6);

	// Outdoor lawn & voxel tree well clear of faces
	s.mat = 5;
	s.box(I, {-3.5f, 6.5f, -.32f}, {10.f, 5.5f, .5f}, 0x7cb84b);
	s.box(I, {-2.35f, 4.6f, 1.6f}, {.32f, .32f, 2.4f}, 0x6b422a);
	for (int k = 0; k < 6; k++) {
		s.box(I, {-2.35f + (k % 3 - 1) * .48f, 4.6f + (k / 3) * .32f, 2.55f + (k % 2) * .38f}, {.95f, .92f, .92f}, k % 2 ? 0x69ad45 : 0x82c251);
	}
	for (int i = -3; i <= 1; i++) {
		s.box(I, {i * .42f, 3.2f, 1.25f}, {.46f, .42f, .36f}, (i & 1) ? 0x5ca444 : 0x72b94d);
	}

	// Modern wall TV (x = +1.25, z = 1.95) & cozy media console below
	s.mat = 6;
	s.box(I, {1.25f, 2.22f, 1.98f}, {1.24f, .07f, .76f}, 0x1e222a);
	s.box(I, {1.25f, 2.18f, 1.98f}, {1.12f, .02f, .64f}, 0x2c639c, 1);
	s.box(I, {1.25f, 2.17f, 1.98f}, {.46f, .016f, .30f}, 0xffb648, 2);
	s.mat = 1;
	s.box(I, {1.25f, 1.98f, .42f}, {1.45f, .52f, .84f}, 0x8b5830);
	// Navy living room sofa arm & potted plant on left (x = -2.45)
	s.mat = 0;
	s.box(I, {-2.45f, 1.82f, .45f}, {1.35f, .78f, .90f}, 0x2f5378);
	s.box(I, {-2.45f, 1.65f, .28f}, {1.15f, .62f, .38f}, 0x3b6794);
	s.box(I, {-1.68f, 2.04f, .96f}, {.22f, .22f, .22f}, 0xc86b42);
	s.mat = 5;
	s.box(I, {-1.68f, 2.04f, 1.18f}, {.30f, .28f, .28f}, 0x529944);

	// Hallway warm backdrop behind right doorway
	s.mat = 1;
	s.box(I, {3.0f, 3.25f, -.08f}, {2.6f, 2.0f, .16f}, 0xcfa06b);
	s.mat = 0;
	s.box(I, {3.0f, 4.10f, 1.85f}, {2.8f, .2f, 3.7f}, 0xebd9be);
	s.box(I, {2.02f, 3.25f, 1.85f}, {.18f, 1.9f, 3.7f}, 0xe5d2b5);
	s.box(I, {3.52f, 3.25f, 1.85f}, {.18f, 1.9f, 3.7f}, 0xe5d2b5);
	s.box(I, {2.15f, 2.35f, 1.2f}, {.08f, .24f, 2.36f}, 0x8c5a3c);
	s.box(I, {3.42f, 2.35f, 1.2f}, {.08f, .24f, 2.36f}, 0x8c5a3c);
	s.box(I, {2.78f, 2.35f, 2.36f}, {1.36f, .24f, .08f}, 0x8c5a3c);

	if (showDust) {
		for (int i = 0; i < 20; i++) {
			float x = -1.4f + (i % 6) * .36f + .12f * sinf(s.t * 1.2f + i);
			float y = 1.35f + (i / 6) * .22f;
			float z = 1.85f + .95f * fabsf(sinf(i * 1.7f + s.t * .45f));
			s.box(I, {x, y, z}, {.015f, .015f, .015f}, 0xffe89e, 1);
		}
	}
	s.mat = prevMat;
}

// ==============================================================================
// EPISODE #5 SET: Sunny Backyard Wooden Patio (picnic table top z = 0.84, grass, sky)
// ==============================================================================
inline void patio_set(Props& s) {
	M I;
	int prevMat = s.mat;

	// 1. Wide emerald backyard lawn & cedar patio deck (deck top z = 0.0)
	s.mat = 5;
	s.box(I, {0.f, 2.f, -.18f}, {14.f, 14.f, .24f}, 0x67ad42);
	s.mat = 1;
	for (int i = -4; i <= 4; i++) {
		int c = (i & 1) ? 0xb87b46 : 0xae723e;
		s.box(I, {i * .80f, .20f, -.04f}, {.785f, 4.4f, .08f}, c);
	}

	// 2. Sunny cedar picnic table centered at (0, 0), top exact z = 0.84
	s.mat = 1;
	for (int k = -1; k <= 1; k++) {
		s.box(I, {0.f, k * .28f, .80f}, {2.34f, .26f, .08f}, (k & 1) ? 0xd29152 : 0xc68548);
	}
	s.box(I, {-.82f, 0.f, .38f}, {.14f, .66f, .76f}, 0x995e30);
	s.box(I, {.82f, 0.f, .38f}, {.14f, .66f, .76f}, 0x995e30);
	s.box(I, {0.f, 0.f, .36f}, {1.62f, .10f, .12f}, 0x875128);

	// 3. Wooden backyard fence along y = 2.35 with right house/patio door archway (x = 2.15..3.45)
	s.mat = 1;
	for (int i = -7; i <= 3; i++) {
		float fx = i * .50f;
		s.box(I, {fx, 2.38f, .90f}, {.47f, .14f, 1.80f}, (i & 1) ? 0xc48b53 : 0xb8804a);
		s.box(I, {fx, 2.38f, 1.85f}, {.47f, .15f, .10f}, 0xd69d63);
	}
	// Back patio wall / house entrance siding on right (x = 2.15..5.0)
	s.mat = 0;
	s.box(I, {2.80f, 2.35f, 3.02f}, {1.30f, .20f, 1.35f}, 0xf2e7d0);
	s.box(I, {4.32f, 2.35f, 1.85f}, {1.75f, .20f, 3.70f}, 0xf2e7d0);
	s.mat = 1;
	s.box(I, {2.15f, 2.35f, 1.20f}, {.09f, .24f, 2.36f}, 0x7c4c2e);
	s.box(I, {3.42f, 2.35f, 1.20f}, {.09f, .24f, 2.36f}, 0x7c4c2e);
	s.box(I, {2.78f, 2.35f, 2.36f}, {1.36f, .24f, .09f}, 0x7c4c2e);
	s.box(I, {3.0f, 3.25f, -.08f}, {2.6f, 2.0f, .16f}, 0xcfa06b);
	s.mat = 0;
	s.box(I, {3.0f, 4.10f, 1.85f}, {2.8f, .2f, 3.7f}, 0xebd9be);

	// 4. Lush backyard hedges & side oak trees (placed well clear of character headlines!)
	s.mat = 5;
	for (int i = -5; i <= 3; i++) {
		s.box(I, {i * .55f, 2.75f, 1.25f}, {.60f, .52f, 1.55f}, (i & 1) ? 0x4f993b : 0x62ac48);
	}
	// Tall leafy oak tree far-left (-2.55, 3.8)
	s.box(I, {-2.55f, 3.8f, 1.8f}, {.38f, .38f, 3.6f}, 0x6e4328);
	for (int k = 0; k < 7; k++) {
		s.box(I, {-2.55f + (k % 3 - 1) * .56f, 3.8f + (k / 3) * .38f, 3.35f + (k % 2) * .45f}, {1.08f, 1.05f, 1.05f}, k % 2 ? 0x5ca342 : 0x73b950);
	}
	// Flower beds & charcoal grill in sunny corner (-1.85, 1.85)
	s.box(I, {-1.85f, 1.92f, .45f}, {.56f, .46f, .90f}, 0x2f353d);
	s.box(I, {-1.85f, 1.92f, .94f}, {.60f, .50f, .12f}, 0xe03a32);
	s.box(I, {1.45f, 2.02f, .30f}, {.55f, .42f, .60f}, 0x55a140);
	s.mat = 0;
	s.box(I, {1.35f, 1.88f, .62f}, {.10f, .10f, .10f}, 0xffd21a);
	s.box(I, {1.58f, 1.92f, .62f}, {.10f, .10f, .10f}, 0xff5468);

	s.mat = prevMat;
}

// ==============================================================================
// EPISODE #6 SET: Sunny Tropical Beach & Reflective Ocean (useWater = true)
// ==============================================================================
inline void beach_set(Props& s) {
	M I;
	int prevMat = s.mat;
	s.useWater = true;
	s.waterLevel = -0.02f;

	// 1. Warm golden sand beach peninsula (y: -2.2..+1.75) + wet shoreline strip -> wide open turquoise ocean behind (+Y > 1.95)!
	s.mat = 1;
	s.box(I, {0.f, -.22f, -.08f}, {9.4f, 3.95f, .16f}, 0xf2d18a);
	s.box(I, {0.f, 1.85f, -.095f}, {9.4f, .22f, .16f}, 0xd6b06b);
	// Wooden boardwalk deck runner on front-left & center
	for (int i = -4; i <= 4; i++) {
		s.box(I, {i * .80f, -.18f, -.004f}, {.78f, 1.25f, .024f}, (i & 1) ? 0xc88d52 : 0xbd8148);
	}
	// Low wooden beach snack stand / table on center-left (top z = 0.78)
	s.box(I, {0.f, 0.f, .74f}, {1.65f, .74f, .08f}, 0xd29758);
	s.box(I, {-.64f, 0.f, .36f}, {.14f, .58f, .72f}, 0xa46d3a);
	s.box(I, {.64f, 0.f, .36f}, {.14f, .58f, .72f}, 0xa46d3a);

	// 2. Pastel pink-and-white striped Ice Cream Cart on right (x = +1.72, y = .45) + sun umbrella
	s.mat = 0;
	s.box(I, {1.72f, .45f, .44f}, {.90f, .64f, .88f}, 0xff85a1);
	s.box(I, {1.72f, .12f, .44f}, {.24f, .02f, .86f}, 0xffffff);
	s.box(I, {1.72f, .45f, .90f}, {.96f, .70f, .06f}, 0xfff8f0);
	s.mat = 6;
	s.box(I, {1.72f, .45f, 1.75f}, {.045f, .045f, 1.68f}, 0xdce4ec);
	s.mat = 0;
	s.box(I, {1.72f, .45f, 2.55f}, {1.50f, 1.50f, .10f}, 0xff4252);
	s.box(I, {1.72f, .45f, 2.55f}, {.42f, 1.52f, .11f}, 0xffffff);

	// 3. Bright turquoise surfboard planted on left + 2 leaning tropical palm trees (framing wide ocean)
	s.box(I, {-1.68f, .78f, .82f}, {.38f, .08f, 1.64f}, 0x24d4e8);
	s.box(I, {-1.68f, .73f, .82f}, {.10f, .09f, 1.58f}, 0xffd21a);
	for (float px : {-2.65f, 2.85f}) {
		s.mat = 1;
		for (int seg = 0; seg < 6; seg++) {
			float lean = (px < 0 ? 1.f : -1.f) * seg * .07f;
			s.box(I, {px + lean, 1.40f, .30f + seg * .48f}, {.28f, .28f, .52f}, 0x8a5430);
		}
		float topX = px + (px < 0 ? .35f : -.35f);
		s.mat = 5;
		for (int k = 0; k < 4; k++) {
			float a = k * 1.5708f + .4f;
			s.box(at(topX + cosf(a) * .62f, 1.40f + sinf(a) * .62f, 2.95f) * rz(a) * ry(.28f), {}, {1.15f, .44f, .12f}, 0x4ca63c);
		}
	}
	s.mat = prevMat;
}

// ==============================================================================
// EPISODE #7 SET: Neon Midnight Movie Theater (tiered crimson velvet rows)
// ==============================================================================
inline void cinema_set(Props& s) {
	M I;
	int prevMat = s.mat;
	s.useWater = false;

	// 1. Deep plum-navy theater carpet & stepped back-row platform (y = +0.70..+2.50, floor z = 0.36)
	s.mat = 0;
	s.box(I, {0.f, -.50f, -.08f}, {9.0f, 3.0f, .16f}, 0x261e38);
	s.box(I, {0.f, 1.75f, .18f}, {9.0f, 2.2f, .36f}, 0x2c2242);
	// Glowing warm gold step light strip along front edge of platform (y = 0.65, z = 0.36)
	s.box(I, {0.f, .65f, .355f}, {7.5f, .04f, .032f}, 0xffd046, 2);

	// 2. Dark navy theater walls & non-shadow-casting dark ceiling (flag = 4)
	s.box(I, {0.f, 2.65f, 1.85f}, {9.0f, .24f, 3.8f}, 0x1c233a);
	s.box(I, {-3.4f, .5f, 1.85f}, {.24f, 6.0f, 3.8f}, 0x181f34);
	s.box(I, {3.4f, .5f, 1.85f}, {.24f, 6.0f, 3.8f}, 0x181f34);
	s.box(I, {0.f, .2f, 3.65f}, {9.0f, 6.4f, .20f}, 0x151b2e, 4);

	// Neon cyan & magenta wall light columns + warm movie-projector screen glow from front (-Y)!
	for (float sx : {-1.85f, -0.95f, 0.95f, 1.85f}) {
		int nCol = fabsf(sx) > 1.4f ? 0x2ae8ff : 0xff44a6;
		s.box(I, {sx, 2.50f, 1.85f}, {.08f, .06f, 2.20f}, nCol, 2);
	}
	// Decorative glowing neon movie poster frame on back-left wall
	s.box(I, {-2.35f, 2.50f, 1.95f}, {.72f, .04f, .96f}, 0xffd046, 2);
	s.box(I, {-2.35f, 2.48f, 1.95f}, {.60f, .04f, .84f}, 0x1f365c);

	// 3. Front-Row Plush Crimson Velvet Cinema Seats (Row 1: seats centered around y = -0.15, facing -Y!)
	for (float sx : {-1.35f, -.48f, .48f, 1.35f}) {
		// Seat cushion (top z = 0.42) & plush crimson backrest (at y = +0.16, z = 0.42..0.96)
		s.box(I, {sx, -.12f, .21f}, {.68f, .56f, .42f}, 0x9e1f30);
		s.box(I, {sx, .16f, .64f}, {.68f, .16f, .54f}, 0x751422);
	}
	// Shared Row 1 armrests
	for (float ax : {-1.74f, -.87f, 0.f, .87f, 1.74f}) {
		s.box(I, {ax, -.08f, .36f}, {.10f, .54f, .50f}, 0x181c26);
	}

	// 4. Elevated Back-Row Crimson Cinema Seats (Row 2: platform floor z = 0.36, seats at y = 1.45)
	for (float sx : {-.95f, 0.f, .95f}) {
		s.box(I, {sx, 1.42f, .56f}, {.72f, .56f, .40f}, 0x9e1f30);
		s.box(I, {sx, 1.72f, .98f}, {.72f, .16f, .56f}, 0x751422);
	}
	for (float ax : {-1.36f, -.46f, .46f, 1.36f}) {
		s.box(I, {ax, 1.45f, .70f}, {.10f, .54f, .46f}, 0x181c26);
	}
	s.mat = prevMat;
}

// ==============================================================================
// EPISODE #8 SET: Starlit Campfire Pine Clearing (stump table top z = 0.76)
// ==============================================================================
inline void camp_set(Props& s) {
	M I;
	int prevMat = s.mat;
	s.useWater = false;
	s.amberAmt = .22f;

	// 1. Pine-forest mossy grass ground & packed camp dirt clearing
	s.mat = 5;
	s.box(I, {0.f, 1.2f, -.12f}, {14.f, 14.f, .24f}, 0x26442a);
	s.mat = 1;
	s.box(I, {0.f, .35f, -.005f}, {4.4f, 3.2f, .02f}, 0x4b3b2c);

	// 2. Midnight indigo sky backdrop & glowing stars + crescent moon (y = 4.4)
	s.mat = 0;
	s.box(I, {0.f, 4.4f, 2.8f}, {12.f, .24f, 6.5f}, 0x111936);
	s.box(I, {0.f, 1.2f, 5.8f}, {12.f, 7.0f, .20f}, 0x0f1630, 4);
	// Crisp glowing star voxels & crescent moon high upper right
	float stars[10][2] = {{-2.1f, 3.9f}, {-1.4f, 4.4f}, {-.7f, 4.1f}, {-.2f, 4.7f}, {.5f, 4.3f}, {1.9f, 4.6f}, {-1.9f, 3.1f}, {.9f, 3.5f}, {-.9f, 3.4f}, {2.2f, 3.3f}};
	for (int i = 0; i < 10; i++) {
		s.box(I, {stars[i][0], 4.24f, stars[i][1]}, {.09f, .04f, .09f}, (i & 1) ? 0xffffff : 0xffe994, 2);
	}
	s.box(I, {1.35f, 4.22f, 4.10f}, {.38f, .06f, .38f}, 0xffe994, 2);
	s.box(I, {1.47f, 4.18f, 4.18f}, {.28f, .06f, .28f}, 0x111936);

	// 3. Central tree-stump snack table (top z = 0.76)
	s.mat = 1;
	s.box(I, {0.f, .02f, .36f}, {1.20f, .76f, .72f}, 0x6b4328);
	s.box(I, {0.f, .02f, .73f}, {1.36f, .86f, .06f}, 0xc79258);

	// 4. Crackling glowing campfire on front-left of clearing (x = -0.98, y = +0.05)
	for (int k = 0; k < 6; k++) {
		float a = k * tau / 6.f;
		s.box(I, {-.98f + .24f * cosf(a), .05f + .24f * sinf(a), .07f}, {.13f, .13f, .13f}, 0x666d78);
	}
	s.box(I, {-.98f, .05f, .06f}, {.34f, .08f, .08f}, 0x5c341d);
	s.box(I, {-.98f, .05f, .06f}, {.08f, .34f, .08f}, 0x5c341d);
	float fl = .06f * sinf(s.t * 14.f);
	s.mat = 0;
	s.box(I, {-.98f, .05f, .20f + fl * .5f}, {.18f, .18f, .22f}, 0xff6b1a, 2);
	s.box(I, {-.98f, .05f, .31f + fl}, {.12f, .12f, .16f}, 0xffbf2e, 2);
	s.box(I, {-.98f, .05f, .40f - fl}, {.07f, .07f, .10f}, 0xfff08a, 2);

	// 5. Cozy orange A-frame camping tent on back-right & pine trees
	s.box(at(1.85f, 1.85f, .52f) * rz(-.35f), {}, {1.35f, 1.25f, 1.04f}, 0xeb6b26);
	s.box(at(1.62f, 1.32f, .42f) * rz(-.35f), {}, {.54f, .18f, .82f}, 0x221b18);
	for (float px : {-2.4f, -1.65f, 2.55f}) {
		s.mat = 1;
		s.box(I, {px, 2.35f, .65f}, {.30f, .30f, 1.30f}, 0x5c361e);
		s.mat = 5;
		s.box(I, {px, 2.35f, 1.55f}, {1.25f, 1.25f, .85f}, 0x1e4d2b);
		s.box(I, {px, 2.35f, 2.20f}, {.92f, .92f, .70f}, 0x276135);
		s.box(I, {px, 2.35f, 2.72f}, {.56f, .56f, .55f}, 0x2f753f);
	}
	// Floating warm fireflies
	s.mat = 0;
	for (int i = 0; i < 8; i++) {
		s.box(I, {-1.4f + i * .42f, 1.1f + .3f * sinf(s.t * 1.4f + i), 1.4f + .35f * cosf(s.t * 1.9f + i)}, {.026f, .026f, .026f}, 0xffe878, 2);
	}
	s.mat = prevMat;
}

// ==============================================================================
// EPISODE #9 SET: Pastel French Pastry Bakery (counter top z = 0.78)
// ==============================================================================
inline void bakery_set(Props& s) {
	M I;
	int prevMat = s.mat;
	s.useWater = false;
	s.amberAmt = .08f;

	// 1. Checkered mint & cream tile floor
	s.mat = 4;
	for (int ix = -4; ix <= 4; ix++) {
		for (int iy = -2; iy <= 3; iy++) {
			int col = ((ix + iy) & 1) ? 0xcceee0 : 0xfff6e6;
			s.box(I, {ix * .90f, iy * .90f, -.04f}, {.89f, .89f, .08f}, col);
		}
	}

	// 2. Warm buttercream back wall & pastel pink/white striped indoor awning trim
	s.mat = 0;
	s.box(I, {0.f, 2.45f, 1.85f}, {9.0f, .24f, 3.8f}, 0xfff0d4);
	s.box(I, {-3.4f, .5f, 1.85f}, {.24f, 6.0f, 3.8f}, 0xffe7c2);
	s.box(I, {3.4f, .5f, 1.85f}, {.24f, 6.0f, 3.8f}, 0xffe7c2);
	s.box(I, {0.f, .2f, 3.65f}, {9.0f, 6.4f, .20f}, 0xfff6e6, 4);
	for (int i = -6; i <= 6; i++) {
		s.box(I, {i * .48f, 2.28f, 2.55f}, {.47f, .32f, .26f}, (i & 1) ? 0xff7aa8 : 0xffffff);
	}

	// 3. Glowing brick pastry oven on back-right (x = 1.85, y = 1.85) & wooden shelf on back-left
	s.mat = 1;
	s.box(I, {1.85f, 1.95f, .95f}, {1.25f, .90f, 1.90f}, 0xc86446);
	s.mat = 0;
	s.box(I, {1.85f, 1.48f, .92f}, {.72f, .06f, .52f}, 0x262124);
	s.box(I, {1.85f, 1.49f, .82f}, {.56f, .06f, .28f}, 0xff922e, 2); // oven hearth glow
	s.mat = 1;
	s.box(I, {-1.65f, 2.15f, 1.45f}, {1.45f, .35f, .08f}, 0xd29758);
	s.box(I, {-1.65f, 2.15f, 2.00f}, {1.45f, .35f, .08f}, 0xd29758);
	s.mat = 0;
	s.box(I, {-1.95f, 2.12f, 1.60f}, {.34f, .26f, .22f}, 0xff96ba);
	s.box(I, {-1.35f, 2.12f, 1.60f}, {.34f, .26f, .22f}, 0x99e6cf);
	s.box(I, {-1.65f, 2.12f, 2.15f}, {.42f, .26f, .22f}, 0xffd275);

	// 4. Central wooden bakery counter (top z = 0.78)
	s.mat = 1;
	s.box(I, {0.f, .02f, .37f}, {2.10f, .84f, .74f}, 0xffe0b2);
	s.box(I, {0.f, .02f, .75f}, {2.22f, .92f, .06f}, 0xd29758);
	s.mat = prevMat;
}

// ==============================================================================
// EPISODE #10 SET: Cozy Snowy Ski-Lodge Porch + Glossy Ice Patch (table top z = 0.78)
// ==============================================================================
inline void snow_set(Props& s) {
	M I;
	int prevMat = s.mat;
	s.useWater = false;
	s.amberAmt = .05f;

	// 1. Crisp white snow terrain + cedar ski-lodge porch deck + frozen ice patch
	s.mat = 0;
	s.box(I, {0.f, 2.0f, -.14f}, {14.f, 14.f, .24f}, 0xf2f7fc);
	s.mat = 1;
	for (int i = -4; i <= 4; i++) {
		s.box(I, {i * .80f, .15f, -.03f}, {.78f, 3.8f, .06f}, (i & 1) ? 0x9e6739 : 0x915e33);
	}
	// Glossy pale-cyan ice patch on left-center deck where Jax slips!
	s.mat = 6;
	s.box(I, {-.42f, .68f, .012f}, {1.20f, .88f, .024f}, 0x9be5ff);

	// 2. Wooden porch snack table (top z = 0.78)
	s.mat = 1;
	s.box(I, {0.f, .02f, .74f}, {1.68f, .76f, .08f}, 0xb57b45);
	s.box(I, {-.66f, .02f, .36f}, {.14f, .58f, .72f}, 0x855329);
	s.box(I, {.66f, .02f, .36f}, {.14f, .58f, .72f}, 0x855329);

	// 3. Log cabin wall behind with glowing golden cabin windows, snow eaves & festive string lights
	s.box(I, {0.f, 2.35f, 1.50f}, {7.5f, .24f, 3.0f}, 0x7a4b2a);
	s.mat = 0;
	for (float wx : {-1.65f, 1.65f}) {
		s.box(I, {wx, 2.20f, 1.65f}, {.95f, .06f, .85f}, 0xffd266, 2);
		s.box(I, {wx, 2.16f, 1.65f}, {.98f, .04f, .07f}, 0x4f2e17);
		s.box(I, {wx, 2.16f, 1.65f}, {.07f, .04f, .88f}, 0x4f2e17);
	}
	// Warm cabin door right-center
	s.box(I, {.35f, 2.22f, 1.05f}, {.95f, .06f, 2.10f}, 0x5c341d);
	// Roof snow trim + glowing colored string lights
	s.box(I, {0.f, 2.18f, 2.95f}, {7.8f, .42f, .28f}, 0xf2f7fc);
	int bulbCols[4] = {0xff4a4a, 0x3ee87b, 0xffd633, 0x3dd5ff};
	for (int i = -6; i <= 6; i++) {
		s.box(I, {i * .48f, 2.12f, 2.75f - .06f * fabsf(float(i % 2))}, {.075f, .075f, .085f}, bulbCols[(i + 12) % 4], 2);
	}
	// Snow-capped pine trees
	for (float px : {-2.65f, 2.75f}) {
		s.mat = 1;
		s.box(I, {px, 1.80f, .55f}, {.28f, .28f, 1.10f}, 0x693e22);
		s.mat = 5;
		s.box(I, {px, 1.80f, 1.45f}, {1.20f, 1.20f, .85f}, 0x245e3b);
		s.mat = 0;
		s.box(I, {px, 1.80f, 1.88f}, {1.05f, 1.05f, .18f}, 0xf2f7fc);
		s.mat = 5;
		s.box(I, {px, 1.80f, 2.25f}, {.76f, .76f, .65f}, 0x2b6e46);
		s.mat = 0;
		s.box(I, {px, 1.80f, 2.58f}, {.62f, .62f, .16f}, 0xf2f7fc);
	}
	// Gently falling snow particles
	for (int i = 0; i < 24; i++) {
		float fx = -2.2f + (i % 8) * .62f + .16f * sinf(s.t * 1.4f + i);
		float fy = -.5f + (i / 8) * 1.1f;
		float fz = 3.2f - fmodf(s.t * .55f + i * .37f, 3.1f);
		s.box(I, {fx, fy, fz}, {.04f, .04f, .04f}, 0xffffff, 1);
	}
	s.mat = prevMat;
}

// ==============================================================================
// EPISODE #11 SET: Warm Hinoki Sushi Bar & Crimson Lanterns (counter top z = 0.78)
// ==============================================================================
inline void sushi_set(Props& s) {
	M I;
	int prevMat = s.mat;
	s.useWater = false;
	s.amberAmt = .10f;

	s.mat = 1;
	for (int i = -4; i <= 4; i++) {
		s.box(I, {i * .80f, .2f, -.04f}, {.78f, 5.2f, .08f}, (i & 1) ? 0xc8955c : 0xbd8a52);
	}
	// Cream shoji lattice back wall
	s.mat = 0;
	s.box(I, {0.f, 2.40f, 1.85f}, {9.0f, .22f, 3.8f}, 0xfff3dd);
	s.box(I, {-3.4f, .5f, 1.85f}, {.24f, 6.0f, 3.8f}, 0xf2dfc0);
	s.box(I, {3.4f, .5f, 1.85f}, {.24f, 6.0f, 3.8f}, 0xf2dfc0);
	s.box(I, {0.f, .2f, 3.65f}, {9.0f, 6.4f, .20f}, 0xebd4b0, 4);
	for (int gx = -4; gx <= 4; gx++) {
		s.box(I, {gx * .75f, 2.27f, 1.85f}, {.05f, .04f, 3.4f}, 0x6e4226);
	}
	for (int gz = 1; gz <= 3; gz++) {
		s.box(I, {0.f, 2.27f, gz * .85f}, {7.5f, .04f, .05f}, 0x6e4226);
	}
	// 4 glowing red Japanese lanterns overhead + green bamboo left/right
	for (float lx : {-1.45f, -.50f, .50f, 1.45f}) {
		s.box(I, {lx, 2.05f, 2.55f}, {.28f, .28f, .36f}, 0xff3d3d, 2);
		s.box(I, {lx, 2.05f, 2.75f}, {.18f, .18f, .05f}, 0xffd24c);
		s.box(I, {lx, 2.05f, 2.35f}, {.18f, .18f, .05f}, 0xffd24c);
	}
	s.mat = 5;
	for (float bx : {-2.05f, 2.05f}) {
		s.box(I, {bx, 1.85f, 1.15f}, {.14f, .14f, 2.30f}, 0x4ca63c);
		s.box(I, {bx + (bx < 0 ? .18f : -.18f), 1.85f, .95f}, {.11f, .11f, 1.90f}, 0x62bd4f);
	}
	// Central hinoki sushi bar counter (top z = 0.78) + slate train track strip
	s.mat = 1;
	s.box(I, {0.f, .02f, .37f}, {2.20f, .86f, .74f}, 0xd6a063);
	s.box(I, {0.f, .02f, .75f}, {2.32f, .94f, .06f}, 0xe6b57c);
	s.mat = 0;
	s.box(I, {0.f, .02f, .785f}, {1.92f, .36f, .016f}, 0x2a2f38);
	s.mat = prevMat;
}

// ==============================================================================
// EPISODE #12 SET: Neon Midnight Arcade Lounge (prize counter top z = 0.78)
// ==============================================================================
inline void arcade_set(Props& s) {
	M I;
	int prevMat = s.mat;
	s.useWater = false;
	s.amberAmt = .0f;

	s.mat = 0;
	s.box(I, {0.f, .4f, -.08f}, {9.0f, 5.5f, .16f}, 0x1b1633);
	s.box(I, {0.f, 2.55f, 1.85f}, {9.0f, .24f, 3.8f}, 0x151129);
	s.box(I, {-3.4f, .5f, 1.85f}, {.24f, 6.0f, 3.8f}, 0x141026);
	s.box(I, {3.4f, .5f, 1.85f}, {.24f, 6.0f, 3.8f}, 0x141026);
	s.box(I, {0.f, .2f, 3.65f}, {9.0f, 6.4f, .20f}, 0x110e21, 4);
	// Neon wall strips & glowing retro arcade cabinets flanking left/right
	for (float sx : {-1.90f, -.95f, .95f, 1.90f}) {
		int nc = fabsf(sx) > 1.4f ? 0x2ae8ff : 0xff38b8;
		s.box(I, {sx, 2.40f, 1.85f}, {.08f, .06f, 2.30f}, nc, 2);
	}
	for (float cx : {-2.05f, 2.05f}) {
		s.box(I, {cx, 1.85f, .95f}, {.78f, .68f, 1.90f}, 0x262147);
		s.box(I, {cx, 1.48f, 1.25f}, {.56f, .06f, .44f}, cx < 0 ? 0x3bff6f : 0xffd21a, 2);
	}
	// Sleek black & neon-cyan arcade prize counter (top z = 0.78)
	s.box(I, {0.f, .02f, .37f}, {2.10f, .84f, .74f}, 0x21243b);
	s.box(I, {0.f, -.41f, .66f}, {2.12f, .04f, .06f}, 0x2ae8ff, 2);
	s.box(I, {0.f, .02f, .75f}, {2.20f, .92f, .06f}, 0x2b304d);
	s.mat = prevMat;
}

// ==============================================================================
// EPISODE #13 SET: Cozy Brick-Oven Italian Pizzeria (counter top z = 0.78)
// ==============================================================================
inline void pizzeria_set(Props& s) {
	M I;
	int prevMat = s.mat;
	s.useWater = false;
	s.amberAmt = .12f;

	s.mat = 4;
	for (int ix = -4; ix <= 4; ix++) {
		for (int iy = -2; iy <= 3; iy++) {
			s.box(I, {ix * .90f, iy * .90f, -.04f}, {.89f, .89f, .08f}, ((ix + iy) & 1) ? 0xc46b48 : 0xb35d3c);
		}
	}
	s.mat = 0;
	s.box(I, {0.f, 2.45f, 1.85f}, {9.0f, .24f, 3.8f}, 0xfff0d4);
	s.box(I, {-3.4f, .5f, 1.85f}, {.24f, 6.0f, 3.8f}, 0xf7e3c1);
	s.box(I, {3.4f, .5f, 1.85f}, {.24f, 6.0f, 3.8f}, 0xf7e3c1);
	s.box(I, {0.f, .2f, 3.65f}, {9.0f, 6.4f, .20f}, 0xfff4e0, 4);
	// Italian flag bunting overhead (green, white, red)
	int bCols[3] = {0x35b84b, 0xffffff, 0xe02828};
	for (int i = -6; i <= 6; i++) {
		s.box(I, {i * .46f, 2.25f, 2.55f}, {.42f, .18f, .24f}, bCols[(i + 12) % 3]);
	}
	// Glowing brick pizza oven back-right
	s.mat = 1;
	s.box(I, {1.85f, 1.95f, .95f}, {1.25f, .90f, 1.90f}, 0xb54b32);
	s.mat = 0;
	s.box(I, {1.85f, 1.48f, .88f}, {.68f, .06f, .46f}, 0x221b18);
	s.box(I, {1.85f, 1.49f, .80f}, {.52f, .06f, .26f}, 0xff7e26, 2);
	// Red/white checkered trim wooden prep counter (top z = 0.78)
	s.mat = 1;
	s.box(I, {0.f, .02f, .37f}, {2.10f, .84f, .74f}, 0xc88d52);
	s.box(I, {0.f, .02f, .75f}, {2.22f, .92f, .06f}, 0xe0a86c);
	s.mat = 0;
	for (int i = -4; i <= 4; i++) {
		s.box(I, {i * .24f, -.44f, .72f}, {.23f, .02f, .10f}, (i & 1) ? 0xffffff : 0xd92626);
	}
	s.mat = prevMat;
}

// ==============================================================================
// EPISODE #14 SET: Sunny Red-Barn Farm Meadow (picnic table top z = 0.78)
// ==============================================================================
inline void farm_set(Props& s) {
	M I;
	int prevMat = s.mat;
	s.useWater = false;
	s.amberAmt = .06f;

	s.mat = 5;
	s.box(I, {0.f, 2.0f, -.14f}, {14.f, 14.f, .24f}, 0x5da83e);
	s.mat = 1;
	s.box(I, {0.f, .2f, -.005f}, {4.2f, 2.8f, .02f}, 0xc99c62);
	// Classic red barn wall + white X-trim doors + loft window
	s.mat = 0;
	s.box(I, {0.f, 2.45f, 1.60f}, {7.6f, .24f, 3.2f}, 0xc92c2c);
	s.box(I, {0.f, 2.30f, .95f}, {1.65f, .06f, 1.85f}, 0xa82020);
	s.box(I, {0.f, 2.26f, .95f}, {1.75f, .06f, .10f}, 0xffffff);
	s.box(I, {-.78f, 2.26f, .95f}, {.10f, .06f, 1.90f}, 0xffffff);
	s.box(I, {.78f, 2.26f, .95f}, {.10f, .06f, 1.90f}, 0xffffff);
	s.box(I, {0.f, 2.26f, 2.35f}, {.65f, .06f, .55f}, 0x261f24);
	// Golden hay bales framing left/right + white fence
	s.mat = 1;
	s.box(I, {-2.15f, 1.55f, .34f}, {.82f, .62f, .68f}, 0xe8be52);
	s.box(I, {2.15f, 1.55f, .34f}, {.82f, .62f, .68f}, 0xe8be52);
	// Wooden farm snack table (top z = 0.78)
	s.box(I, {0.f, .02f, .74f}, {1.74f, .78f, .08f}, 0xd29758);
	s.box(I, {-.66f, .02f, .36f}, {.14f, .58f, .72f}, 0xa46d3a);
	s.box(I, {.66f, .02f, .36f}, {.14f, .58f, .72f}, 0xa46d3a);
	s.mat = prevMat;
}

// ==============================================================================
// EPISODE #15 SET: Sunset Fiesta City Rooftop (counter top z = 0.78)
// ==============================================================================
inline void rooftop_set(Props& s) {
	M I;
	int prevMat = s.mat;
	s.useWater = false;
	s.amberAmt = .16f;

	s.mat = 0;
	s.box(I, {0.f, .2f, -.08f}, {9.0f, 4.4f, .16f}, 0x6f7682);
	s.box(I, {0.f, 1.65f, .42f}, {9.0f, .22f, .84f}, 0x5c636e); // parapet wall
	// Sunset gradient backdrop + dark city skyline silhouettes + glowing windows!
	s.box(I, {0.f, 4.3f, 1.2f}, {12.f, .20f, 2.2f}, 0xf27948);
	s.box(I, {0.f, 4.3f, 2.8f}, {12.f, .20f, 1.6f}, 0x8c3c7a);
	s.box(I, {0.f, 4.3f, 4.3f}, {12.f, .20f, 2.0f}, 0x22204a);
	s.box(I, {0.f, 1.2f, 5.4f}, {12.f, 7.0f, .20f}, 0x1a183b, 4);
	float bld[4][3] = {{-2.1f, 3.6f, 2.8f}, {-.7f, 3.6f, 3.2f}, {.8f, 3.6f, 2.6f}, {2.2f, 3.6f, 3.1f}};
	for (int b = 0; b < 4; b++) {
		s.box(I, {bld[b][0], bld[b][1], bld[b][2] * .5f}, {.95f, .25f, bld[b][2]}, 0x1c1e36);
		s.box(I, {bld[b][0] - .18f, bld[b][1] - .14f, bld[b][2] - .45f}, {.12f, .04f, .14f}, 0xffd25a, 2);
		s.box(I, {bld[b][0] + .18f, bld[b][1] - .14f, bld[b][2] - .75f}, {.12f, .04f, .14f}, 0x3ef0ff, 2);
	}
	// Festive warm patio string lights overhead
	int fCols[4] = {0xff4a6a, 0xffd433, 0x3be881, 0x38d9ff};
	for (int i = -6; i <= 6; i++) {
		s.box(I, {i * .48f, 1.55f, 2.65f - .08f * fabsf(float(i % 2))}, {.075f, .075f, .085f}, fCols[(i + 12) % 4], 2);
	}
	// Wooden rooftop bar counter (top z = 0.78)
	s.mat = 1;
	s.box(I, {0.f, .02f, .37f}, {1.95f, .82f, .74f}, 0xb57b45);
	s.box(I, {0.f, .02f, .75f}, {2.08f, .90f, .06f}, 0xd49a5e);
	s.mat = prevMat;
}

// ==============================================================================
// EP009 SET: Sunlit Village Cobble Street & Wooden River Bridge (useWater = true)
// ==============================================================================
inline void village_bridge_set(Props& s) {
	M I;
	int prevMat = s.mat;
	s.useWater = true;
	s.waterLevel = -.02f;
	s.amberAmt = .14f;

	// Left & right cobblestone embankments well above waterLevel (-0.02 -> floor top z = 0.06)
	s.mat = 0;
	s.box(I, {-2.8f, .0f, -.04f}, {4.2f, 4.4f, .20f}, 0xa7adba);
	s.box(I, {3.0f, .0f, -.04f}, {4.0f, 4.4f, .20f}, 0xa7adba);
	// Riverbed depth tint beneath bridge span
	s.box(I, {.15f, .0f, -.45f}, {1.9f, 5.0f, .20f}, 0x206875);
	// Lush green grassy park verges along far side of street
	s.box(I, {-2.8f, 1.55f, .03f}, {4.2f, 1.3f, .10f}, 0x62b84a);
	s.box(I, {3.0f, 1.55f, .03f}, {4.0f, 1.3f, .10f}, 0x62b84a);

	// Arched wooden bridge spanning x = -0.80 .. +1.10 (planks top z = 0.22..0.28)
	s.mat = 1;
	for (int p = 0; p < 10; p++) {
		float px = -.72f + p * .19f;
		float arch = .12f * sinf(float(p) / 9.f * pi);
		s.box(I, {px, .0f, .12f + arch}, {.175f, 1.45f, .12f}, (p % 2 == 0) ? 0xb57942 : 0xa16a37);
	}
	// Low wooden bridge handrails along front/back (open enough never to block faces)
	for (int sx : {-1, 0, 1}) {
		s.box(I, {.15f + sx * .78f, .68f, .38f}, {.09f, .09f, .44f}, 0x7d4c25);
		s.box(I, {.15f + sx * .78f, -.68f, .38f}, {.09f, .09f, .44f}, 0x7d4c25);
	}
	s.box(I, {.15f, .68f, .58f}, {1.75f, .07f, .07f}, 0x915b2e);
	// Warm European timber village houses behind the street
	s.mat = 0;
	s.box(I, {-2.45f, 2.25f, .95f}, {1.45f, .95f, 1.80f}, 0xf7e8ce);
	s.box(I, {-2.45f, 2.25f, 2.02f}, {1.62f, 1.12f, .36f}, 0xd64e36);
	s.box(I, {-2.45f, 1.76f, 1.15f}, {.42f, .05f, .42f}, 0xffde70, 2);
	s.box(I, {2.75f, 2.25f, 1.05f}, {1.50f, .95f, 2.00f}, 0xf2dfc2);
	s.box(I, {2.75f, 2.25f, 2.20f}, {1.68f, 1.10f, .34f}, 0x45739e);
	// Outdoor Butcher / Grill Market Stall on Left (-2.15, .45, top z = .78)
	s.mat = 1;
	s.box(I, {-2.15f, .55f, .39f}, {1.25f, .70f, .78f}, 0x9e6334);
	s.box(I, {-2.15f, .55f, .80f}, {1.34f, .78f, .06f}, 0xd69a5c);
	s.box(I, {-2.68f, .85f, 1.25f}, {.08f, .08f, 1.85f}, 0x7a4822);
	s.box(I, {-1.62f, .85f, 1.25f}, {.08f, .08f, 1.85f}, 0x7a4822);
	s.mat = 0;
	for (int k = -2; k <= 2; k++) {
		s.box(I, {-2.15f + k * .26f, .52f, 2.08f}, {.26f, .95f, .14f}, (k % 2 == 0) ? 0xe6352b : 0xfff8f0);
	}
	s.mat = prevMat;
}

// ==============================================================================
// EP010 SET: Sunny Food Festival Burger Duel Arena (twin stations + height ruler)
// ==============================================================================
inline void festival_arena_set(Props& s) {
	M I;
	int prevMat = s.mat;
	s.useWater = false;
	s.amberAmt = .14f;

	s.mat = 0;
	// Warm checkered festival plaza floor
	s.box(I, {0.f, .2f, -.08f}, {9.0f, 6.0f, .16f}, 0xe6d3b3);
	for (int i = -4; i <= 4; i++) {
		s.box(I, {i * .8f, 1.6f, .01f}, {.42f, 2.2f, .02f}, 0xd4be9a);
	}
	// Red-and-gold tournament backdrop banner & carnival tent tops
	s.box(I, {0.f, 2.4f, 1.6f}, {6.8f, .18f, 3.2f}, 0xf2e4cc);
	s.box(I, {0.f, 2.28f, 2.95f}, {6.4f, .14f, .45f}, 0xd92b2b);
	for (int k = -4; k <= 4; k++) {
		s.box(I, {k * .65f, 2.1f, 3.35f}, {.62f, .45f, .38f}, (k % 2 == 0) ? 0xe6352b : 0xfff6e5);
	}
	// Center Height Meter Ruler Post (reads dramatic skyscraper burger height!)
	s.box(I, {0.f, .32f, 1.9f}, {.10f, .10f, 3.8f}, 0x262d38);
	for (int h = 1; h <= 7; h++) {
		s.box(I, {0.f, .25f, .45f * h}, {.22f, .04f, .04f}, (h >= 6) ? 0xff3b3b : 0xffd433, 2);
	}
	// Twin wooden dueling stations (Left x = -0.68, Right x = +0.68, top z = 0.78)
	s.mat = 1;
	for (float tx : {-.68f, .68f}) {
		s.box(I, {tx, .02f, .37f}, {.82f, .72f, .74f}, 0xa46d3a);
		s.box(I, {tx, .02f, .75f}, {.88f, .78f, .06f}, 0xd49a5e);
	}
	s.mat = prevMat;
}

// ==============================================================================
// EP011 SET: Dark High-Tech Laser Snack Vault Corridor (Role Reversal Heist)
// ==============================================================================
inline void vault_corridor_set(Props& s) {
	M I;
	int prevMat = s.mat;
	s.useWater = false;
	s.amberAmt = .03f;

	s.mat = 6;
	// Brushed dark slate/steel vault floor & side ribbed bulkheads
	s.box(I, {0.f, .2f, -.08f}, {8.0f, 7.0f, .16f}, 0x202733);
	s.box(I, {-2.2f, .4f, 1.6f}, {.35f, 6.2f, 3.4f}, 0x1a202b);
	s.box(I, {2.2f, .4f, 1.6f}, {.35f, 6.2f, 3.4f}, 0x1a202b);
	s.box(I, {0.f, .4f, 3.35f}, {4.8f, 6.2f, .25f}, 0x141922);
	// Floor cyan cyber accent guide strips
	s.box(I, {-1.25f, .2f, .012f}, {.06f, 5.0f, .024f}, 0x1be7ff, 2);
	s.box(I, {1.25f, .2f, .012f}, {.06f, 5.0f, .024f}, 0x1be7ff, 2);
	// Heavy Titanium Vault Door back wall + gold locking wheel
	s.box(I, {0.f, 2.35f, 1.55f}, {4.4f, .28f, 3.2f}, 0x2d3645);
	s.box(I, {0.f, 2.18f, 1.45f}, {1.65f, .18f, 1.75f}, 0x435063);
	s.box(I, {0.f, 2.06f, 1.45f}, {.42f, .10f, .42f}, 0xffc83b);
	// Central Cookie Trophy Pedestal (center x = 0, y = 0.85, top z = 0.86)
	s.box(I, {0.f, .85f, .42f}, {.56f, .56f, .84f}, 0x3b4657);
	s.box(I, {0.f, .85f, .84f}, {.62f, .62f, .05f}, 0x1be7ff, 2);
	s.mat = prevMat;
}

// ==============================================================================
// EP012 SET: Sunny Lakeside Park Bench & Jetty (useWater = true)
// ==============================================================================
inline void lakeside_park_set(Props& s) {
	M I;
	int prevMat = s.mat;
	s.useWater = true;
	s.waterLevel = -.02f;
	s.amberAmt = .14f;

	// Park grass shore (y < 0.70, top z = 0.08 well above waterLevel -0.02!)
	s.mat = 0;
	s.box(I, {0.f, -1.25f, -.04f}, {9.0f, 3.9f, .24f}, 0x5ab846);
	// Sandy shore trim & wooden lake jetty jutting into y >= 0.70
	s.box(I, {0.f, .62f, -.01f}, {9.0f, .28f, .16f}, 0xdcc48e);
	s.box(I, {0.f, 3.2f, -.48f}, {11.0f, 5.2f, .20f}, 0x1b7a8c);
	s.mat = 1;
	// Wooden jetty planks running from y = .70 to y = 2.05 (top z = 0.14)
	for (int p = 0; p < 6; p++) {
		s.box(I, {0.f, .76f + p * .24f, .10f}, {1.15f, .21f, .08f}, (p % 2 == 0) ? 0xb37840 : 0x9e6733);
	}
	// Park Bench on left-back shore (x = -1.35, y = 0.22) + snack picnic table right-back (x = 1.15, y = 0.22)
	s.box(I, {-2.00f, .22f, .36f}, {.08f, .46f, .44f}, 0x453e38);
	s.box(I, {-.70f, .22f, .36f}, {.08f, .46f, .44f}, 0x453e38);
	s.box(I, {-1.35f, .22f, .44f}, {1.45f, .44f, .07f}, 0xc7894a);
	s.box(I, {-1.35f, .42f, .72f}, {1.45f, .07f, .32f}, 0xb5763a);
	// Picnic pepper table at x = 1.15, y = .22 (top z = 0.78), keeping foreground wide open!
	s.box(I, {1.15f, .22f, .37f}, {.78f, .62f, .74f}, 0xa46d3a);
	s.box(I, {1.15f, .22f, .75f}, {.84f, .68f, .06f}, 0xd49a5e);
	// Park Trees on Left/Right edges
	s.mat = 0;
	for (float sx : {-2.6f, 2.7f}) {
		s.box(I, {sx, .15f, .75f}, {.28f, .28f, 1.50f}, 0x734a26);
		s.box(I, {sx, .15f, 1.75f}, {1.15f, 1.15f, .95f}, 0x43a83d);
	}
	s.mat = prevMat;
}

// ==============================================================================
// EP013 SET: Golden Courtyard Wedding Garden & Obstacle Path
// ==============================================================================
inline void courtyard_path_set(Props& s) {
	M I;
	int prevMat = s.mat;
	s.useWater = false;
	s.amberAmt = .18f;

	s.mat = 0;
	s.box(I, {0.f, .3f, -.08f}, {10.0f, 6.2f, .16f}, 0x62b84a);
	// Cream courtyard stepping stone path running x = -3.2 .. +3.2 along y = 0
	for (int k = -6; k <= 6; k++) {
		s.box(I, {k * .52f, 0.f, .01f}, {.42f, 1.05f, .025f}, (k % 2 == 0) ? 0xf0e2c9 : 0xe3d1b3);
	}
	// Shallow sparkling courtyard puddle at x = 0.35, y = 0.0 (hazard!)
	s.box(I, {.35f, .0f, .018f}, {.62f, .52f, .014f}, 0x56c7eb);
	// Manicured boxwood hedges in background
	for (int i = -4; i <= 4; i++) {
		s.box(I, {i * .82f, 1.35f, .42f}, {.76f, .55f, .84f}, 0x3b8e36);
		s.box(I, {i * .82f, 1.15f, .55f}, {.12f, .12f, .12f}, (i % 2 == 0) ? 0xff7da6 : 0xfff5d6);
	}
	// White & Blush Floral Wedding Arch behind banquet table (x = 1.45 & 2.65, y = 0.75) so camera view is unobstructed!
	s.box(I, {1.45f, .75f, 1.15f}, {.16f, .16f, 2.30f}, 0xf7f5f0);
	s.box(I, {2.65f, .75f, 1.15f}, {.16f, .16f, 2.30f}, 0xf7f5f0);
	s.box(I, {2.05f, .75f, 2.32f}, {1.45f, .22f, .24f}, 0xff9ec2);
	s.mat = 1;
	s.box(I, {2.05f, .10f, .37f}, {.88f, .92f, .74f}, 0xf5ede1);
	s.box(I, {2.05f, .10f, .75f}, {.94f, .98f, .06f}, 0xffffff);
	s.mat = prevMat;
}

// ==============================================================================
// EP014 SET: Ocean Harbor Wooden Fishing Pier (useWater = true)
// ==============================================================================
inline void fishing_pier_set(Props& s) {
	M I;
	int prevMat = s.mat;
	s.useWater = true;
	s.waterLevel = -.02f;
	s.amberAmt = .14f;

	s.mat = 0;
	// Deep ocean floor tint everywhere
	s.box(I, {0.f, 1.2f, -.52f}, {12.0f, 8.0f, .20f}, 0x165a73);
	// Elevated weathered oak fishing pier (x = -2.2..+1.3, y = -0.9..+0.9, top z = 0.24!)
	s.mat = 1;
	for (int p = -7; p <= 4; p++) {
		s.box(I, {p * .30f, 0.f, .16f}, {.27f, 1.65f, .16f}, (p % 2 == 0) ? 0x9e6c41 : 0x875a34);
	}
	// Heavy dock pilings & red-white lifebuoy (short front pilings top z = 0.36 so characters are never blocked!)
	for (float px : {-1.8f, -.2f, 1.25f}) {
		s.box(I, {px, .82f, .42f}, {.16f, .16f, .95f}, 0x6b4525);
		s.box(I, {px, -.82f, .10f}, {.16f, .16f, .52f}, 0x6b4525);
	}
	s.mat = 0;
	s.box(I, {-1.25f, .78f, .62f}, {.28f, .08f, .28f}, 0xe6352b);
	s.box(I, {-1.25f, .78f, .62f}, {.12f, .09f, .12f}, 0xffffff);
	// Bait Tackle Cooler on pier (x = -0.95, y = 0.35, top z = 0.62)
	s.box(I, {-.95f, .35f, .43f}, {.48f, .34f, .38f}, 0x268cd9);
	s.box(I, {-.95f, .35f, .62f}, {.51f, .37f, .05f}, 0xf7f8fa);
	// Distant Lighthouse Silhouette on cliff right-back
	s.box(I, {2.85f, 3.6f, 1.15f}, {.46f, .46f, 2.4f}, 0xf2f2ec);
	s.box(I, {2.85f, 3.6f, 1.35f}, {.48f, .48f, .48f}, 0xd93026);
	s.box(I, {2.85f, 3.6f, 2.45f}, {.34f, .34f, .26f}, 0xffe066, 2);
	s.mat = prevMat;
}

// ==============================================================================
// EP015 SET: Golden Sunset Concrete Skatepark Quarter-Ramp
// ==============================================================================
inline void skatepark_set(Props& s) {
	M I;
	int prevMat = s.mat;
	s.useWater = false;
	s.amberAmt = .22f;

	s.mat = 0;
	// Smooth concrete skatepark floor
	s.box(I, {0.f, .2f, -.08f}, {11.0f, 6.0f, .16f}, 0x9aa2b0);
	// Teal street-paint launch lane stripe
	s.box(I, {-.8f, .0f, .008f}, {4.2f, .92f, .016f}, 0x28b5b5);
	// Voxel Skatepark Launch Wedge / Quarter Ramp spanning x = -0.15 .. +1.25 (z rising 0.0 -> 0.64)
	for (int i = 0; i < 14; i++) {
		float u = float(i) / 13.f;
		float rzH = .05f + .59f * u * u;
		s.box(I, {-.10f + i * .10f, .0f, rzH * .5f}, {.11f, 1.38f, rzH}, (i % 3 == 0) ? 0x7c8594 : 0x8b94a3);
	}
	// Yellow steel ramp coping rail at crest (x = 1.25, z = 0.66)
	s.box(I, {1.24f, .0f, .66f}, {.06f, 1.42f, .06f}, 0xffd433);
	// Sunset gradient horizon sky + neon pizzeria sign behind skatepark
	s.box(I, {0.f, 3.8f, 1.3f}, {13.f, .20f, 2.4f}, 0xf27d46);
	s.box(I, {0.f, 3.8f, 2.9f}, {13.f, .20f, 1.4f}, 0x944080);
	s.box(I, {-2.2f, 1.65f, 1.25f}, {1.65f, .35f, 2.50f}, 0x3b3545);
	s.box(I, {-2.2f, 1.46f, 2.10f}, {1.15f, .06f, .36f}, 0xff4252, 2); // glowing neon pizzeria marquee
	s.mat = prevMat;
}

// ==============================================================================
// EP016 SET: Sunlit Mediterranean Downhill Cobble Street & Bottom Café Plaza
// ==============================================================================
inline float downhillZ(float x) {
	if (x <= -2.4f) return .78f;
	if (x >= 1.50f) return 0.f;
	float u = (x + 2.4f) / 3.90f;
	return .78f * (1.f - u);
}

inline void downhill_street_set(Props& s) {
	M I;
	int prevMat = s.mat;
	s.useWater = false;
	s.amberAmt = .16f;

	s.mat = 0;
	// Base ground under plaza & uphill slabs
	s.box(I, {3.0f, .3f, -.10f}, {5.4f, 6.0f, .20f}, 0xb5bcc9);
	s.box(I, {-3.4f, .3f, .29f}, {2.2f, 6.0f, .98f}, 0xa7afbd);
	// Sloped cobblestone ramp spanning x = -2.4 .. +1.50 (20 smooth tiles!)
	for (int i = 0; i < 20; i++) {
		float cx = -2.30f + i * .195f;
		float cz = downhillZ(cx);
		s.box(I, {cx, .3f, cz * .5f - .05f}, {.21f, 5.2f, cz + .10f}, (i % 2 == 0) ? 0x9ea7b5 : 0xadb6c4);
	}
	// Yellow hazard speed bump / curb ramp right at bottom of hill (x = 1.52, z = 0.04)
	s.box(I, {1.52f, 0.f, .04f}, {.18f, 1.55f, .08f}, 0xffcc1a);
	// Stepping Mediterranean pastel townhouses along back side of hill (y = 2.1)
	float hX[4] = {-2.6f, -1.1f, .4f, 2.2f};
	int hC[4]   = {0xf7d8a8, 0xf5b5a8, 0xd8ebd2, 0xf7e7c8};
	for (int k = 0; k < 4; k++) {
		float bz = downhillZ(hX[k]);
		s.box(I, {hX[k], 2.15f, bz + 1.15f}, {1.38f, .85f, 2.30f}, hC[k]);
		s.box(I, {hX[k], 2.15f, bz + 2.38f}, {1.50f, .96f, .22f}, 0xc94a38);
		s.box(I, {hX[k], 1.70f, bz + 1.35f}, {.38f, .05f, .46f}, 0x45709c);
	}
	// Patio café table in background right plaza (x = 2.75, y = 0.72, top z = 0.74 — never blocks lane y = 0!)
	s.mat = 1;
	s.box(I, {2.75f, .72f, .36f}, {.14f, .14f, .72f}, 0x5c4028);
	s.box(I, {2.75f, .72f, .73f}, {.92f, .68f, .05f}, 0xf7f2e8);
	s.mat = prevMat;
}

// ==============================================================================
// EP017 SET: Moonlit 2:00 AM Dark Kitchen (Stealth Midnight Fridge Raid)
// ==============================================================================
inline void moonlit_kitchen_set(Props& s, bool lightsSnappedOn = false) {
	M I;
	int prevMat = s.mat;
	s.useWater = false;
	s.amberAmt = lightsSnappedOn ? .16f : .01f;

	s.mat = 0;
	int floorA = lightsSnappedOn ? 0xd9e0eb : 0x263247;
	int floorB = lightsSnappedOn ? 0xc2cbd9 : 0x1d2638;
	s.box(I, {0.f, .2f, -.08f}, {8.5f, 6.0f, .16f}, floorA);
	for (int x = -4; x <= 4; x++) {
		for (int y = -2; y <= 3; y++) {
			if ((x + y + 10) % 2 == 0) {
				s.box(I, {x * .65f, y * .65f, .005f}, {.63f, .63f, .012f}, floorB);
			}
		}
	}
	// Back kitchen wall & dark midnight cabinetry (left side x = -2.2..-0.4, leaving right x = +0.75 open for Fridge!)
	int wallCol = lightsSnappedOn ? 0xf2eadc : 0x1b2336;
	s.box(I, {0.f, 1.85f, 1.65f}, {8.5f, .24f, 3.4f}, wallCol);
	s.mat = 1;
	s.box(I, {-1.35f, 1.38f, .42f}, {1.95f, .68f, .84f}, lightsSnappedOn ? 0x9c673a : 0x2c3547);
	s.box(I, {-1.35f, 1.38f, .86f}, {2.02f, .74f, .05f}, lightsSnappedOn ? 0xe8e2d8 : 0x45536b);
	// Glowing pale-blue crescent moonlit kitchen window above sink!
	s.mat = 0;
	s.box(I, {-1.35f, 1.72f, 1.75f}, {1.05f, .06f, .92f}, 0x5cd6ff, 2);
	s.box(I, {-1.35f, 1.70f, 1.75f}, {1.09f, .08f, .05f}, 0x1d2638);
	s.box(I, {-1.35f, 1.70f, 1.75f}, {.05f, .08f, .96f}, 0x1d2638);
	s.mat = prevMat;
}

// ==============================================================================
// EP018 SET: Vibrant Neon Tokyo Kaiten-Sushi Revolving Bar
// ==============================================================================
inline void kaiten_bar_set(Props& s, float beltPhase) {
	M I;
	int prevMat = s.mat;
	s.useWater = false;
	s.amberAmt = .14f;

	s.mat = 0;
	// Dark polished izakaya wood/slate floor
	s.box(I, {0.f, .3f, -.08f}, {8.5f, 5.5f, .16f}, 0x2b262d);
	// Back shoji & neon Tokyo accent wall (y = 1.75)
	s.box(I, {0.f, 1.75f, 1.60f}, {8.0f, .20f, 3.2f}, 0x231d2e);
	for (int k = -2; k <= 2; k++) {
		s.box(I, {k * 1.25f, 1.63f, 1.55f}, {.82f, .06f, 1.55f}, 0xf7ebd2);
	}
	// Neon cyan & magenta bar sign strips + high glowing paper lanterns (z = 2.48 above all heads!)
	s.box(I, {0.f, 1.60f, 2.52f}, {3.6f, .06f, .10f}, 0x26f2ff, 2);
	for (int i = -2; i <= 2; i++) {
		s.box(I, {i * .95f, .65f, 2.52f}, {.24f, .24f, .32f}, (i % 2 == 0) ? 0xff3b5c : 0xffb833, 2);
	}
	// Warm Cedar Dining Counter & Revolving Conveyor Track across y = -0.15 (top z = 0.76)
	s.mat = 1;
	s.box(I, {0.f, -.15f, .36f}, {6.6f, .68f, .72f}, 0xb87d46);
	s.box(I, {0.f, -.15f, .73f}, {6.8f, .76f, .05f}, 0xdeb078);
	// Moving conveyor track slats along y = -0.22, z = 0.77
	s.mat = 6;
	s.box(I, {0.f, -.22f, .765f}, {6.6f, .34f, .03f}, 0x353c47);
	float off = fmodf(beltPhase * .24f, .24f);
	for (int k = -14; k <= 14; k++) {
		s.box(I, {k * .24f + off, -.22f, .783f}, {.19f, .30f, .012f}, 0x505a69);
	}
	s.mat = prevMat;
}

// ==============================================================================
// EP019 SET: Sunny City Park Plaza with Bouncy Shop Awning & High Skyline
// ==============================================================================
inline void city_park_plaza_set(Props& s, float awningBounce = 0.f) {
	M I;
	int prevMat = s.mat;
	s.useWater = false;
	s.amberAmt = .14f;

	s.mat = 0;
	s.box(I, {0.f, .3f, -.08f}, {10.0f, 6.5f, .16f}, 0xcfc5b4);
	s.box(I, {0.f, 1.4f, .02f}, {10.0f, 2.2f, .08f}, 0x5ec248); // park grass strip
	// Left Bakery/Candy Shopfront with Bouncy Red-White Striped Awning at x = -1.35, y = 0.45, z = 1.32!
	s.box(I, {-2.05f, .85f, 1.35f}, {1.45f, 1.25f, 2.70f}, 0xf5e2c4);
	float awZ = 1.32f - .22f * awningBounce;
	for (int k = -2; k <= 2; k++) {
		s.box(I, {-1.15f, .35f + k * .24f, awZ}, {.98f, .24f, .12f}, (k % 2 == 0) ? 0xe63232 : 0xfff8f0);
	}
	// Park Bench on right-center (x = 0.55, y = 0.35 — behind main standing lane y = 0!)
	s.mat = 1;
	s.box(I, {.05f, .35f, .22f}, {.08f, .42f, .44f}, 0x3d3835);
	s.box(I, {1.05f, .35f, .22f}, {.08f, .42f, .44f}, 0x3d3835);
	s.box(I, {.55f, .35f, .42f}, {1.18f, .42f, .06f}, 0xc78646);
	s.box(I, {.55f, .53f, .66f}, {1.18f, .06f, .28f}, 0xb07237);
	// Distant Skyscrapers so vertical sky crane feels 30 feet high!
	s.mat = 0;
	float sk[4][2] = {{-1.2f, 2.9f}, {.2f, 3.6f}, {1.5f, 2.7f}, {2.8f, 3.3f}};
	for (int b = 0; b < 4; b++) {
		s.box(I, {sk[b][0], 3.8f, sk[b][1] * .5f}, {.95f, .35f, sk[b][1]}, 0x7ba1c7);
	}
	s.mat = prevMat;
}

// ==============================================================================
// EP020 SET: Sunny Backyard Swimming Pool & Diving Board Deck (useWater = true)
// ==============================================================================
inline void pool_party_set(Props& s) {
	M I;
	int prevMat = s.mat;
	s.useWater = true;
	s.waterLevel = -.02f;
	s.amberAmt = .15f;

	s.mat = 0;
	// Bright azure tiled pool basin bottom (z = -0.52)
	s.box(I, {.35f, .3f, -.52f}, {4.2f, 6.0f, .16f}, 0x1999c4);
	// Left stone pool deck (x = -3.1..-1.05, top z = 0.14 well above waterLevel -0.02!)
	s.box(I, {-2.65f, .3f, -.03f}, {3.2f, 6.0f, .34f}, 0xede2ce);
	s.box(I, {-1.10f, .3f, .08f}, {.18f, 5.6f, .16f}, 0xffffff); // white coping lip
	// Right sunny lounge deck (x = +1.75..+4.2, top z = 0.14)
	s.box(I, {3.00f, .3f, -.03f}, {2.5f, 6.0f, .34f}, 0xede2ce);
	s.box(I, {1.80f, .3f, .08f}, {.18f, 5.6f, .16f}, 0xffffff);
	// Back pool coping walkway (y = 1.65..3.0, top z = 0.14) + wooden backyard privacy fence & greenery
	s.box(I, {.35f, 2.35f, -.03f}, {3.0f, 1.5f, .34f}, 0xede2ce);
	s.mat = 1;
	s.box(I, {.35f, 2.75f, .85f}, {9.0f, .14f, 1.65f}, 0xb37c49);
	s.mat = 0;
	for (int k = -3; k <= 3; k++) {
		s.box(I, {k * 1.15f, 2.52f, 1.45f}, {.75f, .35f, .75f}, 0x4db540);
	}
	// Right-deck sunny striped lounge towel & high patio umbrella (z = 2.15)
	s.box(I, {2.35f, .15f, .155f}, {.92f, .54f, .025f}, 0xff6b8b);
	s.box(I, {2.75f, .65f, 1.15f}, {.05f, .05f, 2.05f}, 0xdce3ed);
	s.box(I, {2.75f, .65f, 2.15f}, {1.25f, 1.25f, .14f}, 0xffcc29);
	s.mat = prevMat;
}
