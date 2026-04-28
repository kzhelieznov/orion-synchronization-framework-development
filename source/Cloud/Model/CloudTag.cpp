//------------------------------------------------------------
// Name: CloudTag.cpp
//
// Description: CloudTag class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Cloud/GraphQLManager.h"
#include "Cloud/Model/AnnotationNode.h"
#include "Cloud/Model/CloudJob.h"
#include "Cloud/Model/CloudTag.h"
#include "Cloud/Model/CustomMetadata/CustomMetadataManager.h"
#include "Cloud/Model/CustomMetadataNode.h"
#include "Cloud/Model/TagLoaderFactory.h"
#include "Cloud/SessionManager.h"
#include "SynchronizationFramework.h"

#include <algorithm>

namespace Hexagon::Orion::Cloud::Model
{
	namespace
	{
		inline Base::Uuid GetRealCloudId(const Base::Uuid &objectId)
		{
			// fail fast
			if (objectId.IsNull())
			{
				return objectId;
			}

			auto &framework = SynchronizationFramework::GetInstance();
			auto &cacheManager = framework.GetCacheManager();

			const auto cloudObject = cacheManager.LookUp(GetModelId(objectId));
			if (!cloudObject)
			{
				return Base::Uuid::Null();
			}
			Base::Uuid cloudId = cloudObject->GetId();
			if (cloudObject->GetType() == DataModel::DataType::Job)
			{
				cloudId = std::static_pointer_cast<CloudJob>(cloudObject)->GetSceneRootId();
			}
			return cloudId;
		}
	}
	CloudTag::CloudTag() : CloudObject(DataModel::DataType::Tag)
	{
	}

	bool CloudTag::Load()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();

		Base::Logger::Log(Base::LogLevel::Warning, "[CloudTag] Loading tag directly is very inefficient, use DeppLoad on parent instead");
		auto parentId = GetRealCloudId(GetParentId());
		if (parentId.IsNull())
		{
			Base::Logger::Log(Base::LogLevel::Error, "[CloudTag] Cannot load tag without parent ID");
			return false;
		}

		auto parentNode = graphQLManager.GetSceneNodeDetails(parentId);
		if (!parentNode)
		{
			return false;
		}

		for (const auto &child : parentNode->GetChildren())
		{
			if (child->GetId() != GetId())
			{
				continue;
			}

			return LoadFromNode(*child);
		}

