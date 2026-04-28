//------------------------------------------------------------
// Name: TagMetadataSerializer.cpp
//
// Description: TagMetadataSerializer class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/CloudObject.h"
#include "Cloud/Model/CloudTag.h"
#include "Cloud/Model/CustomMetadata/Common/CommonSerializers.h"
#include "Cloud/Model/CustomMetadata/Common/ThumbnailMetadata.h"
#include "Cloud/Model/CustomMetadata/TagMetadataSerializer.h"
#include "Cloud/Model/CustomMetadata/TagMetadata.h"
#include "Helpers/Json.h"
#include <nlohmann/json.hpp>

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	struct TagMetadataSerializer::Impl
	{
		Impl()
		{
		}

		static nlohmann::json ToJson(const TagAttachment &attachment)
		{
			nlohmann::json jsonObject;
			jsonObject[Attachment::kUuid] = Helpers::Json::ToJson(attachment.m_uuid);
			jsonObject[Attachment::kOriginalId] = Helpers::Json::ToJson(attachment.m_originalId);
			jsonObject[Attachment::kMIMEType] = attachment.m_MIMEType;
			jsonObject[kAttachmentType] = static_cast<int>(attachment.m_attachmentType);
			jsonObject[FileRef::kFileReference] = CustomMetadata::ToJson(attachment.m_fileReference);
			jsonObject[AttachmentThumbnail::kThumbnailProperties] = CustomMetadata::ToJson(attachment.m_thumbnail);
			return jsonObject;
		}

		std::string Serialize(const CloudObject &cloudObject)
		{
			const auto &cloudTag = static_cast<const CloudTag &>(cloudObject);

			nlohmann::json jsonObject;

			jsonObject[Thumbnail::kThumbnail] = CustomMetadata::ToJson(static_cast<const ThumbnailProperties &>(cloudTag.GetThumbnail()));
			jsonObject[kAttachments] = Helpers::Json::ToJsonArray(cloudTag.GetAttachments(), ToJson);

			return jsonObject.dump();
		}
	};

	TagMetadataSerializer::TagMetadataSerializer() : m_pImpl(std::make_unique<Impl>())
	{
	}

	TagMetadataSerializer::~TagMetadataSerializer() = default;

	TagMetadataSerializer::Ptr TagMetadataSerializer::Create()
	{
		return Ptr(new TagMetadataSerializer());
	}

	std::string TagMetadataSerializer::Serialize(const CloudObject &cloudObject)
	{
		return m_pImpl->Serialize(cloudObject);
	}
}
