//
//  Created by Matt Hartley on 31/12/2025.
//  Copyright 2023 GiantJelly. All rights reserved.
//

#include <core/core.h>
#include <core/math.h>
#include <core/time.h>
#include <core/bmp.h>

#include "assets.h"
#include "sys_pc.h"
#include "r_render.h"
#include "r_util.c"
#include "r_clip.c"
#include "r_rasterize.c"
#include "r_font.c"
#include "r_pipeline.c"


// renderer_t renderer;
// uint32_t* framebuffer;
// float* depthbuffer;
// vec3_t __rTranslation = {0};
// vec3_t __rRotation = {0};
// vec3_t __rScale = {1, 1, 1};
// texture_t* __rActiveTexture = NULL;
// // projection_type_t __rProjectionType = R_PROJECTION_NULL;
// perspective_factors_t __rPerspectiveFactors = {0};
// // bool_t __rScanlineRasterization = FALSE;
// camera_t __rCamera = {0};
// // bool_t __rLightingEnabled = FALSE;


vidrect_t R_Resolution()
{
	return GetRenderer()->displayResolution;
}

int R_BufferIndex(int x, int y) // or FBI for framebuffer index
{
	vidrect_t bufferRes = GetRenderer()->bufferResolution;
	return y * bufferRes.w + x;
}

color_t Color32(float r, float g, float b, float a)
{
	uint32_t color =
		(uint32_t)(r*255.0f) |
		(uint32_t)(g*255.0f)<<8 |
		(uint32_t)(b*255.0f)<<16 |
		(uint32_t)(a*255.0f)<<24;
	return color;
}

color_t Color32FromVec3(vec3_t v)
{
	uint32_t color =
		(uint32_t)(v.r*255.0f) |
		(uint32_t)(v.g*255.0f)<<8 |
		(uint32_t)(v.b*255.0f)<<16;
	return color;
}

vec4_t Color32ToFloat(color_t c)
{
	vec4_t color = {
		(c&0xFF)/255.0f,
		((c>>8)&0xFF)/255.0f,
		((c>>16)&0xFF)/255.0f,
		((c>>24)&0xFF)/255.0f,
	};

	return color;
}

uint32_t MixColor32(color_t a, color_t b)
{
	vec4_t af = Color32ToFloat(a);
	vec4_t bf = Color32ToFloat(b);
	vec4_t c = mul4(af, bf);
	return Color32(c.r, c.g, c.b, c.a);
}

vidrect_t ClampRect(vidrect_t rect, vidrect_t clamp)
{
	vidrect_t result = {
		smax(rect.x, clamp.x),
		smax(rect.y, clamp.y),
		smin(rect.w, clamp.w),
		smin(rect.h, clamp.h),
	};

	return result;
}

void R_ResetTransform()
{
	renderer_t* r = GetRenderer();
	r->state.translation = (vec3_t){0};
	r->state.rotation = (vec3_t){0};
	r->state.scale = (vec3_t){1, 1, 1};
}

void R_SetTranslation(vec3_t translation)
{
	renderer_t* r = GetRenderer();
	r->state.translation = translation;
}

void R_SetRotation(vec3_t rotation)
{
	renderer_t* r = GetRenderer();
	r->state.rotation = rotation;
}

void R_SetScale(vec3_t scale)
{
	renderer_t* r = GetRenderer();
	r->state.scale = scale;
}

void R_Texture(texture_t* tex)
{
	renderer_t* r = GetRenderer();

	if (tex && (!tex->texels || !tex->width || !tex->height)) {
		print_err("Trying to use invalid texture, disabling textures \n");
		r->state.texture = NULL;
		return;
	}
	r->state.texture = tex;
}

void R_Color(color_t color)
{
	renderer_t* r = GetRenderer();
	r->state.color = color;
}

// void R_Projection(projection_type_t type)
// {
// 	__rProjectionType = type;
// }

void R_SetCamera(vec3_t pos, vec3_t rotation)
{
	renderer_t* r = GetRenderer();
	r->state.camera.pos = pos;
	r->state.camera.rotation = rotation;
}

// void R_EnableLighting(bool_t v)
// {
// 	__rLightingEnabled = v;
// }

void R_Enable(r_option_flag_t setting)
{
	GetRenderer()->state.flags |= setting;
}

void R_Disable(r_option_flag_t setting)
{
	GetRenderer()->state.flags &= ~setting;
}

bool_t R_IsEnabled(r_option_flag_t option)
{
	return GetRenderer()->state.flags & option;
}

/*
	// Creating the factors
	float a = aspect;
	float s = 1.0f / tanf((fov/180.0f*PI) / 2.0f);
	float n = near;
	float f = far;

	__rPerspectiveFactors = (perspective_factors_t){
		.xFactor = s / a,
		.yFactor = s,
		.zFactor = (f+n)/(n-f),
		.zOffset = ((2*f*n)/(n-f)) * 1,
	};

	// Using the factors
	out.pos.x = in.pos.x * p.xFactor;
	out.pos.y = in.pos.z * p.yFactor;
	out.pos.z = -in.pos.y * p.zFactor + p.zOffset;
	out.pos.w = +in.pos.y;
*/

void R_PerspectiveProjection(float fov, float aspect, float near, float far)
{
	renderer_t* r = GetRenderer();

	R_Enable(R_PERSPECTIVE_PROJECTION);

	float a = aspect;
	float s = 1.0f / tanf((fov/180.0f*PI) / 2.0f);
	float n = near;
	float f = far;

	r->state.perspectiveFactors = (perspective_factors_t){
		.xFactor = s / a,
		.yFactor = s,
		.zFactor = -(f+n)/(n-f),
		.zOffset = ((2*f*n)/(n-f)) * 1,
	};
}

void R_DisableProjection()
{
	R_Disable(R_PERSPECTIVE_PROJECTION | R_ORTHORAPHIC_PROJECTION);
}

vertex_t R_PerspectiveTransform__(mvertex_t in)
{
	renderer_t* r = GetRenderer();

	vertex_t out;
	out.texcoord = in.texcoord;
	out.normal = in.normal;
	out.color = in.color;

	perspective_factors_t p = r->state.perspectiveFactors;

	// out.pos.x = in.pos.x * p.xFactor;
	// out.pos.y = in.pos.y * p.yFactor;
	// out.pos.z = in.pos.z * p.zFactor + p.zOffset;
	// out.pos.w = -in.pos.z;
	out.pos.x = in.pos.x * p.xFactor;
	out.pos.y = in.pos.z * p.yFactor;
	out.pos.z = in.pos.y * p.zFactor + p.zOffset;
	out.pos.w = +in.pos.y;

	return out;
}

vec4_t R_PerspectiveTransform(vec3_t in, perspective_factors_t factors)
{
	renderer_t* r = GetRenderer();

	vec4_t out;

	perspective_factors_t p = factors; //r->state.perspectiveFactors;

	// out.pos.x = in.pos.x * p.xFactor;
	// out.pos.y = in.pos.y * p.yFactor;
	// out.pos.z = in.pos.z * p.zFactor + p.zOffset;
	// out.pos.w = -in.pos.z;
	out.x = in.x * p.xFactor;
	out.y = in.z * p.yFactor;
	out.z = in.y * p.zFactor + p.zOffset;
	out.w = +in.y;

	return out;
}

vec3_t R_WorldTransform(vec3_t in)
{
	renderer_t* r = GetRenderer();

	// in = R_RotateVector3(in, __rRotation);
	in = R_RotateVec3X(in, r->state.rotation.x);
	in = R_RotateVec3Y(in, r->state.rotation.y);
	in = R_RotateVec3Z(in, r->state.rotation.z);

	in = mul3(in, r->state.scale);
	in = add3(in, r->state.translation);

	return in;
}

vec3_t R_CameraTransform(vec3_t in)
{
	renderer_t* r = GetRenderer();

	vec3_t cameraTranslation = neg3(r->state.camera.pos);
	vec3_t cameraRotation = neg3(r->state.camera.rotation);

	in = add3(in, cameraTranslation);
	in = R_RotateVec3Z(in, cameraRotation.z);
	in = R_RotateVec3X(in, cameraRotation.x);
	// in = R_RotateVec3Y(in, cameraRotation.y);

	return in;
}

vec3_t R_ApplyTransforms(vec3_t in)
{
	in = R_WorldTransform(in);
	in = R_CameraTransform(in);
	return in;
}

vec3_t R_WorldRotation(vec3_t in)
{
	renderer_t* r = GetRenderer();

	// World Transform
	in = R_RotateVector3(in, r->state.rotation);

	// // Camera Transform
	// vec3_t cameraRotation = neg3(__rCamera.rotation);
	// in = R_RotateVector3(in, cameraRotation);

	return in;
}

vec4_t R_ApplyProjection(vec3_t in)
{
	renderer_t* r = GetRenderer();
	vec4_t out;

	// switch (__rProjectionType) {
	// 	case R_PERSPECTIVE:
	// 		out = R_PerspectiveTransform(in);
	// 		break;
	// 	default:
	// 		out.xyz = in;
	// 		out.w = 1;
	// 		break;
	// }

	if (R_IsEnabled(R_PERSPECTIVE_PROJECTION)) {
		out = R_PerspectiveTransform(in, r->state.perspectiveFactors);
	} else {
		out.xyz = in;
		out.w = 1;
	}

	return out;
}

vertex_t R_TransformAndProject(mvertex_t in) // NOTE: This doesn't rotate normals
{
	renderer_t* r = GetRenderer();

	// World Transform
	in.pos = R_RotateVector3(in.pos, r->state.rotation);
	in.pos = mul3(in.pos, r->state.scale);
	in.pos = add3(in.pos, r->state.translation);

	// Camera Transform
	vec3_t cameraTranslation = neg3(r->state.camera.pos);
	vec3_t cameraRotation = neg3(r->state.camera.rotation);
	in.pos = add3(in.pos, cameraTranslation);
	in.pos = R_RotateVector3(in.pos, cameraRotation);

	vertex_t out;

	// switch (__rProjectionType) {
	// 	case R_PERSPECTIVE:
	// 		out = R_PerspectiveTransform__(in);
	// 		break;
	// 	default:
	// 		out = MVertexToVertex(in);
	// 		break;
	// }

	if (R_IsEnabled(R_PERSPECTIVE_PROJECTION)) {
		out = R_PerspectiveTransform__(in);
	} else {
		out = MVertexToVertex(in);
	}

	return out;
}

bool_t PointBoxIntersection2(vec2_t point, vec2_t boxPos, vec2_t boxSize)
{
	if (point.x > boxPos.x &&
		point.y > boxPos.y &&
		point.x < (boxPos.x + boxSize.x) &&
		point.y < (boxPos.y + boxSize.y)) {
		return TRUE;
	}

	return FALSE;
}

