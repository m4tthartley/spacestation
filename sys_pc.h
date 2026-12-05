//
//  Created by Matt Hartley on 21/04/2026.
//  Copyright 2026 GiantJelly. All rights reserved.
//

#ifndef SYS_PC_H
#define SYS_PC_H

#include <GL/gl.h>
#include <core/core.h>
#include <core/video.h>
#include "r_render.h"


#define LEVEL_GRID_SIZE 64
typedef enum {
	TILE_WALL_LIGHT = (1<<0),
	TILE_WALL_LEFT = (1<<1),
	TILE_WALL_RIGHT = (1<<2),
	TILE_WALL_BACK = (1<<3),
	TILE_WALL_FRONT = (1<<4),
} tile_flag_t;
typedef enum {
	TILE_NONE,
	TILE_FLOOR,
	TILE_WALL,
	TILE_WALL_CORNER,
	TILE_WALL_CONVEX_CORNER,
} tile_type_t;
typedef struct {
	tile_type_t type;
	uint32_t flags;
	float rotation;
} tile_t;
typedef struct {
	tile_t level[LEVEL_GRID_SIZE*LEVEL_GRID_SIZE];

	vec3_t playerPos;
	vec3_t playerRotation;
} game_t;

typedef struct {
	char name[32];
	model_t model;
} asset_t;

typedef struct {
	// System
	window_t window;

	// Memory
	allocator_t assetArena;

	// Renderer
	uint32_t* framebuffer;
	float* depthbuffer;
	GLuint framebufferTex;
	r_light_t lights[16];
	int lightCount;

	// Assets
	mesh_t cryoMesh;
	model_t cryoModel;
	model_t cubeModel;
	model_t testboxModel;
	model_t corridorDefaultModel;

	// TODO: Maybe make a macro for making static arrays with counts and include add/remove functions
	asset_t assets[64];
	int assetCount;

	// Time
	double sysTime;
	double sysTimePrev;
	float deltaTime;
	float gameTime;
	int fps;
	int fpsCounter;
	double lastFpsSample;
	float frameTime;
	float avgFrameTime;

	game_t game;
} state_t;


state_t* GetState();
file_data_t* Sys_LoadFile(allocator_t* allocator, char* path);
texture_t R_LoadTexture(char* path);
model_t GenerateModelFromQuads(mvertex_t* vertices, int quadCount, char* textureFile);
asset_t* GetAsset(char* name);


#endif
