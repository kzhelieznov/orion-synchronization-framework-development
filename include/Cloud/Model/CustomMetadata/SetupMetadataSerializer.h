//------------------------------------------------------------
// Name: SetupMetadataSerializer.h
//
// Description: Header for SetupMetadataSerializer class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_SETUP_CUSTOM_METADATA_SERIALIZER_H__
#define __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_SETUP_CUSTOM_METADATA_SERIALIZER_H__

#include "ICustomMetadataSerializer.h"
#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudObject;
}

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	class SetupMetadataSerializer : public ICustomMetadataSerializer
	{
		using Ptr = std::shared_ptr<SetupMetadataSerializer>;
	public:
		~SetupMetadataSerializer();

		static Ptr Create();

		std::string Serialize(const CloudObject &cloudObject) override;

	private:
		SetupMetadataSerializer();
		SetupMetadataSerializer(const SetupMetadataSerializer&) = delete;
		SetupMetadataSerializer &operator=(const SetupMetadataSerializer&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}


#endif // __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_SETUP_CUSTOM_METADATA_SERIALIZER_H__