void R_Clear()
{
	renderer_t* r = GetRenderer();
	state_t* state = GetState();

	// TODO: This can not include the buffer overrun area
	sys_zero_memory(r->framebuffer, r->bufferResolution.w*r->bufferResolution.h*4);
	for (int idx=0; idx<r->bufferResolution.w*r->bufferResolution.h; ++idx) {
		r->depthbuffer[idx] = 100.0f;
	}

	R_ResetTransform();
}

float TriangleArea(vec2_t v0, vec2_t v1, vec2_t v2)
{
	// This gives a signed area depending on the order
	float result =
		((v1.y-v0.y)*(v1.x+v0.x)
		+ (v2.y-v1.y)*(v2.x+v1.x)
		+ (v0.y-v2.y)*(v0.x+v2.x))
		* 0.5f;

	return (result);
}

vec3_t BarycentricCoords(vec2_t coord, vec2_t v0, vec2_t v1, vec2_t v2)
{
	float total = TriangleArea(v0, v1, v2);

	if (total < 1.0f) {
		return vec3f(0.0f);
	}

	vec3_t result = {
		TriangleArea(coord, v1, v2) / total,
		TriangleArea(coord, v2, v0) / total,
		TriangleArea(coord, v0, v1) / total,
	};

	return result;
}

vertex_t LerpTriVetices(vec3_t t, vertex_t v0, vertex_t v1, vertex_t v2)
{
	// vec3_t t = BarycentricCoords(vec2(coord.x, coord.y), v0.pos.xy, v1.pos.xy, v2.pos.xy);
	vertex_t v;
	// v.pos = vec4f2(coord, 0, 1);

	vec4_t pos = {
		v0.pos.x*t.x + v1.pos.x*t.y + v2.pos.x*t.z,
		v0.pos.y*t.x + v1.pos.y*t.y + v2.pos.y*t.z,
		v0.pos.z*t.x + v1.pos.z*t.y + v2.pos.z*t.z,
		v0.pos.w*t.x + v1.pos.w*t.y + v2.pos.w*t.z,
	};

	vec3_t color3 = {
		v0.color.r*t.x + v1.color.r*t.y + v2.color.r*t.z,
		v0.color.g*t.x + v1.color.g*t.y + v2.color.g*t.z,
		v0.color.b*t.x + v1.color.b*t.y + v2.color.b*t.z,
	};

	vec2_t texcoord = {
		// clamp(v0.texcoord.x*t.x + v1.texcoord.x*t.y + v2.texcoord.x*t.z, 0.001f, 0.999f),
		// clamp(v0.texcoord.y*t.x + v1.texcoord.y*t.y + v2.texcoord.y*t.z, 0.001f, 0.999f),
		v0.texcoord.x*t.x + v1.texcoord.x*t.y + v2.texcoord.x*t.z,
		v0.texcoord.y*t.x + v1.texcoord.y*t.y + v2.texcoord.y*t.z,
	};

	// if (isnan(texcoord.x) || isnan(texcoord.y)) {
	// 	int x = 0;
	// 	print("NOOOOOOOOOOOOOOO");
	// }

	// if (isnan(pos.x) || isnan(pos.y)) {
	// 	int x = 0;
	// 	print("NOOOOOOOOOOOOOOO");
	// }

	v.pos = pos;
	v.color = color3;
	v.texcoord = texcoord;

	return v;
}

vertex_t LerpTriangle(r_tricoords_t t, vertex_t v0, vertex_t v1, vertex_t v2)
{
	// vec3_t t = BarycentricCoords(vec2(coord.x, coord.y), v0.pos.xy, v1.pos.xy, v2.pos.xy);
	vertex_t v;
	// v.pos = vec4f2(coord, 0, 1);

	vec4_t pos = {
		v0.pos.x*t.t0 + v1.pos.x*t.t1 + v2.pos.x*t.t2,
		v0.pos.y*t.t0 + v1.pos.y*t.t1 + v2.pos.y*t.t2,
		v0.pos.z*t.t0 + v1.pos.z*t.t1 + v2.pos.z*t.t2,
		v0.pos.w*t.t0 + v1.pos.w*t.t1 + v2.pos.w*t.t2,
	};

	vec3_t color3 = {
		v0.color.r*t.t0 + v1.color.r*t.t1 + v2.color.r*t.t2,
		v0.color.g*t.t0 + v1.color.g*t.t1 + v2.color.g*t.t2,
		v0.color.b*t.t0 + v1.color.b*t.t1 + v2.color.b*t.t2,
	};

	vec2_t texcoord = {
		// clamp(v0.texcoord.x*t.x + v1.texcoord.x*t.y + v2.texcoord.x*t.z, 0.001f, 0.999f),
		// clamp(v0.texcoord.y*t.x + v1.texcoord.y*t.y + v2.texcoord.y*t.z, 0.001f, 0.999f),
		v0.texcoord.x*t.t0 + v1.texcoord.x*t.t1 + v2.texcoord.x*t.t2,
		v0.texcoord.y*t.t0 + v1.texcoord.y*t.t1 + v2.texcoord.y*t.t2,
	};

	// if (isnan(texcoord.x) || isnan(texcoord.y)) {
	// 	int x = 0;
	// 	print("NOOOOOOOOOOOOOOO");
	// }

	// if (isnan(pos.x) || isnan(pos.y)) {
	// 	int x = 0;
	// 	print("NOOOOOOOOOOOOOOO");
	// }

	v.pos = pos;
	v.color = color3;
	v.texcoord = texcoord;

	return v;
}

vec4_t ClipSpaceToFramebufferSpace(vec4_t v)
{
	vidrect_t res = R_Resolution();

	// v = mul3(v, vec3f(0.5f));
	vec4_t result = {
		(v.x + 1.0f) * ((float)res.w/2),
		(v.y + 1.0f) * ((float)res.h/2),
		v.z,
		v.w,
	};

	return result;
}

void R_BlitPixel(int x, int y, color_t color)
{
	renderer_t* rdr = GetRenderer();
	vidrect_t res = R_Resolution();

	if (x >= 0 && x < res.w && y >= 0 && y < res.h) {
		rdr->framebuffer[R_BufferIndex(x, y)] = color;
	}
}

void R_BlitPixelWithDepth(int x, int y, color_t color, float depth)
{
	renderer_t* rdr = GetRenderer();
	vidrect_t res = R_Resolution();
	int index = R_BufferIndex(x, y);

	if (x >= 0 && x < res.w && y >= 0 && y < res.h) {
		if (R_IsEnabled(R_DEPTHBUFFER)) {
			if (rdr->depthbuffer[index] < depth) {
				return;
			}
			rdr->depthbuffer[index] = depth;
		}

		rdr->framebuffer[index] = color;
	}
}

/*
	The Rasterize functions take NDCs
*/
void R_RasterizePoint(vec4_t pos, color_t color)
{
	vidrect_t res = R_Resolution();

	vec4_t coords = ClipSpaceToFramebufferSpace(pos);
	int x = coords.x;
	int y = coords.y;

	if (x >= res.x && x < res.w && y >= res.y && y < res.h) {
		R_BlitPixelWithDepth(coords.x, coords.y, color, coords.w);
	}
}

void R_RasterizeLine(vec4_t v0, vec4_t v1, color_t color)
{
	// v0 = ClipSpaceToFramebufferSpace(v0);
	// v1 = ClipSpaceToFramebufferSpace(v1);

	// int x0 = coords0.x;
	// int y0 = coords0.y;
	// int x1 = coords1.x;
	// int y1 = coords1.y;

	// if (x >= res.x && x < res.w && y >= res.y && y < res.h) {
		// R_DrawLine(v0.x, v0.y, v1.x, v1.y, color);
	// }

	// float v0x = v0.x;
	// float v0y = v0.y;
	// float v0w = v0.w;
	// float v1x = v1.x;
	// float v1y = v1.y;
	// float v1w = v1.w;

	// v0x += __rTranslation.x;
	// v0y += __rTranslation.y;
	// v1x += __rTranslation.x;
	// v1y += __rTranslation.y;

	// float v0xy[] = {v0x, v0y};
	// float v1xy[] = {v1x, v1y};
	// float diffx = v1xy[0] - v0xy[0];
	// float diffy = v1xy[1] - v0xy[1];
	// bool steep = fabs(diffy) > fabs(diffx);
	// int i0 = steep;
	// int i1 = !i0;
	// if (v0xy[i0] > v1xy[i0]) {
	// 	SWAP(v0xy[0], v1xy[0]);
	// 	SWAP(v0xy[1], v1xy[1]);
	// }

	// float len = (v1xy[i0]-v0xy[i0]);
	// float ratio = (v1xy[i1]-v0xy[i1]) / len;

	// for (int i=0; i<len; ++i) {
	// 	int32_t p[2];
	// 	p[i1] = v0xy[i1] + ratio*i;
	// 	p[i0] = v0xy[i0] + i;
	// 	R_BlitPixel(p[0], p[1], color);
	// }

	v0.w = 1.0f / v0.w;
	v1.w = 1.0f / v1.w;

	float dx = v1.x - v0.x;
	float dy = v1.y - v0.y;
	float dw = v1.w - v0.w;
	bool_t steep = fabs(dy) > fabs(dx);

	if (steep) {
		// Step in Y
		if (v0.y > v1.y) {
			SWAP(v0, v1);
		}

		float len = v1.y - v0.y;
		float xstep = (v1.x-v0.x) / len;
		float wstep = (v1.w-v0.w) / len;

		for (int i=0; i<len; ++i) {
			float py = v0.y + i;
			float px = v0.x + xstep*i;
			float w = v0.w + wstep*i;
			w = 1.0f / w;

			R_BlitPixelWithDepth(px, py, color, w);
		}
	} else {
		// Step in X
		if (v0.x > v1.x) {
			SWAP(v0, v1);
		}

		float len = v1.x - v0.x;
		float xstep = (v1.y-v0.y) / len;
		float wstep = (v1.w-v0.w) / len;

		for (int i=0; i<len; ++i) {
			float px = v0.x + i;
			float py = v0.y + xstep*i;
			float w = v0.w + wstep*i;
			w = 1.0f / w;

			R_BlitPixelWithDepth(px, py, color, w);
		}
	}
}

// void R_DrawLine(float v0x, float v0y, float v1x, float v1y, color_t color)
// {
	
// }

// void R_DrawLineTriangles(mvertex_t* verts, int count, color_t color)
// {
// 	assert(count % 3 == 0);

