//
//  Created by Matt Hartley on 28/12/2025.
//  Copyright 2023 GiantJelly. All rights reserved.
//

#define CORE_IMPL
#include <core/core.h>
#include <core/sys.h>
#include <core/video.h>
#include <core/print.h>
#include <core/gltf.h>
#include <core/bmp.h>

#include "sys_pc.h"
#include "r_render_pc.c"
#include "level.c"


state_t* __state;

state_t* GetState()
{
	return __state;
}

file_data_t* Sys_LoadFile(allocator_t* allocator, char* path)
{
	file_t file = sys_open(path);
	if (!file) {
		return NULL;
	}

	stat_t info = sys_fstat(file);
	file_data_t* result = alloc_memory(allocator, info.size + sizeof(stat_t));
	result->stat = info;
	sys_read(file, 0, result->data, info.size);
	sys_close(file);
	return result;
}

texture_t R_LoadTexture(char* path)
{
	state_t* state = GetState();

	file_data_t* file = Sys_LoadFile(&state->assetArena, path);

	texture_t result;
	bmp_info_t info = bmp_get_info(file->data);
	result.texels = alloc_memory(&state->assetArena, info.width*info.height*sizeof(color_t));
	result.width = info.width;
	result.height = info.height;
	bmp_load_rgba32(file->data, result.texels);

	for (int idx=0; idx<result.width*result.height; ++idx) {
		// vec4_t c = Color32ToFloat(result.texels[idx]);
		// result.texels[idx] = Color32(c.b, c.g, c.r, c.a);
		colorrgba_t tmp;
		tmp.color = result.texels[idx];
		swap(tmp.r, tmp.b);
		result.texels[idx] = tmp.color;
	}

	free_memory(&state->assetArena, file);

	return result;
}

void R_FreeTexture(texture_t* texture)
{
	if (texture->texels) {
		free_memory(&GetState()->assetArena, texture->texels);
	}
}

mesh_t ConvertToMesh(gltf_model_t* gltf)
{
	// NOTE: This is currently just translating the model containing multiple meshes
	// 		into a single mesh for simplicity

	int vertexCount = 0;
	for (int idx=0; idx<gltf->meshCount; ++idx) {
		vertexCount += gltf->meshes[idx].vertexCount;
	}

	int size = vertexCount * sizeof(mvertex_t);

	state_t* state = GetState();

	mesh_t mesh = {
		.vertices = alloc_memory(&state->assetArena, size),
		.vertexCount = vertexCount,
	};

	for (int mi=0; mi<gltf->meshCount; ++mi) {
		for (int idx=0; idx<gltf->meshes[mi].vertexCount; ++idx) {
			mesh.vertices[idx] = (mvertex_t){
				.pos = gltf->meshes[mi].vertices[idx].pos,
				.normal = gltf->meshes[mi].vertices[idx].normal,
				.color = gltf->meshes[mi].vertices[idx].color,
				.texcoord = gltf->meshes[mi].vertices[idx].uv,
			};
		}
	}

	return mesh;
}

model_t ConvertToModel(gltf_model_t* gltf)
{
	state_t* state = GetState();

	mesh_t* meshes = alloc_memory(&state->assetArena, sizeof(mesh_t)*gltf->meshCount);

	for (int i=0; i<gltf->meshCount; ++i) {
		gltf_mesh_t* gmesh = gltf->meshes + i;
		meshes[i].vertexCount = gltf->meshes[i].vertexCount;
		meshes[i].vertices = alloc_memory(&state->assetArena, sizeof(mvertex_t)*meshes[i].vertexCount);
		for (int vi=0; vi<meshes[i].vertexCount; ++vi) {
			meshes[i].vertices[vi] = (mvertex_t){
				.pos = gltf->meshes[i].vertices[vi].pos,
				.normal = gltf->meshes[i].vertices[vi].normal,
				.color = gltf->meshes[i].vertices[vi].color,
				.texcoord = gltf->meshes[i].vertices[vi].uv,
			};
		}

		if (strsize(gmesh->textureFile)) {
			meshes[i].texture = R_LoadTexture(gmesh->textureFile);
		}
	}

	model_t model = {
		.meshCount = gltf->meshCount,
		.meshes = meshes,
	};

	return model;
}

