//
//  Created by Matt Hartley on 08/12/2026.
//  Copyright 2026 GiantJelly. All rights reserved.
//


#include <core/core.h>
#include "r_render.h"


// extern uint32_t* framebuffer;
// extern float* depthbuffer;
// extern vec3_t __rTranslation;
// extern vec3_t __rRotation;
// extern vec3_t __rScale;
// extern texture_t* __rActiveTexture;
// extern projection_type_t __rProjectionType;
// extern perspective_factors_t __rPerspectiveFactors;


void* R_RasterTask(void* data)
{
	renderer_t* rdr = GetRenderer();
	r_cell_t* tile = data;

	for (int pi=0; pi<tile->primitiveCount; ++pi) {
		r_cell_primitive_t* prim = tile->primitives + pi;
		// vertex_t* vertices = prim->drawcall->vertices + prim->offset;
		switch (prim->tileRasterType) {
			case R_TILE_ACCEPT:
				R_RasterizeTriangleFullCell(prim, tile);
				break;
			case R_TILE_OVERLAP:
				R_RasterizeTriangleOverlapCell(prim, tile);
				break;
			default:
			break;
		}
	}

#if 0
	color_t color = 0xFFFFFF;
	if (tile->primitiveCount > (array_size(tile->primitives)/2)) {
		color = 0x00FFFF;
	}
	if (tile->primitiveCount > (array_size(tile->primitives)-(array_size(tile->primitives)/4))) {
		color = 0x0055FF;
	}

	rdr->framebuffer[R_BufferIndex(tile->rect.x+1+0, tile->rect.y+1+0)] = color;
	rdr->framebuffer[R_BufferIndex(tile->rect.x+1+1, tile->rect.y+1+0)] = color;
	rdr->framebuffer[R_BufferIndex(tile->rect.x+1+0, tile->rect.y+1+1)] = color;

	rdr->framebuffer[R_BufferIndex(tile->rect.x1-2+0, tile->rect.y+1+0)] = color;
	rdr->framebuffer[R_BufferIndex(tile->rect.x1-2-1, tile->rect.y+1+0)] = color;
	rdr->framebuffer[R_BufferIndex(tile->rect.x1-2+0, tile->rect.y+1+1)] = color;

	rdr->framebuffer[R_BufferIndex(tile->rect.x+1+0, tile->rect.y1-2+0)] = color;
	rdr->framebuffer[R_BufferIndex(tile->rect.x+1+1, tile->rect.y1-2+0)] = color;
	rdr->framebuffer[R_BufferIndex(tile->rect.x+1+0, tile->rect.y1-2-1)] = color;

	rdr->framebuffer[R_BufferIndex(tile->rect.x1-2+0, tile->rect.y1-2+0)] = color;
	rdr->framebuffer[R_BufferIndex(tile->rect.x1-2-1, tile->rect.y1-2+0)] = color;
	rdr->framebuffer[R_BufferIndex(tile->rect.x1-2+0, tile->rect.y1-2-1)] = color;
#endif

	tile->primitiveCount = 0;

	return data;
}

