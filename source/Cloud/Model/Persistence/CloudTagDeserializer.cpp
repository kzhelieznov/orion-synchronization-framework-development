//------------------------------------------------------------
// Name: CloudTagDeserializer.cpp
//
// Description: CloudTagDeserializer class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/Persistence/CloudTagDeserializer.h"
#include "Cloud/Model/Persistence/CloudObjectJsonDeserializer.h"
#include "Cloud/Model/Persistence/CloudObjectSerializationConstants.h"
#include "Cloud/Model/CloudTag.h"

#include "Helpers/Json.h"

#include "Base/Logger.h"

#include <fstream>

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	using Reader = Helpers::Json::Reader;

	namespace
	{
		FileRepresentation FileRepresentationFromJson(const nlohmann::json &jsonObject)
		{
			Reader reader{ jsonObject };
			FileRepresentation file;
			file.m_size = reader.ReadObjectThrow<size_t>(kSize);
			file.m_referencedAsset = reader.ReadObjectThrow<Base::Uuid>(kReferencedAsset);
			file.m_uri = reader.ReadObjectThrow<std::string>(kUri);
			file.m_localFileReference = reader.ReadObjectThrow<std::string>(kLocalFileReference);
			file.m_checksum = reader.ReadObjectThrow<std::string>(kChecksum);
			file.m_visible = reader.ReadObjectThrow<bool>(kIsVisible);
			return file;
		}

		ThumbnailProperties ThumbnailPropertiesFromJson(const nlohmann::json &jsonObject)
		{
			Reader reader{ jsonObject };
			ThumbnailProperties thumbnail;
			thumbnail.m_id = reader.ReadObjectThrow<Base::Uuid>(kId);
			thumbnail.m_name = reader.ReadObjectThrow<std::string>(kName);
			thumbnail.m_lastModificationTime = reader.ReadObjectThrow<uint64_t>(kLastModificationTime);
			thumbnail.m_isSynchronized = reader.ReadObjectThrow<bool>(kIsSynchronized);
			return thumbnail;
		}

		CloudTag::TagThumbnail TagThumbnailFromJson(const nlohmann::json &jsonObject)
		{
			Reader reader{ jsonObject };
			CloudTag::TagThumbnail thumbnail;
			auto base = ThumbnailPropertiesFromJson(jsonObject);
			thumbnail.m_id = base.m_id;
			thumbnail.m_name = base.m_name;
			thumbnail.m_lastModificationTime = base.m_lastModificationTime;
			thumbnail.m_isSynchronized = base.m_isSynchronized;
			thumbnail.m_downloadUrl = reader.ReadObjectThrow<std::string>(kDownloadUrl);
			return thumbnail;
		}

		TagAttachment TagAttachmentFromJson(const Reader &reader)
		{
			TagAttachment attachment;
			attachment.m_uuid = reader.ReadObjectThrow<Base::Uuid>(kUuid);
			attachment.m_originalId = reader.ReadObjectThrow<Base::Uuid>(kOriginalId);
			attachment.m_MIMEType = reader.ReadObjectThrow<std::string>(kMimeType);
			attachment.m_uri = reader.ReadObjectThrow<std::string>(kUri);
			attachment.m_uploadUrl = reader.ReadObjectThrow<std::string>(kUploadUrl);
			attachment.m_attachmentType = reader.ReadObjectThrow<AttachmentType>(kAttachmentType);
			attachment.m_fileReference = FileRepresentationFromJson(reader.ReadObjectThrow(kFileReference));
			attachment.m_thumbnail = ThumbnailPropertiesFromJson(reader.ReadObjectThrow(kThumbnailProperties));
			return attachment;
		}

		TagCategoryAssignment TagCategoryAssignmentFromJson(const Reader &reader)
		{
			TagCategoryAssignment category;
			category.first = reader.ReadObjectThrow<Base::Uuid>(kCategoryId);
			category.second = reader.ReadObjectThrow<std::string>(kValueId);
			return category;
		}

		TagField TagFieldFromJson(const Reader &reader)
		{
			TagField field;
			field.m_fieldLabelId = reader.ReadObjectThrow<Base::Uuid>(kFieldLabelId);
			field.m_value = reader.ReadObjectThrow<std::string>(kValueId);
			return field;
		}
	}

	CloudTagDeserializer::Ptr CloudTagDeserializer::Create()
	{
		return std::make_shared<CloudTagDeserializer>();
	}

	std::shared_ptr<CloudObject> CloudTagDeserializer::DeserializeFromString(const std::string &jsonString)
	{
		try
		{
			nlohmann::json jsonObject = nlohmann::json::parse(jsonString);

			auto cloudTag = CloudObjectJsonDeserializer::CloudObjectFromJson<CloudTag>(jsonObject);

			Reader reader{ jsonObject };

			cloudTag->SetOwnerId(reader.ReadObjectThrow<Base::Uuid>(kOwnerId));
			cloudTag->SetParentId(reader.ReadObjectThrow<Base::Uuid>(kParentId));

			cloudTag->SetAttachments(
				reader.ReadArrayObjectThrow<TagAttachment>(kAttachments, TagAttachmentFromJson));

			cloudTag->SetCategories(
				reader.ReadArrayObjectThrow<TagCategoryAssignment>(kCategories, TagCategoryAssignmentFromJson));

			cloudTag->SetTagFields(
				reader.ReadArrayObjectThrow<TagField>(kFields, TagFieldFromJson));

			cloudTag->SetPosition(reader.ReadObjectThrow<Helpers::Math::Vector3d>(kPosition));
			cloudTag->SetCameraPosition(reader.ReadObjectThrow<Helpers::Math::Vector3d>(kCameraPosition));
			cloudTag->SetThumbnail(TagThumbnailFromJson(reader.ReadObjectThrow(kThumbnail)));

			return cloudTag;
		}
		catch (const std::exception &e)
		{
			Base::Logger::Log(Base::LogLevel::Error, "Failed to deserialize CloudTag: {}", e.what());
			return nullptr;
		}
	}

	std::shared_ptr<CloudObject> CloudTagDeserializer::DeserializeFromFile(const std::filesystem::path &filePath)
	{
		try
		{
			std::ifstream file(filePath);
			if (!file.is_open())
			{
				Base::Logger::Log(Base::LogLevel::Error, "Failed to open file for reading: {}", filePath.string());
				return nullptr;
			}
			std::string jsonString((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
			file.close();
			return DeserializeFromString(jsonString);
		}
		catch (const std::exception &e)
		{
			Base::Logger::Log(Base::LogLevel::Error, "Failed to deserialize CloudScan from file: {}", e.what());
			return nullptr;
		}
	}
}