// 	// R_DrawLine(verts[0].pos.x, verts[0].pos.y, verts[1].pos.x, verts[1].pos.y, color);
// 	// R_DrawLine(verts[1].pos.x, verts[1].pos.y, verts[2].pos.x, verts[2].pos.y, color);
// 	// R_DrawLine(verts[2].pos.x, verts[2].pos.y, verts[0].pos.x, verts[0].pos.y, color);
// 	for (int i=0; i<count; i+=3) {
// 		for (int v=0; v<3; ++v) {
// 			vec3_t v0 = verts[i+v].pos;
// 			vec3_t v1 = verts[i + (v+1)%3].pos;
// 			R_DrawLine(v0.x, v0.y, v1.x, v1.y, color);
// 		}
// 	}
// }

void R_Light(vec3_t pos, color_t color, float power)
{
	state_t* state = GetState();
	if (state->lightCount < array_size(state->lights)-1) {
		state->lights[state->lightCount++] = (r_light_t){
			.pos = pos,
			.color = color,
			.power = power,
		};
	}
}

void R_DrawPoint(vec3_t in, color_t color)
{
	vec4_t v = R_ApplyProjection(R_ApplyTransforms(in));

	// Divide by W
	v.xyz = div3(v.xyz, vec3f(v.w));

	if (v.w > 0.0f) {
		R_RasterizePoint(v, color);
	}
}

void R_DrawLine(vec3_t in0, vec3_t in1, color_t color)
{
	// mvertex_t mv0 = {
	// 	.pos = in0,
	// };
	// mvertex_t mv1 = {
	// 	.pos = in1,
	// };
	// vertex_t v0 = R_TransformAndProject(mv0);
	// vertex_t v1 = R_TransformAndProject(mv1);

	vec4_t v0 = R_ApplyProjection(R_ApplyTransforms(in0));
	vec4_t v1 = R_ApplyProjection(R_ApplyTransforms(in1));

	// polygon_t poly = {.vertices={v0, v1}, .count=2};
	// poly = R_ClipWithPlane(poly, PLANE_X0);
	// poly = R_ClipWithPlane(poly, PLANE_X1);
	// poly = R_ClipWithPlane(poly, PLANE_Y0);
	// poly = R_ClipWithPlane(poly, PLANE_Y1);
	// poly = R_ClipWithPlane(poly, PLANE_Z0);
	// poly = R_ClipWithPlane(poly, PLANE_Z1);

	// for (int vi=0; vi<(poly.count-2); ++vi) {
	// 	vertex_t t0 = poly.vertices[0];
	// 	vertex_t t1 = poly.vertices[vi+1];
	// 	vertex_t t2 = poly.vertices[vi+2];

	// 	// R_RasterizeTriangle(t0, t1, t2, color);
	// 	R_RasterizeLine(t0.pos, t1.pos, color);
	// 	R_RasterizeLine(t1.pos, t2.pos, color);
	// 	R_RasterizeLine(t0.pos, t2.pos, color);
	// }

	if (!R_ClipLine(&v0, &v1)) {
		return;
	}

	// Divide by W
	v0.xyz = div3(v0.xyz, vec3f(v0.w));
	v1.xyz = div3(v1.xyz, vec3f(v1.w));

	v0 = ClipSpaceToFramebufferSpace(v0);
	v1 = ClipSpaceToFramebufferSpace(v1);

	// vertex_t t0 = poly.vertices[0];
	// vertex_t t1 = poly.vertices[1];
	R_RasterizeLine(v0, v1, color);
}

void R_DrawLineQuad(vec3_t p0, vec3_t p1, vec3_t p2, vec3_t p3)
{
	renderer_t* rdr = GetRenderer();

	// vec3_t p0 = pos;
	// vec3_t p1 = vec3(pos.x+size.x, pos.y, pos.z);
	// vec3_t p2 = vec3(pos.x+size.x, pos.y+size.y, pos.z);
	// vec3_t p3 = vec3(pos.x, pos.y+size.y, pos.z);
	R_DrawLine(p0, p1, rdr->state.color);
	R_DrawLine(p1, p2, rdr->state.color);
	R_DrawLine(p2, p3, rdr->state.color);
	R_DrawLine(p3, p0, rdr->state.color);
}

// void R_DrawFlatLineQuad(vec3_t p0, vec3_t p0, vec3_t size)
// {
// 	renderer_t* rdr = GetRenderer();

// 	vec3_t p0 = pos;
// 	vec3_t p1 = vec3(pos.x+size.x, pos.y, pos.z);
// 	vec3_t p2 = vec3(pos.x+size.x, pos.y+size.y, pos.z);
// 	vec3_t p3 = vec3(pos.x, pos.y+size.y, pos.z);
// 	R_DrawLine(p0, p1, rdr->state.color);
// 	R_DrawLine(p1, p2, rdr->state.color);
// 	R_DrawLine(p2, p3, rdr->state.color);
// 	R_DrawLine(p3, p0, rdr->state.color);
// }

void R_DrawTriangle(mvertex_t in0, mvertex_t in1, mvertex_t in2, color_t color)
{
	renderer_t* rdr = GetRenderer();

	// vertex_t v0 = MVertexToVertex(in0);
	// vertex_t v1 = MVertexToVertex(in1);
	// vertex_t v2 = MVertexToVertex(in2);

	// R_DrawLine(in0.pos, add3(in0.pos, mul3f(in0.normal, 0.2f)), 0xFF0000);
	// R_DrawLine(in1.pos, add3(in1.pos, mul3f(in1.normal, 0.2f)), 0xFF0000);
	// R_DrawLine(in2.pos, add3(in2.pos, mul3f(in2.normal, 0.2f)), 0xFF0000);

	// R_DrawPoint(in0.pos, 0x00FF00);
	// R_DrawPoint(in1.pos, 0x00FF00);
	// R_DrawPoint(in2.pos, 0x00FF00);

	// World Transform
	// in0.pos = R_RotateVector3(in0.pos, __rRotation);
	// in1.pos = R_RotateVector3(in1.pos, __rRotation);
	// in2.pos = R_RotateVector3(in2.pos, __rRotation);
	// in0.normal = R_RotateVector3(in0.normal, __rRotation);
	// in1.normal = R_RotateVector3(in1.normal, __rRotation);
	// in2.normal = R_RotateVector3(in2.normal, __rRotation);

	// in0.pos = mul3(in0.pos, __rScale);
	// in1.pos = mul3(in1.pos, __rScale);
	// in2.pos = mul3(in2.pos, __rScale);
	
	// in0.pos = add3(in0.pos, __rTranslation);
	// in1.pos = add3(in1.pos, __rTranslation);
	// in2.pos = add3(in2.pos, __rTranslation);

	in0.pos = R_WorldTransform(in0.pos);
	in1.pos = R_WorldTransform(in1.pos);
	in2.pos = R_WorldTransform(in2.pos);

	// bool_t isBackface = dot3(in0.normal, sub3(in0.pos, __rCamera.pos)) >= 0.0f;
	// if (isBackface) {
	// 	return;
	// }

	// Lighting
	// Gouraud shading
	// Do the lighting before the camera transformations, everything in world space
	if (R_IsEnabled(R_LIGHTING)) {	
		in0.color = mul3(in0.color, R_LightVertex(in0));
		in1.color = mul3(in1.color, R_LightVertex(in1));
		in2.color = mul3(in2.color, R_LightVertex(in2));
	}

	// Camera Transform
	// vec3_t cameraTranslation = neg3(__rCamera.pos);
	// in0.pos = add3(in0.pos, cameraTranslation);
	// in1.pos = add3(in1.pos, cameraTranslation);
	// in2.pos = add3(in2.pos, cameraTranslation);

	// vec3_t cameraRotation = neg3(__rCamera.rotation);
	// in0.pos = R_RotateVec3Z(in0.pos, cameraRotation.z);
	// in0.pos = R_RotateVec3X(in0.pos, cameraRotation.x);
	// in1.pos = R_RotateVec3Z(in1.pos, cameraRotation.z);
	// in1.pos = R_RotateVec3X(in1.pos, cameraRotation.x);
	// in2.pos = R_RotateVec3Z(in2.pos, cameraRotation.z);
	// in2.pos = R_RotateVec3X(in2.pos, cameraRotation.x);
	// in0.normal = R_RotateVec3Z(in0.normal, cameraRotation.z);
	// in0.normal = R_RotateVec3X(in0.normal, cameraRotation.x);
	// in1.normal = R_RotateVec3Z(in1.normal, cameraRotation.z);
	// in1.normal = R_RotateVec3X(in1.normal, cameraRotation.x);
	// in2.normal = R_RotateVec3Z(in2.normal, cameraRotation.z);
	// in2.normal = R_RotateVec3X(in2.normal, cameraRotation.x);

	in0.pos = R_CameraTransform(in0.pos);
	in1.pos = R_CameraTransform(in1.pos);
	in2.pos = R_CameraTransform(in2.pos);

	// Projection transform
	vertex_t v0;
	vertex_t v1;
	vertex_t v2;

	if (R_IsEnabled(R_PERSPECTIVE_PROJECTION)) {
		v0 = R_PerspectiveTransform__(in0);
		v1 = R_PerspectiveTransform__(in1);
		v2 = R_PerspectiveTransform__(in2);
	} else {
		v0 = MVertexToVertex(in0);
		v1 = MVertexToVertex(in1);
		v2 = MVertexToVertex(in2);
	}

	// float isBackface = TriangleArea(in0.pos.xy, in1.pos.xy, in2.pos.xy) <= 0.0f;
	// bool_t isBackface = ((in1.pos.x-in0.pos.x) * (in2.pos.y-in0.pos.y) - (in2.pos.x-in0.pos.x) * (in1.pos.y-in0.pos.y)) <= 0.0f;
	// if (isBackface) {
	// 	return;
	// }

	// v0.pos.w = 1.0f;
	// v1.pos.w = 1.0f;
	// v2.pos.w = 1.0f;

	// Screen clipping
	polygon_t poly = {.vertices={v0, v1, v2}, .count=3};
	poly = R_ClipPolygonWithPlane(poly, PLANE_X0);
	poly = R_ClipPolygonWithPlane(poly, PLANE_X1);
	poly = R_ClipPolygonWithPlane(poly, PLANE_Y0);
	poly = R_ClipPolygonWithPlane(poly, PLANE_Y1);
	poly = R_ClipPolygonWithPlane(poly, PLANE_Z0);
	poly = R_ClipPolygonWithPlane(poly, PLANE_Z1);

	// Rasterize loop
	for (int vi=0; vi<(poly.count-2); ++vi) {
		vertex_t t0 = poly.vertices[0];
		vertex_t t1 = poly.vertices[vi+1];
		vertex_t t2 = poly.vertices[vi+2];

		if (rdr->scanlineRasterization) {
			R_RasterizeScanlineTriangle(t0, t1, t2, color);
		} else {
			R_RasterizeTriangle(t0, t1, t2, color);
		}
	}

	// R_RasterizeTriangle(v0, v1, v2, color);
}

