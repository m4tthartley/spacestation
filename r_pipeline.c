//
//  Created by Matt Hartley on 09/12/2026.
//  Copyright 2026 GiantJelly. All rights reserved.
//


#include "sys_pc.h"
#include "r_render.h"
#include "r_clip.h"


void R_Drawcall(
	r_drawcall_type_t type,
	mvertex_t* vertices,
	uint32_t vertexCount,
	uint32_t* indices,
	uint32_t indexCount
)
{
	// grab current state

	renderer_t* rdr = GetRenderer();
	
	assert(vertexCount % 3 == 0); // TODO: this won't work with indices
	assert(rdr->drawcallCount < array_size(rdr->drawcalls));

	rdr->drawcalls[rdr->drawcallCount++] = (r_drawcall_t){
		.type = type,
		.vertices = vertices,
		.vertexCount = vertexCount,
		.indices = indices,
		.indexCount = indexCount,
		.state = rdr->state,
	};
}

// bool_t TriangleRectIntersection(vertex_t* v, vidrect_t rect)
// {
// 	// This is assuming the simple bounding box check has already been done
// 	// as they will have been sorted into cells already

// 	vec2_t v0 = v[0].pos.xy;
// 	vec2_t v1 = v[1].pos.xy;
// 	vec2_t v2 = v[2].pos.xy;

// 	vec2_t center = { (rect.x + rect.x1) / 2, (rect.y + rect.y1) / 2 };
// 	vec2_t half = { (rect.x1 - rect.x) / 2, (rect.y1 - rect.y) / 2 };

// 	vec2_t c = { (rect.x + rect.x1) / 2, (rect.y + rect.y1) / 2 };
// 	vec2_t h = { (rect.x1 - rect.x) / 2, (rect.y1 - rect.y) / 2 };

// 	for (int i=0; i<3; ++i) {
// 		vec2_t a = v[i].pos.xy;
// 		vec2_t b = v[(i+1)%3].pos.xy;
// 		vec2_t normal = { -(b.y - a.y), (b.x - a.x) };

// 		float p0 = dot2(normal, v0);
// 		float p1 = dot2(normal, v1);
// 		float p2 = dot2(normal, v2);
// 		float tmin = min(p0, min(p1, p2));
// 		float tmax = max(p0, max(p1, p2));

// 		float c = dot2(normal, center);
// 		float r = half.x * fabsf(normal.x) + half.y * fabsf(normal.y);

// 		if (tmax < c-r || tmin > c+r) {
// 			return FALSE;
// 		}
// 	}

// 	return TRUE;
// }

r_edge_t R_CreateEdge(vec2_t v0, vec2_t v1)
{
	r_edge_t edge = { {v0.y-v1.y, v1.x-v0.x}, v0.x*v1.y - v1.x*v0.y };
	return edge;
}

r_edgelist_t R_CreateEdgeList(vec2_t v0, vec2_t v1, vec2_t v2)
{
	r_edgelist_t list;
	list.e0 = R_CreateEdge(v0, v1);
	list.e1 = R_CreateEdge(v1, v2);
	list.e2 = R_CreateEdge(v2, v0);
	return list;
}

float R_EdgeFunc(r_edge_t edge, vec2_t point)
{
	return edge.normal.x*point.x + edge.normal.y*point.y + edge.size;
}

r_tricoords_t R_TrilinearCoords(r_edgelist_t edgelist, float area, vec2_t coord)
{
	if (area < 1.0f) {
		return (r_tricoords_t){0};
	}

	r_tricoords_t coords = {
		(R_EdgeFunc(edgelist.e1, coord)*0.5f) / area,
		(R_EdgeFunc(edgelist.e2, coord)*0.5f) / area,
		(R_EdgeFunc(edgelist.e0, coord)*0.5f) / area,
	};

	return coords;
}

