//------------------------------------------------------------
// Name: CloudJob.cpp
//
// Description: CloudJob class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/GraphQLManager.h"
#include "Cloud/Model/CloudJob.h"
#include "Cloud/Model/CloudTag.h"
#include "Cloud/Model/CloudTagCategory.h"
#include "Cloud/Model/CloudTagFieldLabel.h"
#include "Cloud/Model/SceneNode.h"
#include "Cloud/Model/CustomMetadata/CustomMetadataManager.h"
#include "Cloud/Model/CustomMetadataNode.h"
#include "Configuration/ConfigurationManager.h"
#include "SynchronizationFramework.h"

#include <bridgesdk/core/CloudInfo.h>

namespace Hexagon::Orion::Cloud::Model
{
	namespace
	{
		bool IsAnnotationNode(NodeType type)
		{
			return type == NodeType::LabelAnnotation ||
			       type == NodeType::MeasurementAnnotation ||
			       type == NodeType::LimitingBoxAnnotation;
		}
	}
	bool CloudJob::Load()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();
		if (auto node = graphQLManager.GetSceneDetails(GetId()))
		{
			return LoadFromNode(*node);
		}
		return false;
	}

	bool CloudJob::LoadFromNode(const Node &node)
	{
		if (node.GetType() != NodeType::Scene)
		{
			Base::Logger::Log(Base::LogLevel::Error, "[CloudJob] LoadFromNode: expected Scene node, got different type");
			return false;
		}

		const auto &children = node.GetChildren();
		const auto &sceneNode = static_cast<const Model::SceneNode &>(node);

		const Model::Node *rootNodePtr = nullptr;
		const Model::Node *projectNodePtr = nullptr;
		const Model::Node *customMetadataNodePtr = nullptr;

		for (const auto &child : children)
		{
			switch (child->GetType())
			{
				case Model::NodeType::SceneRootNode:
					rootNodePtr = child.get();
					break;
				case Model::NodeType::Project:
					projectNodePtr = child.get();
					break;
				case Model::NodeType::CustomMetadata:
					customMetadataNodePtr = child.get();
					break;
				default:
					break;
			}
		}

		if (!rootNodePtr)
		{
			Base::Logger::Log(Base::LogLevel::Error, "[CloudJob] LoadFromNode: SceneRootNode not found");
			return false;
		}

		if (!projectNodePtr)
		{
			Base::Logger::Log(Base::LogLevel::Error, "[CloudJob] LoadFromNode: Project node not found");
			return false;
		}

		const auto &rootNode = *rootNodePtr;
		const auto &projectNode = *projectNodePtr;

		const Model::Node *projectRootNodePtr = nullptr;
		for (const auto &child : projectNode.GetChildren())
		{
			if (child->GetType() == Model::NodeType::Folder)
			{
				projectRootNodePtr = child.get();
				break;
			}
		}

		if (!projectRootNodePtr)
		{
			Base::Logger::Log(Base::LogLevel::Error, "[CloudJob] LoadFromNode: Project root folder not found");
			return false;
		}

		if (customMetadataNodePtr)
		{
			auto customMetadataManager = CustomMetadata::CustomMetadataManager::Create<CloudJob>();
			if (!customMetadataManager->Load(*customMetadataNodePtr, *this))
			{
				Base::Logger::Log(Base::LogLevel::Info, "[CloudJob] Failed to load custom metadata for job: " + sceneNode.GetName());
			}
		}
		else
		{
			Base::Logger::Log(Base::LogLevel::Info, "[CloudJob] No custom metadata found for job: " + sceneNode.GetName());
		}

		SetName(sceneNode.GetName());
		SetModificationTime(sceneNode.GetModificationTime());
		SetCascadeModificationTime(sceneNode.GetCascadeModificationTime());
		SetId(sceneNode.GetId());
		SetLocalId(GetModelId(sceneNode.GetId()));
		SetOriginalId(rootNode.GetOriginalId());
		SetVisible(sceneNode.IsVisible());
		SetProjectId(projectNode.GetId());
		SetSceneRootId(rootNode.GetId());
		SetProjectRootFolderId(projectRootNodePtr->GetId());
		for (const auto &directChild : rootNode.GetChildren())
		{
			if (directChild->GetType() == Model::NodeType::SceneGroupNode)
			{
				const auto &innerChildren = directChild->GetChildren();
				if (innerChildren.empty())
				{
					continue;
				}
				if (innerChildren.front()->GetType() == Model::NodeType::SceneLeafNode)
				{
					auto childId = GetModelId(*directChild);
					if (directChild->GetId() != childId)
					{
						AddSetup(childId);
					}
				}
				else if (innerChildren.front()->GetType() == Model::NodeType::SceneGroupNode)
				{
					auto childId = GetModelId(*directChild);
					if (directChild->GetId() != childId)
					{
						AddBundle(childId);
					}
				}
			}
		}

		OnLoad();
		return true;
	}

	CloudObject::LoadedObjects CloudJob::DeepLoad()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();

		auto sceneNode = graphQLManager.GetSceneDetails(GetId());
		if (!sceneNode || !LoadFromNode(*sceneNode))
		{
			return {};
		}

		LoadedObjects result;
		result.push_back(shared_from_this());

		// GetSceneNodeDetails for the root returns fully parsed annotation children
		auto rootNode = graphQLManager.GetSceneNodeDetails(GetSceneRootId());
		if (!rootNode)
		{
			return result;
		}

		for (const auto &child : rootNode->GetChildren())
		{
			if (!child)
			{
				continue;
			}

			if (IsAnnotationNode(child->GetType()))
			{
				auto tag = std::make_shared<CloudTag>();
				if (tag->LoadFromNode(*child))
				{
					tag->SetParentId(GetModelId(rootNode->GetOriginalId()));
					auto tagId = GetModelId(*child);
					if (child->GetId() != tagId)
					{
						AddTag(tagId);
					}
					result.push_back(std::move(tag));
				}
			}
			else
			{
				Base::Logger::Log(Base::LogLevel::Info,
					"[CloudJob] DeepLoad: skipping child node, deep loading is not supported for this child type");
			}
		}

		// Load annotation categories and field labels for the project
		auto categoriesNode = graphQLManager.GetAnnotationCategories(GetProjectId());
		if (categoriesNode)
		{
			for (const auto &child : categoriesNode->GetChildren())
			{
				if (!child)
				{
					continue;
				}

				if (child->GetType() == NodeType::AnnotationCategory)
				{
					auto category = std::make_shared<CloudTagCategory>();
					category->SetProjectId(GetProjectId());
					if (category->LoadFromNode(*child))
					{
						auto categoryId = GetModelId(*child);
						if (child->GetId() != categoryId)
						{
							AddTagCategory(categoryId);
						}
						result.push_back(std::move(category));
					}
				}
				else if (child->GetType() == NodeType::AnnotationLabel)
				{
					auto fieldLabel = std::make_shared<CloudTagFieldLabel>();
					fieldLabel->SetProjectId(GetProjectId());
					if (fieldLabel->LoadFromNode(*child))
					{
						auto fieldLabelId = GetModelId(*child);
						if (child->GetId() != fieldLabelId)
						{
							AddTagFieldLabel(fieldLabelId);
						}
						result.push_back(std::move(fieldLabel));
					}
				}
			}
		}

		return result;
	}

	CloudObject::LoadedObjects CloudJob::DeepLoad(const Base::Uuid &objectId)
	{
		auto job = std::make_shared<CloudJob>();
		job->SetId(objectId);
		return job->DeepLoad();
	}

	CloudJob::Ptr CloudJob::Load(const Base::Uuid &objectId)
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();
		auto job = std::make_shared<CloudJob>();
		job->SetId(objectId);
		if (job->Load())
		{
			return job;
		}

		return nullptr;
	}

	bool CloudJob::Store()
	{
		if (m_projectId.IsNull())
		{
			// no cloud project assigned
			return false;
		}
		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();
		auto &configurationManager = framework.GetConfigurationManager();

		CSL::CloudFolder projectFolder;

		for (auto &property : m_remoteJobProperties)
		{
			if (property.second.m_folderId.IsNull())
			{
				if (projectFolder.GetId().empty())
				{
					if (!graphQLManager.GetFolder(projectFolder, m_projectRootFolderId.ToString()))
					{
						Base::Logger::Log(Base::LogLevel::Error, "[CloudJob] Failed to get project folder for job: " + GetName());
						return false;
					}
				}
				auto jobFolderNode = graphQLManager.CreateFolder(projectFolder, property.first);
				if (!jobFolderNode)
				{
					Base::Logger::Log(Base::LogLevel::Error, "[CloudJob] Failed to create job folder for job: " + GetName());
					return false;
				}
				property.second.m_folderId = jobFolderNode->GetId();
			}
		}

		if (GetId().IsNull())
		{
			if (auto scene = graphQLManager.CreateScene(m_projectId, GetName()))
			{
				SetId(scene->GetId());
				SetOriginalId(scene->GetId());
				SetModificationTime(scene->GetModificationTime());
				SetModificationTime(scene->GetCascadeModificationTime());
				return CustomMetadata::CustomMetadataManager::Create<CloudJob>()->StoreOrUpdate(*this);
			}
			// else: error create failed
		}
		else
		{
			if (auto jobNode = graphQLManager.UpdateSceneNode(GetId(), GetName()))
			{
				SetModificationTime(jobNode->GetModificationTime());
				SetCascadeModificationTime(jobNode->GetCascadeModificationTime());
				return CustomMetadata::CustomMetadataManager::Create<CloudJob>()->StoreOrUpdate(*this);
			}
			// else: error update failed
		}
		return false;
	}

	bool CloudJob::Remove()
	{
		if (GetId().IsNull())
		{
			return false;
		}

		// Do not delete scene, only the assets assigned to this job

		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();
		// Delete folder with assets
		// FIXME: Remove all related remote ids
		/*
		const auto jobFolderId = m_remoteJobProperties[GetRemoteId()].m_folderId;
		if (!jobFolderId.IsNull())
		{
			return graphQLManager.DeleteFolder(jobFolderId);
		}*/
		return true;
	}

	CloudJob::CloudJob() : CloudObject(DataModel::DataType::Job)
	{
	}
	CloudJob::~CloudJob() = default;
}
