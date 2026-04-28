//------------------------------------------------------------
// Name: SetupMetadataDeserializer.h
//
// Description: Header for SetupMetadataDeserializer class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_SETUP_CUSTOM_METADATA_DESERIALIZER_H__
#define __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_SETUP_CUSTOM_METADATA_DESERIALIZER_H__

#include "ICustomMetadataDeserializer.h"
#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudObject;
}

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	class SetupMetadataDeserializer : public ICustomMetadataDeserializer
	{
		using Ptr = std::shared_ptr<SetupMetadataDeserializer>;
	public:
		~SetupMetadataDeserializer();

		static Ptr Create();

		void Deserialize(CloudObject &destination, const std::vector<uint8_t> &jsonData) override;

	private:
		SetupMetadataDeserializer();
		SetupMetadataDeserializer(const SetupMetadataDeserializer&) = delete;
		SetupMetadataDeserializer &operator=(const SetupMetadataDeserializer&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}


#endif // __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_SETUP_CUSTOM_METADATA_DESERIALIZER_H__

