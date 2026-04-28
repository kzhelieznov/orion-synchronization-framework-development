//------------------------------------------------------------
// Name: ControlPointData.h
//
// Description: Header for ControlPointData structure (owned by CloudJob)
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_MODEL_CONTROL_POINT_DATA_H__
#define __HEXAGON_ORION_CLOUD_MODEL_CONTROL_POINT_DATA_H__

#include "Base/Uuid.h"
#include "Helpers/MathTypes.h"

#include <string>

namespace Hexagon::Orion::Cloud::Model
{
	struct ControlPointData
	{
		bool operator ==(const ControlPointData &) const noexcept = default;

		Base::Uuid m_id;
		Helpers::Math::Vector3d m_position;
		std::string m_name;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_CONTROL_POINT_DATA_H__
