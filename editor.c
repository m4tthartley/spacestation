//
//  Created by Matt Hartley on 31/12/2026.
//  Copyright 2026 GiantJelly. All rights reserved.
//

#include <core/video.h>
#include "sys_pc.h"


void Edit_Update()
{
	state_t* state = GetState();
	window_t* vid = &GetState()->window;
	editor_t* editor = GetEditor();

	// Camera movement
	int xMove = 0;
	int yMove = 0;
	if (vid_key_down(vid, KEY_W)) {
		yMove += 1;
	}
	if (vid_key_down(vid, KEY_S)) {
		yMove -= 1;
	}
	if (vid_key_down(vid, KEY_A)) {
		xMove -= 1;
	}
	if (vid_key_down(vid, KEY_D)) {
		xMove += 1;
	}
	if (xMove || yMove) {
		float playerSpeed = 10.0f;
		vec3_t playerVelocity = {xMove, yMove, 0};
		playerVelocity = normalize3(playerVelocity);
		playerVelocity = mul3(playerVelocity, vec3f(GetState()->deltaTime * playerSpeed));
		playerVelocity = R_RotateVec3Z(playerVelocity, editor->rotation.z);
		editor->pos = add3(editor->pos, playerVelocity);
	}

	editor->pos.z = 8;
	editor->rotation.x = PI/3;

	// Mouse ray casting
	renderer_t* rdr = GetRenderer();

	vidrect_t viewport = GetState()->viewport;
	float nearPlane = 0.1f;
	vid_point_t pos = vid_mouse_pos(vid);
	pos.x -= viewport.x;
	pos.y -= viewport.y;
	vec2_t mousePos = {
		(float)(pos.x*2) / viewport.w - 1.0f,
		-((float)(pos.y*2) / viewport.h - 1.0f),
	};

	vec3_t mouse3dPos = {
		mousePos.x*nearPlane / rdr->state.perspectiveFactors.xFactor,
		nearPlane,
		mousePos.y*nearPlane / rdr->state.perspectiveFactors.yFactor,
	};

	vec3_t dir = normalize3(mouse3dPos);

	vec3_t cameraTranslation = (rdr->state.camera.pos);
	vec3_t cameraRotation = (rdr->state.camera.rotation);
	mouse3dPos = R_RotateVec3Z(mouse3dPos, cameraRotation.z);
	mouse3dPos = R_RotateVec3X(mouse3dPos, cameraRotation.x);
	mouse3dPos = add3(mouse3dPos, cameraTranslation);
	dir = R_RotateVec3X(dir, cameraRotation.x);

	vec3_t diff = sub3(add3(mouse3dPos, dir), mouse3dPos);
	float diffZ = 0.0f - mouse3dPos.z;
	float ratio = diffZ / diff.z;
	vec3_t planePos = add3(mouse3dPos, mul3(diff, vec3f(ratio)));
	editor->mouseGroundPos = planePos.xy;
	editor->hotTile = (point_t){ floorf(planePos.x), floorf(planePos.y) };

	// Mouse input
	if (vid_mouse_pressed(vid, MOUSE_LEFT)) {
		editor->mouseButton = MOUSE_LEFT;
		editor->activeTile = editor->hotTile;
	}
	if (vid_mouse_pressed(vid, MOUSE_RIGHT)) {
		editor->mouseButton = MOUSE_RIGHT;
		editor->activeTile = editor->hotTile;
	}
	if (vid_mouse_released(vid, MOUSE_LEFT) && editor->mouseButton==MOUSE_LEFT) {
		print("left drag %i,%i => %i,%i \n", editor->activeTile.x, editor->activeTile.y, editor->hotTile.x, editor->hotTile.y);
	}
	if (vid_mouse_released(vid, MOUSE_RIGHT) && editor->mouseButton==MOUSE_RIGHT) {
		print("right drag %i,%i => %i,%i \n", editor->activeTile.x, editor->activeTile.y, editor->hotTile.x, editor->hotTile.y);
	}

	if (editor->activeDrag) {
		print("Drag \n");
		editor->dragMin = (point_t){
			smin(editor->activeTile.x, editor->hotTile.x),
			smin(editor->activeTile.y, editor->hotTile.y)
		};
		editor->dragMax = (point_t){
			smax(editor->activeTile.x+1, editor->hotTile.x+1),
			smax(editor->activeTile.y+1, editor->hotTile.y+1)
		};

		point_t dragSize = {editor->dragMax.x-editor->dragMin.x, editor->dragMax.y-editor->dragMin.y};

		if (vid_mouse_released(vid, MOUSE_RIGHT) && editor->mouseButton==MOUSE_RIGHT) {
			// Create room
			print("create room \n");
			if (dragSize.x > 1 && dragSize.y > 1) {
				AddRoom(state->level, editor->dragMin.x, editor->dragMin.y, dragSize.x, dragSize.y);
			} else {
				print_err("Room too small \n");
			}
		}
	}

	editor->activeDrag =
		(vid_mouse_down(vid, MOUSE_LEFT) && editor->mouseButton==MOUSE_LEFT) ||
		(vid_mouse_down(vid, MOUSE_RIGHT) && editor->mouseButton==MOUSE_RIGHT);
}