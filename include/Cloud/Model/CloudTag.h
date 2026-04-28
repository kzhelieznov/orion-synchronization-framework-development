//------------------------------------------------------------
// Name: CloudTag.h
//
// Description: Header for CloudTag class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_MODEL_CLOUD_TAG_H__
#define __HEXAGON_ORION_CLOUD_MODEL_CLOUD_TAG_H__

#include "CloudObject.h"
#include "ThumbnailProperties.h"
#include "Helpers/MathTypes.h"

#include <memory>
#include <string>
#include <vector>

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	class TagMetadataDeserializer;
}

namespace Hexagon::Orion::Cloud::Model
{
	enum class AttachmentType
	{
		Undefined = 0,
		Document = 1,
		Video = 2,
		Audio = 3,
		Picture = 4,
		Text = 5,
		Measurement = 6,
		CMI = 7,
		Target = 8,
		TargetReferenceFile = 9,
		Clipping_Region = 10,
		GapPointCloud = 11,
		Metadata = 12,
		TrajectoryTag = 13,
		StaticScanTag = 14,
		GnssTag = 15,
		MultipleAttachmentTag = 16,
		Url = 17,
	};

	struct TagAttachment
	{
		Base::Uuid m_uuid;
		Base::Uuid m_originalId;
		std::string m_MIMEType;
		std::string m_uri;
		std::string m_uploadUrl;
		AttachmentType m_attachmentType;
		FileRepresentation m_fileReference;
		ThumbnailProperties m_thumbnail;
	};


	struct TagField
	{
		Base::Uuid m_fieldLabelId;
		std::string m_value;
	};

	using TagCategoryAssignment = std::pair<Base::Uuid, std::string>; // <CategoryId, value>

	class CloudTag : public CloudObject
	{
	public:
		using Ptr = std::shared_ptr<CloudTag>;

		struct TagThumbnail : public ThumbnailProperties
		{
			std::string m_downloadUrl;
		};

		CloudTag();

		const Base::Uuid &GetOwnerId() const
		{
			return m_ownerId;
		}

		const Base::Uuid &GetParentId() const
		{
			return m_parentId;
		}

		void SetOwnerId(const Base::Uuid &ownerId)
		{
			m_ownerId = ownerId;
		}

		void SetParentId(const Base::Uuid &parentId)
		{
			m_parentId = parentId;
		}

		const Helpers::Math::Vector3d &GetPosition() const
		{
			return m_position;
		}

		const Helpers::Math::Vector3d &GetCameraPosition() const
		{
			return m_cameraPosition;
		}

		const TagThumbnail &GetThumbnail() const
		{
			return m_thumbnail;
		}

		const std::vector<TagCategoryAssignment> &GetCategories() const
		{
			return m_categories;
		}

		const std::vector<TagField> &GetTagFields() const
		{
			return m_tagFields;
		}

		const std::vector<TagAttachment> &GetAttachments() const
		{
			return m_attachments;
		}

		void SetPosition(const Helpers::Math::Vector3d &position)
		{
			m_position = position;
		}


		void SetCameraPosition(const Helpers::Math::Vector3d &cameraPosition)
		{
			m_cameraPosition = cameraPosition;
		}

		void SetThumbnail(const TagThumbnail &thumbnail)
		{
			m_thumbnail = thumbnail;
		}

		void SetCategories(const std::vector<TagCategoryAssignment> &categories)
		{
			m_categories = categories;
		}

		void AddCategory(const Base::Uuid &categoryId, const std::string &value)
		{
			m_categories.emplace_back(categoryId, value);
		}

		void SetTagFields(const std::vector<TagField> &tagFields)
		{
			m_tagFields = tagFields;
		}
		void AddTagField(const TagField &tagField)
		{
			m_tagFields.push_back(tagField);
		}

		void SetAttachments(const std::vector<TagAttachment> &attachments)
		{
			m_attachments = attachments;
		}

		void SetAttachments(std::vector<TagAttachment> &&attachments)
		{
			m_attachments = std::move(attachments);
		}

		void AddAttachment(const TagAttachment &attachment)
		{
			m_attachments.push_back(attachment);
		}

		void MergeAttachments(const std::vector<TagAttachment> &other);
		void MergeThumbnail(const TagThumbnail &other);

		static Ptr Load(const Base::Uuid &objectId);
		bool Load() override;
		bool LoadFromNode(const Node &node) override;
		LoadedObjects DeepLoad() override;
		bool Store() override;
		bool Remove() override;
		CloudObject::Ptr Clone() override
		{
			auto newTag = std::make_shared<CloudTag>();
			CloneInternal(newTag);
			return newTag;
		}
	protected:
		void CloneInternal(CloudObject::Ptr object) override
		{
			CloudObject::CloneInternal(object);
			auto &tag = static_cast<CloudTag &>(*object);
			tag.m_ownerId = m_ownerId;
			tag.m_parentId = m_parentId;
			tag.m_position = m_position;
			tag.m_cameraPosition = m_cameraPosition;
			tag.m_thumbnail = m_thumbnail;
			tag.m_categories = m_categories;
			tag.m_tagFields = m_tagFields;
			tag.m_attachments = m_attachments;
		}

	private:
		CloudTag(const CloudTag &) = delete;
		CloudTag &operator=(const CloudTag &) = delete;

		void UpdateFromAnnotationNode(const Node &node);

		Base::Uuid m_ownerId;
		Base::Uuid m_parentId;
		Helpers::Math::Vector3d m_position;
		Helpers::Math::Vector3d m_cameraPosition;
		TagThumbnail m_thumbnail;
		std::vector<TagCategoryAssignment> m_categories;
		std::vector<TagField> m_tagFields;
		std::vector<TagAttachment> m_attachments;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_CLOUD_TAG_H__
