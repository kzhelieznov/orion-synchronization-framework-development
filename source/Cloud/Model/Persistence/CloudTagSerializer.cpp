//------------------------------------------------------------
// Name: CloudTagSerializer.cpp
//
// Description: CloudTagSerializer class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/Persistence/CloudTagSerializer.h"
#include "Cloud/Model/Persistence/CloudObjectJsonSerializer.h"
#include "Cloud/Model/Persistence/CloudObjectSerializationConstants.h"
#include "Cloud/Model/CloudTag.h"

#include "Helpers/Json.h"

#include "Base/Logger.h"

#include <fstream>

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	namespace
	{
		nlohmann::json FileRepresentationToJson(const FileRepresentation &file)
		{
			nlohmann::json json;
			json[kSize] = Helpers::Json::ToJson(file.m_size);
			json[kReferencedAsset] = Helpers::Json::ToJson(file.m_referencedAsset);
			json[kUri] = Helpers::Json::ToJson(file.m_uri);
			json[kLocalFileReference] = Helpers::Json::ToJson(file.m_localFileReference);
			json[kChecksum] = Helpers::Json::ToJson(file.m_checksum);
			json[kIsVisible] = Helpers::Json::ToJson(file.m_visible);

			return json;
		}

		nlohmann::json ThumbnailPropertiesToJson(const ThumbnailProperties &thumbnail)
		{
			nlohmann::json json;
			json[kId] = Helpers::Json::ToJson(thumbnail.m_id);
			json[kName] = Helpers::Json::ToJson(thumbnail.m_name);
			json[kLastModificationTime] = Helpers::Json::ToJson(thumbnail.m_lastModificationTime);
			json[kIsSynchronized] = Helpers::Json::ToJson(thumbnail.m_isSynchronized);

			return json;
		}

		nlohmann::json TagThumbnailToJson(const CloudTag::TagThumbnail &thumbnail)
		{
			auto json = ThumbnailPropertiesToJson(thumbnail);
			json[kDownloadUrl] = thumbnail.m_downloadUrl;

			return json;
		}

		nlohmann::json TagAttachmentToJson(const TagAttachment &attachment)
		{
			nlohmann::json json;
			json[kUuid] = Helpers::Json::ToJson(attachment.m_uuid);
			json[kOriginalId] = Helpers::Json::ToJson(attachment.m_originalId);
			json[kMimeType] = Helpers::Json::ToJson(attachment.m_MIMEType);
			json[kUri] = Helpers::Json::ToJson(attachment.m_uri);
			json[kUploadUrl] = Helpers::Json::ToJson(attachment.m_uploadUrl);
			json[kAttachmentType] = Helpers::Json::ToJson(attachment.m_attachmentType);
			json[kFileReference] = FileRepresentationToJson(attachment.m_fileReference);
			json[kThumbnailProperties] = ThumbnailPropertiesToJson(attachment.m_thumbnail);
			
			return json;
		}

		nlohmann::json TagCategoryAssignmentToJson(const TagCategoryAssignment &category)
		{
			nlohmann::json json;
			json[kCategoryId] = Helpers::Json::ToJson(category.first);
			json[kValueId] = Helpers::Json::ToJson(category.second);

			return json;
		}

		nlohmann::json TagFieldToJson(const TagField &field)
		{
			nlohmann::json json;
			json[kFieldLabelId] = Helpers::Json::ToJson(field.m_fieldLabelId);
			json[kValueId] = Helpers::Json::ToJson(field.m_value);

			return json;
		}
	}

	CloudTagSerializer::Ptr CloudTagSerializer::Create()
	{
		return std::make_shared<CloudTagSerializer>();
	}

	std::string CloudTagSerializer::SerializeToString(const CloudObject &cloudObject)
	{
		nlohmann::json jsonObject = CloudObjectJsonSerializer::CloudObjectToJson(cloudObject);

		const auto &cloudTag = static_cast<const CloudTag &>(cloudObject);
		// Serialize CloudTag-specific fields
		jsonObject[kOwnerId] = Helpers::Json::ToJson(cloudTag.GetOwnerId());
		jsonObject[kParentId] = Helpers::Json::ToJson(cloudTag.GetParentId());

		jsonObject[kAttachments] = Helpers::Json::ToJsonArray(cloudTag.GetAttachments(), TagAttachmentToJson);
		jsonObject[kCameraPosition] = Helpers::Json::ToJson(cloudTag.GetCameraPosition());
		jsonObject[kCategories] = Helpers::Json::ToJsonArray(cloudTag.GetCategories(), TagCategoryAssignmentToJson);
		jsonObject[kPosition] = Helpers::Json::ToJson(cloudTag.GetPosition());
		jsonObject[kFields] = Helpers::Json::ToJsonArray(cloudTag.GetTagFields(), TagFieldToJson);
		jsonObject[kThumbnail] = TagThumbnailToJson(cloudTag.GetThumbnail());

		return jsonObject.dump(4);
	}

	bool CloudTagSerializer::SerializeToFile(const CloudObject &cloudObject, const std::filesystem::path &filePath)
	{
		try
		{
			std::string jsonString = SerializeToString(cloudObject);
			std::ofstream file(filePath);
			if (!file.is_open())
			{
				Base::Logger::Log(Base::LogLevel::Error, "Failed to open file for writing: {}", filePath.string());
				return false;
			}
			file << jsonString;
			file.close();
			return true;
		}
		catch (const std::exception &e)
		{
			Base::Logger::Log(Base::LogLevel::Error, "Failed to serialize CloudScan to file: {}", e.what());
			return false;
		}
	}
}
