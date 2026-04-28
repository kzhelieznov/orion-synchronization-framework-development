//------------------------------------------------------------
// Name: CloudObjectJsonSerializer.h
//
// Description: Serializer for CloudObject to json
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#pragma once

#include <nlohmann/json.hpp>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudObject;
}

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	namespace CloudObjectJsonSerializer
	{
		nlohmann::json CloudObjectToJson(const CloudObject &cloudObject);
	}
}
