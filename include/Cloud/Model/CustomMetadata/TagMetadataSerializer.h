//------------------------------------------------------------
// Name: TagMetadataSerializer.h
//
// Description: Header for TagMetadataSerializer class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_TAG_METADATA_SERIALIZER_H__
#define __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_TAG_METADATA_SERIALIZER_H__

#include "ICustomMetadataSerializer.h"
#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudObject;
}

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	class TagMetadataSerializer : public ICustomMetadataSerializer
	{
		using Ptr = std::shared_ptr<TagMetadataSerializer>;
	public:
		~TagMetadataSerializer();

		static Ptr Create();

		std::string Serialize(const CloudObject &cloudObject) override;

	private:
		TagMetadataSerializer();
		TagMetadataSerializer(const TagMetadataSerializer &) = delete;
		TagMetadataSerializer &operator=(const TagMetadataSerializer &) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_TAG_METADATA_SERIALIZER_H__