r_tile_result R_TileSortTriangle(vertex_t* v, r_cell_t* tile)
{
	// r_edge_t e0 = R_CreateEdge(v[0], v[1]);
	// r_edge_t e1 = R_CreateEdge(v[1], v[2]);
	// r_edge_t e2 = R_CreateEdge(v[2], v[0]);
	r_edge_t edges[] = {
		R_CreateEdge(v[0].pos.xy, v[1].pos.xy),
		R_CreateEdge(v[1].pos.xy, v[2].pos.xy),
		R_CreateEdge(v[2].pos.xy, v[0].pos.xy),
	};

	int numAccepts = 0;

	for (int e=0; e<3; ++e) {
		vec2_t corners[] = {
			vec2(tile->rect.x, tile->rect.y),
			vec2(tile->rect.x1, tile->rect.y),
			vec2(tile->rect.x1, tile->rect.y1),
			vec2(tile->rect.x, tile->rect.y1),
		};
		// float t0 = R_EdgeFunc(edges[e], vec2(tile->rect.x, tile->rect.y));
		// float t1 = R_EdgeFunc(edges[e], vec2(tile->rect.x, tile->rect.y));
		// float t2 = R_EdgeFunc(edges[e], vec2(tile->rect.x, tile->rect.y));
		// float t3 = R_EdgeFunc(edges[e], vec2(tile->rect.x, tile->rect.y));
		float dists[4];
		for (int c=0; c<4; ++c) {
			dists[c] = R_EdgeFunc(edges[e], corners[c]);
		}

		float tr = max(max(dists[0], dists[1]), max(dists[2], dists[3]));
		float ta = min(min(dists[0], dists[1]), min(dists[2], dists[3]));

		if (tr < 0.0f) {
			return R_TILE_REJECT;
		}

		if (ta >= 0.0f) {
			++numAccepts;
		}
	}

	if (numAccepts == 3) {
		return R_TILE_ACCEPT;
	}

	return R_TILE_OVERLAP;
}

vec3_t R_LightVertex(mvertex_t v)
{
	// vec3_t sunDir = normalize3(vec3(1, 1, 1));
	// float sunLight = max(dot3(v.normal, sunDir), 0.0f);
	// return vec3f(1);

	state_t* state = GetState();

	float ambient = 0.1f;
	vec3_t light = {0};

	for (int i=0; i<state->lightCount; ++i) {
		r_light_t caster = state->lights[i];
		vec3_t posDiff = sub3(caster.pos, v.pos);
		vec3_t lightDir = normalize3(posDiff);
		float distance = len3(posDiff);
		// float angle = max(dot3(v.normal, lightDir), 0.0f);
		float angle = max(dot3(v.normal, lightDir), 0);
		if (distance < 0.6f) {
			angle = 1.0f;
		}
		// return vec3f(angle);
		vec3_t lightColor = mul3(Color32ToFloat(caster.color).rgb, vec3f(caster.power));
		vec3_t diffuse = mul3(lightColor, vec3f(angle));

		float aConstant = 1.0f;
		float aLinear = 0.35f;
		float aQuadratic = 0.44f;
		float attenuation = 1.0f / (aConstant + aLinear*distance + aQuadratic*(distance*distance));
		diffuse = mul3(diffuse, vec3f(attenuation));

		// vec3_t light = add3(vec3f(ambient), diffuse);
		light = add3(light, diffuse);
		// return vec3f(min(light, 1.0f));
		// return min3(light, vec3f(1));
	}

	light = add3(vec3f(ambient), light);
	// return min3(light, vec3f(1));
	return light;
	// return vec3f(0.1f);
}

