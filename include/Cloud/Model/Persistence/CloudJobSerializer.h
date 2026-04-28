//------------------------------------------------------------
// Name: CloudJobSerializer.h
//
// Description: Serializer for CloudJob objects to JSON text files
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_JOB_SERIALIZER_H__
#define __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_JOB_SERIALIZER_H__

#include "ICloudObjectSerializer.h"

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	class CloudJobSerializer : public ICloudObjectSerializer
	{
	public:
		using Ptr = std::shared_ptr<CloudJobSerializer>;

		CloudJobSerializer() = default;
		~CloudJobSerializer() override = default;

		static Ptr Create();

		// ICloudObjectSerializer interface
		bool SerializeToFile(const CloudObject &cloudObject, const std::filesystem::path &filePath) override;
		std::string SerializeToString(const CloudObject &cloudObject) override;

	private:
		CloudJobSerializer(const CloudJobSerializer&) = delete;
		CloudJobSerializer &operator=(const CloudJobSerializer&) = delete;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_JOB_SERIALIZER_H__
