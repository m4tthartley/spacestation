//
//  Created by Matt Hartley on 10/12/2026.
//  Copyright 2026 GiantJelly. All rights reserved.
//


#ifndef R_CLIP_H
#define R_CLIP_H


#include "r_render.h"


typedef vec3_t plane_t;
#define CLIP_SPACE_SCALE 1.0f
const plane_t PLANE_X0 = {+(1.0f/CLIP_SPACE_SCALE), 0, 0};
const plane_t PLANE_X1 = {-(1.0f/CLIP_SPACE_SCALE), 0, 0};
const plane_t PLANE_Y0 = {0, +(1.0f/CLIP_SPACE_SCALE), 0};
const plane_t PLANE_Y1 = {0, -(1.0f/CLIP_SPACE_SCALE), 0};
const plane_t PLANE_Z0 = {0, 0, +1};
const plane_t PLANE_Z1 = {0, 0, -1};

typedef struct {
	vertex_t vertices[16];
	int count;
} polygon_t;


polygon_t R_ClipPolygonWithPlane(polygon_t polygon, plane_t plane);
bool_t R_ClipLineWithPlane(vec4_t* v0, vec4_t* v1, plane_t plane);
bool_t R_ClipLine(vec4_t* v0, vec4_t* v1);
bool_t R_ClipAndGetBounds(vertex_t* v, vidrect_t rect, vidrect_t* out);


#endif
