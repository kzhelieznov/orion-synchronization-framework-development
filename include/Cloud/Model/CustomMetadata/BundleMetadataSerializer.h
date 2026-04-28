//------------------------------------------------------------
// Name: BundleMetadataSerializer.h
//
// Description: Header for BundleMetadataSerializer class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_BUNDLE_CUSTOM_METADATA_SERIALIZER_H__
#define __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_BUNDLE_CUSTOM_METADATA_SERIALIZER_H__

#include "ICustomMetadataSerializer.h"
#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudObject;
}

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	class BundleMetadataSerializer : public ICustomMetadataSerializer
	{
		using Ptr = std::shared_ptr<BundleMetadataSerializer>;
	public:
		~BundleMetadataSerializer();

		static Ptr Create();

		std::string Serialize(const CloudObject &cloudObject) override;

	private:
		BundleMetadataSerializer();
		BundleMetadataSerializer(const BundleMetadataSerializer&) = delete;
		BundleMetadataSerializer &operator=(const BundleMetadataSerializer&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}


#endif // __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_BUNDLE_CUSTOM_METADATA_SERIALIZER_H__