void R_DrawLineTriangle(mvertex_t in0, mvertex_t in1, mvertex_t in2, color_t color)
{
	vertex_t v0 = R_TransformAndProject(in0);
	vertex_t v1 = R_TransformAndProject(in1);
	vertex_t v2 = R_TransformAndProject(in2);

	polygon_t poly = {.vertices={v0, v1, v2}, .count=3};
	poly = R_ClipPolygonWithPlane(poly, PLANE_X0);
	poly = R_ClipPolygonWithPlane(poly, PLANE_X1);
	poly = R_ClipPolygonWithPlane(poly, PLANE_Y0);
	poly = R_ClipPolygonWithPlane(poly, PLANE_Y1);
	poly = R_ClipPolygonWithPlane(poly, PLANE_Z0);
	poly = R_ClipPolygonWithPlane(poly, PLANE_Z1);

	for (int vi=0; vi<(poly.count-2); ++vi) {
		vertex_t t0 = poly.vertices[0];
		vertex_t t1 = poly.vertices[vi+1];
		vertex_t t2 = poly.vertices[vi+2];

		// R_RasterizeTriangle(t0, t1, t2, color);
		R_RasterizeLine(t0.pos, t1.pos, color);
		R_RasterizeLine(t1.pos, t2.pos, color);
		R_RasterizeLine(t0.pos, t2.pos, color);
	}
}

void R_DrawTriangles(mvertex_t* verts, int count, color_t color)
{
	assert(count % 3 == 0);

	// R_DrawLineTriangles(verts, count, 0xFFFFFF);

	for (int i=0; i<count; i+=3) {
		mvertex_t v0 = verts[i+0];
		mvertex_t v1 = verts[i+1];
		mvertex_t v2 = verts[i+2];

		R_DrawTriangle(v0, v1, v2, color);
	}
}

void R_DrawLineTriangles(mvertex_t* verts, int count, color_t color)
{
	assert(count % 3 == 0);

	// R_DrawLine(verts[0].pos.x, verts[0].pos.y, verts[1].pos.x, verts[1].pos.y, color);
	// R_DrawLine(verts[1].pos.x, verts[1].pos.y, verts[2].pos.x, verts[2].pos.y, color);
	// R_DrawLine(verts[2].pos.x, verts[2].pos.y, verts[0].pos.x, verts[0].pos.y, color);
	// for (int i=0; i<count; i+=3) {
	// 	for (int v=0; v<3; ++v) {
	// 		vec3_t v0 = verts[i+v].pos;
	// 		vec3_t v1 = verts[i + (v+1)%3].pos;
	// 		R_DrawLine(v0.x, v0.y, v1.x, v1.y, color);
	// 	}
	// }

	for (int i=0; i<count; i+=3) {
		mvertex_t v0 = verts[i+0];
		mvertex_t v1 = verts[i+1];
		mvertex_t v2 = verts[i+2];

		R_DrawLineTriangle(v0, v1, v2, color);
	}
}

void R_DrawQuads(mvertex_t* verts, int count, color_t color)
{
	assert(count % 4 == 0);

	for (int i=0; i<count; i+=4) {
		mvertex_t v0 = verts[i+0];
		mvertex_t v1 = verts[i+1];
		mvertex_t v2 = verts[i+2];
		mvertex_t v3 = verts[i+3];

		R_DrawTriangle(v0, v1, v2, color);
		R_DrawTriangle(v2, v3, v0, color);
	}
}

void R_DrawModel(model_t model, color_t color)
{
	renderer_t* rdr = GetRenderer();

	for (int mi=0; mi<model.meshCount; ++mi) {
		// R_Texture(NULL);
		if (model.meshes[mi].texture.texels) {
			R_Texture(&model.meshes[mi].texture);
		} else {
			R_Texture(NULL);
		}

		if (rdr->deferredRendering) {
			R_Drawcall(R_TRIANGLES, model.meshes[mi].vertices, model.meshes[mi].vertexCount, 0, 0);
		} else {
			R_DrawTriangles(model.meshes[mi].vertices, model.meshes[mi].vertexCount, color);
		}

#if 0
		for (int v=0; v<model.meshes[mi].vertexCount; ++v) {
			mvertex_t vert = model.meshes[mi].vertices[v];
			R_DrawLine(vert.pos, add3(vert.pos, mul3f(vert.normal, 0.1f)), 0xFF0000);
		}
#endif
	}
}

void R_DrawModelAsset(assetid_t asset)
{
	void* data = GetAsset(asset)->data;
	model_t model = *(model_t*)data;
	R_DrawModel(model, 0xFFFFFF);
}

void R_DrawLineModel(model_t model, color_t color)
{
	for (int mi=0; mi<model.meshCount; ++mi) {
		R_DrawLineTriangles(model.meshes[mi].vertices, model.meshes[mi].vertexCount, color);
	}
}

texture_t testTexture;
model_t wallModel;
model_t cornerModel;
model_t floorModel;
model_t wallLightModel;

void R_PerspectiveProjectionSetup()
{
	renderer_t* rdr = GetRenderer();
	float aspect = (float)rdr->displayResolution.w/(float)rdr->displayResolution.h;
	R_PerspectiveProjection(70, aspect, 0.1f, 100.0f);
}

void R_Init()
{
	
}

void RenderTestScene()
{
	static double prevTime;
	double time = time_get_ms();
	float delta = clamp((time - prevTime) / 1000.0f, 0, 0.5f);
	prevTime = time;

	// static texture_t texture;
	// if (!__rActiveTexture) {
	// 	__rActiveTexture = &texture;
	// 	texture.width = 32;
	// 	texture.height = 32;
	// 	texture.texels = sys_alloc_memory(texture.width*texture.height*sizeof(color_t));
	// 	// for (int i=0; i<texture.width*texture.height; ++i) {
	// 	// 	texture.texels[i] = rand() & 0xFF;
	// 	// }
	// 	for (int y=0; y<32; ++y) {
	// 		for (int x=0; x<32; ++x) {
	// 			// float r = rand() & 0xFF;
	// 			// texture.texels[y*32+x] = (int)(r*((float)y/32)) | (int)(r*(1.0f-(float)y/32))<<8;

	// 			// texture.texels[y*32+x] = 255*(y&1) | (255<<8)*(!(y&1)) | (255<<16)*(x&4);

	// 			texture.texels[y*32+x] = Color32((float)(31-x)/32, (float)(x)/32, (float)(y)/32, 0);
	// 		}
	// 	}
	// }

	renderer_t* rdr = GetRenderer();

	if (!testTexture.texels) {
		testTexture = R_LoadTexture("assets/metal2.bmp");
	}

	R_Texture(&testTexture);

	R_Clear();

	vidrect_t bufferRes = rdr->bufferResolution;
	for (int y=0; y<32; ++y) {
		for (int x=0; x<32; ++x) {
			rdr->framebuffer[(bufferRes.h-10-y) * bufferRes.w + (10+x)] = testTexture.texels[y*32+x];
		}
	}

	static int i = 0;
	int r = rand() & 0xFF;
	int g = rand() & 0xFF;
	int b = rand() & 0xFF;
	rdr->framebuffer[i] = (0xFF<<24) | (r<<16) | (g<<8) | (b<<0);
	++i;
	i %= (bufferRes.w*bufferRes.h);

	static float x = 0.0f;
	x += delta * 1.0f;
	R_SetTranslation(vec3(160, 120, 0));
	// R_DrawLine(cosf(x)*100, sinf(x)*100, cosf(x)*-100, sinf(x)*-100, 0x0000FF);
	R_SetTranslation(vec3(0, 0, 0));
	// R_DrawLine(120, 80, 220, 150, 0xFF0000);

	mvertex_t verts[] = {
		{vec3(-10.0f, -10.0f, 0)},
		{vec3(10.0f, 0.0f, 0)},
		{vec3(0.0f, 10.0f, 0)},

		{vec3(-5.0f, -5.0f, 0)},
		{vec3(5.0f, 0.0f, 0)},
		{vec3(0.0f, 5.0f, 0)},
	};

	for (int i=0; i<array_size(verts); ++i) {
		vec3_t v = verts[i].pos;
		verts[i].pos = vec3(cosf(x)*v.x + sinf(x)*v.y, cosf(x)*v.y - sinf(x)*v.x, 0);
		// verts[i].pos.x += 20;
		// verts[i].pos.y += 20;
	}

	R_SetTranslation(vec3(30, 30, 0));
	R_DrawLineTriangles(verts, 6, 0x00FFFF);

	mvertex_t verts2[] = {
		// {vec3(-28.0f, -20.0f, 0), .texcoord=vec2(0, 0), .color=vec3(1, 0, 0)},
		// {vec3(+48.0f, +0.0f, 0), .texcoord=vec2(1, 0), .color=vec3(0, 1, 0)},
		// {vec3(+12.0f, +28.0f, 0), .texcoord=vec2(1, 1), .color=vec3(0, 0, 1)},
		{vec3(-0.5f, -0.5f, 0), .texcoord=vec2(0, 0), .color=vec3(1, 1, 1)},
		{vec3(+0.5f, -0.5f, 0), .texcoord=vec2(1, 0), .color=vec3(1, 1, 1)},
		{vec3(+0.0f, +0.5f, 0), .texcoord=vec2(1, 1), .color=vec3(1, 1, 1)},
	};
	// vertex_t verts2[] = {
	// 	{vec3(-28.0f, -5.0f, 0)},
	// 	{vec3(+48.0f, +0.0f, 0)},
	// 	{vec3(+12.0f, +2.0f, 0)},
	// };

	R_SetTranslation(vec3(0.5f, 0.0f, 0));
	R_SetRotation(vec3(0, 0, x));
	R_SetScale(vec3f(2.0f));
	R_DrawTriangles(verts2, 3, 0xFF8888);

	// R_BlitPixel(160, 120, Color32(1, 0, 1, 1));
}