model_t GenerateModelFromQuads(mvertex_t* vertices, int quadCount, char* textureFile)
{
	// assert(count % 4 == 0);
	state_t* state = GetState();
	mesh_t* mesh = alloc_memory(&state->assetArena, sizeof(mesh_t)*1);

	// gltf_mesh_t* gmesh = gltf->meshes + i;
	int vertexCount = quadCount * 6;
	mesh->vertexCount = vertexCount;
	mesh->vertices = alloc_memory(&state->assetArena, sizeof(mvertex_t)*vertexCount);
	int oi = 0;
	for (int vi=0; vi<quadCount*4; vi+=4) {
		vec3_t u = sub3(vertices[vi+1].pos, vertices[vi].pos);
		vec3_t v = sub3(vertices[vi+2].pos, vertices[vi].pos);
		vec3_t normal = normalize3(cross3(u, v));

		mesh->vertices[oi+0] = (mvertex_t){
			.pos = vertices[vi+0].pos,
			.color = vertices[vi+0].color,
			.texcoord = vertices[vi+0].texcoord,
			.normal = normal,
		};
		mesh->vertices[oi+1] = (mvertex_t){
			.pos = vertices[vi+1].pos,
			.color = vertices[vi+1].color,
			.texcoord = vertices[vi+1].texcoord,
			.normal = normal,
		};
		mesh->vertices[oi+2] = (mvertex_t){
			.pos = vertices[vi+2].pos,
			.color = vertices[vi+2].color,
			.texcoord = vertices[vi+2].texcoord,
			.normal = normal,
		};

		u = sub3(vertices[vi+3].pos, vertices[vi+2].pos);
		v = sub3(vertices[vi+0].pos, vertices[vi+2].pos);
		normal = normalize3(cross3(u, v));

		mesh->vertices[oi+3] = (mvertex_t){
			.pos = vertices[vi+2].pos,
			.color = vertices[vi+2].color,
			.texcoord = vertices[vi+2].texcoord,
			.normal = normal,
		};
		mesh->vertices[oi+4] = (mvertex_t){
			.pos = vertices[vi+3].pos,
			.color = vertices[vi+3].color,
			.texcoord = vertices[vi+3].texcoord,
			.normal = normal,
		};
		mesh->vertices[oi+5] = (mvertex_t){
			.pos = vertices[vi+0].pos,
			.color = vertices[vi+0].color,
			.texcoord = vertices[vi+0].texcoord,
			.normal = normal,
		};

		oi += 6;
	}

	if (textureFile) {
		mesh->texture = R_LoadTexture(textureFile);
	} else {
		mesh->texture = (texture_t){0};
	}

	model_t model = {
		.meshCount = 1,
		.meshes = mesh,
	};

	return model;
}

model_t LoadGltfModel(char* path)
{
	file_data_t* file = Sys_LoadFile(&__state->assetArena, path);
	if (!file) {
		print_err("GLTF file not found: %s", path);
		return (model_t){0};
	}
	gltf_model_t gltf = gltf_load(file->data);
	model_t model = ConvertToModel(&gltf);
	return model;
}

void LoadAssets()
{
	state_t* state = GetState();

	// sys_list_files("assets", FALSE, stat_t *output, int length)
	sys_listing_t list = sys_listing("assets");
	while (sys_next(&list)) {
		if (strfind(list.file.filename, ".glb")) {
			if (state->assetCount < array_size(state->assets)) {
				asset_t* asset = state->assets + state->assetCount++;
				strbcopy(asset->name, list.file.filename, sizeof(asset->name));
				asset->model = LoadGltfModel(strformat("assets/%s", list.file.filename));
				print("%s \n", list.file.filename);
			} else {
				sys_print_err("No more asset slots available");
			}
		}
	}
}