void R_RasterizeTrianglePixel(int x, int y, r_tricoords_t t, r_cell_primitive_t* prim)
{
	renderer_t* rdr = GetRenderer();
	vertex_t v0 = prim->v0;
	vertex_t v1 = prim->v1;
	vertex_t v2 = prim->v2;
	r_state_t* rstate = prim->state;
	int bufferIndex = R_BufferIndex(x, y);

	vertex_t vertex = LerpTriangle(t, v0, v1, v2);
	float w = 1.0f / vertex.pos.w;

	if (R_IsEnabled(R_DEPTHBUFFER)) {
		if (rdr->depthbuffer[bufferIndex] < w) {
			return;
		}

		rdr->depthbuffer[bufferIndex] = w;
	}

	vertex.texcoord = mul2(vertex.texcoord, vec2f(w));
	vertex.color = mul3(vertex.color, vec3f(w));

	// color_t combinedColor = MixColor32(, color);
	// color = Color32(v.color.r, v.color.g, v.color.b, 0);
	// color_t vertexColor = Color32(v.color.r, v.color.g, v.color.b, 0);

	uint32_t texel = 0xFFFFFFFF;

	// if (x==iright) {
	// 	int asd = 0;
	// }

	texture_t* tex = rstate->texture;
	if (tex) {
		int tx = (float)tex->width * vertex.texcoord.x;
		int ty = (float)tex->height * vertex.texcoord.y;
		if (ty >= 0 && tx >= 0) {
			texel = tex->texels[ty*tex->width+tx];
			// texel = Color32(v.texcoord.x, v.texcoord.y, 0, 0);
		}

#if 0
		uint32_t texCoordViz = ((uint32_t)((float)tx*8)<<0) | ((uint32_t)((float)ty*8)<<8);
		texel = texCoordViz;
#endif
	}

	
	// MixColor32(MixColor32(color, vertexColor), texel)
	vec4_t c = Color32ToFloat(rstate->color);
	// vec4_t vc = Color32ToFloat(vertexColor);
	vec4_t texelf = Color32ToFloat(texel);
	vec4_t finalColor = min4(mul4(mul4(c, vec4f3(vertex.color, 1)), texelf), vec4f(1));
	rdr->framebuffer[bufferIndex] = Color32(finalColor.r, finalColor.g, finalColor.b, finalColor.a);
}

void R_RasterizeTriangleFullCell(r_cell_primitive_t* prim, r_cell_t* cell)
{
	renderer_t* rdr = GetRenderer();

	// vertex_t* v = prim->vertices;
	// vertex_t v0 = prim->v0;
	// vertex_t v1 = prim->v1;
	// vertex_t v2 = prim->v2;
	// r_state_t* rstate = prim->state;

	// float area = TriangleArea(v[0].pos.xy, v[1].pos.xy, v[2].pos.xy);
	// if (area < 0.0f) {
	// 	SWAP(v[1], v[2]);
	// }

	// float left = min(v[0].pos.x, min(v[1].pos.x, v[2].pos.x));
	// float right = max(v[0].pos.x, max(v[1].pos.x, v[2].pos.x));
	// float bottom = min(v[0].pos.y, min(v[1].pos.y, v[2].pos.y));
	// float top = max(v[0].pos.y, max(v[1].pos.y, v[2].pos.y));
	// int ileft = max(left, 0);
	// int iright = min(right, res.w);
	// int ibottom = max(bottom, 0);
	// int itop = min(top, res.h);

	vec2_t boundsSize = {prim->bounds.x1-prim->bounds.x, prim->bounds.y1-prim->bounds.y};

	vidrect_t rect = {
		max(cell->rect.x, prim->bounds.x),
		max(cell->rect.y, prim->bounds.y),
		min(cell->rect.x1, prim->bounds.x1),
		min(cell->rect.y1, prim->bounds.y1),
	};
	// vidrect_t rect = cell->rect;

	for (int y=rect.y; y<rect.y1; ++y) {
		for (int x=rect.x; x<rect.x1; ++x) {
			float tx = (float)(x - prim->bounds.x) / (boundsSize.x);
			float ty = (float)(y - prim->bounds.y) / (boundsSize.y);
			r_tricoords_t t = {
				prim->tc.t0 + prim->tdx.t0*tx + prim->tdy.t0*ty,
				prim->tc.t1 + prim->tdx.t1*tx + prim->tdy.t1*ty,
				prim->tc.t2 + prim->tdx.t2*tx + prim->tdy.t2*ty,
			};

			R_RasterizeTrianglePixel(x, y, t, prim);
		}
	}
}

