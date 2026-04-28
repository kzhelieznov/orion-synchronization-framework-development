//------------------------------------------------------------
// Name: TagMetadataDeserializer.h
//
// Description: Header for TagMetadataDeserializer class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_TAG_METADATA_DESERIALIZER_H__
#define __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_TAG_METADATA_DESERIALIZER_H__

#include "ICustomMetadataDeserializer.h"
#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudObject;
}

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	class TagMetadataDeserializer : public ICustomMetadataDeserializer
	{
		using Ptr = std::shared_ptr<TagMetadataDeserializer>;
	public:
		~TagMetadataDeserializer();

		static Ptr Create();

		void Deserialize(CloudObject &destination, const std::vector<uint8_t> &jsonData) override;

	private:
		TagMetadataDeserializer();
		TagMetadataDeserializer(const TagMetadataDeserializer &) = delete;
		TagMetadataDeserializer &operator=(const TagMetadataDeserializer &) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_TAG_METADATA_DESERIALIZER_H__
