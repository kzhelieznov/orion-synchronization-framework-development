//------------------------------------------------------------
// Name: ModificationQueryParser.cpp
//
// Description: ModificationQueryParser class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Converters.h"
#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Parsers/CommonKeys.h"
#include "Cloud/Parsers/ModificationQueryParser.h"
#include <nlohmann/json.hpp>

#include <cstdio>
#include <ctime>

namespace Hexagon::Orion::Cloud::Parser
{
	namespace
	{
		constexpr auto kSceneOutputTypename = "SceneOutput";
	
		void ThrowRequestErrorFromJson(const nlohmann::json &jsonObject, const char* defaultMsg = "Unknown request error")
		{
			if (auto messageIt = jsonObject.find(kMessageKey); messageIt != jsonObject.end())
			{
				throw Model::RequestError(messageIt->get<std::string>());
			}
			
			throw Model::RequestError(defaultMsg);
		}
	}
	
	struct ModificationQueryParser::Impl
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
			node.SetModificationTime(Base::Converters::ToTimestamp(object[kModifiedAtKey].get<std::string>()));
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
		}

		inline void ParseInnerSceneNodes(Node *node, const nlohmann::json &childNodes)
		{
			if (!childNodes.is_array() || childNodes.empty())
			{
				return;
			}
			for (const auto &innerScene : childNodes)
			{
				auto sceneNode = Node::Create();
				if (innerScene.contains(kChildNodesKey))
				{
					SetCommonData(innerScene, *sceneNode.get(), NodeType::SceneGroupNode);
					SetLockData(innerScene, *sceneNode.get());
					ParseInnerSceneNodes(sceneNode.get(), innerScene[kChildNodesKey]);
				}
				else
				{
					SetCommonData(innerScene, *sceneNode.get(), NodeType::SceneLeafNode);
					SetLockData(innerScene, *sceneNode.get());
				}
				if (innerScene.contains(kAnnotationsKey))
				{
					ParseAnnotations(sceneNode.get(), innerScene[kAnnotationsKey]);
				}
				node->AddChild(std::move(sceneNode));
			}
		}

		inline void ParseAnnotations(Node *node, const nlohmann::json &annotations)
		{
			if (annotations.empty())
			{
				return;
			}
			const auto &labels = annotations[kLabelAnnotationsKey];
			const auto &limitingBoxes = annotations[kLimitingBoxAnnotationsKey];
			const auto &measurements = annotations[kMeasurementAnnotationsKey];

			for (const auto &[type, list] : {std::make_tuple(NodeType::LabelAnnotation, labels),
				std::make_tuple(NodeType::LimitingBoxAnnotation, limitingBoxes),
				std::make_tuple(NodeType::MeasurementAnnotation, measurements)})
			{
				if (list.is_array() && !list.empty())
				{
					for (const auto &annotation : list)
					{
						auto annotationNode = Node::Create();
						SetCommonData(annotation, *annotationNode.get(), type);
						node->AddChild(std::move(annotationNode));
					}
				}
			}
		}

        inline Node::Ptr ParseScene(const nlohmann::json &scene)
		{
			if (const auto type = scene[kTypeNameKey].get<std::string>(); type != kSceneOutputTypename)
			{
				ThrowRequestErrorFromJson(scene, "Unexpected type provided while waiting for SceneOutput");
			}
			
			auto rootNodeIt = scene.find(kRootNodeKey);
			if (rootNodeIt == scene.end())
			{
				ThrowRequestErrorFromJson(scene, "Root node not found in response");
			}
			
			auto sceneNode = Node::Create();
			SetCommonData(scene, *sceneNode.get(), NodeType::Scene);
			
			const auto &rootNode = *rootNodeIt;
			auto sceneRootNode = Node::Create();
			sceneRootNode->SetId(rootNode[kIdKey].get<std::string>());
			sceneRootNode->SetModificationTime(sceneNode->GetModificationTime());
			if (rootNode.contains(kAnnotationsKey))
			{
				ParseAnnotations(sceneRootNode.get(), rootNode[kAnnotationsKey]);
			}
			if (rootNode.contains(kCascadeModifiedAtKey))
			{
				sceneRootNode->SetCascadeModificationTime(Base::Converters::ToTimestamp(rootNode[kCascadeModifiedAtKey].get<std::string>()));
			}
			if (rootNode.contains(kOriginalIdKey))
			{
				sceneRootNode->SetOriginalId(rootNode[kOriginalIdKey].get<std::string>());
			}
			if (rootNode.contains(kDefaultVersionKey))
			{
				sceneRootNode->SetDefault(rootNode[kDefaultVersionKey].get<bool>());
			}
			SetLockData(rootNode, *sceneRootNode.get());
			sceneRootNode->SetType(NodeType::SceneRootNode);
			ParseInnerSceneNodes(sceneRootNode.get(), rootNode[kChildNodesKey]);
			sceneNode->AddChild(std::move(sceneRootNode));
			
			return sceneNode;
		}

		Node::Ptr Parse(const std::string &response)
		{
			using json = nlohmann::json;

			try
			{
				const auto jsonData = json::parse(response);
				if (auto errorsIt = jsonData.find(kErrorsKey); errorsIt != jsonData.end())
				{
					ThrowRequestErrorFromJson(*errorsIt);
				}
				const auto &responseData = jsonData[kDataKey];
                const auto it = responseData.find(kSceneKey);
                if (it == responseData.end())
                {
                    throw Model::RequestError("Scene node not found in response");
                }
                
                return ParseScene(*it);
			}
			catch (const std::exception &e)
			{
				return Model::ErrorNode::Create(e.what());
			}
		}
	private:

	};

	ModificationQueryParser::ModificationQueryParser() : m_pImpl(std::make_unique<Impl>())
	{
	}

	ModificationQueryParser::~ModificationQueryParser() = default;

	ModificationQueryParser::Ptr ModificationQueryParser::Create()
	{
		return Ptr(new ModificationQueryParser());
	}

	Model::Node::Ptr ModificationQueryParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}
