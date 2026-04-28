//------------------------------------------------------------
// Name: MockGraphQLManager.cpp
//
// Description: MockGraphQLManager class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#include "MockGraphQLManager.h"
#include <Cloud/Model/CustomMetadataNode.h>
#include <Cloud/Model/LockNode.h>
#include <Cloud/Model/Node.h>
#include <Cloud/Model/ResultNode.h>
#include <Cloud/Model/SceneLeafNode.h>
#include <Cloud/Model/SceneNode.h>
#include <Cloud/Model/SceneRootNode.h>
#include <Cloud/SessionManager.h>
#include <Cloud/UserInfo.h>
#include <Configuration/ConfigurationManager.h>
#include <Helpers/MathTypes.h>
#include <SynchronizationFramework.h>

#include <chrono>
#include <nlohmann/json.hpp>
#include <optional>
#include <set>
#include <sstream>
#include <vector>

namespace Hexagon::Orion::Cloud
{
	using Node = Model::Node;
	namespace
	{
		uint64_t GetCurrentTimestamp()
		{
			return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
		}

		// FIXME: Move it outside this class
		inline std::string NodeTypeToDocumentType(Model::NodeType type)
		{
			switch (type)
			{
				case Model::NodeType::SceneRootNode:
				case Model::NodeType::SceneGroupNode:
				case Model::NodeType::SceneLeafNode:
					return "SCENE_NODE";
				case Model::NodeType::Scene:
					return "SCENE";
				case Model::NodeType::Project:
					return "PROJECT";
				case Model::NodeType::Asset:
					return "GROUPED_ASSET";
				default:
					return "UNKNOWN";
			}
		}
	}
	struct MockGraphQLManager::Impl
	{
		Impl()
		{
			const uint64_t creationTime = GetCurrentTimestamp();
			auto projectNode = Node::Create();
			projectNode->SetId(Base::Uuid::Random());
			projectNode->SetName("Orion Mockup Project");
			projectNode->SetType(Model::NodeType::Project);
			projectNode->SetModificationTime(creationTime);
			projectNode->SetCascadeModificationTime(creationTime);
			auto projectRootNode = Node::Create();
			projectRootNode->SetId(Base::Uuid::Random());
			projectRootNode->SetModificationTime(creationTime);
			projectRootNode->SetCascadeModificationTime(creationTime);
			projectRootNode->SetType(Model::NodeType::Folder);
			auto sceneNode = Model::SceneNode::Create();
			sceneNode->SetId(Base::Uuid::Random());
			sceneNode->SetOriginalId(sceneNode->GetId());
			sceneNode->SetName("Job 001");
			sceneNode->SetType(Model::NodeType::Scene);
			sceneNode->SetModificationTime(creationTime);
			sceneNode->SetCascadeModificationTime(creationTime);
			auto sceneRootNode = Model::SceneRootNode::Create();
			sceneRootNode->SetId(Base::Uuid::Random());
			sceneRootNode->SetOriginalId(sceneRootNode->GetOriginalId());
			sceneRootNode->SetName(sceneNode->GetName());
			sceneRootNode->SetModificationTime(creationTime);
			sceneRootNode->SetCascadeModificationTime(creationTime);
			sceneRootNode->SetType(Model::NodeType::SceneRootNode);
			m_projectId = projectNode->GetId();
			m_projectRootId = projectRootNode->GetId();
			m_sceneId = sceneNode->GetId();
			m_sceneRootId = sceneRootNode->GetId();
			projectNode->AddChild(std::move(projectRootNode));
			sceneNode->AddChild(std::move(sceneRootNode));
			projectNode->AddChild(std::move(sceneNode));
			m_projectTree = std::move(projectNode);
			m_currentUser.userId = Base::Uuid::Random();
			m_currentUser.userName = "mockuser";
		}

		Model::Node::ChildrenList::iterator FindNode(const Model::Node::ChildrenList &children, const Base::Uuid &objectId) const
		{
			auto &childrenMutable = const_cast<Model::Node::ChildrenList &>(children);
			auto it = childrenMutable.begin();
			while (it != childrenMutable.end())
			{
				if ((*it)->GetId() == objectId)
				{
					return it;
				}
				try
				{
					return FindNode((*it)->GetChildren(), objectId);
				}
				catch (const std::exception &e)
				{
					++it;
				}
			}
			throw std::runtime_error("Node not found");
		}


		std::unique_ptr<Node> GetModificationTree(const Base::Uuid &sceneId) const try
		{
			auto node = FindNode(m_projectTree->GetChildren(), sceneId);
			return (*node)->Clone();
		}
		catch (const std::exception &e)
		{
			return nullptr;
		}

		std::unique_ptr<Node> GetSceneTree(const Base::Uuid &sceneId)
		{
			try
			{
				auto node = FindNode(m_projectTree->GetChildren(), sceneId);
				return (*node)->Clone();
			}
			catch (const std::exception &e)
			{
				return nullptr;
			}
		}

		std::unique_ptr<Node> GetSceneDetails(const Base::Uuid &sceneId) const
		{
			try
			{
				auto node = FindNode(m_projectTree->GetChildren(), sceneId);
				auto sceneNode = (*node)->Clone();

				auto projectNode = Model::Node::Create();
				projectNode->SetId(m_projectId);
				projectNode->SetName(m_projectTree->GetName());
				projectNode->SetType(Model::NodeType::Project);
				auto rootNode = Model::Node::Create();
				rootNode->SetId(m_projectRootId);
				rootNode->SetOriginalId(m_projectRootId);
				rootNode->SetType(Model::NodeType::Folder);
				projectNode->AddChild(std::move(rootNode));
				sceneNode->AddChild(std::move(projectNode));
				return sceneNode;
			}
			catch (const std::exception &e)
			{
				return nullptr;
			}
		}

