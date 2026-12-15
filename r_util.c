//
//  Created by Matt Hartley on 10/12/2026.
//  Copyright 2026 GiantJelly. All rights reserved.
//


#include <core/math.h>


vec3_t R_RotateVector3(vec3_t v, vec3_t rotation)
{
	float xCos = cosf(rotation.x);
	float xSin = sinf(rotation.x);
	v = (vec3_t){
		v.x,
		xCos*v.y + xSin*v.z,
		xCos*v.z - xSin*v.y,
	};

	float yCos = cosf(rotation.y);
	float ySin = sinf(rotation.y);
	v = (vec3_t){
		yCos*v.x + ySin*v.z,
		v.y,
		yCos*v.z - ySin*v.x,
	};

	float zCos = cosf(rotation.z);
	float zSin = sinf(rotation.z);
	v = (vec3_t){
		zCos*v.x + zSin*v.y,
		zCos*v.y - zSin*v.x,
		v.z,
	};

	return v;
}

vec3_t R_RotateVec3X(vec3_t v, float r)
{
	float xCos = cosf(r);
	float xSin = sinf(r);
	v = (vec3_t){
		v.x,
		xCos*v.y + xSin*v.z,
		xCos*v.z - xSin*v.y,
	};
	return v;
}

vec3_t R_RotateVec3Y(vec3_t v, float r)
{
	float yCos = cosf(r);
	float ySin = sinf(r);
	v = (vec3_t){
		yCos*v.x + ySin*v.z,
		v.y,
		yCos*v.z - ySin*v.x,
	};
	return v;
}

vec3_t R_RotateVec3Z(vec3_t v, float r)
{
	float zCos = cosf(r);
	float zSin = sinf(r);
	v = (vec3_t){
		zCos*v.x + zSin*v.y,
		zCos*v.y - zSin*v.x,
		v.z,
	};
	return v;
}
