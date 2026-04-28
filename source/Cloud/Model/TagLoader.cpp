//------------------------------------------------------------
// Name: TagLoader.cpp
//
// Description: TagLoader base class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/TagLoader.h"
#include "Cloud/Model/AnnotationNode.h"
#include "Base/Logger.h"

namespace Hexagon::Orion::Cloud::Model
{
	struct TagLoader::Impl
	{
		bool Load(CloudTag &tag, const Node &node)
		{
			const auto &annotationNode = static_cast<const AnnotationNode &>(node);

			tag.SetName(annotationNode.GetTitle());
			tag.SetDescription(annotationNode.GetDescription());
			tag.SetCameraPosition(annotationNode.GetLookAt().ref);

			for (const auto &categoryOrField : annotationNode.GetCategories())
			{
				if (categoryOrField.categoryType == AnnotationCategoryData::CategoryType::PredefinedList)
				{
					tag.AddCategory(categoryOrField.categoryId, categoryOrField.value);
				}
				else if (categoryOrField.categoryType == AnnotationCategoryData::CategoryType::Text)
				{
					TagField tagField;
					tagField.m_fieldLabelId = categoryOrField.categoryId;
					tagField.m_value = categoryOrField.value;
					tag.AddTagField(tagField);
				}
			}

			for (const auto &file : annotationNode.GetFiles())
			{
				TagAttachment attachment;
				attachment.m_uuid = file.id;
				attachment.m_originalId = file.originalId;
				attachment.m_uri = file.path;
				attachment.m_uploadUrl = file.uploadUrl;
				attachment.m_MIMEType = file.mediaType;
				attachment.m_fileReference.m_referencedAsset = file.originalId;
				attachment.m_fileReference.m_uri = file.path;
				attachment.m_fileReference.m_localFileReference = file.fileName;
				// TODO: Load attachment thumbnail from custom metadata
				tag.AddAttachment(attachment);
			}

			if (!annotationNode.GetThumbnailPath().empty())
			{
				CloudTag::TagThumbnail thumbnail;
				thumbnail.m_downloadUrl = annotationNode.GetThumbnailPath();
				tag.SetThumbnail(thumbnail);
			}

			return true;
		}
	};

	TagLoader::TagLoader()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	TagLoader::~TagLoader() = default;

	bool TagLoader::Load(CloudTag &tag, const Node &node)
	{
		return m_pImpl->Load(tag, node);
	}
}
