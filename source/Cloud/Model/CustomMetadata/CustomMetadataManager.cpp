//------------------------------------------------------------
// Name: CustomMetadataManager.cpp
//
// Description: Common custom metadata Load/Store/Update operations
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/CustomMetadata/CustomMetadataManager.h"
#include "Cloud/Model/CloudObject.h"
#include "Cloud/Model/CustomMetadataNode.h"
#include "Helpers/Retry.h"
#include "Base/Logger.h"
#include "SynchronizationFramework.h"

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	namespace
	{
		const Node &FindNodeByType(const Node::ChildrenList &nodes, NodeType type)
		{
			for (const auto &node : nodes)
			{
				if (node->GetType() == type)
				{
					return *node.get();
				}
			}
			throw std::runtime_error("Node not found");
		}
	}

	struct CustomMetadataManager::Impl
	{
		Impl(std::shared_ptr<ICustomMetadataSerializer> serializer,
		     std::shared_ptr<ICustomMetadataDeserializer> deserializer,
		     GetNodeDetailsFn getNodeDetailsFn,
		     NodeType nodeType,
		     const char *logTag)
			: m_serializer(std::move(serializer))
			, m_deserializer(std::move(deserializer))
			, m_getNodeDetailsFn(getNodeDetailsFn)
			, m_nodeType(nodeType)
			, m_logTag(logTag)
		{
		}

		bool Load(const Node &node, CloudObject &object) try
		{
			const auto &customMetadataNode = static_cast<const CustomMetadataNode &>(node);
			const auto &jsonData = customMetadataNode.GetDocument();
			m_deserializer->Deserialize(object, jsonData);
			object.SetCustomMetadataVersion(customMetadataNode.GetVersion());
			object.SetCustomMetadataId(customMetadataNode.GetId());
			return true;
		}
		catch (const std::exception &e)
		{
			Base::Logger::Log(Base::LogLevel::Error,
				"{} Exception while loading custom metadata: {}",
				m_logTag, e.what());
			return false;
		}

		bool Store(CloudObject &object) try
		{
			return Helpers::Retry([this, &object]()
			{
				auto &graphqlManager = SynchronizationFramework::GetInstance().GetGraphQLManager();
				const auto jsonData = m_serializer->Serialize(object);
				auto node = graphqlManager.CreateCustomMetadata(
					object.GetId(), m_nodeType, jsonData);
				if (!node || node->GetType() != NodeType::CustomMetadata)
				{
					Base::Logger::Log(Base::LogLevel::Error,
						"{} Failed to store custom metadata for: {}",
						m_logTag, object.GetName());
					return false;
				}
				auto customMetadataNode = static_cast<CustomMetadataNode *>(node.get());
				object.SetCustomMetadataVersion(customMetadataNode->GetVersion());
				object.SetCustomMetadataId(customMetadataNode->GetId());
				return true;
			});
		}
		catch (const std::exception &e)
		{
			Base::Logger::Log(Base::LogLevel::Error,
				"{} Exception while storing custom metadata for: {} - {}",
				m_logTag, object.GetName(), e.what());
			return false;
		}

		bool Update(CloudObject &object) try
		{
			auto &graphqlManager = SynchronizationFramework::GetInstance().GetGraphQLManager();
			const auto jsonData = m_serializer->Serialize(object);
			auto node = graphqlManager.UpdateCustomMetadata(
				object.GetCustomMetadataId(), object.GetCustomMetadataVersion(), jsonData);

			if (!node || node->GetType() != NodeType::CustomMetadata)
			{
				Base::Logger::Log(Base::LogLevel::Warning,
					"{} Rewriting custom metadata version", m_logTag);

				if (m_getNodeDetailsFn == nullptr)
				{
					Base::Logger::Log(Base::LogLevel::Warning,
							  "{} Custom metadata can't be retried for this type of object. Update failed for: {}",
							  m_logTag, object.GetName());
					return false;
				}
				auto sceneNode = (graphqlManager.*m_getNodeDetailsFn)(object.GetId());
				if (!sceneNode)
				{
					return false;
				}
				const auto &children = sceneNode->GetChildren();
				const auto &cmdNode = FindNodeByType(children, NodeType::CustomMetadata);
				const auto &latestCmd = static_cast<const CustomMetadataNode &>(cmdNode);

				node = graphqlManager.UpdateCustomMetadata(
					latestCmd.GetId(), latestCmd.GetVersion(), jsonData);

				if (!node || node->GetType() != NodeType::CustomMetadata)
				{
					Base::Logger::Log(Base::LogLevel::Error,
						"{} Failed to update custom metadata for: {}",
						m_logTag, object.GetName());
					return false;
				}
				auto updatedNode = static_cast<CustomMetadataNode *>(node.get());
				object.SetCustomMetadataId(updatedNode->GetId());
				object.SetCustomMetadataVersion(updatedNode->GetVersion());
				return true;
			}
			auto customMetadataNode = static_cast<CustomMetadataNode *>(node.get());
			object.SetCustomMetadataVersion(customMetadataNode->GetVersion());
			return true;
		}
		catch (const std::exception &e)
		{
			Base::Logger::Log(Base::LogLevel::Error,
				"{} Exception while updating custom metadata for: {} - {}",
				m_logTag, object.GetName(), e.what());
			return false;
		}

		bool StoreOrUpdate(CloudObject &object)
		{
			if (object.GetCustomMetadataId().IsNull())
			{
				return Store(object);
			}
			return Update(object);
		}

		std::shared_ptr<ICustomMetadataSerializer> m_serializer;
		std::shared_ptr<ICustomMetadataDeserializer> m_deserializer;
		GetNodeDetailsFn m_getNodeDetailsFn;
		NodeType m_nodeType;
		const char *m_logTag;
	};

	CustomMetadataManager::CustomMetadataManager(
		std::shared_ptr<ICustomMetadataSerializer> serializer,
		std::shared_ptr<ICustomMetadataDeserializer> deserializer,
		GetNodeDetailsFn getNodeDetailsFn,
		NodeType nodeType,
		const char *logTag)
		: m_pImpl(std::make_unique<Impl>(
			std::move(serializer), std::move(deserializer), getNodeDetailsFn, nodeType, logTag))
	{
	}

	CustomMetadataManager::~CustomMetadataManager() = default;

	bool CustomMetadataManager::Load(const Node &node, CloudObject &object)
	{
		return m_pImpl->Load(node, object);
	}

	bool CustomMetadataManager::Store(CloudObject &object)
	{
		return m_pImpl->Store(object);
	}

	bool CustomMetadataManager::Update(CloudObject &object)
	{
		return m_pImpl->Update(object);
	}

	bool CustomMetadataManager::StoreOrUpdate(CloudObject &object)
	{
		return m_pImpl->StoreOrUpdate(object);
	}
}
