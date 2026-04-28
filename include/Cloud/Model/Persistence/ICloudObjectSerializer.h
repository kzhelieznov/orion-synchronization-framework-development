//------------------------------------------------------------
// Name: ICloudObjectSerializer.h
//
// Description: Common interface for CloudObject serializers
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_ICLOUD_OBJECT_SERIALIZER_H__
#define __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_ICLOUD_OBJECT_SERIALIZER_H__

#include <filesystem>
#include <memory>
#include <string>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudObject;

	namespace Persistence
	{
		class ICloudObjectSerializer
		{
		public:
			using Ptr = std::shared_ptr<ICloudObjectSerializer>;

			virtual ~ICloudObjectSerializer() = default;

			// Serialize CloudObject to JSON text file
			virtual bool SerializeToFile(const CloudObject &cloudObject, const std::filesystem::path &filePath) = 0;

			// Serialize CloudObject to JSON string
			virtual std::string SerializeToString(const CloudObject &cloudObject) = 0;
		};
	}
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_ICLOUD_OBJECT_SERIALIZER_H__
