//
//  Created by Matt Hartley on 05/12/2026.
//  Copyright 2026 GiantJelly. All rights reserved.
//


#include "sys_pc.h"
#include "level.h"


room_t* AddRoom(level_t* level, int width, int depth)
{
	state_t* state = GetState();

	assert(level->roomCount < 64);
	room_t* room = &level->rooms[level->roomCount++];
	size_t tileMemorySize = sizeof(tile_t) * width * depth;
	room->tiles = alloc_memory(&state->assetArena, tileMemorySize);
	sys_zero_memory(room->tiles, tileMemorySize);
	room->size = int2(width, depth);

	for (int y=0; y<depth; ++y) {
		for (int x=0; x<width; ++x) {
			room->tiles[y*width + x].type = TILE_FLOOR;
		}
	}

	return room;
}

void AddPortal(room_t* r0, room_t* r1, int2_t pos)
{
	assert(r0->portalCount < array_size(r0->portals));
	r0->portals[r0->portalCount++] = (portal_t){
		.room = r1,
		.pos = pos,
		.size = int2(1, 2),
	};
}

void AddWallLight(room_t* room, int x, int y)
{
	room->tiles[y*room->size.x + x].flags |= TILE_WALL_LIGHT;
}

void ConnectRooms(room_t* r0, int x0, int y0, room_t* r1, int x1, int y1)
{
	AddPortal(r0, r1, int2(x0, y0));
	AddPortal(r1, r0, int2(x0, y0));
	r1->worldOffset.x = r0->worldOffset.x + x0 - x1;
	r1->worldOffset.y = r0->worldOffset.y + y0 - y1;
}

tile_t* GetRoomTile(room_t* room, point_t pos)
{
	return room->tiles + (pos.y * room->size.x + pos.x);
}

void AddTile(room_t* room, point_t pos, tile_type_t type, int8_t rotation)
{
	if (pos.x < 0 || pos.y < 0 || pos.x >= room->size.x || pos.y >= room->size.y) {
		print_err("Tile pos outside of room bounds \n");
	}

	tile_t* tile = GetRoomTile(room, pos);
	tile->type = type;
	tile->rotation = rotation;
}

void AddTileBlock(room_t* room, point_t pos, point_t size, tile_type_t type, int8_t rotation)
{
	for (int y=0; y<size.y; ++y) {
		for (int x=0; x<size.x; ++x) {
			AddTile(room, point(pos.x + x, pos.y + y), type, rotation);
		}
	}
}

level_t* GenerateBenchmarkLevel()
{
	state_t* state = GetState();
	level_t* level = alloc_memory(&state->assetArena, sizeof(level_t));
	sys_zero_memory(level, sizeof(level_t));

	room_t* start = AddRoom(level, 9, 9);
	// AddWallLight(start, 2, 0);
	// AddWallLight(start, 6, 0);
	// AddWallLight(start, 6, 8);
	// AddWallLight(start, 2, 8);
	// AddWallLight(start, 0, 2);
	// AddWallLight(start, 0, 6);
	AddWallLight(start, 8, 2);
	AddWallLight(start, 8, 6);

	AddTileBlock(start, point(8, 0), point(1, 8), TILE_WALL, 2);
	AddTileBlock(start, point(0, 0), point(1, 8), TILE_WALL, -2);
	AddTileBlock(start, point(0, 0), point(8, 1), TILE_WALL, 4);
	AddTileBlock(start, point(1, 8), point(7, 1), TILE_WALL, 0);
	AddTile(start, point(0, 0), TILE_WALL_CORNER, -2);
	AddTile(start, point(8, 0), TILE_WALL_CORNER, 4);
	AddTile(start, point(0, 8), TILE_WALL_CORNER, 0);
	AddTile(start, point(8, 8), TILE_WALL_CORNER, 2);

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

	room_t* start = AddRoom(level, 9, 9);
	AddWallLight(start, 2, 0);
	AddWallLight(start, 6, 0);
	AddWallLight(start, 2, 8);
	AddWallLight(start, 6, 8);
	AddWallLight(start, 0, 2);
	AddWallLight(start, 0, 6);
	AddWallLight(start, 8, 2);
	AddWallLight(start, 8, 6);
	// AddTile(start, point(8, 4), TILE_WALL, 2);

	AddTileBlock(start, point(8, 0), point(1, 8), TILE_WALL, 2);
	AddTileBlock(start, point(0, 0), point(1, 8), TILE_WALL, -2);
	AddTileBlock(start, point(0, 0), point(8, 1), TILE_WALL, 4);
	AddTileBlock(start, point(1, 8), point(2, 1), TILE_WALL, 0);
	AddTileBlock(start, point(6, 8), point(2, 1), TILE_WALL, 0);

	AddTile(start, point(3, 8), TILE_WALL_CONVEX_CORNER, -1);
	AddTile(start, point(5, 8), TILE_WALL_CONVEX_CORNER, 1);

	AddTile(start, point(0, 0), TILE_WALL_CORNER, -2);
	AddTile(start, point(8, 0), TILE_WALL_CORNER, 4);
	AddTile(start, point(0, 8), TILE_WALL_CORNER, 0);
	AddTile(start, point(8, 8), TILE_WALL_CORNER, 2);

	room_t* hall = AddRoom(level, 3, 7);
	AddTileBlock(hall, point(0, 0), point(1, 7), TILE_WALL, -2);
	AddTileBlock(hall, point(2, 0), point(1, 7), TILE_WALL, 2);
	AddWallLight(hall, 2, 1);
	AddWallLight(hall, 2, 5);
	AddWallLight(hall, 0, 1);
	AddWallLight(hall, 0, 5);
	
	ConnectRooms(start, 4, 9, hall, 1, 0);

	room_t* second = AddRoom(level, 15, 20);
	ConnectRooms(hall, 1, 7, second, 7, 0);

	level->spawn = point(4, 4);

	print("Level generated... \n");

	return level;
}
