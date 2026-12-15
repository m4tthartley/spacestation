//
//  Created by Matt Hartley on 19/04/2026.
//  Copyright 2026 GiantJelly. All rights reserved.
//

#include <core/core.h>

#include "core/sys.h"
#include "r_render.h"
#include "r_clip.h"


vertex_t LerpVertex(vertex_t a, vertex_t b, float t)
{
	vertex_t v;
	v.pos.x = a.pos.x + t*(b.pos.x-a.pos.x);
	v.pos.y = a.pos.y + t*(b.pos.y-a.pos.y);
	v.pos.z = a.pos.z + t*(b.pos.z-a.pos.z);
	v.pos.w = a.pos.w + t*(b.pos.w-a.pos.w);

	v.normal.x = a.normal.x + t*(b.normal.x-a.normal.x);
	v.normal.y = a.normal.y + t*(b.normal.y-a.normal.y);
	v.normal.z = a.normal.z + t*(b.normal.z-a.normal.z);

	v.color.r = a.color.r + t*(b.color.r-a.color.r);
	v.color.g = a.color.g + t*(b.color.g-a.color.g);
	v.color.b = a.color.b + t*(b.color.b-a.color.b);
	// v.color.a = a.color.a + t*(b.color.a-a.color.a);

	v.texcoord.u = a.texcoord.u + t*(b.texcoord.u-a.texcoord.u);
	v.texcoord.v = a.texcoord.v + t*(b.texcoord.v-a.texcoord.v);

	return v;
}

float _ClipPlaneDist(vec4_t pos, plane_t plane)
{
	return pos.x*plane.x + pos.y*plane.y + pos.z*plane.z + pos.w;
}

float ClipPlaneDist2D(vec2_t pos, vec3_t plane)
{
	return pos.x*plane.x + pos.y*plane.y + plane.z;
}

polygon_t R_ClipPolygonWithPlane(polygon_t polygon, plane_t plane)
{
	// int previ = clip->count-1;
	// for (int vi=0; vi<clip->count; ++vi) {
	// 	rdp_vertex_t v0 = clip->verts[vi];
	// 	rdp_vertex_t v1 = clip->verts[previ];
		
	// 	float d0 = GFX_ClipPlaneDist(v0.pos, plane);
	// 	float d1 = GFX_ClipPlaneDist(v1.pos, plane);
		
	// 	bool inclip0 = d0 >= 0;
	// 	bool inclip1 = d1 >= 0;
		
	// 	if (inclip0 != inclip1) {
	// 		float t = divsafe(d0, (d0 - d1));
	// 		vertex_t v = LerpVertex(v0, v1, t);
	// 		clip->tmpVerts[clip->tmpCount++] = v;
	// 	}
		
	// 	if (inclip0) {
	// 		clip->tmpVerts[clip->tmpCount++] = clip->verts[vi];
	// 	}

	// 	previ = vi;
	// }

	// for (int idx=0; idx<clip->tmpCount; ++idx) {
	// 	clip->verts[idx] = clip->tmpVerts[idx];
	// }
	// clip->count = clip->tmpCount;
	// clip->tmpCount = 0;

	polygon_t clipped = {0};

	for (int vi=0; vi<polygon.count; ++vi) {
		vertex_t v0 = polygon.vertices[vi];
		vertex_t v1 = polygon.vertices[(vi+1)%polygon.count];

		float d0 = _ClipPlaneDist(v0.pos, plane);
		float d1 = _ClipPlaneDist(v1.pos, plane);

		bool inclip0 = d0 >= 0;
		bool inclip1 = d1 >= 0;

		if (inclip0) {
			clipped.vertices[clipped.count++] = v0;
		}
				
		if (inclip0 != inclip1) {
			float t = d0 / (d0 - d1);
			vertex_t v = LerpVertex(v0, v1, t);
			clipped.vertices[clipped.count++] = v;
		}
	}

	return clipped;
}

bool_t R_ClipLineWithPlane(vec4_t* v0, vec4_t* v1, plane_t plane)
{
	float d0 = _ClipPlaneDist(*v0, plane);
	float d1 = _ClipPlaneDist(*v1, plane);

	bool inclip0 = d0 >= 0;
	bool inclip1 = d1 >= 0;

	if (!inclip0 && !inclip1) {
		return FALSE;
	}

	if (!inclip0) {
		float t = d0 / (d0 - d1);
		*v0 = lerp4(*v0, *v1, t);
	}

	if (!inclip1) {
		float t = d0 / (d0 - d1);
		*v1 = lerp4(*v0, *v1, t);
	}

	return TRUE;
}

