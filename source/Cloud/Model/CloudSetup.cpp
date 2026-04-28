//------------------------------------------------------------
// Name: CloudSetup.cpp
//
// Description: CloudSetup class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/GraphQLManager.h"
#include "Cloud/Model/CloudBundle.h"
#include "Cloud/Model/CloudJob.h"
#include "Cloud/Model/CloudSetup.h"
#include "Cloud/Model/CloudTag.h"
#include "Cloud/Model/CustomMetadata/CustomMetadataManager.h"
#include "Cloud/Model/CustomMetadataNode.h"
#include "Cloud/Model/ResultNode.h"
#include "Cloud/Model/SceneNode.h"
#include "Configuration/ConfigurationManager.h"
#include "SynchronizationFramework.h"

#include <bridgesdk/core/CloudInfo.h>
#include <set>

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
	CloudSetup::CloudSetup() : CloudObject(DataModel::DataType::Setup)
	{
	}

	bool CloudSetup::Load()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();
		if (auto node = graphQLManager.GetSceneNodeDetails(GetId()))
		{
			return LoadFromNode(*node);
		}
		return false;
	}

	bool CloudSetup::LoadFromNode(const Node &node)
	{
		if (node.GetType() != NodeType::SceneGroupNode)
		{
			Base::Logger::Log(Base::LogLevel::Error, "[CloudSetup] LoadFromNode: expected SceneGroupNode, got different type");
			return false;
		}

		const auto &sceneNode = static_cast<const Model::SceneNode &>(node);

		const Model::Node *customMetadataNodePtr = nullptr;
		for (const auto &child : node.GetChildren())
		{
			if (child->GetType() == Model::NodeType::CustomMetadata)
			{
				customMetadataNodePtr = child.get();
				break;
			}
		}

		if (!customMetadataNodePtr)
		{
			Base::Logger::Log(Base::LogLevel::Error, "[CloudSetup] LoadFromNode: CustomMetadata node not found");
			return false;
		}

		auto customMetadataManager = CustomMetadata::CustomMetadataManager::Create<CloudSetup>();
		if (!customMetadataManager->Load(*customMetadataNodePtr, *this))
		{
			return false;
		}

		if (sceneNode.GetParentNodeType() == Model::NodeType::SceneGroupNode)
		{
			SetParentBundleId(GetModelId(sceneNode.GetParentNodeId()));
		}
		SetLocalId(GetModelId(sceneNode.GetOriginalId()));
		SetOriginalId(sceneNode.GetOriginalId());
		SetName(sceneNode.GetName());
		SetModificationTime(sceneNode.GetModificationTime());
		SetCascadeModificationTime(sceneNode.GetCascadeModificationTime());
		SetVisible(sceneNode.IsVisible());
		SetPosition(sceneNode.GetTransformation().position);
		SetRotation(sceneNode.GetTransformation().rotation);
		SetScale(sceneNode.GetTransformation().scale);
		SetParentJobId(GetModelId(sceneNode.GetParentSceneId()));

		auto &framework = SynchronizationFramework::GetInstance();
		for (const auto &child : sceneNode.GetChildren())
		{
			auto childId = framework.GetCacheManager().GetLocalIdByRemoteId(child->GetId());
			if (!childId.IsNull())
			{
				AddScan(childId);
			}
		}
		OnLoad();
		return true;
	}

	CloudObject::LoadedObjects CloudSetup::DeepLoad()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();

		auto node = graphQLManager.GetSceneNodeDetails(GetId());
		if (!node || !LoadFromNode(*node))
		{
			return {};
		}

		LoadedObjects result;
		result.push_back(shared_from_this());

		// SceneNodeDetails includes fully parsed annotation children
		for (const auto &child : node->GetChildren())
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
					tag->SetParentId(GetModelId(node->GetOriginalId()));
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
					"[CloudSetup] DeepLoad: skipping child node, deep loading is not supported for this child type");
			}
		}

		return result;
	}

	CloudObject::LoadedObjects CloudSetup::DeepLoad(const Base::Uuid &objectId)
	{
		auto setup = std::make_shared<CloudSetup>();
		setup->SetId(objectId);
		return setup->DeepLoad();
	}

	CloudSetup::Ptr CloudSetup::Load(const Base::Uuid &objectId)
	{
		auto setup = std::make_shared<CloudSetup>();
		setup->SetId(objectId);
		return setup->Load() ? setup : nullptr;
	}

	bool CloudSetup::Store()
	{
		if (GetParentJobId().IsNull())
		{
			// Error: no parent job
			return false;
		}
		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();
		auto &cloudModelCache = framework.GetCacheManager();

		CloudJob::Ptr job = std::static_pointer_cast<CloudJob>(cloudModelCache.LookUp(Cloud::Model::GetModelId(GetParentJobId())));
		if (!job)
		{
			// Error: can't load job
			Base::Logger::Log(Base::LogLevel::Error, "[CloudSetup] Failed to store setup: " + GetName() + ". Parent job could not be found.");
			return false;
		}

		Base::Uuid parentNodeId;
		if (!m_bundleId.IsNull())
		{
			if (auto bundle = std::static_pointer_cast<CloudBundle>(cloudModelCache.LookUp(Cloud::Model::GetModelId(m_bundleId))))
			{
				parentNodeId = bundle->GetId();
			}
			else
			{
				Base::Logger::Log(Base::LogLevel::Error, "[CloudSetup] Failed to store setup: " + GetName() + ". Parent bundle could not be found.");
				return false;
			}
		}
		else
		{
			parentNodeId = job->GetSceneRootId();
		}

		if (GetId().IsNull())
		{
			const auto &jobFolderId = job->GetAssetsFolderId(job->GetRemoteId(GetOwner()));
			CSL::CloudFolder jobFolder;
			graphQLManager.GetFolder(jobFolder, jobFolderId);
			auto setupFolderNode = graphQLManager.CreateFolder(jobFolder, GetRemoteId(GetOwner()));
			if (!setupFolderNode)
			{
				return false;
			}

			m_assetFolderId = setupFolderNode->GetId();

			auto setupGroupNode = graphQLManager.CreateSceneGroupNode(parentNodeId,
										  GetName(),
										  SceneNodeTransformation
										  {
											.position = m_position,
											.rotation = m_rotation,
											.scale = m_scale
										  },
										  IsVisible());

			if (!setupGroupNode)
			{
				// setup group node creation failed
				return false;
			}
			SetId(setupGroupNode->GetId());
			SetOriginalId(setupGroupNode->GetId());
			SetModificationTime(setupGroupNode->GetModificationTime());
			SetCascadeModificationTime(setupGroupNode->GetCascadeModificationTime());

			if (!CustomMetadata::CustomMetadataManager::Create<CloudSetup>()->Store(*this))
			{
				return false;
			}
		}
		else
		{
			auto setupGroupNode = graphQLManager.UpdateSceneGroupNode(GetId(),
										  parentNodeId,
										  GetName(),
										  SceneNodeTransformation
										  {
											.position = m_position,
											.rotation = m_rotation,
											.scale = m_scale
										  },
										  IsVisible());
			if (!setupGroupNode)
			{
				return false;
			}
			SetModificationTime(setupGroupNode->GetModificationTime());
			SetCascadeModificationTime(setupGroupNode->GetCascadeModificationTime());
			if (!CustomMetadata::CustomMetadataManager::Create<CloudSetup>()->Update(*this))
			{
				return false;
			}
		}
		return true;
	}

	bool CloudSetup::Remove()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();
		auto result = graphQLManager.DeleteSceneNode(GetId());
		if (!result || result->GetType() != Model::NodeType::Result)
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[CloudSetup] Failed to delete setup: " + GetName());
			return false;
		}

		auto resultNode = static_cast<Model::ResultNode *>(result.get());
		if (resultNode->GetResult() == Model::Result::Fail)
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[CloudSetup] Failed to delete setup: " + GetName());
			return false;
		}

		if (!m_assetFolderId.IsNull())
		{
			return graphQLManager.DeleteFolder(m_assetFolderId);
		}
		// FIXME: Delete setup also from bundle
		return true;
	}
}

