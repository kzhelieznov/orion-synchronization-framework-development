//------------------------------------------------------------
// Name: CloudBundle.cpp
//
// Description: CloudBundle class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/GraphQLManager.h"
#include "Cloud/Model/CloudBundle.h"
#include "Cloud/Model/CloudJob.h"
#include "Cloud/Model/CloudSetup.h"
#include "Cloud/Model/CustomMetadata/CustomMetadataManager.h"
#include "Cloud/Model/CustomMetadataNode.h"
#include "Cloud/Model/ResultNode.h"
#include "Cloud/Model/SceneNode.h"
#include "Configuration/ConfigurationManager.h"
#include "SynchronizationFramework.h"

#include <cmath>

namespace Hexagon::Orion::Cloud::Model
{
	namespace
	{
		inline bool IsNearlyEqual(double a, double b, double epsilon = 1e-9)
		{
			return std::abs(a - b) <= epsilon;
		}

		inline bool IsNearlyEqual(const Helpers::Math::Matrix4d &a, const Helpers::Math::Matrix4d &b, double epsilon = 1e-9)
		{
			for (int col = 0; col < 4; ++col)
			{
				for (int row = 0; row < 4; ++row)
				{
					if (std::abs(a[col][row] - b[col][row]) > epsilon)
					{
						return false;
					}
				}
			}
			return true;
		}
	}

	bool CloudBundle::Link::SameAs(const Link &otherLink) const
	{
		return ((m_setupFrom == otherLink.m_setupFrom && m_setupTo == otherLink.m_setupTo) ||
				(m_setupFrom == otherLink.m_setupTo && m_setupTo == otherLink.m_setupFrom))
				&& m_linkType == otherLink.m_linkType
				&& IsNearlyEqual(m_quality, otherLink.m_quality)
				&& IsNearlyEqual(m_offset, otherLink.m_offset)
				&& m_locked == otherLink.m_locked;
	}

	CloudBundle::CloudBundle() : CloudObject(DataModel::DataType::Bundle)
	{
	}

	bool CloudBundle::Load()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();
		if (auto node = graphQLManager.GetSceneNodeDetails(GetId()))
		{
			return LoadFromNode(*node);
		}
		return false;
	}

	bool CloudBundle::LoadFromNode(const Node &node)
	{
		if (node.GetType() != NodeType::SceneGroupNode)
		{
			Base::Logger::Log(Base::LogLevel::Error, "[CloudBundle] LoadFromNode: expected SceneGroupNode, got different type");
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
			Base::Logger::Log(Base::LogLevel::Error, "[CloudBundle] LoadFromNode: CustomMetadata node not found");
			return false;
		}

		auto customMetadataManager = CustomMetadata::CustomMetadataManager::Create<CloudBundle>();
		if (!customMetadataManager->Load(*customMetadataNodePtr, *this))
		{
			return false;
		}

		SetName(sceneNode.GetName());
		SetLocalId(GetModelId(sceneNode.GetOriginalId()));
		SetOriginalId(sceneNode.GetOriginalId());
		SetModificationTime(sceneNode.GetModificationTime());
		SetCascadeModificationTime(sceneNode.GetCascadeModificationTime());
		SetVisible(sceneNode.IsVisible());
		SetParentJobId(GetModelId(sceneNode.GetParentSceneId()));

		auto &framework = SynchronizationFramework::GetInstance();
		for (const auto &child : sceneNode.GetChildren())
		{
			if (child->GetType() == Model::NodeType::SceneGroupNode)
			{
				auto childId = framework.GetCacheManager().GetLocalIdByRemoteId(child->GetId());
				if (!childId.IsNull())
				{
					AddSetup(childId);
				}
			}
		}
		OnLoad();
		return true;
	}

	CloudObject::LoadedObjects CloudBundle::DeepLoad()
	{
		Base::Logger::Log(Base::LogLevel::Info, "[CloudBundle] DeepLoad is not implemented for this type");
		return {};
	}

	CloudBundle::Ptr CloudBundle::Load(const Base::Uuid &objectId)
	{
		auto bundle = std::make_shared<CloudBundle>();
		bundle->SetId(objectId);
		return bundle->Load() ? bundle : nullptr;
	}

	bool CloudBundle::Store()
	{
		if (GetParentJobId().IsNull())
		{
			// Error: no parent job
			return false;
		}
		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();
		auto &cloudModelCache = framework.GetCacheManager();

		CloudJob::Ptr job = std::static_pointer_cast<CloudJob>(cloudModelCache.LookUp(GetParentJobId()));
		if (!job)
		{
			// Error: can't load job
			Base::Logger::Log(Base::LogLevel::Error, "[CloudBundle] Failed to load parent job for bundle: " + GetName());
			return false;
		}
		Base::Uuid parentNodeId = job->GetSceneRootId();

		if (GetId().IsNull())
		{
			auto bundleGroupNode = graphQLManager.CreateSceneGroupNode(parentNodeId,
										   GetName(),
										   SceneNodeTransformation
										   {
				.position = Helpers::Math::Vector3d{0.0},
				.rotation = Helpers::Math::Vector3d{0.0},
				.scale = Helpers::Math::Vector3d{0.0}
										   },
										   IsVisible());

			if (!bundleGroupNode)
			{
				// setup group node creation failed
				return false;
			}
			SetId(bundleGroupNode->GetId());
			SetOriginalId(bundleGroupNode->GetId());
			SetModificationTime(bundleGroupNode->GetModificationTime());
			SetCascadeModificationTime(bundleGroupNode->GetCascadeModificationTime());
			// no need to update removed setups here, because object is not stored yet
			auto customMetadataManager = CustomMetadata::CustomMetadataManager::Create<CloudBundle>();
			if (!customMetadataManager->Store(*this))
			{
				return false;
			}
		}
		else
		{
			auto bundleGroupNode = graphQLManager.UpdateSceneGroupNode(GetId(),
										   parentNodeId,
										   GetName(),
										   SceneNodeTransformation
										   {
				.position = Helpers::Math::Vector3d{0.0},
				.rotation = Helpers::Math::Vector3d{0.0},
				.scale = Helpers::Math::Vector3d{0.0}
										   },
										   IsVisible());
			if (!bundleGroupNode)
			{
				return false;
			}
			SetModificationTime(bundleGroupNode->GetModificationTime());
			SetCascadeModificationTime(bundleGroupNode->GetCascadeModificationTime());
			auto customMetadataManager = CustomMetadata::CustomMetadataManager::Create<CloudBundle>();
			if (!customMetadataManager->Update(*this))
			{
				return false;
			}
		}
		return true;
	}

	bool CloudBundle::Remove()
	{
		// FIXME: It should cause also deletion of all children setups
		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();
		auto result = graphQLManager.DeleteSceneNode(GetId());
		if (!result || result->GetType() != Model::NodeType::Result)
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[CloudBundle] Failed to delete bundle: " + GetName());
			return false;
		}

		auto resultNode = static_cast<Model::ResultNode *>(result.get());
		if (resultNode->GetResult() == Model::Result::Fail)
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[CloudBundle] Failed to delete bundle: " + GetName());
			return false;
		}

		return true;
	}	
}