		std::unique_ptr<Node> GetSceneNodeDetails(const Base::Uuid &nodeId) const
		{
			try
			{
				auto node = FindNode(m_projectTree->GetChildren(), nodeId);
				return (*node)->Clone();
			}
			catch (const std::exception &e)
			{
				return nullptr;
			}
		}

		std::unique_ptr<Node> GetProjectFromScene(const Base::Uuid &sceneId) const
		{
			try
			{
				auto node = FindNode(m_projectTree->GetChildren(), sceneId);
				auto sceneNode = Model::Node::Create();
				sceneNode->SetId(sceneId);
				sceneNode->SetOriginalId(sceneId);
				sceneNode->SetType(Model::NodeType::Scene);
				auto projectNode = Model::Node::Create();
				projectNode->SetId(m_projectId);
				projectNode->SetType(Model::NodeType::Project);
				auto rootNode = Model::Node::Create();
				rootNode->SetId(m_projectRootId);
				rootNode->SetOriginalId(m_projectRootId);
				rootNode->SetType(Model::NodeType::Folder);
				projectNode->AddChild(std::move(rootNode));
				sceneNode->AddChild(std::move(projectNode));
				return sceneNode;
			}
			catch (const std::exception &e)
			{
				return nullptr;
			}
		}

		std::unique_ptr<Node> CreateScene(const Base::Uuid &projectId, const std::string &name)
		{
			try
			{
				auto node = FindNode(m_projectTree->GetChildren(), m_sceneId);
				return (*node)->Clone();
			}
			catch (const std::exception &e)
			{
				return nullptr;
			}
		}

		std::unique_ptr<Node> CreateSceneGroupNode(const Base::Uuid &parentNodeId,
							   const std::string &name,
							   const SceneNodeTransformation& transformation,
							   bool visible)
		{
			try
			{
				auto node = FindNode(m_projectTree->GetChildren(), parentNodeId);
				auto sceneGroupNode = Model::SceneNode::Create();
				sceneGroupNode->SetId(Base::Uuid::Random());
				sceneGroupNode->SetId(sceneGroupNode->GetId());
				sceneGroupNode->SetName(name);
				sceneGroupNode->SetType(Model::NodeType::SceneGroupNode);
				Model::Transformation nodeTransformation
				{
					.position = transformation.position,
					.rotation = transformation.rotation,
					.scale = transformation.scale
				};
				sceneGroupNode->SetTransformation(nodeTransformation);
				sceneGroupNode->SetParentNodeId(parentNodeId);
				sceneGroupNode->SetParentNodeType((*node)->GetType());
				sceneGroupNode->SetParentScene(m_sceneId);
				sceneGroupNode->SetModificationTime(GetCurrentTimestamp());
				sceneGroupNode->SetCascadeModificationTime(sceneGroupNode->GetModificationTime());
				auto result = sceneGroupNode->Clone();
				(*node)->AddChild(std::move(sceneGroupNode));
				return std::move(result);
			}
			catch (const std::exception &e)
			{
				return nullptr;
			}
		}

		std::unique_ptr<Node> CreateSceneLeafNode(const Base::Uuid &parentNodeId,
							  const std::string &name,
							  const Base::Uuid &groupedAssetId,
							  const SceneNodeTransformation& transformation,
							  bool visible)
		{
			try
			{
				auto node = FindNode(m_projectTree->GetChildren(), parentNodeId);
				auto sceneLeafNode = Model::SceneLeafNode::Create();
				sceneLeafNode->SetId(Base::Uuid::Random());
				sceneLeafNode->SetOriginalId(sceneLeafNode->GetId());
				sceneLeafNode->SetName(name);
				sceneLeafNode->SetType(Model::NodeType::SceneLeafNode);
				Model::Transformation nodeTransformation
				{
					.position = transformation.position,
					.rotation = transformation.rotation,
					.scale = transformation.scale
				};
				sceneLeafNode->SetTransformation(nodeTransformation);
				sceneLeafNode->SetParentNodeId(parentNodeId);
				sceneLeafNode->SetParentNodeType((*node)->GetType());
				sceneLeafNode->SetParentScene(m_sceneId);
				sceneLeafNode->SetGroupedAssetId(groupedAssetId);
				sceneLeafNode->SetModificationTime(GetCurrentTimestamp());
				sceneLeafNode->SetCascadeModificationTime(sceneLeafNode->GetModificationTime());
				auto result = sceneLeafNode->Clone();
				(*node)->AddChild(std::move(sceneLeafNode));
				return std::move(result);
			}
			catch (const std::exception &e)
			{
				return nullptr;
			}
		}

		std::unique_ptr<Node> UpdateSceneNode(const Base::Uuid &sceneId, const std::string &name)
		{
			try
			{
				auto &node = *FindNode(m_projectTree->GetChildren(), sceneId);
				node->SetName(name);
				node->SetModificationTime(GetCurrentTimestamp());
				node->SetCascadeModificationTime(node->GetModificationTime());
				return node->Clone();
			}
			catch (const std::exception &e)
			{
				return nullptr;
			}
		}

		std::unique_ptr<Node> UpdateSceneGroupNode(const Base::Uuid &sceneId,
							   const Base::Uuid &parentNodeId,
							   const std::string &name,
							   const SceneNodeTransformation& transformation,
							   bool visible)
		{
			try
			{
				auto parentNode = FindNode(m_projectTree->GetChildren(), parentNodeId);
				auto node = FindNode(m_projectTree->GetChildren(), sceneId);
				{
					if ((*node)->GetType() != Model::NodeType::SceneGroupNode)
					{
						return nullptr;
					}
					auto &sceneNode = static_cast<Model::SceneNode &>(*(*node).get());
					auto oldParentNode = FindNode(m_projectTree->GetChildren(), sceneNode.GetParentNodeId());

					sceneNode.SetName(name);
					sceneNode.SetModificationTime(GetCurrentTimestamp());
					sceneNode.SetCascadeModificationTime(sceneNode.GetModificationTime());
					sceneNode.SetVisible(visible);
					Model::Transformation nodeTransformation
					{
						.position = transformation.position,
						.rotation = transformation.rotation,
						.scale = transformation.scale
					};
					sceneNode.SetTransformation(nodeTransformation);
					auto result = (*node)->Clone();
					if (parentNodeId != sceneNode.GetParentNodeId())
					{
						sceneNode.SetParentNodeId(parentNodeId);
						sceneNode.SetParentNodeType((*parentNode)->GetType());
						(*parentNode)->AddChild(std::move(*node));
						auto &mutableChildren = const_cast<Model::Node::ChildrenList &>((*oldParentNode)->GetChildren());
						mutableChildren.erase(node);
					}
					return result;
				}
				return nullptr;
			}
			catch (const std::exception &e)
			{
				return nullptr;
			}
		}

