//------------------------------------------------------------
// Name: MathTypes.h
//
// Description: Header for MathTypes
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_HELPERS_MATH_TYPES_H__
#define __HEXAGON_ORION_HELPERS_MATH_TYPES_H__

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

namespace Hexagon::Orion::Helpers::Math
{
	using Matrix4d = glm::mat<4, 4, double, glm::defaultp>;
	using Matrix4f = glm::mat<4, 4, float, glm::defaultp>;
	using Vector2d = glm::vec<2, double, glm::defaultp>;
	using Vector3d = glm::vec<3, double, glm::defaultp>;
}


#endif // __HEXAGON_ORION_HELPERS_MATH_TYPES_H__