void R_RasterizeTriangleOverlapCell(r_cell_primitive_t* prim, r_cell_t* cell)
{
	renderer_t* rdr = GetRenderer();

	// vertex_t* v = prim->vertices;
	// vertex_t v0 = prim->v0;
	// vertex_t v1 = prim->v1;
	// vertex_t v2 = prim->v2;
	// r_state_t* rstate = prim->state;

	// float area = TriangleArea(v[0].pos.xy, v[1].pos.xy, v[2].pos.xy);
	// if (area < 0.0f) {
	// 	SWAP(v[1], v[2]);
	// }

	// float left = min(v[0].pos.x, min(v[1].pos.x, v[2].pos.x));
	// float right = max(v[0].pos.x, max(v[1].pos.x, v[2].pos.x));
	// float bottom = min(v[0].pos.y, min(v[1].pos.y, v[2].pos.y));
	// float top = max(v[0].pos.y, max(v[1].pos.y, v[2].pos.y));
	// int ileft = max(left, 0);
	// int iright = min(right, res.w);
	// int ibottom = max(bottom, 0);
	// int itop = min(top, res.h);

	// vec3_t t00 = BarycentricCoords(vec2(cell->rect.x, cell->rect.y), v0.pos.xy, v1.pos.xy, v2.pos.xy);
	// vec3_t t10 = BarycentricCoords(vec2(cell->rect.x+rdr->cellSize.w, cell->rect.y), v0.pos.xy, v1.pos.xy, v2.pos.xy);
	// vec3_t t01 = BarycentricCoords(vec2(cell->rect.x, cell->rect.y+rdr->cellSize.h), v0.pos.xy, v1.pos.xy, v2.pos.xy);
	// t10 = sub3(t10, t00);
	// t01 = sub3(t01, t00);

	vec2_t boundsSize = {prim->bounds.x1-prim->bounds.x, prim->bounds.y1-prim->bounds.y};

	vidrect_t rect = {
		max(cell->rect.x, prim->bounds.x),
		max(cell->rect.y, prim->bounds.y),
		min(cell->rect.x1, prim->bounds.x1),
		min(cell->rect.y1, prim->bounds.y1),
	};
	// vidrect_t rect = cell->rect;

	for (int y=rect.y; y<rect.y1; ++y) {
		for (int x=rect.x; x<rect.x1; ++x) {
			

			// rdr->framebuffer[bufferIndex] = 0xFF0000;
			// continue;

			// bool_t inFrameBounds = y > -1 && y < res.h && x > -1 && x < res.w;
			// if (!inFrameBounds) {
			// 	// TODO: This check really needs to not be here
			// 	continue;
			// }

			// vec3_t t = BarycentricCoords(vec2(x, y), v0.pos.xy, v1.pos.xy, v2.pos.xy);
			// float tx = (float)(x - cell->rect.x) / rdr->cellSize.w;
			// float ty = (float)(y - cell->rect.y) / rdr->cellSize.h;
			float tx = (float)(x - prim->bounds.x) / (boundsSize.x);
			float ty = (float)(y - prim->bounds.y) / (boundsSize.y);
			r_tricoords_t t = {
				prim->tc.t0 + prim->tdx.t0*tx + prim->tdy.t0*ty,
				prim->tc.t1 + prim->tdx.t1*tx + prim->tdy.t1*ty,
				prim->tc.t2 + prim->tdx.t2*tx + prim->tdy.t2*ty,
			};
			// vec3_t t = {
			// 	t00.x + t10.x*tx + t01.x*ty,
			// 	t00.y + t10.y*tx + t01.y*ty,
			// 	t00.z + t10.z*tx + t01.z*ty,
			// };
			// vec3_t t = add3(prim->t00, mul3f(prim->t10, x));
			// t = add3(t, mul3f(prim->t01, y));
			// vec3_t bctop = lerp3(prim->t00, prim->t10, (float)x / rdr->displayResolution.w);
			// vec3_t bcbottom = lerp3(prim->t01, prim->t11, (float)x / rdr->displayResolution.w);
			// vec3_t t = lerp3(bctop, bcbottom, (float)y / rdr->displayResolution.h);
			// vec3_t t = vec3f(0);

			if (t.t0 < 0 || t.t1 < 0 || t.t2 < 0) {
				continue;
			}

			// if (x==iright && y==120) {
			// 	int asd = 0;
			// }

			R_RasterizeTrianglePixel(x, y, t, prim);
		}
	}
}

