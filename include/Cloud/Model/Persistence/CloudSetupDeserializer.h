//------------------------------------------------------------
// Name: CloudSetupDeserializer.h
//
// Description: Deserializer for CloudScan objects from JSON text files
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_SETUP_DESERIALIZER_H__
#define __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_SETUP_DESERIALIZER_H__

#include "ICloudObjectDeserializer.h"

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	class CloudSetupDeserializer : public ICloudObjectDeserializer
	{
	public:
		using Ptr = std::shared_ptr<CloudSetupDeserializer>;

		CloudSetupDeserializer() = default;
		~CloudSetupDeserializer() override = default;

		static Ptr Create();

		// ICloudObjectDeserializer interface
		std::shared_ptr<CloudObject> DeserializeFromFile(const std::filesystem::path &filePath) override;
		std::shared_ptr<CloudObject> DeserializeFromString(const std::string &jsonString) override;

	private:
		CloudSetupDeserializer(const CloudSetupDeserializer&) = delete;
		CloudSetupDeserializer &operator=(const CloudSetupDeserializer&) = delete;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_SETUP_DESERIALIZER_H__