		return false;
	}

	CloudTag::Ptr CloudTag::Load(const Base::Uuid &objectId)
	{
		auto tag = std::make_shared<CloudTag>();
		tag->SetId(objectId);
		return tag->Load() ? tag : nullptr;
	}

	bool CloudTag::LoadFromNode(const Node &node)
	{
		if (node.GetType() != NodeType::LabelAnnotation &&
		    node.GetType() != NodeType::LimitingBoxAnnotation &&
		    node.GetType() != NodeType::MeasurementAnnotation)
		{
			Base::Logger::Log(Base::LogLevel::Error, "[CloudTag] LoadFromNode: expected annotation node, got different type");
			return false;
		}

		SetId(node.GetId());
		SetLocalId(GetModelId(node.GetId()));
		SetOriginalId(node.GetOriginalId());
		SetModificationTime(node.GetModificationTime());
		SetCascadeModificationTime(node.GetCascadeModificationTime());

		auto loader = TagLoaderFactory::Create(node.GetType());
		if (loader)
		{
			loader->Load(*this, node);
		}
		else
		{
			Base::Logger::Log(Base::LogLevel::Warning,
				"[CloudTag] No loader found for node type, tag data will be incomplete");
		}

		// Phase 2: Load custom metadata (deserializer merges into this tag)
		for (const auto &child : node.GetChildren())
		{
			if (child->GetType() == NodeType::CustomMetadata)
			{
				auto customMetadataManager = CustomMetadata::CustomMetadataManager::Create<CloudTag>();
				if (!customMetadataManager->Load(*child, *this))
				{
					Base::Logger::Log(Base::LogLevel::Warning,
						"[CloudTag] Failed to load custom metadata, tag data will be incomplete");
				}
				break;
			}
		}

		OnLoad();
		return true;
	}

	CloudObject::LoadedObjects CloudTag::DeepLoad()
	{
		Base::Logger::Log(Base::LogLevel::Info, "[CloudTag] DeepLoad is not implemented for this type");
		return {};
	}

	bool CloudTag::Store()
	{
		auto parentId = GetRealCloudId(GetParentId());
		if (parentId.IsNull())
		{
			Base::Logger::Log(Base::LogLevel::Error, "[CloudTag] Cannot store tag without parent ID");
			return false;
		}

		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();

		const AnnotationLookAtData lookAt = {
			.ref = m_cameraPosition,
		};

		std::vector<AnnotationFile> annotationFiles;
		for (const auto &attachment : m_attachments)
		{
			std::string fileName = attachment.m_fileReference.m_localFileReference.filename().string();
			annotationFiles.push_back({attachment.m_uuid, fileName});
		}

		std::vector<AnnotationCategory> annotationCategories;
		for (const auto &category : m_categories)
		{
			annotationCategories.push_back({category.first, category.second});
		}

		for (const auto &fieldLabel : m_tagFields)
		{
			annotationCategories.push_back({fieldLabel.m_fieldLabelId, fieldLabel.m_value});
		}

		// TODO: Keep measurements in measurement annotation
		if (GetId().IsNull())
		{
			auto node = graphQLManager.CreateLabelAnnotation(
				parentId,
				GetName(),
				GetDescription(),
				{},
				m_position,
				lookAt,
				annotationFiles,
				annotationCategories);

			if (!node || node->GetType() != NodeType::LabelAnnotation)
			{
				Base::Logger::Log(Base::LogLevel::Error,
					"[CloudTag] Failed to create annotation for: " + GetName());
				return false;
			}

			SetId(node->GetId());
			SetOriginalId(node->GetId());
			SetModificationTime(node->GetModificationTime());
			SetCascadeModificationTime(node->GetCascadeModificationTime());

			UpdateFromAnnotationNode(*node);

			if (!CustomMetadata::CustomMetadataManager::Create<CloudTag>()->Store(*this))
			{
				Base::Logger::Log(Base::LogLevel::Warning,
					"[CloudTag] Failed to store custom metadata for: " + GetName());
			}
		}
		else
		{
			auto node = graphQLManager.UpdateLabelAnnotation(
				GetId(),
				GetName(),
				GetDescription(),
				{},
				m_position,
				lookAt,
				annotationFiles,
				annotationCategories);

			if (!node || node->GetType() != NodeType::LabelAnnotation)
			{
				Base::Logger::Log(Base::LogLevel::Error,
					"[CloudTag] Failed to update annotation for: " + GetName());
				return false;
			}

			SetModificationTime(node->GetModificationTime());
			SetCascadeModificationTime(node->GetCascadeModificationTime());

			UpdateFromAnnotationNode(*node);

			if (!CustomMetadata::CustomMetadataManager::Create<CloudTag>()->Update(*this))
			{
				Base::Logger::Log(Base::LogLevel::Warning,
					"[CloudTag] Failed to update custom metadata for: " + GetName());
			}
		}

		return true;
	}

	bool CloudTag::Remove()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();

		if (auto result = graphQLManager.DeleteAnnotation(GetId()))
		{
			return true;
		}
		return false;
	}

	void CloudTag::UpdateFromAnnotationNode(const Node &node)
	{
		const auto &annotationNode = static_cast<const AnnotationNode &>(node);

		// Update attachment fields from server response
		const auto &files = annotationNode.GetFiles();
		for (size_t i = 0; i < files.size() && i < m_attachments.size(); ++i)
		{
			m_attachments[i].m_uuid = files[i].id;
			m_attachments[i].m_originalId = files[i].originalId;
			m_attachments[i].m_uri = files[i].path;
			m_attachments[i].m_uploadUrl = files[i].uploadUrl;
			m_attachments[i].m_fileReference.m_uri = files[i].path;
			m_attachments[i].m_fileReference.m_referencedAsset = files[i].originalId;
			m_attachments[i].m_fileReference.m_localFileReference = files[i].fileName;
		}

		// Update thumbnail download URL from server response
		if (!annotationNode.GetThumbnailPath().empty())
		{
			m_thumbnail.m_downloadUrl = annotationNode.GetThumbnailPath();
		}
	}

	void CloudTag::MergeAttachments(const std::vector<TagAttachment> &other)
	{
		// Enrich existing scene-node attachments with custom metadata fields
		for (auto &existing : m_attachments)
		{
			auto it = std::find_if(other.begin(), other.end(),
				[&existing](const TagAttachment &attachment)
				{
					return attachment.m_originalId == existing.m_originalId;
				});

			if (it != other.end())
			{
				existing.m_attachmentType = it->m_attachmentType;
				existing.m_MIMEType = it->m_MIMEType;
				existing.m_fileReference = it->m_fileReference;
				existing.m_thumbnail = it->m_thumbnail;
				// m_uuid: scene node value (AnnotationFileData::id) has precedence - keep existing
				// m_uri, m_uploadUrl: scene node only - keep existing
			}
		}

		// Add attachments that exist only in custom metadata (no scene node counterpart)
		for (const auto &attachment : other)
		{
			auto it = std::find_if(m_attachments.begin(), m_attachments.end(),
				[&attachment](const TagAttachment &existing)
				{
					return existing.m_originalId == attachment.m_originalId;
				});

			if (it == m_attachments.end())
			{
				m_attachments.push_back(attachment);
			}
		}
	}

	void CloudTag::MergeThumbnail(const TagThumbnail &other)
	{
		// Preserve scene-node URL, take persistent fields from custom metadata
		std::string downloadUrl = m_thumbnail.m_downloadUrl;
		static_cast<ThumbnailProperties &>(m_thumbnail) =
			static_cast<const ThumbnailProperties &>(other);
		m_thumbnail.m_downloadUrl = downloadUrl;
	}
}
