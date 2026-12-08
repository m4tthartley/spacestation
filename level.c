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

level_t* GenerateLevel()
{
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

	room_t* hall = AddRoom(level, 3, 7);
	// room_t* second = AddRoom(14, 6);
	ConnectRooms(start, 5, 9, hall, 1, 0);

	room_t* second = AddRoom(level, 14, 6);
	ConnectRooms(hall, 1, 7, second, 3, 0);

	level->spawn = point(4, 4);

	return level;
}
