//------------------------------------------------------------
// Name: CloudScan.cpp
//
// Description: CloudScan class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/GraphQLManager.h"
#include "Cloud/Model/CloudScan.h"
#include "Cloud/Model/CloudSetup.h"
#include "Cloud/Model/CustomMetadata/CustomMetadataManager.h"
#include "Cloud/Model/CustomMetadataNode.h"
#include "Cloud/Model/Node.h"
#include "Cloud/Model/ResultNode.h"
#include "Cloud/Model/SceneLeafNode.h"
#include "Cloud/SessionManager.h"
#include "SynchronizationFramework.h"

#include <chrono>

namespace Hexagon::Orion::Cloud::Model
{
	namespace
	{
		constexpr auto kTimeout = 15;
	}

	CloudScan::CloudScan() : CloudObject(DataModel::DataType::Scan)
	{
	}

	bool CloudScan::Load()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();
		if (auto node = graphQLManager.GetSceneNodeDetails(GetId()))
		{
			return LoadFromNode(*node);
		}
		return false;
	}

	bool CloudScan::LoadFromNode(const Node &node)
	{
		if (node.GetType() != NodeType::SceneLeafNode)
		{
			Base::Logger::Log(Base::LogLevel::Error, "[CloudScan] LoadFromNode: expected SceneLeafNode, got different type");
			return false;
		}

		const auto &sceneNode = static_cast<const Model::SceneLeafNode &>(node);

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
			Base::Logger::Log(Base::LogLevel::Error, "[CloudScan] LoadFromNode: CustomMetadata node not found");
			return false;
		}

		auto customMetadataManager = CustomMetadata::CustomMetadataManager::Create<CloudScan>();
		if (!customMetadataManager->Load(*customMetadataNodePtr, *this))
		{
			return false;
		}

		SetLocalId(GetModelId(sceneNode.GetOriginalId()));
		SetName(sceneNode.GetName());
		SetOriginalId(sceneNode.GetOriginalId());
		SetScanDataAssetId(sceneNode.GetGroupedAssetId());
		SetModificationTime(sceneNode.GetModificationTime());
		SetCascadeModificationTime(sceneNode.GetCascadeModificationTime());
		SetVisible(sceneNode.IsVisible());
		SetParentSetupId(GetModelId(sceneNode.GetParentNodeId()));

		OnLoad();
		return true;
	}

	CloudObject::LoadedObjects CloudScan::DeepLoad()
	{
		Base::Logger::Log(Base::LogLevel::Info, "[CloudScan] DeepLoad is not implemented for this type");
		return {};
	}

	Base::Uuid CloudScan::GetScanOrSetupOwnedRemoteId() const
	{
		if (!GetOwnedRemoteId().IsNull())
		{
			return GetOwnedRemoteId();
		}

		auto &framework = SynchronizationFramework::GetInstance();
		auto &cacheManager = framework.GetCacheManager();

		const auto cloudSetup = std::dynamic_pointer_cast<CloudSetup>(cacheManager.LookUp(GetParentSetupId()));
		if (!cloudSetup)
		{
			return Base::Uuid::Null();
		}

		return cloudSetup->GetOwnedRemoteId();
	}

	CloudScan::Ptr CloudScan::Load(const Base::Uuid &objectId)
	{
		auto scan = std::make_shared<CloudScan>();
		scan->SetId(objectId);
		return scan->Load() ? scan : nullptr;
	}

	bool CloudScan::Store()
	{
		if (GetParentSetupId().IsNull())
		{
			// Error: no parent setup
			return false;
		}

		auto &framework = SynchronizationFramework::GetInstance();
		auto &cloudModelCache = framework.GetCacheManager();
		auto &graphQLManager = framework.GetGraphQLManager();

		const CloudSetup::Ptr setup = std::static_pointer_cast<CloudSetup>(cloudModelCache.LookUp(GetParentSetupId()));
		if (!setup)
		{
			// Error: can't load setup
			Base::Logger::Log(Base::LogLevel::Error, "[CloudScan] Unable to load parent setup with ID " + GetParentSetupId().ToString());
			return false;
		}

		if (GetId().IsNull())
		{
			// Create scan in HxDR cloud
			const auto &setupAssetsFolderId = setup->GetAssetFolderId();
			if (setupAssetsFolderId.IsNull())
			{
				// Error: No job assets folder exist
				return false;
			}

			// Create dummy asset
			auto assetNode = graphQLManager.CreatePlaceholderAsset(setupAssetsFolderId, GetLocalId().ToString());
			if (!assetNode)
			{
				// can't create empty asset for leaf
				return false;
			}

			auto setupLeafNode = graphQLManager.CreateSceneLeafNode(setup->GetId(),
										GetName(),
										assetNode->GetId(),
										SceneNodeTransformation{},
										IsVisible());
			if (!setupLeafNode)
			{
				graphQLManager.DeleteAsset(assetNode->GetId());
				return false;
			}
			//if (!graphQLManager.DeleteAsset(assetNode->GetId()))
			{
				// can't delete dummy asset, hold it to delete it later
				SetScanDataAssetId(assetNode->GetId());
			}
			SetId(setupLeafNode->GetId());
			SetOriginalId(setupLeafNode->GetOriginalId());
			SetModificationTime(setupLeafNode->GetModificationTime());
			SetCascadeModificationTime(setupLeafNode->GetCascadeModificationTime());
			if (!CustomMetadata::CustomMetadataManager::Create<CloudScan>()->Store(*this))
			{
				return false;
			}
		}
		else
		{
			std::vector<Base::Uuid> visibleArtifactsIds;
			for (const auto &pc : m_pointClouds)
			{
				for (const auto &f : pc.m_files)
				{
					if (f.m_visible)
					{
						visibleArtifactsIds.push_back(f.m_referencedAsset);
					}
				}
			}

			auto setupLeafNode = graphQLManager.UpdateSceneLeafNode(GetId(),
										setup->GetId(),
										GetName(),
										GetScanDataAssetId(),
										SceneNodeTransformation{},
										IsVisible(),
										visibleArtifactsIds);
			if (!setupLeafNode)
			{
				return false;
			}
			SetModificationTime(setupLeafNode->GetModificationTime());
			SetCascadeModificationTime(setupLeafNode->GetCascadeModificationTime());
			if (!CustomMetadata::CustomMetadataManager::Create<CloudScan>()->Update(*this))
			{
				return false;
			}
		}
		return true;
	}

	bool CloudScan::Remove()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &sessionManager = framework.GetSessionManager();
		auto &graphQLManager = framework.GetGraphQLManager();

		const auto session = sessionManager.GetSession();
		if (!session || !session->IsLoggedIn())
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[CloudScan] Failed to delete scan: " + GetName());
			return false;
		}

		const auto result = graphQLManager.DeleteSceneNode(GetId());
		if (!result || result->GetType() != NodeType::Result)
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[CloudScan] Failed to delete scan: " + GetName());
			return false;
		}

		auto resultNode = static_cast<Model::ResultNode *>(result.get());
		if (resultNode->GetResult() == Model::Result::Fail)
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[CloudScan] Failed to delete scan: " + GetName());
			return false;
		}

		CSL::CloudFile scanAsset;
		scanAsset.SetId(m_scanDataAssetId);
		// FIXME: Handle situation when node is deleted but asset folder is not
		return session->Delete(scanAsset) == CSL::RetrieveStatus::RetrieveStatus_Successful;
	}
}
