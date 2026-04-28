//------------------------------------------------------------
// Name: CloudBundleDeserializer.h
//
// Description: Deserializer for CloudBundle objects from JSON text files
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_BUNDLE_DESERIALIZER_H__
#define __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_BUNDLE_DESERIALIZER_H__

#include "ICloudObjectDeserializer.h"

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	class CloudBundleDeserializer : public ICloudObjectDeserializer
	{
	public:
		using Ptr = std::shared_ptr<CloudBundleDeserializer>;

		CloudBundleDeserializer() = default;
		~CloudBundleDeserializer() override = default;

		static Ptr Create();

		// ICloudObjectDeserializer interface
		std::shared_ptr<CloudObject> DeserializeFromFile(const std::filesystem::path &filePath) override;
		std::shared_ptr<CloudObject> DeserializeFromString(const std::string &jsonString) override;

	private:
		CloudBundleDeserializer(const CloudBundleDeserializer&) = delete;
		CloudBundleDeserializer &operator=(const CloudBundleDeserializer&) = delete;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_CLOUD_BUNDLE_DESERIALIZER_H__
