//------------------------------------------------------------
// Name: TargetData.h
//
// Description: Header for TargetData structure (owned by CloudSetup)
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_MODEL_TARGET_DATA_H__
#define __HEXAGON_ORION_CLOUD_MODEL_TARGET_DATA_H__

#include "Base/Uuid.h"
#include "Base/Vertex.h"

namespace Hexagon::Orion::Cloud::Model
{
	struct TargetData
	{
		enum class TargetType : int
		{
			Inch_4_5,
			Inch_6_5,
			OverKnownPoint,
			Natural = 254,

			UNKNOWN = 255,
		};

		enum class TraversingType : int
		{
			UNKNOWN = -1,

			Backsight,
			Foresight,
		};

		enum class TargetRole : int
		{
			UNKNOWN = -1,

			ControlPoint,
			CheckPoint,
			TrajectoryControlPoint,
			TrajectoryCheckPoint,
			TrajectoryCorrectionPoint,
		};

		bool operator ==(const TargetData &) const noexcept = default;

		std::string m_name;
		Base::Uuid m_referencingObjectId;
		Base::Vertex m_position;
		double m_height = 0.0;
		double m_weight = 0.0;
		TargetType m_type = TargetType::UNKNOWN;
		Base::Uuid m_controlPointId;
		TraversingType m_traversing = TraversingType::UNKNOWN;
		bool m_isFit = false;
		TargetRole m_role = TargetRole::UNKNOWN;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_TARGET_DATA_H__