void Render3DTestScene()
{
	static double prevTime;
	double time = time_get_ms();
	float delta = clamp((time - prevTime) / 1000.0f, 0, 0.5f);
	prevTime = time;

	if (!testTexture.texels) {
		testTexture = R_LoadTexture("assets/metal2.bmp");
	}

	R_Texture(&testTexture);

	R_Clear();

	static float x = 0.0f;
	x += delta * 1.0f;

	mvertex_t verts2[] = {
		{vec3(-0.5f, +0.5f, -0.5f), .texcoord=vec2(0, 0), /*.color=vec3(1, 0, 0)},*/ .color=vec3(1, 1, 1)},
		{vec3(+0.5f, +0.5f, -0.5f), .texcoord=vec2(1, 0), /*.color=vec3(0, 1, 0)},*/ .color=vec3(1, 1, 1)},
		{vec3(+0.5f, +0.5f, +0.5f), .texcoord=vec2(1, 1), /*.color=vec3(0, 0, 1)},*/ .color=vec3(1, 1, 1)},
		{vec3(-0.5f, +0.5f, +0.5f), .texcoord=vec2(0, 1), /*.color=vec3(1, 0, 1)},*/ .color=vec3(1, 1, 1)},
		{vec3(+0.5f, +0.5f, -0.5f), .texcoord=vec2(0, 0), /*.color=vec3(1, 0, 0)},*/ .color=vec3(1, 1, 1)},
		{vec3(+0.5f, -0.5f, -0.5f), .texcoord=vec2(1, 0), /*.color=vec3(0, 1, 0)},*/ .color=vec3(1, 1, 1)},
		{vec3(+0.5f, -0.5f, +0.5f), .texcoord=vec2(1, 1), /*.color=vec3(0, 0, 1)},*/ .color=vec3(1, 1, 1)},
		{vec3(+0.5f, +0.5f, +0.5f), .texcoord=vec2(0, 1), /*.color=vec3(1, 0, 1)},*/ .color=vec3(1, 1, 1)},
		{vec3(-0.5f, -0.5f, -0.5f), .texcoord=vec2(0, 0), /*.color=vec3(1, 0, 0)},*/ .color=vec3(1, 1, 1)},
		{vec3(-0.5f, +0.5f, -0.5f), .texcoord=vec2(1, 0), /*.color=vec3(0, 1, 0)},*/ .color=vec3(1, 1, 1)},
		{vec3(-0.5f, +0.5f, +0.5f), .texcoord=vec2(1, 1), /*.color=vec3(0, 0, 1)},*/ .color=vec3(1, 1, 1)},
		{vec3(-0.5f, -0.5f, +0.5f), .texcoord=vec2(0, 1), /*.color=vec3(1, 0, 1)},*/ .color=vec3(1, 1, 1)},
	};

	// R_Projection(R_PERSPECTIVE);
	R_PerspectiveProjectionSetup();

	R_SetTranslation(vec3(0.0f, 1.0f - (sinf(x) * 0.5f), 0.0));
	R_SetRotation(vec3(0, x, 0));
	// R_SetRotation(vec3(0, -0.5, 0));
	R_SetScale(vec3f(0.5f));
	R_DrawQuads(verts2, 12, 0xFF8888);
	// R_DrawTriangles(verts2, 3, 0xFF8888);
}

void RenderTestWallPanel()
{
	state_t* state = GetState();

	R_Texture(&testTexture);

	static float x = 0.0f;
	x += state->deltaTime * 1.0f;

	mvertex_t verts2[] = {
		{vec3(-0.5f, -0.5f, +0.5f), .texcoord=vec2(0, 0), /*.color=vec3(1, 0, 0)},*/ .color=vec3(1, 1, 1), .normal=vec3(0, 0, 1)},
		{vec3(+0.5f, -0.5f, +0.5f), .texcoord=vec2(1, 0), /*.color=vec3(0, 1, 0)},*/ .color=vec3(1, 1, 1), .normal=vec3(0, 0, 1)},
		{vec3(+0.5f, +0.5f, +0.5f), .texcoord=vec2(1, 1), /*.color=vec3(0, 0, 1)},*/ .color=vec3(1, 1, 1), .normal=vec3(0, 0, 1)},
		{vec3(-0.5f, +0.5f, +0.5f), .texcoord=vec2(0, 1), /*.color=vec3(1, 0, 1)},*/ .color=vec3(1, 1, 1), .normal=vec3(0, 0, 1)},

		{vec3(+0.5f, -0.5f, +0.5f), .texcoord=vec2(0, 0), /*.color=vec3(1, 0, 0)},*/ .color=vec3(1, 1, 1), .normal=vec3(1, 0, 0)},
		{vec3(+0.5f, -0.5f, -0.5f), .texcoord=vec2(1, 0), /*.color=vec3(0, 1, 0)},*/ .color=vec3(1, 1, 1), .normal=vec3(1, 0, 0)},
		{vec3(+0.5f, +0.5f, -0.5f), .texcoord=vec2(1, 1), /*.color=vec3(0, 0, 1)},*/ .color=vec3(1, 1, 1), .normal=vec3(1, 0, 0)},
		{vec3(+0.5f, +0.5f, +0.5f), .texcoord=vec2(0, 1), /*.color=vec3(1, 0, 1)},*/ .color=vec3(1, 1, 1), .normal=vec3(1, 0, 0)},

		{vec3(-0.5f, -0.5f, -0.5f), .texcoord=vec2(0, 0), /*.color=vec3(1, 0, 0)},*/ .color=vec3(1, 1, 1), .normal=vec3(-1, 0, 0)},
		{vec3(-0.5f, -0.5f, +0.5f), .texcoord=vec2(1, 0), /*.color=vec3(0, 1, 0)},*/ .color=vec3(1, 1, 1), .normal=vec3(-1, 0, 0)},
		{vec3(-0.5f, +0.5f, +0.5f), .texcoord=vec2(1, 1), /*.color=vec3(0, 0, 1)},*/ .color=vec3(1, 1, 1), .normal=vec3(-1, 0, 0)},
		{vec3(-0.5f, +0.5f, -0.5f), .texcoord=vec2(0, 1), /*.color=vec3(1, 0, 1)},*/ .color=vec3(1, 1, 1), .normal=vec3(-1, 0, 0)},
	};

	// R_Projection(R_PERSPECTIVE);
	R_PerspectiveProjectionSetup();

	R_SetTranslation(vec3(4.5f, 4.5f, 0.0f));
	R_SetRotation(vec3(0, 0, x));
	// R_SetRotation(vec3(0, -0.5, 0));
	R_SetScale(vec3f(1));
	R_DrawQuads(verts2, 12, 0xFFAA88);

	R_DrawModel(wallModel, 0xFFFFFF);

	// R_SetTranslation(vec3(32.0f, 4.0f, 0.0f));
	// asset_t* wallCorner = GetAsset("wall_corner.glb");
	// if (wallCorner) {
	// 	R_DrawModel(wallCorner->model, 0xFFFFFF);
	// }
}

void Render3DModelTestScene()
{
	state_t* state = GetState();

	static double prevTime;
	double time = time_get_ms();
	float delta = clamp((time - prevTime) / 1000.0f, 0, 0.5f);
	prevTime = time;

	R_SetCamera(vec3(32, 0, 1), vec3(0, 0, 0));
	
	RenderTestWallPanel();
	

	// {
	// 	R_SetTranslation(vec3(0.0f, 0.0, -0.7f));
		// R_SetRotation(vec3(0, 0.0f + sinf(x)*0.2f, 0));
	// 	R_DrawQuads(verts2, 4, 0xFF8888);
	// }

	// R_DrawLineTriangles(state->cryoMesh.vertices, state->cryoMesh.vertexCount, 0xFF8888);
	// R_DrawModel(state->testboxModel, 0xFF8888);
	// R_DrawModel(state->cryoModel, 0xFF8888);
	// R_DrawModel(state->corridorDefaultModel, 0xFF8888);

	// R_DrawModel(wallModel, 0xFF8888);
	// R_DrawModel(floorModel, 0xFF8888);
	
}

void R_DrawRoomPortals(room_t* room);

void R_DrawRoom(room_t* room)
{
	R_Disable(R_LIGHTING);
	for (int y=0; y<room->size.y; ++y) {
		for (int x=0; x<room->size.x; ++x) {
			tile_t tile = room->tiles[y*room->size.x + x];
			vec3_t tilePos = vec3(room->pos.x + x, room->pos.y + y, 0);

			if (tile.flags & TILE_WALL_LIGHT) {
				// R_SetRotation(vec3(-1.0f, 0, tile.rotation));
				// R_SetTranslation(vec3(wx, wy - 0.3f, 0.5f + 1.9f));

				color_t lightColor = 0xFFAA88;
				float rotation = PI/4 * tile.rotation;
				tilePos = add3(tilePos, vec3(0.5f, 0.5f, 0));

				R_SetTranslation(tilePos);
				R_SetRotation(vec3(0.0f, 0, rotation));
				R_DrawModel(wallLightModel, 0xFFFFFF);

				vec3_t lightOffset = vec3(0.0f, -0.3f, 2.4f);
				lightOffset = R_RotateVec3Z(lightOffset, rotation);
				R_Light(add3(vec3(tilePos.x, tilePos.y, 0), lightOffset), lightColor, 1.5f /*1.0f + (sinf(time*2)*0.5f)*/);

				// R_SetTranslation(vec3f(0));
				// R_SetRotation(vec3f(0));
				// R_DrawPoint(add3(vec3(tilePos.x, tilePos.y, 0), lightOffset), 0xFF0000);
			}
		}
	}

	// if (GetSys()->mode == MODE_GAME) {
		R_Enable(R_LIGHTING);
	// }

	// R_ResetTransform();

	for (int y=0; y<room->size.y; ++y) {
		for (int x=0; x<room->size.x; ++x) {
			tile_t tile = room->tiles[y*room->size.x + x];
			vec3_t tilePos = vec3(room->pos.x + x, room->pos.y + y, 0);

			R_SetTranslation(add3(tilePos, vec3(0.5f, 0.5f, 0)));

			if (tile.type==TILE_FLOOR || tile.type==TILE_WALL_CONVEX_CORNER) {
				R_SetRotation(vec3(0, 0, 0));
				R_DrawModel(floorModel, 0xFFFFFF);

				R_SetRotation(vec3(PI, 0, 0));
				R_SetTranslation(add3(tilePos, vec3(0.5f, 0.5f, 2.6f)));
				R_DrawModel(floorModel, 0xFFFFFF);
			}

			if (tile.type == TILE_WALL) {
				R_SetTranslation(add3(tilePos, vec3(0.5f, 0.5f, 0)));
				R_SetRotation(vec3(0, 0, PI/4 * tile.rotation));
				// R_DrawModel(wallModel, 0xFFFFFF);
				R_DrawModelAsset(ASSET_WALL_WITH_BEAM);
			}

			if (tile.type == TILE_WALL_CORNER) {
				R_SetRotation(vec3(0, 0, PI/4 * tile.rotation));
				R_DrawModel(cornerModel, 0xFFFFFF);
			}

			if (tile.type == TILE_WALL_CONVEX_CORNER) {
				// R_SetRotation(vec3(0, 0, 0));
				// R_DrawModel(floorModel, 0xFFFFFF);
				R_SetTranslation(add3(tilePos, vec3(0.5f, 0.5f, 0)));

				R_SetRotation(vec3(0, 0, PI/4 * tile.rotation));
				R_DrawModelAsset(ASSET_WALL_CONVEX_CORNER);
			}
		}
	}
}

