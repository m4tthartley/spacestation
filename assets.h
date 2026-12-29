//
//  Created by Matt Hartley on 21/12/2026.
//  Copyright 2026 GiantJelly. All rights reserved.
//

#ifndef ASSETS_HEADER
#define ASSETS_HEADER

#include "gen/asset_def.h"
#include "r_render.h"


typedef enum {
	ASSET_TYPE_MODEL,
	ASSET_TYPE_TEXTURE,
	ASSET_TYPE_SOUND,
} asset_type_t;
typedef enum {
	ASSET_SUBTYPE_GLB,
	ASSET_SUBTYPE_OBJ,
	ASSET_SUBTYPE_FBX,
	ASSET_SUBTYPE_PNG,
	ASSET_SUBTYPE_BMP,
} asset_subtype_t;

typedef struct {
	asset_type_t type;
	asset_subtype_t subtype;
	char* filename;
	char* name;
	char* ext;
	void* data;
} asset_t;


file_data_t* Sys_LoadFile(allocator_t* allocator, char* path);
model_t LoadGltfModel(char* path);
asset_t* GetAsset(assetid_t assetid);


#endif
