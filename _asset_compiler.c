//
//  Created by Matt Hartley on 19/12/2026.
//  Copyright 2026 GiantJelly. All rights reserved.
//

#define CORE_IMPL
#define CORE_DISABLE_MALLOC_WARNING
#include <core/sys.h>
#include <core/core.h>
#include <core/obj.h>

#include "assets.h"


asset_t assets[1024];
int numAssets = 0;
file_t outputFile;

void AddAsset(asset_t asset)
{
	assert(numAssets < array_size(assets));

	// assets[numAssets++] = (asset_t){
	// 	.name = name,
	// 	.ext = ext,
	// };
	assets[numAssets++] = asset;
}

void Output(char* str)
{
	sys_write_seq(outputFile, str, strsize(str));
}

file_data_t* LoadFile(char* filename)
{
	file_t file = sys_open(strformat("assets/%s", filename));
	if (!file) {
		print_err("Failed to open file: %s \n", filename);
	}
	stat_t info = sys_fstat(file);
	file_data_t* data = malloc(sizeof(file_data_t) + info.size);
	data->stat = info;
	sys_read(file, 0, data->data, info.size);
	sys_close(file);

	return data;
}

int main()
{
	sys_listing_t listing = sys_listing("./assets");
	while (sys_next(&listing)) {
		char* file = listing.file.filename;
		// print("%s \n", listing.file.filename);
		// int numDots = strfindn(listing.file.filename, ".");
		// if (numDots != 1) {
		// 	print_err("%s: Wrong number of dots \n", listing.file.filename);
		// 	continue;
		// }
		char* dot = strfindreverse(file, ".");
		if (!dot) continue;

		int size = strsize(listing.file.filename);
		// char* dotLoc = strfind(listing.file.filename, ".");
		char* ext = strsubstr(listing.file.filename, dot-file+1, size-(dot-file)-1);
		char* name = strsubstr(file, 0, dot-file);
		// print("%s->%s \n", name, ext);

		asset_t asset = (asset_t){
			.filename = file,
			.name = strstore(name),
			.ext = strstore(ext),
		};

		if (strcompare(ext, "glb")) {
			asset.type = ASSET_TYPE_MODEL;
			asset.subtype = ASSET_SUBTYPE_GLB;
			AddAsset(asset);
		}

		if (strcompare(ext, "obj")) {
			asset.type = ASSET_TYPE_MODEL;
			asset.subtype = ASSET_SUBTYPE_OBJ;
			AddAsset(asset);

			print("%s \n", asset.filename);
			
			// print("size %li \n", listing.file.size);
			// file_data_t* file = LoadFile(asset.filename);
			// obj_model_t obj = load_obj(file->data, file->stat.size);
		}

		if (strcompare(ext, "fbx")) {
			asset.type = ASSET_TYPE_MODEL;
			asset.subtype = ASSET_SUBTYPE_FBX;
			AddAsset(asset);

			print("%s \n", asset.filename);
		}

		if (strcompare(ext, "bmp")) {
			asset.type = ASSET_TYPE_TEXTURE;
			asset.subtype = ASSET_SUBTYPE_BMP;
			AddAsset(asset);
		}

		if (strcompare(ext, "png")) {
			asset.type = ASSET_TYPE_TEXTURE;
			asset.subtype = ASSET_SUBTYPE_PNG;
			AddAsset(asset);
		}
	}

	outputFile = sys_create("gen/asset_def.h");
	sys_truncate(outputFile, 0);

	Output("// AUTO GENERATED FILE \n");
	Output("// ASSET DEFINITIONS \n\n");

	Output("typedef enum {\n");
	for (int i=0; i<numAssets; ++i) {
		asset_t* asset = assets + i;
		// print("%s->%s \n", asset->name, asset->ext);

		char* enumName = strstore(strformat("ASSET_%s", asset->name));

		if (asset->type == ASSET_TYPE_TEXTURE) {
			enumName = strappend(enumName, "_texture");
		}

		for (int a=0; a<numAssets; ++a) {
			if (a != i && assets[i].type==assets[a].type) {
				if (strcompare(asset->name, assets[a].name)) {
					// Found duplicate
					// enumName = strstore(strformat("%s_%s", asset->name, asset->ext));
					enumName = strappend(enumName, strformat("_%s", asset->ext));
					break;
				}
			}
		}

		strupper(enumName);
		Output(strformat("\t%s = %i,\n", enumName, i));
	}
	Output(strformat("\tASSET_COUNT = %i,\n", numAssets));
	Output("} assetid_t; \n\n");

	Output("const char* assetFilenames[] = {\n");
	for (int i=0; i<numAssets; ++i) {
		asset_t* asset = assets + i;
		Output(strformat("\t\"%s.%s\", \n", asset->name, asset->ext));
	}
	Output("};\n\n");

	sys_close(outputFile);
}