void R_DrawRoomPortals(room_t* room)
{
	for (int i=0; i<room->portalCount; ++i) {
		portal_t* portal = room->portals + i;
		room_t* portalRoom = &GetState()->level->rooms[portal->room];
		R_DrawRoom(portalRoom);
	}
}

void GenTempModels()
{
	if (!wallModel.meshes) {
		// Assume all those static models need to be generated
		vec3_t p0 = vec3(0, 0, 0);
		vec3_t p1 = vec3(0, 0.5f, 0.3f);
		vec3_t p2 = vec3(0, 0.8f, 1.3f);
		vec3_t p3 = vec3(0, 0.5f, 2.3f);
		vec3_t p4 = vec3(0, 0.0f, 2.6f);

		// Wall
		mvertex_t vertices[] = {
			{vec3(-0.5f, -0.5f + p0.y, p0.z), .texcoord=vec2(0, 0), .color=vec3f(1)},
			{vec3(+0.5f, -0.5f + p0.y, p0.z), .texcoord=vec2(1, 0), .color=vec3f(1)},
			{vec3(+0.5f, -0.5f + p1.y, p1.z), .texcoord=vec2(1, 1), .color=vec3f(1)},
			{vec3(-0.5f, -0.5f + p1.y, p1.z), .texcoord=vec2(0, 1), .color=vec3f(1)},

			{vec3(-0.5f, -0.5f + p1.y, p1.z), .texcoord=vec2(0, 0), .color=vec3f(1)},
			{vec3(+0.5f, -0.5f + p1.y, p1.z), .texcoord=vec2(1, 0), .color=vec3f(1)},
			{vec3(+0.5f, -0.5f + p2.y, p2.z), .texcoord=vec2(1, 1), .color=vec3f(1)},
			{vec3(-0.5f, -0.5f + p2.y, p2.z), .texcoord=vec2(0, 1), .color=vec3f(1)},

			{vec3(-0.5f, -0.5f + p2.y, p2.z), .texcoord=vec2(0, 0), .color=vec3f(1)},
			{vec3(+0.5f, -0.5f + p2.y, p2.z), .texcoord=vec2(1, 0), .color=vec3f(1)},
			{vec3(+0.5f, -0.5f + p3.y, p3.z), .texcoord=vec2(1, 1), .color=vec3f(1)},
			{vec3(-0.5f, -0.5f + p3.y, p3.z), .texcoord=vec2(0, 1), .color=vec3f(1)},

			{vec3(-0.5f, -0.5f + p3.y, p3.z), .texcoord=vec2(0, 0), .color=vec3f(1)},
			{vec3(+0.5f, -0.5f + p3.y, p3.z), .texcoord=vec2(1, 0), .color=vec3f(1)},
			{vec3(+0.5f, -0.5f + p4.y, p4.z), .texcoord=vec2(1, 1), .color=vec3f(1)},
			{vec3(-0.5f, -0.5f + p4.y, p4.z), .texcoord=vec2(0, 1), .color=vec3f(1)},
			// {vec3(-0.5f, -0.25f + p3.y, p3.z-0.15f), .texcoord=vec2(0, 0), .color=vec3f(1)},
			// {vec3(+0.0f, -0.25f + p3.y, p3.z-0.15f), .texcoord=vec2(1, 0), .color=vec3f(1)},
			// {vec3(+0.0f, -0.25f + p4.y, p4.z-0.15f), .texcoord=vec2(1, 1), .color=vec3f(1)},
			// {vec3(-0.5f, -0.25f + p4.y, p4.z-0.15f), .texcoord=vec2(0, 1), .color=vec3f(1)},

			// {vec3(-0.0f, -0.25f + p3.y, p3.z-0.15f), .texcoord=vec2(0, 0), .color=vec3f(1)},
			// {vec3(+0.5f, -0.25f + p3.y, p3.z-0.15f), .texcoord=vec2(1, 0), .color=vec3f(1)},
			// {vec3(+0.5f, -0.25f + p4.y, p4.z-0.15f), .texcoord=vec2(1, 1), .color=vec3f(1)},
			// {vec3(-0.0f, -0.25f + p4.y, p4.z-0.15f), .texcoord=vec2(0, 1), .color=vec3f(1)},

			// {vec3(-0.5f, -0.25f + p3.y, p3.z-0.15f), .texcoord=vec2(0, 0), .color=vec3f(1)},
			// {vec3(+0.0f, -0.25f + p3.y, p3.z-0.15f), .texcoord=vec2(1, 0), .color=vec3f(1)},
			// {vec3(+0.0f, -0.25f + p4.y, p4.z-0.15f), .texcoord=vec2(1, 1), .color=vec3f(1)},
			// {vec3(-0.5f, -0.25f + p4.y, p4.z-0.15f), .texcoord=vec2(0, 1), .color=vec3f(1)},

			// {vec3(-0.0f, -0.25f + p3.y, p3.z-0.15f), .texcoord=vec2(0, 0), .color=vec3f(1)},
			// {vec3(+0.5f, -0.25f + p3.y, p3.z-0.15f), .texcoord=vec2(1, 0), .color=vec3f(1)},
			// {vec3(+0.5f, -0.25f + p4.y, p4.z-0.15f), .texcoord=vec2(1, 1), .color=vec3f(1)},
			// {vec3(-0.0f, -0.25f + p4.y, p4.z-0.15f), .texcoord=vec2(0, 1), .color=vec3f(1)},
		};
		wallModel = GenerateModelFromQuads(vertices, array_size(vertices)/4, "assets/metal2.bmp");

		// Corner
		mvertex_t cornerVertices[] = {
			{vec3(+0.5f + -0.0f, -0.5f + p0.y, p0.z), .texcoord=vec2(0.5f, 0), .color=vec3f(1)},
			{vec3(+0.5f + +0.0f, -0.5f + p0.y, p0.z), .texcoord=vec2(0.5f, 0), .color=vec3f(1)},
			{vec3(+0.5f + +0.0f, -0.5f + p1.y, p1.z), .texcoord=vec2(1, 1), .color=vec3f(1)},
			{vec3(+0.5f + -0.5f, -0.5f + p0.y, p1.z), .texcoord=vec2(0, 1), .color=vec3f(1)},

			{vec3(+0.5f + -p1.y, -0.5f + 0.0f, p1.z), .texcoord=vec2(0, 0), .color=vec3f(1)},
			{vec3(+0.5f + +0.0f, -0.5f + p1.y, p1.z), .texcoord=vec2(1, 0), .color=vec3f(1)},
			{vec3(+0.5f + +0.0f, -0.5f + p2.y, p2.z), .texcoord=vec2(1, 1), .color=vec3f(1)},
			{vec3(+0.5f + -p2.y, -0.5f + 0.0f, p2.z), .texcoord=vec2(0, 1), .color=vec3f(1)},

			{vec3(+0.5f + -p2.y, -0.5f + 0.0f, p2.z), .texcoord=vec2(0, 0), .color=vec3f(1)},
			{vec3(+0.5f + +0.0f, -0.5f + p2.y, p2.z), .texcoord=vec2(1, 0), .color=vec3f(1)},
			{vec3(+0.5f + +0.0f, -0.5f + p3.y, p3.z), .texcoord=vec2(1, 1), .color=vec3f(1)},
			{vec3(+0.5f + -p3.y, -0.5f + 0.0f, p3.z), .texcoord=vec2(0, 1), .color=vec3f(1)},

			{vec3(+0.5f + -p3.y, -0.5f + 0.0f, p3.z), .texcoord=vec2(0, 0), .color=vec3f(1)},
			{vec3(+0.5f + +0.0f, -0.5f + p3.y, p3.z), .texcoord=vec2(1, 0), .color=vec3f(1)},
			{vec3(+0.5f + +0.0f, -0.5f + p4.y, p4.z), .texcoord=vec2(0.5f, 1), .color=vec3f(1)},
			{vec3(+0.5f + -0.0f, -0.5f + p4.y, p4.z), .texcoord=vec2(0.5f, 1), .color=vec3f(1)},
		};
		cornerModel = GenerateModelFromQuads(cornerVertices, array_size(vertices)/4, "assets/metal4.bmp");

		// Floor
		mvertex_t floorVertices[] = {
			{vec3(-0.5f, -0.5f, 0.0f), .texcoord=vec2(0, 0), .color=vec3f(1)},
			{vec3(+0.5f, -0.5f, 0.0f), .texcoord=vec2(1, 0), .color=vec3f(1)},
			{vec3(+0.5f, +0.5f, 0.0f), .texcoord=vec2(1, 1), .color=vec3f(1)},
			{vec3(-0.5f, +0.5f, 0.0f), .texcoord=vec2(0, 1), .color=vec3f(1)},
		};
		floorModel = GenerateModelFromQuads(floorVertices, array_size(floorVertices)/4, "assets/metal3.bmp");

		// Wall light
		p0 = vec3(-0.3f, 0, -0.1f);
		p1 = vec3(+0.3f, 0, -0.1f);
		p2 = vec3(+0.3f, 0, +0.1f);
		p3 = vec3(-0.3f, 0, +0.1f);
		float wr = 0.3f;
		float hr = 0.1f;
		float d = 0.1f;
		mvertex_t vWallLight[] = {
			{vec3(p0.x, p0.y, p0.z), .texcoord=vec2(0, 0), .color=vec3f(1)},
			{vec3(p1.x, p1.y, p1.z), .texcoord=vec2(1, 0), .color=vec3f(1)},
			{vec3(p2.x, p2.y, p2.z), .texcoord=vec2(1, 1), .color=vec3f(1)},
			{vec3(p3.x, p3.y, p3.z), .texcoord=vec2(0, 1), .color=vec3f(1)},

			{vec3(wr, 0, -hr), .texcoord=vec2(0, 0), .color=vec3f(1)},
			{vec3(wr, d, -hr), .texcoord=vec2(1, 0), .color=vec3f(1)},
			{vec3(wr, d, +hr), .texcoord=vec2(1, 1), .color=vec3f(1)},
			{vec3(wr, 0, +hr), .texcoord=vec2(0, 1), .color=vec3f(1)},

			{vec3(-wr, d, -hr), .texcoord=vec2(0, 0), .color=vec3f(1)},
			{vec3(-wr, 0, -hr), .texcoord=vec2(1, 0), .color=vec3f(1)},
			{vec3(-wr, 0, +hr), .texcoord=vec2(1, 1), .color=vec3f(1)},
			{vec3(-wr, d, +hr), .texcoord=vec2(0, 1), .color=vec3f(1)},

			{vec3(-wr, 0, hr), .texcoord=vec2(0, 0), .color=vec3f(1)},
			{vec3(+wr, 0, hr), .texcoord=vec2(1, 0), .color=vec3f(1)},
			{vec3(+wr, d, hr), .texcoord=vec2(1, 1), .color=vec3f(1)},
			{vec3(-wr, d, hr), .texcoord=vec2(0, 1), .color=vec3f(1)},

			{vec3(-wr, d, -hr), .texcoord=vec2(0, 0), .color=vec3f(1)},
			{vec3(+wr, d, -hr), .texcoord=vec2(1, 0), .color=vec3f(1)},
			{vec3(+wr, 0, -hr), .texcoord=vec2(1, 1), .color=vec3f(1)},
			{vec3(-wr, 0, -hr), .texcoord=vec2(0, 1), .color=vec3f(1)},
		};
		for (int i=0; i<array_size(vWallLight); ++i) {
			vWallLight[i].pos = R_RotateVector3(vWallLight[i].pos, vec3(-1.0f, 0, 0));
			vWallLight[i].pos = add3(vWallLight[i].pos, vec3(0, -0.3, 2.4f));
		}
		wallLightModel = GenerateModelFromQuads(vWallLight, array_size(vWallLight)/4, NULL);
	}


	if (!testTexture.texels) {
		testTexture = R_LoadTexture("assets/metal2.bmp");
	}
}