void R_RasterizeTriangle(vertex_t v0, vertex_t v1, vertex_t v2, color_t color)
{
	renderer_t* rdr = GetRenderer();

	// R_RasterizeLine(v0.pos, v1.pos, color);
	// R_RasterizeLine(v1.pos, v2.pos, color);
	// R_RasterizeLine(v0.pos, v2.pos, color);

	// Divide by W
	v0.pos.xyz = div3(v0.pos.xyz, vec3f(v0.pos.w));
	v1.pos.xyz = div3(v1.pos.xyz, vec3f(v1.pos.w));
	v2.pos.xyz = div3(v2.pos.xyz, vec3f(v2.pos.w));

	// R_RasterizePoint(vec3(v0.pos.x, v0.pos.y, 0), 0xFFFFFF);
	// R_RasterizePoint(vec3(v1.pos.x, v1.pos.y, 0), 0xFFFFFF);
	// R_RasterizePoint(vec3(v2.pos.x, v2.pos.y, 0), 0xFFFFFF);

	// Calc reciprocals of UV, Color and W for perspective correction
	v0.texcoord = div2(v0.texcoord, vec2f(v0.pos.w));
	v1.texcoord = div2(v1.texcoord, vec2f(v1.pos.w));
	v2.texcoord = div2(v2.texcoord, vec2f(v2.pos.w));
	v0.color = div3(v0.color, vec3f(v0.pos.w));
	v1.color = div3(v1.color, vec3f(v1.pos.w));
	v2.color = div3(v2.color, vec3f(v2.pos.w));
	v0.pos.w = 1.0f / v0.pos.w;
	v1.pos.w = 1.0f / v1.pos.w;
	v2.pos.w = 1.0f / v2.pos.w;

	// Transform NDC to framebuffer coords
	v0.pos = ClipSpaceToFramebufferSpace(v0.pos);
	v1.pos = ClipSpaceToFramebufferSpace(v1.pos);
	v2.pos = ClipSpaceToFramebufferSpace(v2.pos);

	float area = TriangleArea(v0.pos.xy, v1.pos.xy, v2.pos.xy);
	if (area < 0.0f) {
		SWAP(v1, v2);
	}

	float left = min(v0.pos.x, min(v1.pos.x, v2.pos.x));
	float right = max(v0.pos.x, max(v1.pos.x, v2.pos.x));
	float bottom = min(v0.pos.y, min(v1.pos.y, v2.pos.y));
	float top = max(v0.pos.y, max(v1.pos.y, v2.pos.y));
	int ileft = max(left, 0);
	int iright = min(right, rdr->displayResolution.w);
	int ibottom = max(bottom, 0);
	int itop = min(top, rdr->displayResolution.h);

	for (int y=ibottom; y<=itop; ++y) {
		for (int x=ileft; x<=iright; ++x) {
			int bufferIndex = R_BufferIndex(x, y);

			bool_t inFrameBounds = y > -1 && y < rdr->displayResolution.h && x > -1 && x < rdr->displayResolution.w;
			if (!inFrameBounds) {
				// TODO: This check really needs to not be here
				continue;
			}

			vec3_t t = BarycentricCoords(vec2(x, y), v0.pos.xy, v1.pos.xy, v2.pos.xy);
			if (t.x < 0 || t.y < 0 || t.z < 0) {
				continue;
			}

			if (x==iright && y==120) {
				int asd = 0;
			}

			vertex_t v = LerpTriVetices(t, v0, v1, v2);
			float w = 1.0f / v.pos.w;

			if (R_IsEnabled(R_DEPTHBUFFER)) {
				if (rdr->depthbuffer[bufferIndex] < w) {
					continue;
				}

				rdr->depthbuffer[bufferIndex] = w;
			}

			v.texcoord = mul2(v.texcoord, vec2f(w));
			v.color = mul3(v.color, vec3f(w));

			// color_t combinedColor = MixColor32(, color);
			// color = Color32(v.color.r, v.color.g, v.color.b, 0);
			// color_t vertexColor = Color32(v.color.r, v.color.g, v.color.b, 0);

			uint32_t texel = 0xFFFFFFFF;

			if (x==iright) {
				int asd = 0;
			}

			texture_t* tex = rdr->state.texture;
			if (tex != 0) {
				int tx = (float)tex->width * v.texcoord.x;
				int ty = (float)tex->height * v.texcoord.y;
				if (ty >= 0 && tx >= 0) {
					texel = tex->texels[ty*tex->width+tx];
					// texel = Color32(v.texcoord.x, v.texcoord.y, 0, 0);
				}

				uint32_t texCoordViz =
					((uint32_t)((float)tx*8)<<0) |
					((uint32_t)((float)ty*8)<<8);
			}

			
			// MixColor32(MixColor32(color, vertexColor), texel)
			vec4_t c = Color32ToFloat(color);
			// vec4_t vc = Color32ToFloat(vertexColor);
			vec4_t texelf = Color32ToFloat(texel);
			vec4_t finalColor = min4(mul4(mul4(c, vec4f3(v.color, 1)), texelf), vec4f(1));
			rdr->framebuffer[bufferIndex] = Color32(finalColor.r, finalColor.g, finalColor.b, finalColor.a);
		}
	}
}