		std::unique_ptr<Node> UpdateSceneLeafNode(const Base::Uuid &sceneId,
							  const Base::Uuid &parentNodeId,
							  const std::string &name,
							  const Base::Uuid &groupedAssetId,
							  const SceneNodeTransformation& transformation,
							  bool visible)
		{
			try
			{
				auto parentNode = FindNode(m_projectTree->GetChildren(), parentNodeId);
				auto node = FindNode(m_projectTree->GetChildren(), sceneId);
				{
					if ((*node)->GetType() != Model::NodeType::SceneLeafNode)
					{
						return nullptr;
					}
					auto &sceneNode = static_cast<Model::SceneLeafNode &>(*(*node).get());
					auto oldParentNode = FindNode(m_projectTree->GetChildren(), sceneNode.GetParentNodeId());

					sceneNode.SetName(name);
					sceneNode.SetModificationTime(GetCurrentTimestamp());
					sceneNode.SetCascadeModificationTime(sceneNode.GetModificationTime());
					sceneNode.SetVisible(visible);
					Model::Transformation nodeTransformation
					{
						.position = transformation.position,
						.rotation = transformation.rotation,
						.scale = transformation.scale
					};
					sceneNode.SetTransformation(nodeTransformation);
					sceneNode.SetGroupedAssetId(groupedAssetId);
					auto result = (*node)->Clone();
					if (parentNodeId != sceneNode.GetParentNodeId())
					{
						sceneNode.SetParentNodeId(parentNodeId);
						sceneNode.SetParentNodeType((*parentNode)->GetType());
						(*parentNode)->AddChild(std::move(*node));
						auto &mutableChildren = const_cast<Model::Node::ChildrenList &>((*oldParentNode)->GetChildren());
						mutableChildren.erase(node);
					}
					return result;
				}
				return nullptr;
			}
			catch (const std::exception &e)
			{
				return nullptr;
			}
		}

		std::unique_ptr<Node> DeleteScene(const Base::Uuid &sceneId)
		{
			// Operation not possible
			return nullptr;
		}

		std::unique_ptr<Node> DeleteSceneNode(const Base::Uuid &nodeId)
		{
			try
			{
				auto node = FindNode(m_projectTree->GetChildren(), m_sceneId);
				auto supportedTypes = std::set<Model::NodeType> { Model::NodeType::SceneGroupNode, Model::NodeType::SceneRootNode };
				if (supportedTypes.count((*node)->GetType()) == 0)
				{
					// unsupported type
					return nullptr;
				}
				auto &sceneNode = static_cast<Model::SceneNode &>(*(*node).get());
				auto parentNode = FindNode(m_projectTree->GetChildren(), sceneNode.GetParentNodeId());
				auto &mutableChildren = const_cast<Model::Node::ChildrenList &>((*parentNode)->GetChildren());
				mutableChildren.erase(node);
				return Model::ResultNode::Create(true);

			}
			catch (const std::exception &e)
			{
				return nullptr;
			}
		}

		std::unique_ptr<Node> CreateLabelAnnotation(const Base::Uuid &parentId, const std::string &title,
							    const std::string &description,
							    std::span<const LinkData> links,
							    const Helpers::Math::Vector3d &position,
							    const AnnotationLookAtData &data,
							    std::span<const AnnotationFile> files,
							    std::span<const AnnotationCategory> categories)
		{
			return nullptr;
		}

		std::unique_ptr<Node> CreateMeasurementAnnotation(const Base::Uuid &parentId, const std::string &title,
								  const std::string &description,
								  std::span<const LinkData> links,
								  const Helpers::Math::Vector3d &points,
								  const AnnotationLookAtData &data,
								  std::span<const AnnotationFile> files,
								  std::span<const AnnotationCategory> categories)
		{
			return nullptr;
		}

		// TODO: Refactor limit box annotation

		std::unique_ptr<Node> UpdateLabelAnnotation(const Base::Uuid &annotationId, const std::string &title,
							    const std::string &description,
							    std::span<const LinkData> links,
							    const Helpers::Math::Vector3d &position,
							    const AnnotationLookAtData &data,
							    std::span<const AnnotationFile> files,
							    std::span<const AnnotationCategory> categories)
		{
			return nullptr;
		}

		std::unique_ptr<Node> UpdateMeasurementAnnotation(const Base::Uuid &annotationId, const std::string &title,
								  const std::string &description,
								  std::span<const LinkData> links,
								  const Helpers::Math::Vector3d &points,
								  const AnnotationLookAtData &data,
								  std::span<const AnnotationFile> files,
								  std::span<const AnnotationCategory> categories)
		{
			return nullptr;
		}

		std::unique_ptr<Node> CreateLimitBoxAnnotation(const Base::Uuid &parentId, const std::string &title,
							       const std::string &description,
							       std::span<const LinkData> links,
							       const LimitBoxData &limitBox,
							       const AnnotationLookAtData &lookAt,
							       std::span<const AnnotationFile> files,
							       std::span<const AnnotationCategory> categories)
		{
			return nullptr;
		}

