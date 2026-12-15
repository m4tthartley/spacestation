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
#include "level.h"


typedef struct {
	vec3_t playerPos;
	vec3_t playerRotation;
} game_t;

typedef struct {
	char name[32];
	model_t model;
} asset_t;

typedef struct {
	int sampleCount;
	float avg;
	float low;
	float high;
	bool_t active;
	bool_t processed;
} r_profiling_t;

typedef struct {
	// System
	window_t window;
	bool_t reloaded;

	// Memory
	allocator_t assetArena;
	// allocator_t levelArena;

	// Renderer
	renderer_t renderer;
	// uint32_t* framebuffer;
	// float* depthbuffer;
	GLuint framebufferTex;
	r_light_t lights[16];
	int lightCount;
	r_profiling_t rProfiling;

	// World
	tile_t tiles[LEVEL_GRID_SIZE*LEVEL_GRID_SIZE];
	level_t* level;
	room_t* currentRoom;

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

	bool_t benchmarkMovement;
} state_t;


state_t* GetState();
file_data_t* Sys_LoadFile(allocator_t* allocator, char* path);
texture_t R_LoadTexture(char* path);
model_t GenerateModelFromQuads(mvertex_t* vertices, int quadCount, char* textureFile);
asset_t* GetAsset(char* name);


#endif