void RenderWorld()
{
	state_t* state = GetState();
	game_t* game = &state->game;
	sys_t* sys = GetSys();
	float time = state->gameTime;

	// print("%f, %f, %f \n", game->playerRotation.x, game->playerRotation.y, game->playerRotation.z);
	// R_SetCamera(vec3(32, 2 + sinf(state->gameTime)*1, 1.5f), vec3(0.0f, 0.2f, 0));

	// R_EnableLighting(FALSE);
	// for (int wy=0; wy<LEVEL_GRID_SIZE; ++wy) {
	// 	for (int wx=0; wx<LEVEL_GRID_SIZE; ++wx) {
	// 		tile_t tile = game->tiles[wy*LEVEL_GRID_SIZE + wx];
	// 		if (tile.flags & TILE_WALL_LIGHT) {
	// 			// R_SetRotation(vec3(-1.0f, 0, tile.rotation));
	// 			// R_SetTranslation(vec3(wx, wy - 0.3f, 0.5f + 1.9f));

	// 			color_t lightColor = 0xFFAA88;

	// 			R_SetRotation(vec3(0.0f, 0, tile.rotation));
	// 			R_SetTranslation(vec3(wx, wy, 0));
	// 			R_DrawModel(wallLightModel, 0xFFFFFF);

	// 			vec3_t lightOffset = vec3(0, -0.3f, 2.4f);
	// 			lightOffset = R_RotateVec3Z(lightOffset, tile.rotation);
	// 			R_Light(add3(vec3(wx, wy, 0), lightOffset), lightColor, 1.5f /*1.0f + (sinf(time*2)*0.5f)*/);
	// 		}
	// 	}
	// }

	// R_EnableLighting(TRUE);

	R_PerspectiveProjectionSetup();
	R_Enable(R_DEPTHBUFFER);

	GenTempModels();

	// RenderTestWallPanel();

	R_SetScale(vec3f(0.5f));
	R_Enable(R_LIGHTING);

	R_SetRotation(vec3(/*-PI/4*/0, 0, state->gameTime));
	// R_SetRotation(vec3(/*-PI/4*/0, 0, 0));

	// R_SetTranslation(vec3(4.5f, 4.5f, 1.0f));
	// R_SetRotation(vec3(/*-PI/4*/0, 0, state->gameTime));
	// R_DrawModelAsset(ASSET_BUNNY);

	R_SetScale(vec3f(8));
	R_SetTranslation(vec3(5.5f, 4.5f, 1.0f));
	R_DrawModelAsset(ASSET_COMPUTER);

	// R_SetScale(vec3f(8));
	// R_SetTranslation(vec3(4.5f, 5.5f, 1.0f));
	// R_DrawModelAsset(ASSET_COMPUTER_GLB);

	// R_SetScale(vec3f(0.5f));
	// R_SetTranslation(vec3(5.5f, 5.5f, 1.0f));
	// R_SetRotation(vec3(/*-PI/4*/0, 0, state->gameTime));
	// R_DrawModelAsset(ASSET_TEAPOT_OBJ);

	R_SetScale(vec3f(0.5));
	R_SetTranslation(vec3(7.5f, 4.5f, 1.0f));
	R_DrawModelAsset(ASSET_CUBETEST);

	R_SetScale(vec3f(1));

	// R_SetTranslation(vec3(0, -0.5f, -2));
	// R_SetTranslation(vec3(0.0f, -0.5f, -1.5f - (sinf(x) * 0.5f)));
	// R_DrawModel(floorModel, 0xFF8888);

	
	#if 0
	R_SetTranslation(vec3(32, 3, 1));
	R_SetRotation(vec3(0, 0, 0));
	R_SetScale(vec3f(1));

	color_t worldTint = 0xFFFFFF; //0xFF8888
	for (int wy=0; wy<LEVEL_GRID_SIZE; ++wy) {
		for (int wx=0; wx<LEVEL_GRID_SIZE; ++wx) {
			tile_t tile = game->tiles[wy*LEVEL_GRID_SIZE + wx];

			if (tile.type == TILE_FLOOR) {
				R_SetRotation(vec3(0, 0, 0));
				R_SetTranslation(vec3(wx, wy, 0));
				R_DrawModel(floorModel, worldTint);

				R_SetRotation(vec3(PI, 0, 0));
				R_SetTranslation(vec3(wx, wy, 2.6f));
				R_DrawModel(floorModel, worldTint);

				// bool_t left = game->level[wy*LEVEL_GRID_SIZE + (wx-1)].type == TILE_FLOOR;
				// bool_t right = game->level[wy*LEVEL_GRID_SIZE + (wx+1)].type == TILE_FLOOR;
				// bool_t back = game->level[(wy-1)*LEVEL_GRID_SIZE + wx].type == TILE_FLOOR;
				// bool_t front = game->level[(wy+1)*LEVEL_GRID_SIZE + wx].type == TILE_FLOOR;
				// if (!left) {
				// 	R_SetTranslation(vec3(wx - 0.5f, wy, 0));
				// 	R_SetRotation(vec3(0, 0, -PI/2));
				// 	R_DrawModel(wallModel, worldTint);
				// 	if (!front) {
				// 		// Corner piece
				// 		R_SetTranslation(vec3(wx - 0.5f, wy + 0.5f, 0));
				// 		R_SetRotation(vec3(0, 0, 0));
				// 		R_DrawModel(cornerModel, worldTint);
				// 	}
				// 	if (!back) {
				// 		// Corner piece
				// 		R_SetTranslation(vec3(wx - 0.5f, wy - 0.5f, 0));
				// 		R_SetRotation(vec3(0, 0, -PIHALF));
				// 		R_DrawModel(cornerModel, worldTint);
				// 	}
				// }
				// if (!right) {
				// 	R_SetTranslation(vec3(wx + 0.5f, wy, 0));
				// 	R_SetRotation(vec3(0, 0, PI/2));
				// 	R_DrawModel(wallModel, worldTint);
				// 	if (!front) {
				// 		// Corner piece
				// 		R_SetTranslation(vec3(wx + 0.5f, wy + 0.5f, 0));
				// 		R_SetRotation(vec3(0, 0, PIHALF));
				// 		R_DrawModel(cornerModel, worldTint);
				// 	}
				// 	if (!back) {
				// 		// Corner piece
				// 		R_SetTranslation(vec3(wx + 0.5f, wy - 0.5f, 0));
				// 		R_SetRotation(vec3(0, 0, PI));
				// 		R_DrawModel(cornerModel, worldTint);
				// 	}
				// }
				// if (!back) {
				// 	R_SetTranslation(vec3(wx, wy - 0.5f, 0));
				// 	R_SetRotation(vec3(0, 0, PI));
				// 	R_DrawModel(wallModel, worldTint);
				// }
				// if (!front) {
				// 	R_SetTranslation(vec3(wx, wy + 0.5f, 0));
				// 	R_SetRotation(vec3(0, 0, 0));
				// 	R_DrawModel(wallModel, worldTint);
				// }
			}

			R_SetTranslation(vec3(wx, wy, 0));
			if (tile.flags & TILE_WALL_LEFT) {
				R_SetRotation(vec3(0, 0, -PI/2));
				R_DrawModel(wallModel, worldTint);
			}
			if (tile.flags & TILE_WALL_RIGHT) {
				R_SetRotation(vec3(0, 0, PI/2));
				R_DrawModel(wallModel, worldTint);
			}
			if (tile.flags & TILE_WALL_BACK) {
				R_SetRotation(vec3(0, 0, PI));
				R_DrawModel(wallModel, worldTint);
			}
			if (tile.flags & TILE_WALL_FRONT) {
				R_SetRotation(vec3(0, 0, 0));
				R_DrawModel(wallModel, worldTint);
			}

			if (tile.type == TILE_WALL_CORNER) {
				// R_SetTranslation(vec3(wx - 0.5f, wy + 0.5f, 0));
				R_SetRotation(vec3(0, 0, tile.rotation));
				R_DrawModel(cornerModel, worldTint);
			}

			if (tile.type == TILE_WALL_CONVEX_CORNER) {
				// R_SetTranslation(vec3(wx - 0.5f, wy + 0.5f, 0));
				asset_t* asset = GetAsset("wall_corner.glb");
				if (asset) {
				R_SetRotation(vec3(0, 0, tile.rotation));
					R_DrawModel(asset->model, worldTint);
				}
			}

			// if (tile.flags & TILE_WALL_LIGHT) {
			// 	// R_SetRotation(vec3(-1.0f, 0, tile.rotation));
			// 	// R_SetTranslation(vec3(wx, wy - 0.3f, 0.5f + 1.9f));
			// 	R_SetRotation(vec3(0.0f, 0, tile.rotation));
			// 	R_SetTranslation(vec3(wx, wy, 0));
			// 	R_DrawModel(wallLightModel, 0xFFFFFFFF);

			// 	R_Light(vec3(wx, wy, 0), 0xFFFFFFFF, 1.0f);
			// }
		}
	}
#endif


	level_t* level = state->level;
	for (int i=0; i<level->roomCount; ++i) {
		room_t* room = level->rooms + i;
		if (PointBoxIntersection2(game->playerPos.xy, point_to_vec2(room->pos), point_to_vec2(room->size))) {
			state->currentRoom = room;
		}
	}

	// Assume the first room is the right one FOR NOW
	if (sys->mode == MODE_GAME) {
		assert(state->level->roomCount);
		room_t* room = state->currentRoom;
		if (!room && state->level->roomCount) {
			room = state->level->rooms;
		}

		if (room) {
			R_DrawRoom(room);
			R_DrawRoomPortals(room);

			// R_ResetTransform();
			// R_Disable(R_DEPTHBUFFER);
			// vec3_t pos = vec3f2(point_to_vec2(room->worldOffset), 0);
			// vec3_t size = vec3f2(point_to_vec2(room->size), 0);
			// R_DrawLineQuad(pos, size);
		}
	} else {
		for (int i=0; i<level->roomCount; ++i) {
			room_t* room = level->rooms + i;
			R_DrawRoom(room);
		}
	}

	// Lights debug
	// R_SetTranslation(vec3(0, 0, 0));
	// R_SetRotation(vec3f(0));
	// for (int i=0; i<state->lightCount; ++i) {
	// 	R_DrawPoint(state->lights[i].pos, 0xFF00FF00);
	// }
}