		std::unique_ptr<Node> UpdateLimitBoxAnnotation(const Base::Uuid &annotationId, const std::string &title,
							       const std::string &description,
							       std::span<const LinkData> links,
							       const LimitBoxData &limitBox,
							       const AnnotationLookAtData &lookAt,
							       std::span<const AnnotationFile> files,
							       std::span<const AnnotationCategory> categories)
		{
			return nullptr;
		}

		// Annotation Categories and Labels
		std::unique_ptr<Node> CreateAnnotationCategory(const Base::Uuid &projectId,
							       const std::string &name,
							       int priority,
							       std::span<const CategoryValue> values)
		{
			return nullptr;
		}

		std::unique_ptr<Node> CreateAnnotationLabel(const Base::Uuid &projectId,
							    const std::string &name,
							    int priority)
		{
			return nullptr;
		}

		std::unique_ptr<Node> UpdateAnnotationCategory(const Base::Uuid &categoryId,
							       const std::string &name,
							       int priority,
							       std::span<const CategoryValue> values)
		{
			return nullptr;
		}

		std::unique_ptr<Node> UpdateAnnotationLabel(const Base::Uuid &labelId,
							    const std::string &name,
							    int priority)
		{
			return nullptr;
		}

		std::unique_ptr<Node> DeleteAnnotationCategory(const Base::Uuid &categoryId)
		{
			return nullptr;
		}

		std::unique_ptr<Node> DeleteAnnotation(const Base::Uuid &annotationId)
		{
			return nullptr;
		}

		std::unique_ptr<Node> GetAnnotationCategories(const Base::Uuid &projectId) const
		{
			return nullptr;
		}

		std::unique_ptr<Node> CreateEmptyAsset(const Base::Uuid &folderId, const std::optional<std::string> &name)
		{
			return nullptr;
		}
		std::unique_ptr<Node> DeleteAsset(const Base::Uuid &groupedAssetId)
		{
			return nullptr;
		}

		std::unique_ptr<Node> CreateArtifact(const Base::Uuid &groupedAssetId)
		{
			return nullptr;
		}

		std::unique_ptr<Node> PatchArtifact(const Base::Uuid &artifactId, const Base::Uuid &groupedAssetId, const std::string &name)
		{
			return nullptr;
		}

		std::unique_ptr<Node> CompleteUpload(const Base::Uuid &artifactId, const Base::Uuid &groupedAssetId, const std::string &name)
		{
			return nullptr;
		}


		bool GetFolder(CSL::CloudFolder &outputFolder, const Base::Uuid &folderId) const
		{
			try
			{
				auto node = FindNode(m_projectTree->GetChildren(), folderId);
				outputFolder.SetId((*node)->GetId());
				outputFolder.SetName((*node)->GetName());
				return true;
			}
			catch (const std::exception &e)
			{
				return false;
			}
		}

		std::shared_ptr<HxDR::File> FindFile(const Base::Uuid &parentFolderId, const std::string &name) const
		{
			return nullptr;
		}

		std::unique_ptr<Node> CreateFolder(const CSL::CloudFolder &parentFolder, const std::string &name)
		{
			try
			{
				auto node = FindNode(m_projectTree->GetChildren(), parentFolder.GetId());
				for (const auto &folder : (*node)->GetChildren())
				{
					if (folder->GetName() == name)
					{
						return (*node)->Clone();
					}
				}
				auto childNode = Model::SceneNode::Create(); // hack for parent ID
				childNode->SetId(Base::Uuid::Random());
				childNode->SetName(name);
				childNode->SetType(Model::NodeType::Folder);
				childNode->SetParentNodeId(parentFolder.GetId());
				childNode->SetParentNodeType(Model::NodeType::Folder);
				auto result = childNode->Clone();
				(*node)->AddChild(std::move(childNode));
				return result;
			}
			catch (const std::exception &e)
			{
				return nullptr;
			}
		}

		bool DeleteFolder(const Base::Uuid &folderId)
		{
			try
			{
				auto node = FindNode(m_projectTree->GetChildren(), folderId);
				auto supportedTypes = std::set<Model::NodeType> { Model::NodeType::Folder };
				if (supportedTypes.count((*node)->GetType()) == 0)
				{
					// unsupported type
					return false;
				}
				auto &sceneNode = static_cast<Model::SceneNode &>(*(*node).get());
				auto parentNode = FindNode(m_projectTree->GetChildren(), sceneNode.GetParentNodeId());
				auto &mutableChildren = const_cast<Model::Node::ChildrenList &>((*parentNode)->GetChildren());
				mutableChildren.erase(node);
				return true;

			}
			catch (const std::exception &e)
			{
				return false;
			}
		}

		Base::Uuid GetProjectId() const
		{
			return m_projectId;
		}
		Base::Uuid GetProjectRootId() const
		{
			return m_projectRootId;
		}
		Base::Uuid GetSceneId() const
		{
			return m_sceneId;
		}
		Base::Uuid GetSceneRootId() const
		{
			return m_sceneRootId;
		}

		DownloadDelegate::Ptr Download(IDownloadStrategy::Ptr downloadStrategy,
					       const Base::Uuid &folderId,
					       const Base::Uuid &groupedAssetId,
					       std::span<const Base::Uuid> subfileIds,
					       const std::filesystem::path &destinationDirectory)
		{
			return nullptr;
		}

		UploadDelegate::Ptr Upload(IUploadStrategy::Ptr uploadStrategy,
					   const Base::Uuid &assetFolderId,
					   const std::vector<std::filesystem::path> &files,
					   const Base::Uuid &assetId)
		{
			return nullptr;
		}

		std::unique_ptr<Node> CreateCustomMetadata(const Base::Uuid &parentId,
							   Model::NodeType type,
							   const std::string &content)
		{
			try
			{
				auto parentNode = FindNode(m_projectTree->GetChildren(), parentId);
				auto customMetadataNode = Model::CustomMetadataNode::Create();
				auto jsonObject = nlohmann::json::parse(content);
				auto jsonData = nlohmann::json::to_bson(jsonObject);
				customMetadataNode->SetId(Base::Uuid::Random());
				customMetadataNode->SetParentId(parentId);
				customMetadataNode->SetParentType(NodeTypeToDocumentType(type));
				customMetadataNode->SetDocument(jsonData);
				customMetadataNode->SetVersion(1);
				auto result = customMetadataNode->Clone();
				(*parentNode)->AddChild(std::move(customMetadataNode));

				return result;
			}
			catch (const std::exception &e)
			{
				return nullptr;
			}
		}