// SCANLINE VERSION

// void _RasterizeTriangleHalf(
// 	vertex_t v0,
// 	vertex_t v1,
// 	vertex_t v2,
// 	float lineStart,
// 	float lineEnd,
// 	float startStep,
// 	float endStep,
// 	vec2_t startPoint,
// 	vec2_t endPoint
// )
// {

// 	for (int l=v0.pos.y; l<=v1.pos.y; ++l) {
// 		float start = lineStart;
// 		float end = lineEnd;
// 		// if (startPoint.x > v0.x) {
// 		// 	start = min(lineStart, startPoint.x);
// 		// } else {
// 		// 	start = max(lineStart, startPoint.x);
// 		// }
// 		// if (endPoint.x > v0.x) {
// 		// 	end = min(lineEnd, endPoint.x);
// 		// } else {
// 		// 	end = max(lineEnd, endPoint.x);
// 		// }
// 		for (int x=start; x<=end; ++x) {
// 			if ((int)v1.pos.y-1 == l) {
// 				int asd = 0;
// 			}

// 			if (startPoint.x < v0.pos.x && x < startPoint.x) {
// 				continue;
// 			}
// 			if (endPoint.x > v0.pos.x && x > endPoint.x) {
// 				continue;
// 			}

// 			// vec3_t triCoords = BarycentricCoords(vec2(x, l), v0.pos.xy, v1.pos.xy, v2.pos.xy);
// 			// vec3_t color3 = {
// 			// 	v0.color.r*triCoords.f[0] + v1.color.r*triCoords.f[1] + v2.color.r*triCoords.f[2],
// 			// 	v0.color.g*triCoords.f[0] + v1.color.g*triCoords.f[1] + v2.color.g*triCoords.f[2],
// 			// 	v0.color.b*triCoords.f[0] + v1.color.b*triCoords.f[1] + v2.color.b*triCoords.f[2],
// 			// };

// 			vec3_t t = BarycentricCoords(vec2(x, l), v0.pos.xy, v1.pos.xy, v2.pos.xy);

// 			// if (t.x <= 0 || t.y <= 0 || t.z <= 0) {
// 			// 	continue;
// 			// }