asset_t* GetAsset(char* name)
{
	state_t* state = GetState();

	for (int i=0; i<state->assetCount; ++i) {
		if (strcompare(state->assets[i].name, name)) {
			return state->assets + i;
		}
	}

	return NULL;
}

tile_t* GetTile(int x, int y)
{
	return &GetState()->tiles[y*LEVEL_GRID_SIZE + x];
}

void LoadLevel()
{
	state_t* state = GetState();
	game_t* game = &state->game;
	texture_t levelBitmap = R_LoadTexture("assets/level.bmp");
	texture_t levelSpawnBitmap = R_LoadTexture("assets/level_spawn.bmp");
	texture_t levelLightsBitmap = R_LoadTexture("assets/level_lights.bmp");

	assert(levelBitmap.width == LEVEL_GRID_SIZE && levelBitmap.height == LEVEL_GRID_SIZE);
	// for (int i=0; i<(levelBitmap.width*levelBitmap.height); ++i) {
	// 	if (levelBitmap.texels[i] == 0xFF0000FF) {
	// 		game->level[i].type = TILE_FLOOR;
	// 	}
	// }

	sys_zero_memory(state->tiles, sizeof(state->tiles));

	for (int y=0; y<LEVEL_GRID_SIZE; ++y) for (int x=0; x<LEVEL_GRID_SIZE; ++x) {
		int index = y*LEVEL_GRID_SIZE+x;

		color_t floorColor = 0xFF0000FF;
		if (levelBitmap.texels[index] == floorColor) {
			state->tiles[index].type = TILE_FLOOR;

			bool_t left = levelBitmap.texels[y*LEVEL_GRID_SIZE + (x-1)] == floorColor;
			bool_t right = levelBitmap.texels[y*LEVEL_GRID_SIZE + (x+1)] == floorColor;
			bool_t back = levelBitmap.texels[(y-1)*LEVEL_GRID_SIZE + x] == floorColor;
			bool_t front = levelBitmap.texels[(y+1)*LEVEL_GRID_SIZE + x] == floorColor;

			bool_t backLeft = levelBitmap.texels[(y-1)*LEVEL_GRID_SIZE + (x-1)] == floorColor;

			if (!left) {
				if (backLeft) {
					// corner
					tile_t* tile = GetTile(x-1, y);
					tile->type = TILE_WALL_CONVEX_CORNER;
					tile->rotation = PI/2;
				} else {
					tile_t* leftTile = &state->tiles[y*LEVEL_GRID_SIZE + (x-1)];
					leftTile->flags |= TILE_WALL_LEFT;
					leftTile->rotation = -PI/2;

					// Corner pieces
					if (!front) {
						tile_t* tile = GetTile(x-1, y+1);
						tile->type = TILE_WALL_CORNER;
						tile->rotation = 0;
					}
					if (!back) {
						tile_t* tile = GetTile(x-1, y-1);
						tile->type = TILE_WALL_CORNER;
						tile->rotation = -PI/2;
					}
				}
			}
			if (!right) {
				tile_t* leftTile = &state->tiles[y*LEVEL_GRID_SIZE + (x+1)];
				leftTile->flags |= TILE_WALL_RIGHT;
				leftTile->rotation = PI/2;

				// Corner pieces
				if (!front) {
					tile_t* tile = GetTile(x+1, y+1);
					tile->type = TILE_WALL_CORNER;
					tile->rotation = PI/2;
				}
				if (!back) {
					tile_t* tile = GetTile(x+1, y-1);
					tile->type = TILE_WALL_CORNER;
					tile->rotation = PI;
				}
			}
			if (!back) {
				tile_t* leftTile = &state->tiles[(y-1)*LEVEL_GRID_SIZE + x];
				leftTile->flags |= TILE_WALL_BACK;
				leftTile->rotation = PI;
			}
			if (!front) {
				tile_t* leftTile = &state->tiles[(y+1)*LEVEL_GRID_SIZE + x];
				leftTile->flags |= TILE_WALL_FRONT;
				leftTile->rotation = 0;
			}
		}

		if (levelSpawnBitmap.texels[index] == 0xFFFFFFFF) {
			if (game->playerPos.x == 0.0f && game->playerPos.y == 0.0f) {
				game->playerPos = vec3(x, y, 0);
			}
		}

		if (levelLightsBitmap.texels[index] == 0xFF00FF00) {
			state->tiles[index].flags |= TILE_WALL_LIGHT;
		}
	}

	R_FreeTexture(&levelBitmap);
	R_FreeTexture(&levelSpawnBitmap);
	R_FreeTexture(&levelLightsBitmap);

	// bool_t left = game->level[wy*LEVEL_GRID_SIZE + (wx-1)].type == TILE_FLOOR;
	// 			bool_t right = game->level[wy*LEVEL_GRID_SIZE + (wx+1)].type == TILE_FLOOR;
	// 			bool_t back = game->level[(wy-1)*LEVEL_GRID_SIZE + wx].type == TILE_FLOOR;
	// 			bool_t front = game->level[(wy+1)*LEVEL_GRID_SIZE + wx].type == TILE_FLOOR;
	// 			if (!left) {
	// 				R_SetTranslation(vec3(wx - 0.5f, wy, 0));
	// 				R_SetRotation(vec3(0, 0, -PI/2));
	// 				R_DrawModel(wallModel, worldTint);
	// 				if (!front) {
	// 					// Corner piece
	// 					R_SetTranslation(vec3(wx - 0.5f, wy + 0.5f, 0));
	// 					R_SetRotation(vec3(0, 0, 0));
	// 					R_DrawModel(cornerModel, worldTint);
	// 				}
	// 				if (!back) {
	// 					// Corner piece
	// 					R_SetTranslation(vec3(wx - 0.5f, wy - 0.5f, 0));
	// 					R_SetRotation(vec3(0, 0, -PIHALF));
	// 					R_DrawModel(cornerModel, worldTint);
	// 				}
	// 			}
	// 			if (!right) {
	// 				R_SetTranslation(vec3(wx + 0.5f, wy, 0));
	// 				R_SetRotation(vec3(0, 0, PI/2));
	// 				R_DrawModel(wallModel, worldTint);
	// 				if (!front) {
	// 					// Corner piece
	// 					R_SetTranslation(vec3(wx + 0.5f, wy + 0.5f, 0));
	// 					R_SetRotation(vec3(0, 0, PIHALF));
	// 					R_DrawModel(cornerModel, worldTint);
	// 				}
	// 				if (!back) {
	// 					// Corner piece
	// 					R_SetTranslation(vec3(wx + 0.5f, wy - 0.5f, 0));
	// 					R_SetRotation(vec3(0, 0, PI));
	// 					R_DrawModel(cornerModel, worldTint);
	// 				}
	// 			}
	// 			if (!back) {
	// 				R_SetTranslation(vec3(wx, wy - 0.5f, 0));
	// 				R_SetRotation(vec3(0, 0, PI));
	// 				R_DrawModel(wallModel, worldTint);
	// 			}
	// 			if (!front) {
	// 				R_SetTranslation(vec3(wx, wy + 0.5f, 0));
	// 				R_SetRotation(vec3(0, 0, 0));
	// 				R_DrawModel(wallModel, worldTint);
	// 			}

	print("Level loaded \n");
}