		std::unique_ptr<Node> UpdateCustomMetadata(const Base::Uuid &customMetadataId,
							   int version,
							   const std::string &content)
		{
			try
			{
				auto &node = *FindNode(m_projectTree->GetChildren(), customMetadataId);
				auto &customMetadataNode = static_cast<Model::CustomMetadataNode &>(*node.get());
				auto jsonObject = nlohmann::json::parse(content);
				auto jsonData = nlohmann::json::to_bson(jsonObject);
				customMetadataNode.SetVersion(version+1);
				customMetadataNode.SetDocument(jsonData);
				return node->Clone();
			}
			catch (const std::exception &e)
			{
				return nullptr;
			}
		}

		std::unique_ptr<Node> DeleteCustomMetadata(const Base::Uuid &customMetadataId)
		{
			try
			{
				auto node = FindNode(m_projectTree->GetChildren(), customMetadataId);
				auto supportedTypes = std::set<Model::NodeType> { Model::NodeType::CustomMetadata };
				if (supportedTypes.count((*node)->GetType()) == 0)
				{
					// unsupported type
					return nullptr;
				}
				auto &customMetadataNode = static_cast<Model::CustomMetadataNode &>(*(*node).get());
				auto parentNode = FindNode(m_projectTree->GetChildren(), customMetadataNode.GetParentId());
				auto &mutableChildren = const_cast<Model::Node::ChildrenList &>((*parentNode)->GetChildren());
				mutableChildren.erase(node);
				return Model::ResultNode::Create(true);

			}
			catch (const std::exception &e)
			{
				return nullptr;
			}
		}

		std::unique_ptr<Node> CreateThumbnail(const Base::Uuid &ownerId,
						      Model::NodeType ownerType,
						      std::filesystem::path &thumbnailPath)
		{
			return nullptr;
		}

		std::unique_ptr<Node> UploadThumbnailToAnnotation(const Base::Uuid &annotationId,
								  std::filesystem::path &thumbnailPath)
		{
			return nullptr;
		}

		std::unique_ptr<Node> DeleteThumbnail(const Base::Uuid &thumbnailId)
		{
			return nullptr;
		}

		bool DownloadThumbnail(const std::filesystem::path &outputPath, const std::string &thumbnailPath)
		{
			return false;
		}

		std::vector<ProjectInfo> GetProjects() const
		{
			std::vector<ProjectInfo> projects;
			projects.emplace_back(m_projectId, "Orion Mockup Project");
			projects.back().scenes.emplace_back(m_sceneId, "Orion Mockup Scene", ProjectSceneType::SwarmScanning);
			return projects;
		}

		std::optional<ProjectInfo> GetProject(const Base::Uuid &projectId) const
		{
			return std::nullopt;
		}

		Base::Uuid CreateCollaborativeProject(const std::string &name)
		{
			return Base::Uuid::Null();
		}

		std::unique_ptr<Node> StartTransaction(const std::string &name, std::span<const Base::Uuid> sceneNodeIds)
		{
			auto lockNode = Model::LockNode::Create();
			lockNode->SetId(Base::Uuid::Random());
			lockNode->SetOriginalId(lockNode->GetId());
			lockNode->SetName(name);
			lockNode->SetTransactionLock(true);
			lockNode->SetOwnerId(m_currentUser.userId);

			for (const auto &nodeId : sceneNodeIds)
			{
				try
				{
					auto sceneNode = FindNode(m_projectTree->GetChildren(), nodeId);
					auto child = (*sceneNode)->Clone();
					child->SetDefault(false);
					lockNode->AddChild(std::move(child));
				}
				catch (const std::exception &)
				{
				}
			}

			m_activeLockId = lockNode->GetId();
			m_activeLockCreatorId = m_currentUser.userId;

			auto container = Node::Create();
			container->SetType(Model::NodeType::LocksContainer);
			container->SetId(m_activeLockId);
			container->SetCreatorId(m_currentUser.userId);
			container->AddChild(lockNode->Clone());
			return container;
		}

		std::unique_ptr<Node> CommitTransaction(const Base::Uuid &transactionId)
		{
			if (m_activeLockId.IsNull() || m_activeLockId != transactionId)
			{
				return nullptr;
			}
			auto result = Model::ResultNode::Create(true);
			result->SetId(transactionId);
			m_activeLockId = Base::Uuid::Null();
			m_activeLockCreatorId = Base::Uuid::Null();
			return result;
		}

		std::unique_ptr<Node> RollbackTransaction(const Base::Uuid &transactionId)
		{
			if (m_activeLockId.IsNull() || m_activeLockId != transactionId)
			{
				return nullptr;
			}
			auto result = Model::ResultNode::Create(true);
			result->SetId(transactionId);
			m_activeLockId = Base::Uuid::Null();
			m_activeLockCreatorId = Base::Uuid::Null();
			return result;
		}

		std::unique_ptr<Node> CreateLock(const std::string &name, std::span<const Base::Uuid> sceneNodeIds)
		{
			return StartTransaction(name, sceneNodeIds);
		}

		std::unique_ptr<Node> ReleaseLock(const Base::Uuid &lockId)
		{
			return RollbackTransaction(lockId);
		}