// 			vertex_t v = LerpTriVetices(vec2(x, l), v0, v1, v2);
// 			float w = 1.0f / v.pos.w;

// 			if (depthbuffer[l*res.w + x] < w) {
// 				continue;
// 			}

// 			v.texcoord = mul2(v.texcoord, vec2f(w));
// 			v.color = mul3(v.color, vec3f(w));

// 			uint32_t triColorViz =
// 				((uint32_t)(t.r*255.0f)<<0) |
// 				((uint32_t)(t.g*255.0f)<<8) |
// 				((uint32_t)(t.b*255.0f)<<16);

// 			uint32_t color =
// 				((uint32_t)(v.color.r*255.0f)<<0) |
// 				((uint32_t)(v.color.g*255.0f)<<8) |
// 				((uint32_t)(v.color.b*255.0f)<<16);

// 			int tx = (float)__rActiveTexture->width * v.texcoord.x;
// 			int ty = (float)__rActiveTexture->height * v.texcoord.y;
// 			uint32_t texel = __rActiveTexture->texels[ty*__rActiveTexture->width+tx];

// 			uint32_t texCoordViz =
// 				((uint32_t)((float)tx*8)<<0) |
// 				((uint32_t)((float)ty*8)<<8);

// 			if (l < 0 || l >= res.h || x < 0 || x >= res.w) {
// 				continue; // TODO: Shouldn't be needed
// 			}

// 			framebuffer[l*res.w + x] = MixColor32(color, texel);
// 			// framebuffer[l*res.w + x] = color;
// 			// framebuffer[l*res.w + x] = (1.0f / v.pos.w) * 255.0f;
// 			depthbuffer[l*res.w + x] = w;
// 		}

// 		lineStart += startStep;
// 		lineEnd += endStep;
// 	}
// }

