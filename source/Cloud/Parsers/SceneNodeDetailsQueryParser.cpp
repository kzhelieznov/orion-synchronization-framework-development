//------------------------------------------------------------
// Name: SceneNodeDetailsQueryParser.cpp
//
// Description: SceneNodeDetailsQueryParser class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Converters.h"
#include "Cloud/Model/CustomMetadataNode.h"
#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Model/SceneNodeFactory.h"
#include "Cloud/Parsers/CommonKeys.h"
#include "Cloud/Parsers/CustomDocumentsOutputParser.h"
#include "Cloud/Parsers/SceneNodeCommonParser.h"
#include "Cloud/Parsers/SceneNodeDetailsQueryParser.h"
#include <nlohmann/json.hpp>

namespace Hexagon::Orion::Cloud::Parser
{
	namespace
	{
		constexpr auto kAssetKey = "asset";
		constexpr auto kAssetReferenceKey = "assetReference";
		constexpr auto kSceneNodeKey = "sceneNode";
	}
	using Node = Model::Node;

	struct SceneNodeDetailsQueryParser::Impl
	{
		Impl()
		{

		}

		inline Helpers::Math::Vector3d ToVector3d(const nlohmann::json &object)
		{
			return Helpers::Math::Vector3d {
				object[kXKey].get<double>(),
				object[kYKey].get<double>(),
				object[kZKey].get<double>()
			};
		}

		inline Model::Transformation ToTransformation(const nlohmann::json &object)
		{
			const auto &position = object[kPositionKey];
			const auto &rotation = object[kRotationKey];
			const auto &scale = object[kScaleKey];

			return Model::Transformation {
				.position = ToVector3d(position),
				.rotation = ToVector3d(rotation),
				.scale = ToVector3d(scale)
			};
		}

		inline void Fetch(Model::SceneRootNode &rootNode, const nlohmann::json &object)
		{
			const auto &sceneData = object[kSceneKey];
			rootNode.SetSceneId(sceneData[kIdKey].get<std::string>());
			rootNode.SetName(sceneData[kNameKey].get<std::string>());
			rootNode.SetModificationTime(Base::Converters::ToTimestamp(sceneData[kModifiedAtKey].get<std::string>()));
			if (sceneData.contains(kCascadeModifiedAtKey))
			{
				rootNode.SetCascadeModificationTime(Base::Converters::ToTimestamp(sceneData[kCascadeModifiedAtKey].get<std::string>()));
			}
			if (object.contains(kOriginalIdKey))
			{
				rootNode.SetOriginalId(object[kOriginalIdKey].get<std::string>());
			}
			rootNode.SetVersion(object[kVersionKey].get<int>());
			rootNode.SetDefault(object[kDefaultVersionKey].get<bool>());
			rootNode.SetDefaultVersion(rootNode.IsDefault());
			auto nodeCommonParser = SceneNodeCommonParser::Create();
			nodeCommonParser->Parse(object, rootNode);

		}

