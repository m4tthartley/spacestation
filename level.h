//
//  Created by Matt Hartley on 06/12/2026.
//  Copyright 2026 GiantJelly. All rights reserved.
//


#ifndef LEVEL_H
#define LEVEL_H


#include <core/core.h>


#define LEVEL_GRID_SIZE 64
typedef enum { // TODO: Put FLAG in the names of these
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
	int8_t rotation;
	uint32_t flags;
} tile_t;

typedef struct room_t room_t;

typedef struct {
	int room;
	// int2_t startOffset;
	// int2_t endOffset;
	int2_t pos;
	int2_t size;
} portal_t;

struct room_t {
	// In memory this will be a pointer
	// in file it will be a 64bit offset of the data from the start of the file
	tile_t* tiles;
	int2_t size;
	portal_t portals[8];
	int portalCount;
	int2_t pos;
};

typedef struct {
	room_t rooms[64];
	int roomCount;
	point_t spawn;
} level_t;


int AddRoom(level_t* level, int x, int y, int width, int depth);
void AddPortal(level_t* level, int ri0, int ri1, int2_t pos);
void AddWallLight(level_t* level, int roomIndex, int x, int y);
void ConnectRooms(level_t* level, int ri0, int ri1, int xPortal, int yPortal);
tile_t* GetRoomTile(level_t* level, int roomIndex, point_t pos);
void AddTile(level_t* level, int roomIndex, point_t pos, tile_type_t type, int8_t rotation);
void AddTileBlock(level_t* level, int roomIndex, point_t pos, point_t size, tile_type_t type, int8_t rotation);


#endif