vertex_t R_ProcessVertex(mvertex_t v, r_state_t* state)
{
	renderer_t* rdr = GetRenderer();

	// World transform
	v.pos = R_RotateVec3X(v.pos, state->rotation.x);
	v.pos = R_RotateVec3Y(v.pos, state->rotation.y);
	v.pos = R_RotateVec3Z(v.pos, state->rotation.z);
	v.pos = mul3(v.pos, state->scale);
	v.pos = add3(v.pos, state->translation);

	v.normal = R_RotateVec3X(v.normal, state->rotation.x);
	v.normal = R_RotateVec3Y(v.normal, state->rotation.y);
	v.normal = R_RotateVec3Z(v.normal, state->rotation.z);

	// DEBUG normal visual
#if 0
	R_ResetTransform();
	R_DrawLine(v.pos, add3(v.pos, mul3f(v.normal, 0.05f)), 0xFF0000);
#endif

	// Lighting
	if (state->flags & R_LIGHTING) {
		v.color = mul3(v.color, R_LightVertex(v));
	}

	// Camera transform
	vec3_t cameraTranslation = neg3(state->camera.pos);
	vec3_t cameraRotation = neg3(state->camera.rotation);

	v.pos = add3(v.pos, cameraTranslation);
	v.pos = R_RotateVec3Z(v.pos, cameraRotation.z);
	v.pos = R_RotateVec3X(v.pos, cameraRotation.x);

	// Projection transform
	vertex_t vertex = MVertexToVertex(v);

	if (state->flags & R_PERSPECTIVE_PROJECTION) {
		vertex.pos = R_PerspectiveTransform(v.pos, state->perspectiveFactors);
	}

	return vertex;
}

