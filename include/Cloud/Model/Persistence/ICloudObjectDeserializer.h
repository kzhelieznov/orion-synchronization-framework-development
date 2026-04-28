//------------------------------------------------------------
// Name: ICloudObjectDeserializer.h
//
// Description: Common interface for CloudObject deserializers
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_ICLOUD_OBJECT_DESERIALIZER_H__
#define __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_ICLOUD_OBJECT_DESERIALIZER_H__

#include <filesystem>
#include <memory>
#include <string>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudObject;

	namespace Persistence
	{
		class ICloudObjectDeserializer
		{
		public:
			using Ptr = std::shared_ptr<ICloudObjectDeserializer>;

			virtual ~ICloudObjectDeserializer() = default;

			// Deserialize CloudObject from JSON text file
			// Returns pointer to deserialized CloudObject or nullptr if deserialization failed
			virtual std::shared_ptr<CloudObject> DeserializeFromFile(const std::filesystem::path &filePath) = 0;

			// Deserialize CloudObject from JSON string
			// Returns pointer to deserialized CloudObject or nullptr if deserialization failed
			virtual std::shared_ptr<CloudObject> DeserializeFromString(const std::string &jsonString) = 0;
		};
	}
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_ICLOUD_OBJECT_DESERIALIZER_H__
