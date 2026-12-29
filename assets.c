//
//  Created by Matt Hartley on 21/12/2026.
//  Copyright 2026 GiantJelly. All rights reserved.
//

#include <core/bmp.h>
#include <core/gltf.h>
#include <core/obj.h>
#include <core/fbx.h>

#include "core/sys.h"
#include "sys_pc.h"
#include "assets.h"


file_data_t* Sys_LoadFile(allocator_t* allocator, char* path)
{
	file_t file = sys_open(path);
	if (!file) {
		print_err("Failed to open file: %s \n", path);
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
	if (!file) {
		return (texture_t){0};
	}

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
	sys_zero_memory(meshes, sizeof(mesh_t)*gltf->meshCount);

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
	file_data_t* file = Sys_LoadFile(&GetState()->assetArena, path);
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

	// sys_listing_t list = sys_listing("assets");
	// while (sys_next(&list)) {
	// 	if (strfind(list.file.filename, ".glb")) {
	// 		if (state->assetCount < array_size(state->assets)) {
	// 			asset_t* asset = state->assets + state->assetCount++;
	// 			strbcopy(asset->name, list.file.filename, sizeof(asset->name));
	// 			asset->model = LoadGltfModel(strformat("assets/%s", list.file.filename));
	// 			print("%s \n", list.file.filename);
	// 		} else {
	// 			sys_print_err("No more asset slots available");
	// 		}
	// 	}

	// 	if (strfind(list.file.filename, ".obj")) {
	// 		file_data_t* file = Sys_LoadFile(&GetState()->assetArena, strformat("assets/%s", list.file.filename));
	// 		load_obj(file->data, file->stat.size);
	// 	}
	// }

	for (int i=0; i<ASSET_COUNT; ++i) {
		char* filename = strstore(strformat("assets/%s", assetFilenames[i]));

		if (strfind(filename, ".glb")) {
			file_data_t* file = Sys_LoadFile(&GetState()->assetArena, filename);
			if (file) {
				gltf_model_t gltf = gltf_load(file->data);
				model_t* model = alloc_memory(&state->assetArena, sizeof(model_t));
				*model = ConvertToModel(&gltf);
				state->assets[i].data = model;

				// for (int m=0; m<gltf.meshCount; ++m) {
				// 	print("GLTF: %s => %s \n", filename, gltf.meshes[m].textureFile);
				// }
			}
		}

		if (strfind(filename, ".obj")) {
			// file_data_t* file = Sys_LoadFile(&GetState()->assetArena, filename);
			// obj_model_t obj = load_obj(file->data, file->stat.size);
			obj_model_t obj = load_obj(filename);

			mesh_t* meshes = alloc_memory(&state->assetArena, sizeof(mesh_t)*obj.meshCount);
			for (int m=0; m<obj.meshCount; ++m) {
				obj_mesh_t* mesh = obj.meshes + m;
				meshes[m].vertices = alloc_memory(&state->assetArena, sizeof(mvertex_t)*mesh->numIndices);
				meshes[m].vertexCount = mesh->numIndices;
				for (int v=0; v<mesh->numIndices; ++v) {
					obj_index_t index = mesh->indices[v];
					meshes[m].vertices[v] = (mvertex_t){
						.pos = obj.vertices[index.vertexIndex],
						.normal = obj.normals[index.normalIndex],
						.color = vec3f(1),
						.texcoord = obj.texcoords[index.texcoordIndex],
					};
				}

				meshes[m].texture = (texture_t){0};
				if (mesh->material) {
					if (strfind(mesh->material->mapKd, ".png")) {
						// strbreplace(mesh->material->mapKd, ".png", ".bmp", 0);
						mesh->material->mapKd = strstore(strreplace(mesh->material->mapKd, ".png", ".bmp"));
					}
					meshes[m].texture = R_LoadTexture(mesh->material->mapKd);
				}
			}

			model_t* model = alloc_memory(&state->assetArena, sizeof(model_t));
			model->meshes = meshes;
			model->meshCount = obj.meshCount;
			state->assets[i].data = model;
		}
	}

	// load_fbx("assets/computer.fbx");
}

asset_t* GetAsset(assetid_t assetid)
{
	state_t* state = GetState();

	// for (int i=0; i<state->assetCount; ++i) {
	// 	if (strcompare(state->assets[i].name, name)) {
	// 		return state->assets + i;
	// 	}
	// }

	return &state->assets[assetid];
}
