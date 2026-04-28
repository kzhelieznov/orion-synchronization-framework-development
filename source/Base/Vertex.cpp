//------------------------------------------------------------
// Name: Vertex.cpp
//
// Description:
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Vertex.h"

namespace Hexagon::Orion::Base
{
	Vertex::Vertex(const Helpers::Math::Vector3d &position, const uint64_t timestamp) noexcept
		: m_position(position)
		, m_trajectoryTimestamp(timestamp)
	{
	}

	const Helpers::Math::Vector3d& Vertex::GetPosition() const noexcept
	{
		return m_position;
	}

	uint64_t Vertex::GetTrajectoryTimestamp() const noexcept
	{
		return m_trajectoryTimestamp;
	}

	void Vertex::SetPosition(const Helpers::Math::Vector3d &position) noexcept
	{
		m_position = position;
	}

	void Vertex::SetTrajectoryTimestamp(const uint64_t timestamp) noexcept
	{
		m_trajectoryTimestamp = timestamp;
	}
}