void R_RasterizeScanlineTriangle(vertex_t v0, vertex_t v1, vertex_t v2, color_t color)
{
	renderer_t* rdr = GetRenderer();

	// Divide by W
	v0.pos.xyz = div3(v0.pos.xyz, vec3f(v0.pos.w));
	v1.pos.xyz = div3(v1.pos.xyz, vec3f(v1.pos.w));
	v2.pos.xyz = div3(v2.pos.xyz, vec3f(v2.pos.w));

	// Calc reciprocals of UV, Color and W for perspective correction
	v0.texcoord = div2(v0.texcoord, vec2f(v0.pos.w));
	v1.texcoord = div2(v1.texcoord, vec2f(v1.pos.w));
	v2.texcoord = div2(v2.texcoord, vec2f(v2.pos.w));
	v0.color = div3(v0.color, vec3f(v0.pos.w));
	v1.color = div3(v1.color, vec3f(v1.pos.w));
	v2.color = div3(v2.color, vec3f(v2.pos.w));
	v0.pos.w = 1.0f / v0.pos.w;
	v1.pos.w = 1.0f / v1.pos.w;
	v2.pos.w = 1.0f / v2.pos.w;

	// Transform NDC to framebuffer coords
	v0.pos = ClipSpaceToFramebufferSpace(v0.pos);
	v1.pos = ClipSpaceToFramebufferSpace(v1.pos);
	v2.pos = ClipSpaceToFramebufferSpace(v2.pos);

	// Order vertices along y lowest to highest
	if (v1.pos.y < v0.pos.y) SWAP(v0, v1);
	if (v2.pos.y < v1.pos.y) SWAP(v1, v2);
	if (v1.pos.y < v0.pos.y) SWAP(v0, v1);

	// First half
	int line = 0;
	float lineStart = v0.pos.x;
	float lineEnd = v0.pos.x;
	vec2_t longEdgePoint = {v0.pos.x + ((v1.pos.y-v0.pos.y) / (v2.pos.y-v0.pos.y) * (v2.pos.x-v0.pos.x)), v1.pos.y};
	vec2_t startPoint = longEdgePoint;
	vec2_t endPoint = v1.pos.xy;
	if (endPoint.x < startPoint.x) {
		SWAP(startPoint, endPoint);
	}
	float startStep = (startPoint.x-v0.pos.x) / (startPoint.y-v0.pos.y);
	float endStep = (endPoint.x-v0.pos.x) / (endPoint.y-v0.pos.y);
	
	// ++lineEnd.x;
	int lineCount = v1.pos.y-v0.pos.y;
	// if ((int)v0.pos.y != (int)v1.pos.y) {
		// _RasterizeTriangleHalf(v0, v1, v2, lineStart, lineEnd, startStep, endStep, startPoint, endPoint);

		for (int l=v0.pos.y; l<=v1.pos.y; ++l) {
			float start = lineStart;
			float end = lineEnd;
			// if (startPoint.x > v0.x) {
			// 	start = min(lineStart, startPoint.x);
			// } else {
			// 	start = max(lineStart, startPoint.x);
			// }
			// if (endPoint.x > v0.x) {
			// 	end = min(lineEnd, endPoint.x);
			// } else {
			// 	end = max(lineEnd, endPoint.x);
			// }
			for (int x=start; x<=end; ++x) {
				int bufferIndex = R_BufferIndex(x, l);

				// if ((int)v1.pos.y-1 == l) {
				// 	int asd = 0;
				// }

				if (startPoint.x < v0.pos.x && x < startPoint.x) {
					continue;
				}
				if (endPoint.x > v0.pos.x && x > endPoint.x) {
					continue;
				}

				// vec3_t triCoords = BarycentricCoords(vec2(x, l), v0.pos.xy, v1.pos.xy, v2.pos.xy);
				// vec3_t color3 = {
				// 	v0.color.r*triCoords.f[0] + v1.color.r*triCoords.f[1] + v2.color.r*triCoords.f[2],
				// 	v0.color.g*triCoords.f[0] + v1.color.g*triCoords.f[1] + v2.color.g*triCoords.f[2],
				// 	v0.color.b*triCoords.f[0] + v1.color.b*triCoords.f[1] + v2.color.b*triCoords.f[2],
				// };

				vec3_t t = BarycentricCoords(vec2(x, l), v0.pos.xy, v1.pos.xy, v2.pos.xy);

				// if (t.x <= 0 || t.y <= 0 || t.z <= 0) {
				// 	continue;
				// }

				vertex_t v = LerpTriVetices(t, v0, v1, v2);
				float w = 1.0f / v.pos.w;

				if (rdr->depthbuffer[bufferIndex] < w) {
					continue;
				}

				v.texcoord = mul2(v.texcoord, vec2f(w));
				v.color = mul3(v.color, vec3f(w));

				uint32_t triColorViz =
					((uint32_t)(t.r*255.0f)<<0) |
					((uint32_t)(t.g*255.0f)<<8) |
					((uint32_t)(t.b*255.0f)<<16);

				uint32_t color =
					((uint32_t)(v.color.r*255.0f)<<0) |
					((uint32_t)(v.color.g*255.0f)<<8) |
					((uint32_t)(v.color.b*255.0f)<<16);

				uint32_t texel = 0xFFFFFFFF;

				texture_t* tex = rdr->state.texture;
				if (tex) {
					int tx = (float)tex->width * v.texcoord.x;
					int ty = (float)tex->height * v.texcoord.y;
					texel = tex->texels[ty*tex->width+tx];

					uint32_t texCoordViz =
						((uint32_t)((float)tx*8)<<0) |
						((uint32_t)((float)ty*8)<<8);
				}
				// uint32_t texel = 0xFFFFFFFF;

				if (l < 0 || l >= rdr->displayResolution.h || x < 0 || x >= rdr->displayResolution.w) {
					continue; // TODO: Shouldn't be needed
				}

				rdr->framebuffer[bufferIndex] = MixColor32(color, texel);
				// framebuffer[l*res.w + x] = color;
				// framebuffer[l*res.w + x] = (1.0f / v.pos.w) * 255.0f;
				rdr->depthbuffer[bufferIndex] = w;
			}

			lineStart += startStep;
			lineEnd += endStep;
		}
	// }

	// Second half
	lineStart = longEdgePoint.x;
	lineEnd = v1.pos.x;
	if (isnan(lineStart) || isnan(lineEnd)) {
		return;
	}
	startStep = (v2.pos.x-longEdgePoint.x) / (v2.pos.y-longEdgePoint.y);
	endStep = (v2.pos.x-v1.pos.x) / (v2.pos.y-v1.pos.y);
	if (v1.pos.x < longEdgePoint.x) {
		SWAP(lineStart, lineEnd);
		SWAP(startStep, endStep);
	}

	// _RasterizeTriangleHalf(v0, v1, v2, lineStart, lineEnd, startStep, endStep, startPoint, endPoint);

	// if ((int)v2.y != (int)v1.y) {
		for (int l=v1.pos.y; l<=v2.pos.y; ++l) {
			for (int x=lineStart; x<=lineEnd; ++x) {
				int bufferIndex = R_BufferIndex(x, l);

				vec3_t t = BarycentricCoords(vec2(x, l), v0.pos.xy, v1.pos.xy, v2.pos.xy);
				uint32_t triColorViz =
					((uint32_t)(t.r*255.0f)<<0) |
					((uint32_t)(t.g*255.0f)<<8) |
					((uint32_t)(t.b*255.0f)<<16);

				vertex_t v = LerpTriVetices(t, v0, v1, v2);
				float w = 1.0f / v.pos.w;
				if (isnan(w)) {
					int x = 0;
				}

				if (rdr->depthbuffer[bufferIndex] < w) {
					continue;
				}

				v.texcoord = mul2(v.texcoord, vec2f(1.0f / v.pos.w));
				v.color = mul3(v.color, vec3f(1.0f / v.pos.w));

				uint32_t color =
					((uint32_t)(v.color.r*255.0f)<<0) |
					((uint32_t)(v.color.g*255.0f)<<8) |
					((uint32_t)(v.color.b*255.0f)<<16);

				uint32_t texel = 0xFFFFFFFF;

				texture_t* tex = rdr->state.texture;
				if (tex) {
					int tx = (float)tex->width * v.texcoord.x;
					int ty = (float)tex->height * v.texcoord.y;
					texel = tex->texels[ty*tex->width+tx];

					uint32_t texCoordViz =
						((uint32_t)((float)tx*8)<<0) |
						((uint32_t)((float)ty*8)<<8);
				}
				// uint32_t texel = 0xFFFFFFFF;

				if (l < 0 || l >= rdr->displayResolution.h || x < 0 || x >= rdr->displayResolution.w) {
					continue; // TODO: Shouldn't be needed
				}

				rdr->framebuffer[bufferIndex] = MixColor32(color, texel);
				// framebuffer[l*res.w + x] = color;
				// framebuffer[l*res.w + x] = (1.0f / v.pos.w) * 255.0f;
				rdr->depthbuffer[bufferIndex] = w;
			}

			lineStart += startStep;
			lineEnd += endStep;
		}
	// }

	// Debug lines
	// R_RasterizeLine(v0.pos, v1.pos, color);
	// R_RasterizeLine(v1.pos, v2.pos, color);
	// R_RasterizeLine(v0.pos, v2.pos, color);

	// R_DrawLine(v0.pos.x, v0.pos.y, v1.pos.x, v1.pos.y, color);
	// R_DrawLine(v1.pos.x, v1.pos.y, v2.pos.x, v2.pos.y, color);
	// R_DrawLine(v0.pos.x, v0.pos.y, v2.pos.x, v2.pos.y, color);
}
