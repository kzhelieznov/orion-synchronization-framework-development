//------------------------------------------------------------
// Name: CloudBundleSerializer.h
//
// Description: Serializer for CloudBundle objects to JSON text files
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_BUNDLE_SERIALIZER_H__
#define __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_BUNDLE_SERIALIZER_H__

#include "ICloudObjectSerializer.h"

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	class CloudBundleSerializer : public ICloudObjectSerializer
	{
	public:
		using Ptr = std::shared_ptr<CloudBundleSerializer>;

		CloudBundleSerializer() = default;
		~CloudBundleSerializer() override = default;

		static Ptr Create();

		// ICloudObjectSerializer interface
		bool SerializeToFile(const CloudObject &cloudObject, const std::filesystem::path &filePath) override;
		std::string SerializeToString(const CloudObject &cloudObject) override;

	private:
		CloudBundleSerializer(const CloudBundleSerializer&) = delete;
		CloudBundleSerializer &operator=(const CloudBundleSerializer&) = delete;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_BUNDLE_SERIALIZER_H__
