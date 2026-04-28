//------------------------------------------------------------
// Name: Vertex.h
//
// Description: Vertex class representing a point in 3D space with a timestamp
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_BASE_VERTEX_H__
#define __HEXAGON_ORION_BASE_VERTEX_H__

#include "Helpers/MathTypes.h"

namespace Hexagon::Orion::Base
{
	class Vertex
	{
	public:

		Vertex() noexcept = default;
		Vertex(const Helpers::Math::Vector3d &position, const uint64_t timestamp) noexcept;

		const Helpers::Math::Vector3d& GetPosition() const noexcept;
		uint64_t GetTrajectoryTimestamp() const noexcept;

		void SetPosition(const Helpers::Math::Vector3d &position) noexcept;
		void SetTrajectoryTimestamp(const uint64_t timestamp) noexcept;

		bool operator ==(const Vertex &) const noexcept = default;

	private:

		Helpers::Math::Vector3d m_position;
		uint64_t m_trajectoryTimestamp = 0;
	};
}

#endif //__HEXAGON_ORION_BASE_VERTEX_H__