void Init(state_t* state)
{
	state->assetArena = virtual_heap_allocator(MB(100), MB(1));
	// state->levelArena = virtual_bump_allocator(MB(100), MB(1));

	LoadAssets();

	file_data_t* gltf = Sys_LoadFile(&__state->assetArena, "assets/cryopod_base.glb");
	gltf_model_t cryoGltf = gltf_load(gltf->data);
	state->cryoMesh = ConvertToMesh(&cryoGltf);
	state->cryoModel = ConvertToModel(&cryoGltf);
	state->cubeModel = LoadGltfModel("assets/cube.glb");
	state->testboxModel = LoadGltfModel("assets/testbox.glb");
	state->corridorDefaultModel = LoadGltfModel("assets/corridor_default.glb");

	LoadLevel();
	state->level = GenerateLevel();
	// state->game.playerPos = vec3f(0);
	state->game.playerPos.xy = add2(point_to_vec2(state->level->spawn), vec2f(0.5f));

	state->window = vid_init_window("Linux Window", 320*4, 240*4, 0);

	vid_init_opengl(&state->window);

	state->framebuffer = sys_alloc_memory(320*240*sizeof(color_t));
	state->depthbuffer = sys_alloc_memory(320*240*sizeof(float));

	// GLuint colorBufferTex;
	glGenTextures(1, &state->framebufferTex);
	glBindTexture(GL_TEXTURE_2D, state->framebufferTex);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 320, 240, 0, GL_RGBA, GL_UNSIGNED_BYTE, state->framebuffer);
}