		std::unique_ptr<Node> AddToSceneLock(const Base::Uuid &lockId, std::span<const Base::Uuid> sceneNodeIds) const
		{
			if (m_activeLockId.IsNull() || m_activeLockId != lockId)
			{
				return nullptr;
			}
			auto lockNode = Model::LockNode::Create();
			lockNode->SetId(lockId);
			lockNode->SetOriginalId(lockId);
			lockNode->SetTransactionLock(true);
			lockNode->SetOwnerId(m_currentUser.userId);

			for (const auto &nodeId : sceneNodeIds)
			{
				try
				{
					auto sceneNode = FindNode(m_projectTree->GetChildren(), nodeId);
					auto child = (*sceneNode)->Clone();
					child->SetDefault(false);
					lockNode->AddChild(std::move(child));
				}
				catch (const std::exception &)
				{
				}
			}

			auto container = Node::Create();
			container->SetType(Model::NodeType::LocksContainer);
			container->SetId(m_activeLockId);
			container->SetCreatorId(m_currentUser.userId);
			container->AddChild(lockNode->Clone());
			return container;
		}

		std::unique_ptr<Node> ListLocks(const Base::Uuid &sceneId) const
		{
			auto container = Node::Create();
			container->SetType(Model::NodeType::LocksContainer);
			container->SetId(Base::Uuid::Random());

			if (!m_activeLockId.IsNull())
			{
				container->SetId(m_activeLockId);
				container->SetCreatorId(m_activeLockCreatorId);
				auto lockNode = Model::LockNode::Create();
				lockNode->SetId(m_activeLockId);
				lockNode->SetOriginalId(m_activeLockId);
				lockNode->SetTransactionLock(true);
				lockNode->SetOwnerId(m_activeLockCreatorId);
				container->AddChild(std::move(lockNode));
			}
			return container;
		}

		UserInfo GetCurrentUser() const
		{
			return m_currentUser;
		}

	private:
		mutable Node::Ptr m_projectTree;
		Base::Uuid m_projectId;
		Base::Uuid m_projectRootId;
		Base::Uuid m_sceneId;
		Base::Uuid m_sceneRootId;
		UserInfo m_currentUser;
		mutable Base::Uuid m_activeLockId;
		mutable Base::Uuid m_activeLockCreatorId;
	};

	MockGraphQLManager::MockGraphQLManager() : m_pImpl(std::make_unique<Impl>())
	{
	}

	MockGraphQLManager::~MockGraphQLManager() = default;

	MockGraphQLManager::Ptr MockGraphQLManager::Create()
	{
		return Ptr(new MockGraphQLManager());
	}

	std::unique_ptr<Node> MockGraphQLManager::GetModificationTree(const Base::Uuid &sceneId) const
	{
		return m_pImpl->GetModificationTree(sceneId);
	}

	std::unique_ptr<Node> MockGraphQLManager::GetSceneTree(const Base::Uuid &sceneId) const
	{
		return m_pImpl->GetSceneTree(sceneId);
	}

	std::unique_ptr<Node> MockGraphQLManager::GetSceneDetails(const Base::Uuid &sceneId) const
	{
		return m_pImpl->GetSceneDetails(sceneId);
	}

	std::unique_ptr<Node> MockGraphQLManager::GetSceneNodeDetails(const Base::Uuid &nodeId) const
	{
		return m_pImpl->GetSceneNodeDetails(nodeId);
	}

	std::unique_ptr<Node> MockGraphQLManager::GetProjectFromScene(const Base::Uuid &sceneId) const
	{
		return m_pImpl->GetProjectFromScene(sceneId);
	}