void SimpleModelTest()
{
	game_t* game = &GetState()->game;

	R_SetCamera(vec3(game->playerPos.x, game->playerPos.y, game->playerPos.z + 1.5f), vec3(game->playerRotation.x, game->playerRotation.y, game->playerRotation.z));
	R_PerspectiveProjectionSetup();
	R_Enable(R_DEPTHBUFFER);
	GenTempModels();

	R_Disable(R_LIGHTING);
	R_SetTranslation(vec3f(0));
	R_SetRotation(vec3f(0));
	R_DrawModel(floorModel, 0xFFFFFF);
}

void R_StartFrame()
{
	state_t* state = GetState();
	clear_allocator(&state->renderer.vertexMemory);
	
	state->renderer.drawcallCount = 0;
	state->renderer.deferredRendering = TRUE;
	state->lightCount = 0;

	R_Clear();
	R_Color(0xFFFFFF);
}

// void R_RenderMenu()
// {

// }

// void R_RenderGame()
// {
	
// }

// void R_RenderEditor()
// {
	
// }

void R_RenderMenuFrame()
{
	renderer_t* rdr = GetRenderer();

	R_StartFrame();

	R_BlitFont(vec2(10, rdr->displayResolution.h - 16), strformat("Menu"));
	R_BlitFont(vec2(10, rdr->displayResolution.h - 32), strformat("Press (enter) to play"));
}

void R_RenderGameFrame()
{
	state_t* state = GetState();
	sys_t* sys = GetSys();
	game_t* game = &state->game;
	
	BeginProfiler(&state->clearFrameProfiler);
	R_StartFrame();
	EndProfiler(&state->clearFrameProfiler);

	R_Disable(R_LIGHTING);

	// R_SetCamera(vec3(0, 0, 0), vec3(0, 0, 0));
	// RenderTestScene();
	// Render3DTestScene();
	// Render3DModelTestScene();
	// SimpleModelTest();

	R_SetCamera(vec3(game->playerPos.x, game->playerPos.y, game->playerPos.z + 1.5f), vec3(game->playerRotation.x, game->playerRotation.y, game->playerRotation.z));

	BeginProfiler(&state->drawProfiler);
	RenderWorld();
	EndProfiler(&state->drawProfiler);

	// switch (sys->mode) {
	// 	case MODE_MENU:
	// 		R_RenderMenu();
	// 		break;
	// 	case MODE_GAME:
	// 		R_RenderGame();
	// 		break;
	// 	case MODE_EDITOR:
	// 		R_RenderEditor();
	// 		break;
	// }

	BeginProfiler(&state->vertexProfiler);
	R_VertexPipeline();
	EndProfiler(&state->vertexProfiler);

	BeginProfiler(&state->rasterProfiler);
	R_RasterPipeline();
	EndProfiler(&state->rasterProfiler);

#if 0
	renderer_t* rdr = GetRenderer();
	for (int y=0; y<rdr->cellGrid.h; ++y) {
		for (int x=0; x<rdr->cellGrid.w; ++x) {
			r_cell_t* cell = rdr->cells + (y*rdr->cellGrid.w + x);

			// vec4_t pos0 = { x*rdr->cellSize.w, y*rdr->cellSize.h, 0, 0 };
			// vec4_t pos1 = { x*rdr->cellSize.w + rdr->cellSize.w - 1, y*rdr->cellSize.h, 0, 0 };
			// vec4_t pos2 = { x*rdr->cellSize.w + rdr->cellSize.w - 1, y*rdr->cellSize.h+rdr->cellSize.h, 0, 0 };
			// vec4_t pos3 = { x*rdr->cellSize.w, y*rdr->cellSize.h+rdr->cellSize.h - 1, 0, 0 };
			vec4_t pos0 = { cell->rect.x, cell->rect.y, 0, 0 };
			vec4_t pos1 = { cell->rect.x1-1, cell->rect.y, 0, 0 };
			vec4_t pos2 = { cell->rect.x1-1, cell->rect.y1, 0, 0 };
			vec4_t pos3 = { cell->rect.x, cell->rect.y1-1, 0, 0 };
			color_t color = 0xFFFFFF;
			
			if (cell->primitiveCount) {
				color = 0x00FF00;
				if (cell->primitiveCount > 16) {
					color = 0x00FFFF;
				}
				if (cell->primitiveCount > 24) {
					color = 0x0055FF;
				}
			}

			R_RasterizeLine(pos0, pos1, color /*(pos0.x*4) + (250<<8)*/);
			R_RasterizeLine(pos1, pos2, color /*(pos0.x*4) + (250<<8)*/);
			R_RasterizeLine(pos2, pos3, color /*(pos0.x*4) + (250<<8)*/);
			R_RasterizeLine(pos3, pos0, color /*(pos0.x*4) + (250<<8)*/);

			R_BlitFont(add2(pos0.xy, vec2f(2)), strformat("%i", cell->primitiveCount));

			cell->primitiveCount = 0;
		}
	}
#endif

	// R_RasterizeLine(vec4(50, 50, 0, 0), vec4(100, 100, 0, 0), 0xFF00FF);

	// R_BlitFont(vec2(10, rdr->resolution.h - 16), strformat("fps %i", GetState()->fps));
	// R_BlitFont(vec2(10, renderer.resolution.h - 28), strformat("player %f, %f", state->game.playerPos.x, state->game.playerPos.y));
	
	// R_BlitFont(vec2(10, renderer.resolution.h - 16), "This is a game about being on a spaceship");

	// R_BlitFont(vec2(10, rdr->resolution.h - 16), strformat("cell size %i", sizeof(r_cell_t)));
}

void R_RenderEditorFrame()
{
	state_t* state = GetState();
	renderer_t* rdr = GetRenderer();
	editor_t* editor = GetEditor();

	R_StartFrame();

	R_SetCamera(
		vec3(editor->pos.x, editor->pos.y, editor->pos.z + 1.5f),
		// vec3f(0),
		vec3(editor->rotation.x, editor->rotation.y, editor->rotation.z)
		// vec3f(0)
	);

	R_PerspectiveProjectionSetup();
	R_Enable(R_DEPTHBUFFER);
	R_ResetTransform();

	// Grid
#if 0
	int radius = 16;
	point_t gridStart = {editor->pos.x - radius, editor->pos.y - radius};
	point_t gridEnd = {gridStart.x + radius*2, gridStart.y + radius*2};
	for (int y=gridStart.y; y<gridEnd.y; ++y) {
		for (int x=gridStart.x; x<gridEnd.x; ++x) {
			R_SetTranslation(vec3(x, y, 0));
			R_DrawLineQuad(vec3(0, 0, 0.1f), vec3f(1));
		}
	}
#endif

	R_ResetTransform();
	
	vec3_t mousePos = vec3f2(editor->mouseGroundPos, 0);
	R_DrawLine(mousePos, add3(mousePos, vec3(0,+0.2f, 0.1f)), 0x0000FF);
	R_DrawLine(mousePos, add3(mousePos, vec3(0,-0.2f, 0.1f)), 0x0000FF);
	R_DrawLine(mousePos, add3(mousePos, vec3(+0.2f,0, 0.1f)), 0x0000FF);
	R_DrawLine(mousePos, add3(mousePos, vec3(-0.2f,0, 0.1f)), 0x0000FF);

	mousePos.xy = floor2(mousePos.xy);
	mousePos.z = 0.1f;

	if (editor->activeDrag) {
		R_Color(0xFF0000);
		if (editor->mouseButton == MOUSE_RIGHT) {
			R_Color(0xFF);
		}

		// int xDir = editor->hotTile.x > editor->activeTile.x-1;
		// int yDir = editor->hotTile.y > editor->activeTile.y-1;
		
		vec3_t p =  {editor->dragMin.x, editor->dragMin.y, 0.1f};
		vec3_t p1 = {editor->dragMax.x, editor->dragMin.y, 0.1f};
		vec3_t p2 = {editor->dragMax.x, editor->dragMax.y, 0.1f};
		vec3_t p3 = {editor->dragMin.x, editor->dragMax.y, 0.1f};
		R_DrawLineQuad(p, p1, p2, p3);

		R_BlitFont(vec2(4, 4), strformat("%i, %i", editor->dragMax.x-editor->dragMin.x, editor->dragMax.y-editor->dragMin.y));
	} else {
		R_DrawLineQuad(mousePos, add3(mousePos, vec3(1,0,0)), add3(mousePos, vec3(1,1,0)), add3(mousePos, vec3(0,1,0)));
	}

	RenderWorld();
	R_VertexPipeline();
	R_RasterPipeline();

	R_BlitFont(vec2(10, rdr->displayResolution.h - 16), strformat("Editor"));
	R_BlitFont(vec2(10, rdr->displayResolution.h - 24), strformat("%i,%i -> %i,%i", editor->hotTile.x, editor->hotTile.y, editor->activeTile.x, editor->activeTile.y));
}
