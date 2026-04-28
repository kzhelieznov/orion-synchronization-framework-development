//------------------------------------------------------------
// Name: CommonDeserializers.h
//
// Description: Common deserialization helpers shared across
//              custom metadata deserializers
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_COMMON_DESERIALIZERS_H__
#define __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_COMMON_DESERIALIZERS_H__

#include "Base/Uuid.h"
#include "Helpers/Json.h"
#include "Cloud/Model/CloudObject.h"
#include "Cloud/Model/CustomMetadata/Common/ThumbnailMetadata.h"
#include "Cloud/Model/CustomMetadata/TagMetadata.h"

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	inline ThumbnailProperties ThumbnailFromJsonThrow(const Helpers::Json::Reader &reader)
	{
		ThumbnailProperties thumbnail;
		thumbnail.m_id = reader.ReadObjectThrow<Base::Uuid>(Thumbnail::kThumbnailId);
		thumbnail.m_name = reader.ReadObjectThrow<std::string>(Thumbnail::kThumbnailName);
		thumbnail.m_lastModificationTime = reader.ReadObjectThrow<uint64_t>(Thumbnail::kLastModificationTime);
		return thumbnail;
	}

	inline FileRepresentation FileRepresentationFromJsonThrow(const Helpers::Json::Reader &reader)
	{
		FileRepresentation fileRef;
		fileRef.m_size = reader.ReadObjectThrow<size_t>(FileRef::kSize);
		fileRef.m_referencedAsset = reader.ReadObjectThrow<std::string>(FileRef::kReferencedAsset);
		fileRef.m_localFileReference = reader.ReadObjectThrow<std::string>(FileRef::kLocalFileReference);
		fileRef.m_checksum = reader.ReadObjectThrow<std::string>(FileRef::kChecksum);
		fileRef.m_visible = reader.ReadObjectThrow<bool>(FileRef::kVisible);
		return fileRef;
	}
}

#endif // __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_COMMON_DESERIALIZERS_H__