void R_VertexPipeline()
{
	// vec2_t points[] = { {10, 10}, {100, 50}, {50, 120} };

	// float area = TriangleArea(points[0], points[1], points[2]);

	// r_edge_t edge = R_CreateEdge(points[0], points[1]);
	// float newArea = R_EdgeFunc(edge, points[2]) * 0.5f;

	// print("area %f, %f \n", area, newArea);

	renderer_t* rdr = GetRenderer();

	for (int idx=0; idx<rdr->drawcallCount; ++idx) {
		r_drawcall_t* drawcall = rdr->drawcalls + idx;
		vertex_t* vertices = alloc_memory(&rdr->vertexMemory, sizeof(vertex_t)*drawcall->vertexCount);
		for (int vi=0; vi<drawcall->vertexCount; ++vi) {
			vertices[vi] = R_ProcessVertex(drawcall->vertices[vi], &drawcall->state);
		}

		switch (drawcall->type) {
			case R_TRIANGLES:
				for (int i=0; i<drawcall->vertexCount; i+=3) {
					// if (vertices[0].normal.y < 0.0f) {
					// 	continue;
					// }
					// float area = TriangleArea(vertices[i+0].pos.xy, vertices[i+1].pos.xy, vertices[i+2].pos.xy);
					// if (area < 0.0f) {
					// 	continue;
					// }

					// Screen clipping
					// TODO: We probably don't need this anymore once we are doing
					// 		cell rasterizing, but when we don't need to do this for
					// 		the scanline version, maybe change to just clip in
					// 		framebuffer space. That way it can be done after the
					// 		divide by W stuff
					polygon_t poly = {
						.vertices={vertices[i+0], vertices[i+1], vertices[i+2]},
						.count=3
					};
					poly = R_ClipPolygonWithPlane(poly, PLANE_X0);
					poly = R_ClipPolygonWithPlane(poly, PLANE_X1);
					poly = R_ClipPolygonWithPlane(poly, PLANE_Y0);
					poly = R_ClipPolygonWithPlane(poly, PLANE_Y1);
					poly = R_ClipPolygonWithPlane(poly, PLANE_Z0);
					poly = R_ClipPolygonWithPlane(poly, PLANE_Z1);

					// Triangle binning
					for (int vi=0; vi<(poly.count-2); ++vi) {
						vertex_t v0 = poly.vertices[0];
						vertex_t v1 = poly.vertices[vi+1];
						vertex_t v2 = poly.vertices[vi+2];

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

						// Fix for backface rendering
						float area = TriangleArea(v0.pos.xy, v1.pos.xy, v2.pos.xy);
						if (area < 0.0f) {
							// SWAP(v1, v2);
							continue;
						}

						// For now have to store clipped triangle verts separate
						// cause the clipping can create more than originally
						// vertex_t* clippedVerts = alloc_memory(&rdr->vertexMemory, sizeof(vertex_t)*3);
						// clippedVerts[0] = v0;
						// clippedVerts[1] = v1;
						// clippedVerts[2] = v2;

						// Bounds
						int left = min(v0.pos.x, min(v1.pos.x, v2.pos.x));
						int right = max(v0.pos.x, max(v1.pos.x, v2.pos.x));
						int bottom = min(v0.pos.y, min(v1.pos.y, v2.pos.y));
						int top = max(v0.pos.y, max(v1.pos.y, v2.pos.y));

						vidrect_t bounds = {
							left,
							bottom,
							(right) + 1,
							(top) + 1,
						};

						vidrect_t cellRect = bounds;
						// cellRect.x = left / rdr->cellSize.w;
						// cellRect.y = bottom / rdr->cellSize.h;
						// cellRect.w = (right-left) / rdr->cellSize.w + 1;
						// cellRect.h = (top-bottom) / rdr->cellSize.h + 1;

						// cellRect.x = smax(left / rdr->cellSize.w, 0);
						// cellRect.y = smax(bottom / rdr->cellSize.h, 0);
						// cellRect.w = smin((right / rdr->cellSize.w) + 1, rdr->cellGrid.w);
						// cellRect.h = smin((top / rdr->cellSize.h) + 1, rdr->cellGrid.h);
						// cellRect.w -= cellRect.x;
						// cellRect.h -= cellRect.y;

						// cellRect.x /= rdr->cellSize.w;
						// cellRect.y /= rdr->cellSize.h;
						// cellRect.w /= rdr->cellSize.w;
						// cellRect.h /= rdr->cellSize.h;
						// ++cellRect.w;
						// ++cellRect.h;

						cellRect.x = left / rdr->cellSize.w;
						cellRect.y = bottom / rdr->cellSize.h;
						cellRect.w = right / rdr->cellSize.w + 1;
						cellRect.h = top / rdr->cellSize.h + 1;
						cellRect = ClampRect(cellRect, rdr->cellGrid);
						// cellRect.w -= cellRect.x;
						// cellRect.h -= cellRect.y;

						// Barycentrics
						vidrect_t res = R_Resolution();
						// vec3_t t00 = BarycentricCoords(vec2(0,0), v0.pos.xy, v1.pos.xy, v2.pos.xy);
						// vec3_t t10 = BarycentricCoords(vec2(320,0), v0.pos.xy, v1.pos.xy, v2.pos.xy);
						// vec3_t t01 = BarycentricCoords(vec2(0,240), v0.pos.xy, v1.pos.xy, v2.pos.xy);
						// vec3_t t11 = BarycentricCoords(vec2(320,240), v0.pos.xy, v1.pos.xy, v2.pos.xy);
						// vec3_t t00 = BarycentricCoords(vec2(bounds.x, bounds.y), v0.pos.xy, v1.pos.xy, v2.pos.xy);
						// vec3_t t10 = BarycentricCoords(vec2(bounds.x1, bounds.y), v0.pos.xy, v1.pos.xy, v2.pos.xy);
						// vec3_t t01 = BarycentricCoords(vec2(bounds.x, bounds.y1), v0.pos.xy, v1.pos.xy, v2.pos.xy);
						// t10 = sub3(t10, t00);
						// t01 = sub3(t01, t00);

						r_edgelist_t edges = R_CreateEdgeList(v0.pos.xy, v1.pos.xy, v2.pos.xy);
						float triArea = R_EdgeFunc(edges.e0, v2.pos.xy) * 0.5f;
						r_tricoords_t tc = R_TrilinearCoords(edges, triArea, vec2(bounds.x, bounds.y));
						r_tricoords_t tdx = R_TrilinearCoords(edges, triArea, vec2(bounds.x1, bounds.y));
						r_tricoords_t tdy = R_TrilinearCoords(edges, triArea, vec2(bounds.x, bounds.y1));

						tdx = (r_tricoords_t){tdx.t0-tc.t0, tdx.t1-tc.t1, tdx.t2-tc.t2};
						tdy = (r_tricoords_t){tdy.t0-tc.t0, tdy.t1-tc.t1, tdy.t2-tc.t2};

						// vec3_t t00 = vec3(td.t0, td.t1, td.t2);
						// vec3_t t10 = vec3(tdx.t0, tdx.t1, tdx.t2);
						// vec3_t t01 = vec3(tdy.t0, tdy.t1, tdy.t2);
						// t10 = sub3(t10, t00);
						// t01 = sub3(t01, t00);

						for (int cy=cellRect.y; cy<cellRect.y1; ++cy) {
							for (int cx=cellRect.x; cx<cellRect.x1; ++cx) {
								r_cell_t* cell = &rdr->cells[cy*rdr->cellGrid.w + cx];
								// if (!TriangleRectIntersection(clippedVerts, cell->rect)) {
								// 	continue;
								// }
								r_tile_result tileResult = R_TileSortTriangle(&v0, cell);

								if (tileResult==R_TILE_ACCEPT || tileResult==R_TILE_OVERLAP) {
									// vidrect_t clippedBounds = bounds;
									// if (!R_ClipAndGetBounds(clippedVerts, cell->rect, &clippedBounds)) {
									// 	continue;
									// }

									if (cell->primitiveCount < array_size(cell->primitives)) {
										cell->primitives[cell->primitiveCount++] = (r_cell_primitive_t){
											// .drawcall = drawcall,
											.state = &drawcall->state,
											// .offset = i,
											// .vertices = clippedVerts,
											// .v0 = clippedVerts[0],
											// .v1 = clippedVerts[1],
											// .v2 = clippedVerts[2],
											.v0 = v0,
											.v1 = v1,
											.v2 = v2,
											.tc = tc,
											.tdx = tdx,
											.tdy = tdy,
											// .t11 = t11,
											.bounds = bounds,
											.tileRasterType = tileResult,
										};
									} else {
										// print_err("failed to add primitive to cell \n");
									}
								}
							}
						}

						// if (rdr->scanlineRasterization) {
						// 	R_RasterizeScanlineTriangle(v0, v1, v2, 0xFFFFFF);
						// } else {
						// 	R_RasterizeTriangleInCell(clippedVerts, 0, &drawcall->state);
						// }
					}
				}
			break;

			default:
				return;
		}

		// Sort into framebuffer cells
	}
}

void R_RasterPipeline()
{
	renderer_t* rdr = GetRenderer();

#define MULTITHREADED_RASTERIZER 1
	for (int cy=0; cy<rdr->cellGrid.h; ++cy) {
		for (int cx=0; cx<rdr->cellGrid.w; ++cx) {
			r_cell_t* cell = &rdr->cells[cy*rdr->cellGrid.w + cx];
#if MULTITHREADED_RASTERIZER
			// R_RasterTask(cell);
			AddThreadJob((thread_job_t){
				.routine = R_RasterTask,
				.userData = cell,
			});
#else
			for (int pi=0; pi<cell->primitiveCount; ++pi) {
				r_cell_primitive_t* prim = cell->primitives + pi;
				// vertex_t* vertices = prim->drawcall->vertices + prim->offset;
				switch (prim->tileRasterType) {
					case R_TILE_ACCEPT:
						R_RasterizeTriangleFullCell(prim, cell);
						break;
					case R_TILE_OVERLAP:
						R_RasterizeTriangleOverlapCell(prim, cell);
						break;
					default:
					break;
				}
			}
#endif
		}
	}

#if MULTITHREADED_RASTERIZER
	RunWorkerThreads();
#endif
}
