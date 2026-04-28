//------------------------------------------------------------
// Name: CloudSetupSerializer.h
//
// Description: Serializer for CloudSetup objects to JSON text files
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_SETUP_SERIALIZER_H__
#define __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_SETUP_SERIALIZER_H__

#include "ICloudObjectSerializer.h"

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	class CloudSetupSerializer : public ICloudObjectSerializer
	{
	public:
		using Ptr = std::shared_ptr<CloudSetupSerializer>;

		CloudSetupSerializer() = default;
		~CloudSetupSerializer() override = default;

		static Ptr Create();

		// ICloudObjectSerializer interface
		bool SerializeToFile(const CloudObject &cloudObject, const std::filesystem::path &filePath) override;
		std::string SerializeToString(const CloudObject &cloudObject) override;

	private:
		CloudSetupSerializer(const CloudSetupSerializer&) = delete;
		CloudSetupSerializer &operator=(const CloudSetupSerializer&) = delete;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_SETUP_SERIALIZER_H__