	std::unique_ptr<Node> MockGraphQLManager::CreateScene(const Base::Uuid &projectId, const std::string &name)
	{
		return m_pImpl->CreateScene(projectId, name);
	}
	std::unique_ptr<Node> MockGraphQLManager::CreateSceneGroupNode(const Base::Uuid &parentNodeId,
						   const std::string &name,
						   const SceneNodeTransformation& transformation,
						   bool visible)
	{
		return m_pImpl->CreateSceneGroupNode(parentNodeId, name, transformation, visible);
	}
	std::unique_ptr<Node> MockGraphQLManager::CreateSceneLeafNode(const Base::Uuid &parentNodeId,
						  const std::string &name,
						  const Base::Uuid &groupedAssetId,
						  const SceneNodeTransformation& transformation,
						  bool visible)
	{
		return m_pImpl->CreateSceneLeafNode(parentNodeId, name, groupedAssetId, transformation, visible);
	}
	std::unique_ptr<Node> MockGraphQLManager::UpdateSceneNode(const Base::Uuid &sceneId, const std::string &name)
	{
		return m_pImpl->UpdateSceneNode(sceneId, name);
	}
	std::unique_ptr<Node> MockGraphQLManager::UpdateSceneGroupNode(const Base::Uuid &sceneId,
						   const Base::Uuid &parentNodeId,
						   const std::string &name,
						   const SceneNodeTransformation& transformation,
						   bool visible)
	{
		return m_pImpl->UpdateSceneGroupNode(sceneId, parentNodeId, name, transformation, visible);
	}
	std::unique_ptr<Node> MockGraphQLManager::UpdateSceneLeafNode(const Base::Uuid &sceneId,
						  const Base::Uuid &parentNodeId,
						  const std::string &name,
						  const Base::Uuid &groupedAssetId,
						  const SceneNodeTransformation& transformation,
						  bool visible,
						  std::span<const Base::Uuid> visibleArtifactIds)
	{
		return m_pImpl->UpdateSceneLeafNode(sceneId, parentNodeId, name, groupedAssetId, transformation, visible);
	}
	std::unique_ptr<Node> MockGraphQLManager::DeleteScene(const Base::Uuid &sceneId)
	{
		return m_pImpl->DeleteScene(sceneId);
	}
	std::unique_ptr<Node> MockGraphQLManager::DeleteSceneNode(const Base::Uuid &nodeId)
	{
		return m_pImpl->DeleteSceneNode(nodeId);
	}
	std::unique_ptr<Node> MockGraphQLManager::CreateLabelAnnotation(const Base::Uuid &parentId, const std::string &title,
						    const std::string &description,
						    std::span<const LinkData> links,
						    const Helpers::Math::Vector3d &position, const AnnotationLookAtData &data,
						    std::span<const AnnotationFile> files,
						    std::span<const AnnotationCategory> categories)
	{
		return m_pImpl->CreateLabelAnnotation(parentId, title, description, links, position, data, files, categories);
	}
	std::unique_ptr<Node> MockGraphQLManager::CreateMeasurementAnnotation(const Base::Uuid &parentId, const std::string &title,
							  const std::string &description,
							  std::span<const LinkData> links,
							  const Helpers::Math::Vector3d &points, const AnnotationLookAtData &data,
							  std::span<const AnnotationFile> files,
							  std::span<const AnnotationCategory> categories)
	{
		return m_pImpl->CreateMeasurementAnnotation(parentId, title, description, links, points, data, files, categories);
	}
	std::unique_ptr<Node> MockGraphQLManager::UpdateLabelAnnotation(const Base::Uuid &annotationId, const std::string &title,
						    const std::string &description,
						    std::span<const LinkData> links,
						    const Helpers::Math::Vector3d &position, const AnnotationLookAtData &data,
						    std::span<const AnnotationFile> files,
						    std::span<const AnnotationCategory> categories)
	{
		return m_pImpl->UpdateLabelAnnotation(annotationId, title, description, links, position, data, files, categories);
	}
	std::unique_ptr<Node> MockGraphQLManager::UpdateMeasurementAnnotation(const Base::Uuid &annotationId, const std::string &title,
							  const std::string &description,
							  std::span<const LinkData> links,
							  const Helpers::Math::Vector3d &points, const AnnotationLookAtData &data,
							  std::span<const AnnotationFile> files,
							  std::span<const AnnotationCategory> categories)
	{
		return m_pImpl->UpdateMeasurementAnnotation(annotationId, title, description, links, points, data, files, categories);
	}
	std::unique_ptr<Node> MockGraphQLManager::CreateLimitBoxAnnotation(const Base::Uuid &parentId, const std::string &title,
							       const std::string &description,
							       std::span<const LinkData> links,
							       const LimitBoxData &limitBox,
							       const AnnotationLookAtData &lookAt,
							       std::span<const AnnotationFile> files,
							       std::span<const AnnotationCategory> categories)
	{
		return m_pImpl->CreateLimitBoxAnnotation(parentId, title, description, links, limitBox, lookAt, files, categories);
	}
	std::unique_ptr<Node> MockGraphQLManager::UpdateLimitBoxAnnotation(const Base::Uuid &annotationId, const std::string &title,
							       const std::string &description,
							       std::span<const LinkData> links,
							       const LimitBoxData &limitBox,
							       const AnnotationLookAtData &lookAt,
							       std::span<const AnnotationFile> files,
							       std::span<const AnnotationCategory> categories)
	{
		return m_pImpl->UpdateLimitBoxAnnotation(annotationId, title, description, links, limitBox, lookAt, files, categories);
	}

	// Annotation Categories and Labels
	std::unique_ptr<Node> MockGraphQLManager::CreateAnnotationCategory(const Base::Uuid &projectId,
									   const std::string &name,
									   int priority,
									   std::span<const CategoryValue> values)
	{
		return m_pImpl->CreateAnnotationCategory(projectId, name, priority, values);
	}

	std::unique_ptr<Node> MockGraphQLManager::CreateAnnotationLabel(const Base::Uuid &projectId,
									const std::string &name,
									int priority)
	{
		return m_pImpl->CreateAnnotationLabel(projectId, name, priority);
	}

	std::unique_ptr<Node> MockGraphQLManager::UpdateAnnotationCategory(const Base::Uuid &categoryId,
									   const std::string &name,
									   int priority,
									   std::span<const CategoryValue> values)
	{
		return m_pImpl->UpdateAnnotationCategory(categoryId, name, priority, values);
	}

	std::unique_ptr<Node> MockGraphQLManager::UpdateAnnotationLabel(const Base::Uuid &labelId,
									const std::string &name,
									int priority)
	{
		return m_pImpl->UpdateAnnotationLabel(labelId, name, priority);
	}

	std::unique_ptr<Node> MockGraphQLManager::DeleteAnnotationCategory(const Base::Uuid &categoryId)
	{
		return m_pImpl->DeleteAnnotationCategory(categoryId);
	}

	std::unique_ptr<Node> MockGraphQLManager::DeleteAnnotation(const Base::Uuid &annotationId)
	{
		return m_pImpl->DeleteAnnotation(annotationId);
	}

	std::unique_ptr<Node> MockGraphQLManager::GetAnnotationCategories(const Base::Uuid &projectId) const
	{
		return m_pImpl->GetAnnotationCategories(projectId);
	}

	std::unique_ptr<Node> MockGraphQLManager::CreatePlaceholderAsset(const Base::Uuid &folderId, const std::string &name)
	{
		return m_pImpl->CreateEmptyAsset(folderId, name);
	}

	std::unique_ptr<Node> MockGraphQLManager::DeleteAsset(const Base::Uuid &groupedAssetId)
	{
		return m_pImpl->DeleteAsset(groupedAssetId);
	}

	std::unique_ptr<Node> MockGraphQLManager::CreateArtifact(const Base::Uuid &groupedAssetId)
	{
		return m_pImpl->CreateArtifact(groupedAssetId);
	}

	std::unique_ptr<Node> MockGraphQLManager::PatchArtifact(const Base::Uuid &artifactId, const Base::Uuid &groupedAssetId, const std::string &name)
	{
		return m_pImpl->PatchArtifact(artifactId, groupedAssetId, name);
	}

	std::unique_ptr<Node> MockGraphQLManager::CompleteUpload(const Base::Uuid &artifactId, const Base::Uuid &groupedAssetId, const std::string &name)
	{
		return m_pImpl->CompleteUpload(artifactId, groupedAssetId, name);
	}

