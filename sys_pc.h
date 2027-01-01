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
#include "assets.h"


typedef struct {
	vec3_t playerPos;
	vec3_t playerRotation;
} game_t;

typedef struct {
	vec3_t pos;
	vec3_t rotation;

	vec2_t mouseGroundPos;
	point_t hotTile;
	point_t activeTile;
	int mouseButton;
	bool_t activeDrag;
	point_t dragMin;
	point_t dragMax;
} editor_t;

// typedef struct {
// 	char name[32];
// 	model_t model;
// } asset_t;

typedef struct {
	// bool_t processed;
	int sampleCount;
	float low;
	float high;
	float acc;
	float avg;
	float longAvg;
	double longAcc;
	double frameStartTime;
	// bool_t active;
	uint64_t frameStartCycles;
	uint64_t cyclesAcc;
	uint64_t cyclesAvg;
} profiler_t;

typedef struct {
	sys_thread_routine_t routine;
	void* userData;
} thread_job_t;

typedef struct {
	enum {
		MODE_MENU,
		MODE_GAME,
		MODE_EDITOR,
	} mode;
} sys_t;

typedef struct {
	// System
	sys_t sys;

	window_t window;
	vidrect_t viewport;
	bool_t reloaded;
	file_t logFile;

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

	// World
	tile_t tiles[LEVEL_GRID_SIZE*LEVEL_GRID_SIZE];
	level_t* level;
	room_t* currentRoom;

	// Assets
	// mesh_t cryoMesh;
	// model_t cryoModel;
	// model_t cubeModel;
	// model_t testboxModel;
	// model_t corridorDefaultModel;

	// TODO: Maybe make a macro for making static arrays with counts and include add/remove functions
	asset_t assets[ASSET_COUNT];

	// Time
	double sysTime;
	double sysTimePrev;
	float deltaTime;
	float gameTime;
	float timer;
	bool_t sampleFrame;
	int fps;
	int fpsCounter;
	double lastFpsSample;
	// float frameTime;
	// float avgFrameTime;

	editor_t editor;
	game_t game;

	bool_t benchmarkMovement;

	sys_sem_t workerThreadSignal;
	sys_sem_t workerThreadDoneSignal;

	thread_job_t threadJobs[4096];
	int numThreadJobs;
	int threadJobIndex;
	int numThreadJobsDone;

	// Debug
	bool_t enabledProfiling;
	profiler_t renderProfiler;
	profiler_t drawProfiler;
	profiler_t vertexProfiler;
	profiler_t rasterProfiler;
	profiler_t clearFrameProfiler;
} state_t;


state_t* GetState();
renderer_t* GetRenderer();
sys_t* GetSys();
game_t* GetGame();
editor_t* GetEditor();

void BeginProfiler(profiler_t* profiler);
void EndProfiler(profiler_t* profiler);
void ResetProfiler(profiler_t* profiler);

file_data_t* Sys_LoadFile(allocator_t* allocator, char* path);
texture_t R_LoadTexture(char* path);
model_t GenerateModelFromQuads(mvertex_t* vertices, int quadCount, char* textureFile);

void AddThreadJob(thread_job_t job);
void StartWorkerThreads();
void WaitForWorkerThreads();
void RunWorkerThreads();
void CreateWorkerThreads();
void ExitWorkerThreads();


#endif
