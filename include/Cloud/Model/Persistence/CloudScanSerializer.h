//------------------------------------------------------------
// Name: CloudScanSerializer.h
//
// Description: Serializer for CloudScan objects to JSON text files
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_SCAN_SERIALIZER_H__
#define __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_SCAN_SERIALIZER_H__

#include "ICloudObjectSerializer.h"

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	class CloudScanSerializer : public ICloudObjectSerializer
	{
	public:
		using Ptr = std::shared_ptr<CloudScanSerializer>;

		CloudScanSerializer() = default;
		~CloudScanSerializer() override = default;

		static Ptr Create();

		// ICloudObjectSerializer interface
		bool SerializeToFile(const CloudObject &cloudObject, const std::filesystem::path &filePath) override;
		std::string SerializeToString(const CloudObject &cloudObject) override;

	private:
		CloudScanSerializer(const CloudScanSerializer&) = delete;
		CloudScanSerializer &operator=(const CloudScanSerializer&) = delete;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_SCAN_SERIALIZER_H__
