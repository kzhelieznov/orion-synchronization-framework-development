//------------------------------------------------------------
// Name: CommonSerializers.h
//
// Description: Common serialization helpers shared across
//              custom metadata serializers
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_COMMON_SERIALIZERS_H__
#define __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_COMMON_SERIALIZERS_H__

#include "Helpers/Json.h"
#include "Cloud/Model/CloudObject.h"
#include "Cloud/Model/CustomMetadata/Common/ThumbnailMetadata.h"
#include "Cloud/Model/CustomMetadata/TagMetadata.h"
#include <nlohmann/json.hpp>

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	inline nlohmann::json ToJson(const FileRepresentation &fileRep)
	{
		nlohmann::json jsonObject;
		jsonObject[FileRef::kSize] = Helpers::Json::ToJson(fileRep.m_size);
		jsonObject[FileRef::kReferencedAsset] = Helpers::Json::ToJson(fileRep.m_referencedAsset);
		jsonObject[FileRef::kUri] = Helpers::Json::ToJson(fileRep.m_uri);
		jsonObject[FileRef::kLocalFileReference] = Helpers::Json::ToJson(fileRep.m_localFileReference);
		jsonObject[FileRef::kChecksum] = Helpers::Json::ToJson(fileRep.m_checksum);
		jsonObject[FileRef::kVisible] = Helpers::Json::ToJson(fileRep.m_visible);
		return jsonObject;
	}

	inline nlohmann::json ToJson(const ThumbnailProperties &thumbnail)
	{
		nlohmann::json jsonObject;
		jsonObject[Thumbnail::kThumbnailId] = Helpers::Json::ToJson(thumbnail.m_id);
		jsonObject[Thumbnail::kThumbnailName] = Helpers::Json::ToJson(thumbnail.m_name);
		jsonObject[Thumbnail::kLastModificationTime] = Helpers::Json::ToJson(thumbnail.m_lastModificationTime);
		return jsonObject;
	}
}

#endif // __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_COMMON_SERIALIZERS_H__