void Update(state_t* state)
{
	double beginFrameTime = time_get_ms();

	__state = state;
	framebuffer = state->framebuffer;
	depthbuffer = state->depthbuffer;
	window_t* vid = &state->window;
	game_t* game = &state->game;

	vid_poll_events(vid);

	if (vid->quit) {
		vid_close_window(vid);
		exit(0);
	}

	state->sysTime = time_get_ms();
	state->deltaTime = clamp((state->sysTime - state->sysTimePrev) / 1000.0f, 0, 0.5f);
	state->sysTimePrev = state->sysTime;
	state->gameTime += state->deltaTime * 1.0f;

	++state->fpsCounter;
	if ((state->sysTime - state->lastFpsSample) >= 1000.0f) {
		state->lastFpsSample = state->sysTime;
		state->fps = state->fpsCounter;
		state->fpsCounter = 0;
	}

	// if (vid->keyboard.modifiers.control.down vid_key_down())
	if (vid_key_down(vid, KEY_CONTROL) && vid_key_released(vid, KEY_R)) {
		// LoadLevel();
		state->level = GenerateLevel();
		state->game.playerPos.xy = add2(point_to_vec2(state->level->spawn), vec2f(0.5f));
	}

	int xMove = 0;
	int yMove = 0;
	if (vid_key_down(&state->window, KEY_W)) {
		yMove += 1;
	}
	if (vid_key_down(&state->window, KEY_S)) {
		yMove -= 1;
	}
	if (vid_key_down(&state->window, KEY_A)) {
		xMove -= 1;
	}
	if (vid_key_down(&state->window, KEY_D)) {
		xMove += 1;
	}
	
	if (xMove || yMove) {
		float playerSpeed = 3.0f;
		vec3_t playerVelocity = {xMove, yMove, 0};
		playerVelocity = normalize3(playerVelocity);
		playerVelocity = mul3(playerVelocity, vec3f(state->deltaTime * playerSpeed));
		playerVelocity = R_RotateVec3Z(playerVelocity, game->playerRotation.z);
		game->playerPos = add3(game->playerPos, playerVelocity);
	}

	if (state->window.mouse.left.pressed) {
		vid_grab_pointer(&state->window);
	}
	if (vid_key_released(&state->window, KEY_ESC)) {
		vid_release_pointer(&state->window);
	}

	if (state->window.pointerGrabbed) {
		float lookSpeed = 0.15f;
		state->game.playerRotation.x += state->window.mouse.delta.y * state->deltaTime * lookSpeed;
		state->game.playerRotation.x = min(state->game.playerRotation.x, PIHALF-0.1f);
		state->game.playerRotation.x = max(state->game.playerRotation.x, -(PIHALF-0.1f));
		state->game.playerRotation.z += state->window.mouse.delta.x * state->deltaTime * lookSpeed;
	}

	// state->game.playerRotation.y += state->deltaTime;

	// if (state->game.playerRotation.y > PIHALF) {
	// 	state->game.playerRotation.y = PIHALF;
	// }
	// state->game.playerRotation.z += state->deltaTime;

	// print("player %f, %f, %f \n", game->playerPos.x, game->playerPos.y, game->playerPos.z);

	R_RenderFrame();
	
	// for (int idx=0; idx<320*240; ++idx) {
	// 	framebuffer[idx] = depthbuffer[idx] * 10.0f;
	// }

	// glXMakeCurrent(vid->sysDisplay, vid->sysWindow, vid->sysGLContext);

	uint32_t drawableWidth, drawableHeight;
	glXQueryDrawable(vid->sysDisplay, vid->sysWindow, GLX_WIDTH, &drawableWidth);
	glXQueryDrawable(vid->sysDisplay, vid->sysWindow, GLX_HEIGHT, &drawableHeight);
	// print("size %i, %i \n", w, h);
	// glDisable(GL_SCISSOR_TEST);
	// glScissor(0, 0, vid->width, vid->height);
	// glViewport(0, 0, vid->width, vid->height);

	vidrect_t res = {320, 240};
	vidrect_t scaledRes = {320, 240};
	int sx = 2;
	int sy = 2;
	while (res.x*sx <= drawableWidth && res.y*sy <= drawableHeight) {
		scaledRes.x = res.x * sx;
		scaledRes.y = res.y * sy;
		++sx;
		++sy;
	}

	double endFrameTime = time_get_ms();
	double frameTime = endFrameTime - beginFrameTime;
	state->frameTime = frameTime;

	int xMargin = (drawableWidth - scaledRes.x) / 2;
	int yMargin = (drawableHeight - scaledRes.y) / 2;
	glViewport(xMargin, yMargin, scaledRes.x,  scaledRes.y);

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	glBindTexture(GL_TEXTURE_2D, state->framebufferTex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 320, 240, 0, GL_RGBA, GL_UNSIGNED_BYTE, state->framebuffer);

	glClearColor(0, 0, 0, 1);
	glClear(GL_COLOR_BUFFER_BIT);

	glEnable(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, state->framebufferTex);
	glColor4f(1, 1, 1, 1);
	glBegin(GL_QUADS);
	glTexCoord2f(0.0f, 0.0f); glVertex2f(-1.0f, -1.0f);
	glTexCoord2f(1.0f, 0.0f); glVertex2f(+1.0f, -1.0f);
	glTexCoord2f(1.0f, 1.0f); glVertex2f(+1.0f, +1.0f);
	glTexCoord2f(0.0f, 1.0f); glVertex2f(-1.0f, +1.0f);
	glEnd();

	glXSwapBuffers(vid->sysDisplay, vid->sysWindow);
}

int main()
{
	__state = sys_alloc_memory(sizeof(state_t));
	sys_zero_memory(__state, sizeof(state_t));

	Init(__state);

	dylib_t lib = sys_load_lib("./build/game.so");
	uint64_t modifiedTime = sys_stat("./build/game.so").modified;

	void (*UpdateProc)(state_t* state) = sys_load_lib_sym(lib, "Update");
	state_t** libState = sys_load_lib_sym(lib, "__state");

	for (;;) {
		uint64_t newModifiedTime = sys_stat("./build/game.so").modified;
		if (newModifiedTime != modifiedTime) {
			modifiedTime = newModifiedTime;
			print("Game lib updated \n");

			sys_close_lib(lib);
			lib = sys_load_lib("./build/game.so");
			UpdateProc = sys_load_lib_sym(lib, "Update");

			libState = sys_load_lib_sym(lib, "__state");
			*libState = __state;
		}
		UpdateProc(__state);
	}
}