		inline void Fetch(Model::SceneNode &sceneNode, const nlohmann::json &object)
		{
			static const std::unordered_map<std::string, Model::NodeType> typeMap = {
				{"SceneRootNodeOutput", Model::NodeType::SceneRootNode},
				{"SceneGroupNodeOutput", Model::NodeType::SceneGroupNode}
			};
			sceneNode.SetName(object[kNameKey].get<std::string>());
			sceneNode.SetEditorId(object[kModifiedByKey][kIdKey].get<std::string>());
			sceneNode.SetModificationTime(Base::Converters::ToTimestamp(object[kModifiedAtKey].get<std::string>()));
			if (object.contains(kCascadeModifiedAtKey))
			{
				sceneNode.SetCascadeModificationTime(Base::Converters::ToTimestamp(object[kCascadeModifiedAtKey].get<std::string>()));
			}
			if (object.contains(kOriginalIdKey))
			{
				sceneNode.SetOriginalId(object[kOriginalIdKey].get<std::string>());
			}
			if (object.contains(kDefaultVersionKey))
			{
				sceneNode.SetDefault(object[kDefaultVersionKey].get<bool>());
			}

			sceneNode.SetCreatorId(object[kCreatedByKey][kIdKey].get<std::string>());
			sceneNode.SetCreationTime(Base::Converters::ToTimestamp(object[kCreatedAtKey].get<std::string>()));
			sceneNode.SetTransformation(ToTransformation(object[kTransformationKey]));
			sceneNode.SetParentNodeId(object[kParentNodeKey][kIdKey].get<std::string>());
			const auto it = typeMap.find(object[kParentNodeKey][kTypeNameKey].get<std::string>());
			if (it != typeMap.end())
			{
				sceneNode.SetParentNodeType(it->second);
			}
			else
			{
				throw std::runtime_error("Unsupported parent node type: " + object[kParentNodeKey][kTypeNameKey].get<std::string>());
			}
			if (object.contains(kSceneKey))
			{
				sceneNode.SetParentScene(object[kSceneKey][kIdKey].get<std::string>());
			}
			sceneNode.SetVisible(object[kVisibleKey].get<bool>());
			auto nodeCommonParser = SceneNodeCommonParser::Create();
			nodeCommonParser->Parse(object, sceneNode);
		}

		inline void Fetch(Model::SceneLeafNode &sceneLeafNode, const nlohmann::json &object)
		{
			Fetch(static_cast<Model::SceneNode &>(sceneLeafNode), object);
			const auto &assetReference = object[kAssetReferenceKey];
			const auto &groupedAsset = assetReference[kGroupedAssetKey];
			sceneLeafNode.SetAssetReferenceId(assetReference[kIdKey].get<std::string>());
			sceneLeafNode.SetGroupedAssetId(groupedAsset[kIdKey].get<std::string>());
			sceneLeafNode.SetAssetId(groupedAsset[kAssetKey][kIdKey].get<std::string>());
			if (object.contains(kSceneKey))
			{
				sceneLeafNode.SetParentScene(object[kSceneKey][kIdKey].get<std::string>());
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
				const auto &sceneData = responseData[kSceneNodeKey];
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
				const std::string type = sceneData[kTypeNameKey].get<std::string>();
				auto scene = Model::SceneNodeFactory::Create(type);
				scene->SetId(sceneData[kIdKey].get<std::string>());
				if (sceneData.contains(kCustomDocumentsKey))
				{
					auto customDocumentParser = CustomDocumentsOutputParser::Create();
					customDocumentParser->Parse(sceneData[kCustomDocumentsKey], *scene.get());
				}
				switch (scene->GetType())
				{
					case Model::NodeType::SceneRootNode:
						Fetch(static_cast<Model::SceneRootNode &>(*scene.get()), sceneData);
						break;
					case Model::NodeType::SceneGroupNode:
						Fetch(static_cast<Model::SceneNode &>(*scene.get()), sceneData);
						break;
					case Model::NodeType::SceneLeafNode:
						Fetch(static_cast<Model::SceneLeafNode &>(*scene.get()), sceneData);
						break;
					default:
						//error
						throw std::runtime_error("Unsupported node type");
						break;
				}

				return scene;
			}
			catch (const std::exception &e)
			{
				return Model::ErrorNode::Create(e.what());
			}
			return nullptr;
		}
	private:

	};

	SceneNodeDetailsQueryParser::SceneNodeDetailsQueryParser() : m_pImpl(std::make_unique<Impl>())
	{
	}

	SceneNodeDetailsQueryParser::~SceneNodeDetailsQueryParser() = default;

	SceneNodeDetailsQueryParser::Ptr SceneNodeDetailsQueryParser::Create()
	{
		return Ptr(new SceneNodeDetailsQueryParser());
	}

	Node::Ptr SceneNodeDetailsQueryParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}


