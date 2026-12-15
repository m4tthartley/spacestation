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
	room_t* room;
	// int2_t startOffset;
	// int2_t endOffset;
	int2_t pos;
	int2_t size;
} portal_t;

struct room_t {
	tile_t* tiles;
	int2_t size;
	portal_t portals[8];
	int portalCount;
	int2_t worldOffset;
};

typedef struct {
	room_t rooms[64];
	int roomCount;
	point_t spawn;
} level_t;


#endif
