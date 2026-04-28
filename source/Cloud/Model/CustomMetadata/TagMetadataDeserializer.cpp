//------------------------------------------------------------
// Name: TagMetadataDeserializer.cpp
//
// Description: TagMetadataDeserializer class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Uuid.h"
#include "Base/Logger.h"
#include "Helpers/Json.h"

#include "Cloud/Model/CloudObject.h"
#include "Cloud/Model/CloudTag.h"
#include "Cloud/Model/CustomMetadata/Common/CommonDeserializers.h"
#include "Cloud/Model/CustomMetadata/Common/ThumbnailMetadata.h"
#include "Cloud/Model/CustomMetadata/TagMetadata.h"
#include "Cloud/Model/CustomMetadata/TagMetadataDeserializer.h"

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	struct TagMetadataDeserializer::Impl
	{
		Impl()
		{

		}

		static TagAttachment DeserializeAttachment(const Helpers::Json::Reader &reader)
		{
			TagAttachment attachment;
			attachment.m_uuid = Base::Uuid(reader.ReadObjectThrow<std::string>(Attachment::kUuid));
			attachment.m_originalId = Base::Uuid(reader.ReadObjectThrow<std::string>(Attachment::kOriginalId));
			attachment.m_MIMEType = reader.ReadObjectThrow<std::string>(Attachment::kMIMEType);
			attachment.m_attachmentType = static_cast<AttachmentType>(reader.ReadObjectThrow<int>(kAttachmentType));

			{
				auto fileRefJson = reader.ReadObjectThrow(FileRef::kFileReference);
				Helpers::Json::Reader fileRefReader{ fileRefJson };
				attachment.m_fileReference = FileRepresentationFromJsonThrow(fileRefReader);
			}

			{
				auto thumbnailJson = reader.ReadObjectThrow(AttachmentThumbnail::kThumbnailProperties);
				Helpers::Json::Reader thumbnailReader{ thumbnailJson };
				attachment.m_thumbnail = ThumbnailFromJsonThrow(thumbnailReader);
			}

			return attachment;
		}

		void Deserialize(CloudObject &destination, const std::vector<uint8_t> &jsonData)
		{
			auto &cloudTag = static_cast<CloudTag &>(destination);
			const auto jsonObject = nlohmann::json::from_bson(jsonData);
			Helpers::Json::Reader reader{ jsonObject };

			try
			{
				{
					auto thumbnailJson = reader.ReadObjectThrow(Thumbnail::kThumbnail);
					Helpers::Json::Reader thumbnailReader{ thumbnailJson };
					CloudTag::TagThumbnail thumbnail;
					static_cast<ThumbnailProperties &>(thumbnail) = ThumbnailFromJsonThrow(thumbnailReader);
					cloudTag.MergeThumbnail(thumbnail);
				}

				auto attachments = reader.ReadArrayObjectThrow<TagAttachment>(kAttachments,
					[](const Helpers::Json::Reader &attachmentReader) -> TagAttachment
					{
						return DeserializeAttachment(attachmentReader);
					});
				cloudTag.MergeAttachments(attachments);
			}
			catch (const Helpers::Json::JsonException &e)
			{
				const std::string errorMsg = std::format("[TagMetadataDeserializer] Invalid JSON data: '{}' key not found", e.GetField());
				Base::Logger::Log(Base::LogLevel::Warning, errorMsg);
				throw std::runtime_error(errorMsg);
			}
		}
	};

	TagMetadataDeserializer::TagMetadataDeserializer() : m_pImpl(std::make_unique<Impl>())
	{
	}

	TagMetadataDeserializer::~TagMetadataDeserializer() = default;

	TagMetadataDeserializer::Ptr TagMetadataDeserializer::Create()
	{
		return Ptr(new TagMetadataDeserializer());
	}

	void TagMetadataDeserializer::Deserialize(CloudObject &destination, const std::vector<uint8_t> &jsonData)
	{
		return m_pImpl->Deserialize(destination, jsonData);
	}
}
