//------------------------------------------------------------
// Name: SceneDetailsQueryParser.cpp
//
// Description: SceneDetailsQueryParser class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Converters.h"
#include "Cloud/Model/CustomMetadataNode.h"
#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Model/SceneNodeFactory.h"
#include "Cloud/Parsers/CommonKeys.h"
#include "Cloud/Parsers/SceneDetailsQueryParser.h"
#include <nlohmann/json.hpp>

namespace Hexagon::Orion::Cloud::Parser
{
	using Node = Model::Node;
	using NodeType = Model::NodeType;

	struct SceneDetailsQueryParser::Impl
	{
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

		inline void ParseInnerSceneNodes(Node *node, const nlohmann::json &childNodes)
		{
			if (!childNodes.is_array())
			{
				return;
			}
			for (const auto &innerScene : childNodes)
			{
				if (innerScene.empty())
				{
					return;
				}
				auto sceneNode = Model::SceneNodeFactory::Create(innerScene[kTypeNameKey]);
				sceneNode->SetId(innerScene[kIdKey].get<std::string>());
				if (innerScene.contains(kOriginalIdKey))
				{
					sceneNode->SetOriginalId(innerScene[kOriginalIdKey].get<std::string>());
				}
				if (innerScene.contains(kDefaultVersionKey))
				{
					sceneNode->SetDefault(innerScene[kDefaultVersionKey].get<bool>());
				}
				SetLockData(innerScene, *sceneNode);

				if (sceneNode && innerScene.contains(kChildNodesKey))
				{
					ParseInnerSceneNodes(sceneNode.get(), innerScene[kChildNodesKey]);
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
			const auto &labels = annotations[kLabelAnnotationsKey];
			const auto &limitingBoxes = annotations[kLimitingBoxAnnotationsKey];
			const auto &measurements = annotations[kMeasurementAnnotationsKey];

			for (const auto &[type, list] : {std::make_tuple(NodeType::LabelAnnotation, labels),
				std::make_tuple(NodeType::LimitingBoxAnnotation, limitingBoxes),
				std::make_tuple(NodeType::MeasurementAnnotation, measurements)})
			{
				if (list.is_array())
				{
					for (const auto &annotation : list)
					{
						auto annotationNode = Node::Create();
						annotationNode->SetId(annotation[kIdKey].get<std::string>());
						annotationNode->SetType(type);
						node->AddChild(std::move(annotationNode));
					}
				}
			}
		}

		inline void ParseCustomMetadata(Node *parentNode, const nlohmann::json &customMetadata)
		{
			if (customMetadata.contains(kContentsKey))
			{
				const auto &contents = customMetadata[kContentsKey];
				if (contents.is_array() && !contents.empty())
				{
					for (const auto &content : contents)
					{
						if (!content.contains(kIdKey))
						{
							continue;
						}
						auto customMetadataNode = Model::CustomMetadataNode::Create();
						customMetadataNode->SetId(content[kIdKey].get<std::string>());
						customMetadataNode->SetParentId(content[kParentIdKey].get<std::string>());
						customMetadataNode->SetParentType(content[kParentTypeKey].get<std::string>());
						const auto &document = content[kDocumentKey];
						if (document.is_object())
						{
							auto bson = nlohmann::json::to_bson(content[kDocumentKey]);
							customMetadataNode->SetDocument(bson);
						}
						customMetadataNode->SetVersion(content[kVersionKey].get<int>());
						parentNode->AddChild(std::move(customMetadataNode));
					}
				}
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
				if (!responseData.contains(kSceneKey))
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
				const auto &sceneData = responseData[kSceneKey];
				if (sceneData.empty())
				{
					throw Model::RequestError("Scene not found");
				}
				if (!sceneData.contains(kIdKey))
				{
					if (sceneData.contains(kMessageKey))
					{
						throw Model::RequestError(sceneData[kMessageKey].get<std::string>());
					}
					else
					{
						throw Model::RequestError("Unknown request error");
					}
				}
				const auto &rootNodeData = sceneData[kRootNodeKey];
				const auto modificationTime = Base::Converters::ToTimestamp(sceneData[kModifiedAtKey].get<std::string>());

				// TODO: Use factory here
				auto scene = Model::SceneNode::Create();
				scene->SetType(Model::NodeType::Scene);
				scene->SetId(sceneData[kIdKey].get<std::string>());
				scene->SetName(sceneData[kNameKey].get<std::string>());
				scene->SetModificationTime(modificationTime);
				scene->SetEditorId(sceneData[kModifiedByKey][kIdKey].get<std::string>());
				scene->SetCreatorId(sceneData[kModifiedByKey][kIdKey].get<std::string>());
				scene->SetCreationTime(Base::Converters::ToTimestamp(sceneData[kCreatedAtKey].get<std::string>()));
				if (sceneData.contains(kCustomDocumentsKey))
				{
					ParseCustomMetadata(scene.get(), sceneData[kCustomDocumentsKey]);
				}
				const auto &thumbnailData = sceneData[kThumbnailKey];
				if (!thumbnailData.empty())
				{
					Model::Thumbnail thumbnail =
					{
						.uuid = Base::Uuid(thumbnailData[kIdKey].get<std::string>()),
						.location = thumbnailData[kThumbnailLocationKey].get<std::string>(),
						.signatureValidityTime =
						Base::Converters::ToTimestamp(thumbnailData[kThumbnailSignatureValidityKey].get<std::string>()),
					};
					scene->SetThumbnail(thumbnail);
				}
				// TODO: Use factory here
				auto rootNode = Model::SceneRootNode::Create();
				rootNode->SetId(rootNodeData[kIdKey].get<std::string>());
				rootNode->SetSceneId(scene->GetId());
				rootNode->SetModificationTime(modificationTime);
				if (rootNodeData.contains(kCascadeModifiedAtKey))
				{
					uint64_t cascadeModificationTime = Base::Converters::ToTimestamp(rootNodeData[kCascadeModifiedAtKey].get<std::string>());
					rootNode->SetCascadeModificationTime(cascadeModificationTime);
					// set cascade modification time based on root node cascade modification time
					scene->SetCascadeModificationTime(cascadeModificationTime);
				}
				rootNode->SetType(Model::NodeType::SceneRootNode);
				rootNode->SetVersion(rootNodeData[kVersionKey].get<int>());
				if (rootNodeData.contains(kOriginalIdKey))
				{
					rootNode->SetOriginalId(rootNodeData[kOriginalIdKey].get<std::string>());
				}
				rootNode->SetDefault(rootNodeData[kDefaultVersionKey].get<bool>());
				rootNode->SetDefaultVersion(rootNode->IsDefault());
				SetLockData(rootNodeData, *rootNode);
				ParseInnerSceneNodes(rootNode.get(), rootNodeData[kChildNodesKey]);
				scene->AddChild(std::move(rootNode));

				const auto &projectNodeData = sceneData[kProjectKey];
				auto projectNode = Model::Node::Create();
				projectNode->SetId(projectNodeData[kIdKey].get<std::string>());
				projectNode->SetName(projectNodeData[kNameKey].get<std::string>());
				projectNode->SetType(Model::NodeType::Project);

				const auto &rootFolderData = projectNodeData[kRootFolderKey];
				auto rootFolderNode = Model::Node::Create();
				rootFolderNode->SetId(rootFolderData[kIdKey].get<std::string>());
				rootFolderNode->SetType(Model::NodeType::Folder);
				projectNode->AddChild(std::move(rootFolderNode));
				scene->AddChild(std::move(projectNode));

				return scene;
			}
			catch (const std::exception &e)
			{
				return Model::ErrorNode::Create(e.what());
			}
		}
	private:

	};

	SceneDetailsQueryParser::SceneDetailsQueryParser() : m_pImpl(std::make_unique<Impl>())
	{
	}

	SceneDetailsQueryParser::~SceneDetailsQueryParser() = default;

	SceneDetailsQueryParser::Ptr SceneDetailsQueryParser::Create()
	{
		return Ptr(new SceneDetailsQueryParser());
	}

	Node::Ptr SceneDetailsQueryParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}

