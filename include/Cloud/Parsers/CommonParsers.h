//------------------------------------------------------------
// Name: CommonParsers.h
//
// Description: Common parsing utility functions
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_PARSERS_COMMON_PARSERS_H__
#define __HEXAGON_ORION_CLOUD_PARSERS_COMMON_PARSERS_H__

#include "Cloud/Parsers/CommonKeys.h"
#include "Helpers/MathTypes.h"

#include <nlohmann/json.hpp>
#include <stdexcept>

namespace Hexagon::Orion::Cloud::Parser
{
	inline Helpers::Math::Vector3d ParseVector3d(const nlohmann::json &jsonObject)
	{
		if (!jsonObject.contains(kXKey) || !jsonObject.contains(kYKey) || !jsonObject.contains(kZKey))
		{
			throw std::runtime_error("[CommonParsers] ParseVector3d: Missing required x, y, or z field");
		}

		return Helpers::Math::Vector3d{
			jsonObject[kXKey].get<double>(),
			jsonObject[kYKey].get<double>(),
			jsonObject[kZKey].get<double>()
		};
	}
}

#endif // __HEXAGON_ORION_CLOUD_PARSERS_COMMON_PARSERS_H__