	bool MockGraphQLManager::GetFolder(CSL::CloudFolder &outputFolder, const Base::Uuid &folderId) const
	{
		return m_pImpl->GetFolder(outputFolder, folderId);
	}

	std::shared_ptr<HxDR::File> MockGraphQLManager::FindFile(const Base::Uuid &parentFolderId, const std::string &name) const
	{
		return m_pImpl->FindFile(parentFolderId, name);
	}

	std::unique_ptr<Node> MockGraphQLManager::CreateFolder(const CSL::CloudFolder &parentFolder, const std::string &name)
	{
		return m_pImpl->CreateFolder(parentFolder, name);
	}

	bool MockGraphQLManager::DeleteFolder(const Base::Uuid &folderId)
	{
		return m_pImpl->DeleteFolder(folderId);
	}

	Base::Uuid MockGraphQLManager::GetProjectId() const
	{
		return m_pImpl->GetProjectId();
	}

	Base::Uuid MockGraphQLManager::GetProjectRootId() const
	{
		return m_pImpl->GetProjectRootId();
	}

	Base::Uuid MockGraphQLManager::GetSceneId() const
	{
		return m_pImpl->GetSceneId();
	}

	Base::Uuid MockGraphQLManager::GetSceneRootId() const
	{
		return m_pImpl->GetSceneRootId();
	}

	DownloadDelegate::Ptr MockGraphQLManager::Download(IDownloadStrategy::Ptr downloadStrategy,
							   const Base::Uuid &folderId,
							   const Base::Uuid &groupedAssetId,
							   std::span<const Base::Uuid> subfileIds,
							   const std::filesystem::path &destination)
	{
		return m_pImpl->Download(downloadStrategy, folderId, groupedAssetId, subfileIds, destination);
	}

	UploadDelegate::Ptr MockGraphQLManager::Upload(IUploadStrategy::Ptr uploadStrategy,
						       const Base::Uuid &assetFolderId,
						       const std::vector<std::filesystem::path> &files,
						       const Base::Uuid &assetId)
	{
		return m_pImpl->Upload(uploadStrategy, assetFolderId, files, assetId);
	}

	std::unique_ptr<Node> MockGraphQLManager::CreateCustomMetadata(const Base::Uuid &parentId,
						   Model::NodeType type,
						   const std::string &content)
	{
		return m_pImpl->CreateCustomMetadata(parentId, type, content);
	}

	std::unique_ptr<Node> MockGraphQLManager::UpdateCustomMetadata(const Base::Uuid &customDocumentId,
						   int version,
						   const std::string &content)
	{
		return m_pImpl->UpdateCustomMetadata(customDocumentId, version, content);
	}

	std::unique_ptr<Node> MockGraphQLManager::DeleteCustomMetadata(const Base::Uuid &customDocumentId)
	{
		return m_pImpl->DeleteCustomMetadata(customDocumentId);
	}

	std::unique_ptr<Node> MockGraphQLManager::CreateThumbnail(const Base::Uuid &ownerId,
					      Model::NodeType ownerType,
					      std::filesystem::path &thumbnailPath)
	{
		return m_pImpl->CreateThumbnail(ownerId, ownerType, thumbnailPath);
	}

	std::unique_ptr<Node> MockGraphQLManager::UploadThumbnailToAnnotation(const Base::Uuid &annotationId,
							  std::filesystem::path &thumbnailPath)
	{
		return m_pImpl->UploadThumbnailToAnnotation(annotationId, thumbnailPath);
	}

	std::unique_ptr<Node> MockGraphQLManager::DeleteThumbnail(const Base::Uuid &thumbnailId)
	{
		return m_pImpl->DeleteThumbnail(thumbnailId);
	}

	bool MockGraphQLManager::DownloadThumbnail(const std::filesystem::path &outputPath, const std::string &thumbnailPath)
	{
		return m_pImpl->DownloadThumbnail(outputPath, thumbnailPath);
	}

	std::vector<ProjectInfo> MockGraphQLManager::GetProjects() const
	{
		return m_pImpl->GetProjects();
	}

	std::optional<ProjectInfo> MockGraphQLManager::GetProject(const Base::Uuid &projectId) const
	{
		return m_pImpl->GetProject(projectId);
	}

	UserInfo MockGraphQLManager::GetCurrentUser() const
	{
		return m_pImpl->GetCurrentUser();
	}

	Base::Uuid MockGraphQLManager::CreateCollaborativeProject(const std::string &name)
	{
		return m_pImpl->CreateCollaborativeProject(name);
	}

	std::unique_ptr<Node> MockGraphQLManager::StartTransaction(const std::string &name, std::span<const Base::Uuid> sceneNodeIds)
	{
		return m_pImpl->StartTransaction(name, sceneNodeIds);
	}

	std::unique_ptr<Node> MockGraphQLManager::CommitTransaction(const Base::Uuid &transactionId)
	{
		return m_pImpl->CommitTransaction(transactionId);
	}

	std::unique_ptr<Node> MockGraphQLManager::RollbackTransaction(const Base::Uuid &transactionId)
	{
		return m_pImpl->RollbackTransaction(transactionId);
	}

	std::unique_ptr<Node> MockGraphQLManager::CreateLock(const std::string &name, std::span<const Base::Uuid> sceneNodeIds)
	{
		return m_pImpl->CreateLock(name, sceneNodeIds);
	}

	std::unique_ptr<Node> MockGraphQLManager::ReleaseLock(const Base::Uuid &lockId)
	{
		return m_pImpl->ReleaseLock(lockId);
	}

	std::unique_ptr<Node> MockGraphQLManager::AddToSceneLock(const Base::Uuid &lockId, std::span<const Base::Uuid> sceneNodeIds) const
	{
		return m_pImpl->AddToSceneLock(lockId, sceneNodeIds);
	}

	std::unique_ptr<Node> MockGraphQLManager::ListLocks(const Base::Uuid &sceneId) const
	{
		return m_pImpl->ListLocks(sceneId);
	}
}
