//------------------------------------------------------------
// Name: BundleMetadataDeserializer.h
//
// Description: Header for BundleMetadataDeserializer class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_BUNDLE_CUSTOM_METADATA_DESERIALIZER_H__
#define __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_BUNDLE_CUSTOM_METADATA_DESERIALIZER_H__

#include "ICustomMetadataDeserializer.h"
#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudObject;
}

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	class BundleMetadataDeserializer : public ICustomMetadataDeserializer
	{
		using Ptr = std::shared_ptr<BundleMetadataDeserializer>;
	public:
		~BundleMetadataDeserializer();

		static Ptr Create();

		void Deserialize(CloudObject &destination, const std::vector<uint8_t> &jsonData) override;

	private:
		BundleMetadataDeserializer();
		BundleMetadataDeserializer(const BundleMetadataDeserializer&) = delete;
		BundleMetadataDeserializer &operator=(const BundleMetadataDeserializer&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}


#endif // __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_BUNDLE_CUSTOM_METADATA_DESERIALIZER_H__

