//
//  Created by Matt Hartley on 19/04/2026.
//  Copyright 2026 GiantJelly. All rights reserved.
//

#ifndef R_RENDER_H
#define R_RENDER_H

#include <core/core.h>
#include <core/math.h>


typedef uint32_t color_t;
typedef struct {
	union {
		color_t color;
		struct {
			uint8_t r;
			uint8_t g;
			uint8_t b;
			uint8_t a;
		};
	};
} colorrgba_t;

typedef struct {
	int16_t x, y;
	union {
		struct {
			int16_t w, h;
		};
		struct {
			int16_t x1, y1;
		};
	};
} vidrect_t;

/*
	NOTE: Some ideas for vertex packing.
	- Firstly, make mvertex and vertex the same, its a pain otherwise
	- Storing pos as a vec3 and then have just W separately might be cleaner
	- Normal could possibly be stored as 16bit or even 8bit, test it
	- Color could be stored as color32_t, saves 8bytes
	- Texcoord could be stored as 2 bytes since no textures should be above
		256 for this game, or any game on this engine really
*/

// 3+3+2+3 = 11*4 = 44
// 3*4 + 3*2 + 2 + 4 = 24
typedef struct { // TODO: Pack tight
	vec3_t pos;
	vec3_t normal;
	vec3_t color;
	vec2_t texcoord;
} mvertex_t;

typedef struct { // TODO: Pack tight
	vec4_t pos;
	vec2_t texcoord;
	vec3_t normal;
	vec3_t color;
} vertex_t;

typedef struct {
	color_t* texels;
	int width, height;
} texture_t;

// I'm currently thinking that each mesh will be part of a model
// with a different texture
// But it might end up that a mesh is each part of the skeleton
typedef struct {
	mvertex_t* vertices;
	uint32_t vertexCount;
	texture_t texture;
} mesh_t;

typedef struct {
	mesh_t* meshes;
	uint32_t meshCount;
} model_t;

// typedef enum {
// 	R_PROJECTION_NULL,
// 	R_PERSPECTIVE = 1,
// 	R_ORTHO,
// } projection_type_t;

typedef struct {
	float xFactor;
	float yFactor;
	float zFactor;
	float zOffset;
} perspective_factors_t;

typedef struct {
	vec3_t pos;
	vec3_t rotation;
	// NOTE: maybe FOV?
} camera_t;

// typedef enum {
// 	R_PRIMITIVE_TRIANGLE,
// 	R_PRIMITIVE_LINE,
// 	R_PRIMITIVE_POINT,
// } r_primitive_type_t;
// typedef struct {
// 	r_primitive_type_t type;	
// } r_primitive_t;

typedef struct {
	vec3_t pos;
	color_t color;
	float power;
} r_light_t;

typedef enum {
	R_DEPTHBUFFER				= (1<<0),
	// R_SCANLINE_RASTERIZATION	= (1<<1),
	R_LIGHTING					= (1<<2),
	R_TEXTURING					= (1<<3),

	R_PERSPECTIVE_PROJECTION	= (1<<10),
	R_ORTHORAPHIC_PROJECTION	= (1<<11),
} r_option_flag_t;

typedef struct {
	vec3_t translation;
	vec3_t rotation;
	vec3_t scale;
	camera_t camera;
	texture_t* texture;
	color_t color;
	perspective_factors_t perspectiveFactors;
	uint32_t flags;
} r_state_t;

typedef enum {
	R_TILE_REJECT,
	R_TILE_ACCEPT,
	R_TILE_OVERLAP,
} r_tile_result;

typedef struct {
	vec2_t normal;
	float size;
} r_edge_t;
typedef struct {
	r_edge_t e0;
	r_edge_t e1;
	r_edge_t e2;
} r_edgelist_t;

typedef struct {
	float t0;
	float t1;
	float t2;
} r_tricoords_t;

typedef enum {
	R_POINTS = 0,
	R_LINES,
	R_TRIANGLES,
	R_QUADS,
} r_drawcall_type_t;
typedef struct {
	r_drawcall_type_t type;

	mvertex_t* vertices;
	uint32_t* indices;
	uint32_t vertexCount;
	uint32_t indexCount;

	r_state_t state;

	// All the renderer settings
} r_drawcall_t;

