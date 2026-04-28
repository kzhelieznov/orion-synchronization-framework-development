//------------------------------------------------------------
// Name: GetProjectScenesParser.cpp
//
// Description: GetProjectScenesParser class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Converters.h"
#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Model/ProjectSceneNode.h"
#include "Cloud/Parsers/CommonKeys.h"
#include "Cloud/Parsers/GetProjectScenesParser.h"
#include <nlohmann/json.hpp>

#include <cstdio>
#include <ctime>

namespace Hexagon::Orion::Cloud::Parser
{
	struct GetProjectScenesParser::Impl
	{
		using Node = Model::Node;
		using NodeType = Model::NodeType;

		Impl()
		{

		}

		inline void SetLockData(const nlohmann::json &object, Node &node)
		{
			if (object.contains(kLockKey))
			{
				const auto &lockData = object[kLockKey];
				if (lockData.is_null())
				{
					return;
				}
				Node::Lock lock;
				if (lockData.contains(kIdKey))
				{
					lock.id = lockData[kIdKey].get<std::string>();
				}
				if (lockData.contains(kNameKey))
				{
					lock.name = lockData[kNameKey].get<std::string>();
				}
				if (lockData.contains(kTransactionLockKey))
				{
					lock.transactionLock = lockData[kTransactionLockKey].get<bool>();
				}
				if (lockData.contains(kOwnerKey))
				{
					const auto &lockOwner = lockData[kOwnerKey];
					if (lockOwner.is_null())
					{
						return;
					}
					if (lockOwner.contains(kIdKey))
					{
						lock.owner = lockOwner[kIdKey].get<std::string>();
					}
				}
				node.SetLock(lock);
			}
		}

		inline void SetCommonData(const nlohmann::json &object, Node &node, NodeType type)
		{
			node.SetId(object[kIdKey].get<std::string>());
			node.SetType(type);
			if (object.contains(kModifiedAtKey))
			{
				node.SetModificationTime(Base::Converters::ToTimestamp(object[kModifiedAtKey].get<std::string>()));
			}
			if (object.contains(kCascadeModifiedAtKey))
			{
				node.SetCascadeModificationTime(Base::Converters::ToTimestamp(object[kCascadeModifiedAtKey].get<std::string>()));
			}
			if (object.contains(kOriginalIdKey))
			{
				node.SetOriginalId(object[kOriginalIdKey].get<std::string>());
			}
			if (object.contains(kDefaultVersionKey))
			{
				node.SetDefault(object[kDefaultVersionKey].get<bool>());
			}
			SetLockData(object, node);
		}

		inline void ParseInnerSceneNodes(Node *node, const nlohmann::json &childNodes)
		{
			if (!childNodes.is_array() || childNodes.empty())
			{
				return;
			}
			for (const auto &innerScene : childNodes)
			{
				if (innerScene.empty())
				{
					continue;
				}
				auto sceneNode = Node::Create();
				if (innerScene.contains(kChildNodesKey))
				{
					SetCommonData(innerScene, *sceneNode.get(), NodeType::SceneGroupNode);
					ParseInnerSceneNodes(sceneNode.get(), innerScene[kChildNodesKey]);
				}
				else
				{
					SetCommonData(innerScene, *sceneNode.get(), NodeType::SceneLeafNode);
				}

				node->AddChild(std::move(sceneNode));
			}
		}

		inline void ParseScenes(Node *node, const nlohmann::json &scenes)
		{
			if (!scenes.contains(kContentsKey))
			{
				if (scenes.contains(kMessageKey))
				{
					throw Model::RequestError(scenes[kMessageKey].get<std::string>());
				}
				else
				{
					throw Model::RequestError("Scenes key not found in response");
				}
			}

			const auto &contents = scenes[kContentsKey];
			if (!contents.is_array() || contents.empty())
			{
				return;
			}
			for (const auto &scene : contents)
			{
				if (scene.empty())
				{
					continue;
				}
				const auto &rootNode = scene[kRootNodeKey];
				auto sceneNode = Model::ProjectSceneNode::Create();
				SetCommonData(scene, *sceneNode.get(), NodeType::Scene);
				sceneNode->SetName(scene[kNameKey].get<std::string>());
				sceneNode->SetProjectSceneType(scene[kTypeKey].get<std::string>());
				auto sceneRootNode = Node::Create();
				sceneRootNode->SetId(rootNode[kIdKey].get<std::string>());
				if (rootNode.contains(kOriginalIdKey))
				{
					sceneRootNode->SetOriginalId(rootNode[kOriginalIdKey].get<std::string>());
				}
				sceneRootNode->SetModificationTime(sceneNode->GetModificationTime());
				if (rootNode.contains(kCascadeModifiedAtKey))
				{
					sceneRootNode->SetCascadeModificationTime(Base::Converters::ToTimestamp(rootNode[kCascadeModifiedAtKey].get<std::string>()));
				}
				if (rootNode.contains(kDefaultVersionKey))
				{
					sceneRootNode->SetDefault(rootNode[kDefaultVersionKey].get<bool>());
				}
				SetLockData(rootNode, *sceneRootNode.get());
				sceneRootNode->SetType(NodeType::SceneRootNode);
				ParseInnerSceneNodes(sceneRootNode.get(), rootNode[kChildNodesKey]);
				sceneNode->AddChild(std::move(sceneRootNode));
				node->AddChild(std::move(sceneNode));
			}
		}

		Node::Ptr Parse(const std::string &response)
		{
			using json = nlohmann::json;

			try
			{
				const auto jsonData = json::parse(response);
				if (jsonData.contains(kErrorsKey))
				{
					const auto &errors = jsonData[kErrorsKey];
					if (errors.contains(kMessageKey))
					{
						throw Model::RequestError(errors[kMessageKey].get<std::string>());
					}
					else
					{
						throw Model::RequestError("Unknown request error");
					}
				}
				const auto &responseData = jsonData[kDataKey];
				if (!responseData.contains(kScenesKey) || !responseData.contains(kProjectKey))
				{
					if (responseData.contains(kMessageKey))
					{
						throw Model::RequestError(responseData[kMessageKey].get<std::string>());
					}
					else
					{
						throw Model::RequestError("Unknown request error");
					}
				}
				const auto &scenes = responseData[kScenesKey];
				if (scenes.empty())
				{
					throw Model::RequestError("Project doesn't have scenes");
				}

				auto rootNode = Node::Create();
				rootNode->SetType(NodeType::Project);

				ParseScenes(rootNode.get(), scenes);

				auto projectInfo = responseData[kProjectKey];
				if (projectInfo.contains(kNameKey) && projectInfo.contains(kIdKey))
				{
					rootNode->SetId(projectInfo[kIdKey].get<std::string>());
					rootNode->SetName(projectInfo[kNameKey].get<std::string>());
				}
				else
				{
					throw Model::RequestError("Project information is incomplete missing id or name");
				}

				return rootNode;
			}
			catch (const std::exception &e)
			{
				return Model::ErrorNode::Create(e.what());
			}
		}
	private:

	};

	GetProjectScenesParser::GetProjectScenesParser() : m_pImpl(std::make_unique<Impl>())
	{
	}

	GetProjectScenesParser::~GetProjectScenesParser() = default;

	GetProjectScenesParser::Ptr GetProjectScenesParser::Create()
	{
		return Ptr(new GetProjectScenesParser());
	}

	Model::Node::Ptr GetProjectScenesParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}
