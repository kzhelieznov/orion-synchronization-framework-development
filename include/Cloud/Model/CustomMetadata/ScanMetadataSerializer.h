//------------------------------------------------------------
// Name: ScanMetadataSerializer.h
//
// Description: Header for ScanMetadataSerializer class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_SCAN_CUSTOM_METADATA_SERIALIZER_H__
#define __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_SCAN_CUSTOM_METADATA_SERIALIZER_H__

#include "ICustomMetadataSerializer.h"
#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudObject;
}

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	class ScanMetadataSerializer : public ICustomMetadataSerializer
	{
		using Ptr = std::shared_ptr<ScanMetadataSerializer>;
	public:
		~ScanMetadataSerializer();

		static Ptr Create();

		std::string Serialize(const CloudObject &cloudObject) override;

	private:
		ScanMetadataSerializer();
		ScanMetadataSerializer(const ScanMetadataSerializer&) = delete;
		ScanMetadataSerializer &operator=(const ScanMetadataSerializer&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}


#endif // __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_SCAN_CUSTOM_METADATA_SERIALIZER_H__