bool_t R_ClipLine(vec4_t* v0, vec4_t* v1)
{
	bool_t r0 = R_ClipLineWithPlane(v0, v1, PLANE_X0);
	bool_t r1 = R_ClipLineWithPlane(v0, v1, PLANE_X1);
	bool_t r2 = R_ClipLineWithPlane(v0, v1, PLANE_Y0);
	bool_t r3 = R_ClipLineWithPlane(v0, v1, PLANE_Y1);
	bool_t r4 = R_ClipLineWithPlane(v0, v1, PLANE_Z0);
	bool_t r5 = R_ClipLineWithPlane(v0, v1, PLANE_Z1);

	return r0 && r1 && r2 && r3 && r4 && r5;
}

// vidrect_t R_ClipAndGetBounds(vertex_t* v, vidrect_t rect)
// {
// 	vec2_t points[16] = {
// 		v[0].pos.xy,
// 		v[1].pos.xy,
// 		v[2].pos.xy,
// 	};
// 	int count = 3;

// 	vec2_t planes[] = {
// 		{rect.x1, 0},
// 		{rect.x, 0},
// 		{0, rect.y1},
// 		{0, rect.y},
// 	};

// 	// polygon_t clipped = {0};

// 	for (int p=0; p<4; ++p) {
// 		for (int vi=0; vi<count; ++vi) {
// 			vec2_t v0 = points[vi];
// 			vec2_t v1 = points[(vi+1)%count];
	
// 			float d0 = ClipPlaneDist2(v0, planes[p]);
// 			float d1 = ClipPlaneDist2(v1, planes[p]);
	
// 			bool inclip0 = d0 >= 0;
// 			bool inclip1 = d1 >= 0;
	
// 			if (inclip0) {
// 				points[count++] = v0;
// 			}
					
// 			if (inclip0 != inclip1) {
// 				float t = d0 / (d0 - d1);
// 				vec2_t v = lerp2(v0, v1, t);
// 				points[count++] = v;
// 			}
// 		}
// 	}

// 	rect.x = points[0].x;
// 	rect.x1 = points[0].x;
// 	rect.y = points[0].y;
// 	rect.y1 = points[0].y;
// 	for (int i=1; i<count; ++i) {

// 	}
// }

bool_t R_ClipAndGetBounds(vertex_t* v, vidrect_t rect, vidrect_t* out)
{
	vec2_t points[16] = {
		v[0].pos.xy,
		v[1].pos.xy,
		v[2].pos.xy,
	};
	int count = 3;

	vec3_t planes[] = {
		{-1, 0, rect.x1},
		{+1, 0, rect.x},
		{0, -1, rect.y1},
		{0, +1, rect.y},
	};

	vidrect_t bounds = {
		// points[0].x,
		// points[0].y,
		// points[0].x,
		// points[0].y,
		rect.x1,
		rect.y1,
		rect.x,
		rect.y,
	};

	for (int p=0; p<4; ++p) {
		vec2_t poly[16];
		int polyCount = 0;
		for (int vi=0; vi<count; ++vi) {
			vec2_t v0 = points[vi];
			vec2_t v1 = points[(vi+1)%count];
	
			float d0 = ClipPlaneDist2D(v0, planes[p]);
			float d1 = ClipPlaneDist2D(v1, planes[p]);
	
			bool inclip0 = d0 >= 0;
			bool inclip1 = d1 >= 0;
	
			if (inclip0) {
				// points[count++] = v0;
				vec2_t v = v0;
				// if (v.x < bounds.x) bounds.x = v.x;
				// if (v.x > bounds.x1) bounds.x1 = v.x;
				// if (v.y < bounds.y) bounds.y = v.y;
				// if (v.y > bounds.y1) bounds.y1 = v.y;
				poly[polyCount++] = v;
			}
					
			if (inclip0 != inclip1) {
				float t = d0 / (d0 - d1);
				vec2_t v = lerp2(v0, v1, t);
				// points[count++] = v;
				// if (v.x < bounds.x) bounds.x = v.x;
				// if (v.x > bounds.x1) bounds.x1 = v.x;
				// if (v.y < bounds.y) bounds.y = v.y;
				// if (v.y > bounds.y1) bounds.y1 = v.y;
				poly[polyCount++] = v;
			}
		}

		sys_copy_memory(points, poly, sizeof(points));
		count = polyCount;
	}

	// if (bounds.x1 - bounds.x > 0 && bounds.y1 - bounds.y > 0) {
	// 	++bounds.x1;
	// 	++bounds.y1;
	// 	*out = bounds;
	// 	return TRUE;
	// } else {
	// 	return FALSE;
	// }

	if (!count) {
		return FALSE;
	}

	vidrect_t result = { points[0].x, points[0].y, points[0].x, points[0].y };
	for (int i=1; i<count; ++i) {
		if (points[i].x < result.x) result.x = points[i].x;
		if (points[i].x > result.x1) result.x1 = points[i].x;
		if (points[i].y < result.y) result.y = points[i].y;
		if (points[i].y > result.y1) result.y1 = points[i].y;
	}

	*out = result;
	return TRUE;
}