typedef struct r_cell_primitive_t r_cell_primitive_t;
struct r_cell_primitive_t {
	// r_drawcall_type_t type;
	// mvertex_t* vertices;
	// uint32_t* indices;
	// r_state_t* state;
	// r_drawcall_t* drawcall;
	// int offset;
	// vertex_t* vertices;
	r_state_t* state;
	vertex_t v0, v1, v2;
	r_tricoords_t tc, tdx, tdy;
	vidrect_t bounds;
	r_tile_result tileRasterType;
	// r_cell_primitive_t* next;
};

typedef struct {
	vidrect_t rect;
	r_cell_primitive_t primitives[128];
	int primitiveCount;
} r_cell_t;

typedef struct {
	uint32_t* framebuffer;
	float* depthbuffer;
	vidrect_t displayResolution; // Resolution of what is displayed
	vidrect_t bufferResolution; // Resolution including tile overruns
	
	r_cell_t* cells;
	vidrect_t cellSize;
	vidrect_t cellGrid;
	// int primitivesPerCell;

	allocator_t vertexMemory;

	// vec3_t translation;
	// vec3_t rotation;
	// vec3_t scale;
	// camera_t camera;
	// texture_t* texture;
	// color_t color;
	// // projection_type_t projectionType;
	// perspective_factors_t perspectiveFactors;
	// // bool_t scanlineRasterization;
	// // bool_t lightingEnabled;
	// uint32_t optionFlags;

	r_state_t state;
	bool_t deferredRendering;
	bool_t scanlineRasterization;

	r_drawcall_t drawcalls[1024];
	int drawcallCount;
} renderer_t;


extern inline vertex_t MVertexToVertex(mvertex_t v)
{
	vertex_t result = {
		.pos = vec4f3(v.pos, 1),
		.texcoord = v.texcoord,
		.normal = v.normal,
		.color = v.color,
	};

	return result;
}


renderer_t* GetRenderer();
vidrect_t R_Resolution();
int R_BufferIndex(int x, int y);
bool_t R_IsEnabled(r_option_flag_t option);

vec3_t R_RotateVector3(vec3_t v, vec3_t rotation);
vec3_t R_RotateVec3X(vec3_t v, float r);
vec3_t R_RotateVec3Y(vec3_t v, float r);
vec3_t R_RotateVec3Z(vec3_t v, float r);

color_t Color32(float r, float g, float b, float a);
color_t Color32FromVec3(vec3_t v);
vec4_t Color32ToFloat(color_t c);
uint32_t MixColor32(color_t a, color_t b);
vidrect_t ClampRect(vidrect_t rect, vidrect_t clamp);
float TriangleArea(vec2_t v0, vec2_t v1, vec2_t v2);
vec3_t BarycentricCoords(vec2_t coord, vec2_t v0, vec2_t v1, vec2_t v2);
vertex_t LerpTriVetices(vec3_t t, vertex_t v0, vertex_t v1, vertex_t v2);
vertex_t LerpTriangle(r_tricoords_t t, vertex_t v0, vertex_t v1, vertex_t v2);
vec4_t ClipSpaceToFramebufferSpace(vec4_t v);

vec4_t R_PerspectiveTransform(vec3_t in, perspective_factors_t factors);
vec3_t R_LightVertex(mvertex_t v);

void R_ResetTransform();
void R_DrawLine(vec3_t in0, vec3_t in1, color_t color);

void* R_RasterTask(void* data);
void R_RasterizePoint(vec4_t pos, color_t color);
void R_RasterizeLine(vec4_t v0, vec4_t v1, color_t color);
void R_RasterizeTriangle(vertex_t v0, vertex_t v1, vertex_t v2, color_t color);
void R_RasterizeTriangleFullCell(r_cell_primitive_t* prim, r_cell_t* cell);
void R_RasterizeTriangleOverlapCell(r_cell_primitive_t* prim, r_cell_t* cell);
void R_RasterizeScanlineTriangle(vertex_t v0, vertex_t v1, vertex_t v2, color_t color);

void R_DrawCall(
	r_drawcall_type_t type,
	mvertex_t* vertices,
	uint32_t vertexCount,
	uint32_t* indices,
	uint32_t indexCount
);
void R_VertexPipeline();
void R_RasterPipeline();


#endif
