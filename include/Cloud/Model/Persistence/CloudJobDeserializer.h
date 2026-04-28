//------------------------------------------------------------
// Name: CloudJobDeserializer.h
//
// Description: Deserializer for CloudSetup objects from JSON text files
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_JOB_DESERIALIZER_H__
#define __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_JOB_DESERIALIZER_H__

#include "ICloudObjectDeserializer.h"

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	class CloudJobDeserializer : public ICloudObjectDeserializer
	{
	public:
		using Ptr = std::shared_ptr<CloudJobDeserializer>;

		CloudJobDeserializer() = default;
		~CloudJobDeserializer() override = default;

		static Ptr Create();

		// ICloudObjectDeserializer interface
		std::shared_ptr<CloudObject> DeserializeFromFile(const std::filesystem::path &filePath) override;
		std::shared_ptr<CloudObject> DeserializeFromString(const std::string &jsonString) override;

	private:
		CloudJobDeserializer(const CloudJobDeserializer&) = delete;
		CloudJobDeserializer &operator=(const CloudJobDeserializer&) = delete;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_JOB_DESERIALIZER_H__
