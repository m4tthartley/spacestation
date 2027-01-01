//
//  Created by Matt Hartley on 05/12/2026.
//  Copyright 2026 GiantJelly. All rights reserved.
//


#include "sys_pc.h"
#include "level.h"


int AddRoom(level_t* level, int x, int y, int width, int depth)
{
	state_t* state = GetState();

	assert(level->roomCount < 64);
	room_t* room = &level->rooms[level->roomCount];
	int result = level->roomCount++;
	size_t tileMemorySize = sizeof(tile_t) * width * depth;
	room->tiles = alloc_memory(&state->assetArena, tileMemorySize);
	sys_zero_memory(room->tiles, tileMemorySize);
	room->pos = int2(x, y);
	room->size = int2(width, depth);

	for (int y=0; y<depth; ++y) {
		for (int x=0; x<width; ++x) {
			room->tiles[y*width + x].type = TILE_FLOOR;
		}
	}

	return result;
}

void AddPortal(level_t* level, int ri0, int ri1, int2_t pos)
{
	room_t* r0 = level->rooms + ri0;
	room_t* r1 = level->rooms + ri1;
	assert(r0->portalCount < array_size(r0->portals));
	r0->portals[r0->portalCount++] = (portal_t){
		.room = ri1,
		.pos = pos,
		.size = int2(1, 2),
	};
}

void AddWallLight(level_t* level, int roomIndex, int x, int y)
{
	room_t* room = level->rooms + roomIndex;
	room->tiles[y*room->size.x + x].flags |= TILE_WALL_LIGHT;
}

void ConnectRooms(level_t* level, int ri0, int ri1, int xPortal, int yPortal)
{
	room_t* r0 = level->rooms + ri0;
	room_t* r1 = level->rooms + ri1;
	AddPortal(level, ri0, ri1, int2(xPortal, yPortal));
	AddPortal(level, ri1, ri0, int2(xPortal, yPortal));
	// r1->worldOffset.x = r0->worldOffset.x + x0 - x1;
	// r1->worldOffset.y = r0->worldOffset.y + y0 - y1;
}

tile_t* GetRoomTile(level_t* level, int roomIndex, point_t pos)
{
	room_t* room = level->rooms + roomIndex;
	return room->tiles + (pos.y * room->size.x + pos.x);
}

void AddTile(level_t* level, int roomIndex, point_t pos, tile_type_t type, int8_t rotation)
{
	room_t* room = level->rooms + roomIndex;
	if (pos.x < 0 || pos.y < 0 || pos.x >= room->size.x || pos.y >= room->size.y) {
		print_err("Tile pos outside of room bounds \n");
	}

	tile_t* tile = GetRoomTile(level, roomIndex, pos);
	tile->type = type;
	tile->rotation = rotation;
}

void AddTileBlock(level_t* level, int roomIndex, point_t pos, point_t size, tile_type_t type, int8_t rotation)
{
	room_t* room = level->rooms + roomIndex;
	for (int y=0; y<size.y; ++y) {
		for (int x=0; x<size.x; ++x) {
			AddTile(level, roomIndex, point(pos.x + x, pos.y + y), type, rotation);
		}
	}
}

level_t* GenerateBenchmarkLevel()
{
	state_t* state = GetState();
	level_t* level = alloc_memory(&state->assetArena, sizeof(level_t));
	sys_zero_memory(level, sizeof(level_t));

	int start = AddRoom(level, 0, 0, 9, 9);
	// AddWallLight(start, 2, 0);
	// AddWallLight(start, 6, 0);
	// AddWallLight(start, 6, 8);
	// AddWallLight(start, 2, 8);
	// AddWallLight(start, 0, 2);
	// AddWallLight(start, 0, 6);
	AddWallLight(level, start, 8, 2);
	AddWallLight(level, start, 8, 6);

	AddTileBlock(level, start, point(8, 0), point(1, 8), TILE_WALL, 2);
	AddTileBlock(level, start, point(0, 0), point(1, 8), TILE_WALL, -2);
	AddTileBlock(level, start, point(0, 0), point(8, 1), TILE_WALL, 4);
	AddTileBlock(level, start, point(1, 8), point(7, 1), TILE_WALL, 0);
	AddTile(level, start, point(0, 0), TILE_WALL_CORNER, -2);
	AddTile(level, start, point(8, 0), TILE_WALL_CORNER, 4);
	AddTile(level, start, point(0, 8), TILE_WALL_CORNER, 0);
	AddTile(level, start, point(8, 8), TILE_WALL_CORNER, 2);

	level->spawn = point(4, 4);

	print("Level generated... \n");

	return level;
}

level_t* GenerateLevel()
{
#if 0
	return GenerateBenchmarkLevel();
#endif

	state_t* state = GetState();
	level_t* level = alloc_memory(&state->assetArena, sizeof(level_t));
	sys_zero_memory(level, sizeof(level_t));

	int start = AddRoom(level, 0, 0, 9, 9);
	AddWallLight(level, start, 2, 0);
	AddWallLight(level, start, 6, 0);
	AddWallLight(level, start, 2, 8);
	AddWallLight(level, start, 6, 8);
	AddWallLight(level, start, 0, 2);
	AddWallLight(level, start, 0, 6);
	AddWallLight(level, start, 8, 2);
	AddWallLight(level, start, 8, 6);
	// AddTile(start, point(8, 4), TILE_WALL, 2);

	AddTileBlock(level, start, point(8, 0), point(1, 8), TILE_WALL, 2);
	AddTileBlock(level, start, point(0, 0), point(1, 8), TILE_WALL, -2);
	AddTileBlock(level, start, point(0, 0), point(8, 1), TILE_WALL, 4);
	AddTileBlock(level, start, point(1, 8), point(2, 1), TILE_WALL, 0);
	AddTileBlock(level, start, point(6, 8), point(2, 1), TILE_WALL, 0);

	AddTile(level, start, point(3, 8), TILE_WALL_CONVEX_CORNER, -1);
	AddTile(level, start, point(5, 8), TILE_WALL_CONVEX_CORNER, 1);

	AddTile(level, start, point(0, 0), TILE_WALL_CORNER, -2);
	AddTile(level, start, point(8, 0), TILE_WALL_CORNER, 4);
	AddTile(level, start, point(0, 8), TILE_WALL_CORNER, 0);
	AddTile(level, start, point(8, 8), TILE_WALL_CORNER, 2);

	int hall = AddRoom(level, 3, 9, 3, 7);
	AddTileBlock(level, hall, point(0, 0), point(1, 7), TILE_WALL, -2);
	AddTileBlock(level, hall, point(2, 0), point(1, 7), TILE_WALL, 2);
	AddWallLight(level, hall, 2, 1);
	AddWallLight(level, hall, 2, 5);
	AddWallLight(level, hall, 0, 1);
	AddWallLight(level, hall, 0, 5);
	
	ConnectRooms(level, start, hall, 3, 9);

	int second = AddRoom(level, -3, 16, 15, 20);
	ConnectRooms(level, hall, second, 3, 16);

	level->spawn = point(4, 4);

	print("Level generated... \n");

	return level;
}
