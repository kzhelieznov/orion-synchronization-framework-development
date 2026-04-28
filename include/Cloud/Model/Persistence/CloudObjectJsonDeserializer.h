//------------------------------------------------------------
// Name: CloudObjectJsonDeserializer.h
//
// Description: Serializer for CloudObject to json
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#pragma once

#include <nlohmann/json.hpp>

#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudObject;
}

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	namespace CloudObjectJsonDeserializer
	{
		void CloudObjectFromJson(CloudObject &cloudObject, const nlohmann::json& json);
		template<typename T>
		std::shared_ptr<T> CloudObjectFromJson(const nlohmann::json& json)
		{
			auto object = std::make_shared<T>();
			CloudObjectFromJson(*object, json);

			return object;
		}
	}
}
