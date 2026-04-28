//------------------------------------------------------------
// Name: IGraphQLManager.h
//
// Description: Header for IGraphQLManager interface
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_IGRAPHQL_MANAGER_H__
#define __HEXAGON_ORION_CLOUD_IGRAPHQL_MANAGER_H__

#include "Base/Uuid.h"
#include "Cloud/DownloadDelegate.h"
#include "Cloud/Model/Node.h"
#include "Cloud/UploadDelegate.h"
#include "Cloud/UserInfo.h"
#include "Helpers/MathTypes.h"
#include "IDownloadStrategy.h"
#include "IUploadStrategy.h"
#include "Model/ProjectSceneNode.h"
#include <memory>
#include <span>

namespace CSL
{
	class CloudFile;
	class CloudFolder;
}

namespace HxDR{
	class File;
}

namespace Hexagon::Orion::Cloud
{
	struct SceneNodeTransformation
	{
		Helpers::Math::Vector3d position;
		Helpers::Math::Vector3d rotation;
		Helpers::Math::Vector3d scale;
	};

	struct AnnotationFile
	{
		Base::Uuid uuid;
		std::string name;
	};

	struct LinkData
	{
		std::string link;
	};

	struct AnnotationCategory
	{
		Base::Uuid categoryId;
		std::string value;
	};

	struct CategoryValue
	{
		Base::Uuid id;
		std::string value;
		std::string color;
	};

	struct AnnotationLookAtData
	{
		Helpers::Math::Vector3d ref {0.0};
		double yaw = 1.0;
		double roll = 1.0;
		double pitch = 1.0;
		double distance = 1.0;
	};

	struct LimitBoxData
	{
		Helpers::Math::Vector3d min {0.0};
		Helpers::Math::Vector3d max {0.0};
		Helpers::Math::Vector3d offset {0.0};
		Helpers::Math::Vector3d rotation {0.0};
	};

	enum class ProjectSceneType
	{
		Generic,
		Alignment,
		SwarmScanning
	};

	struct SceneInfo
	{
		explicit SceneInfo(const Base::Uuid &id, const std::string &name, ProjectSceneType projectSceneType)
			: sceneId(id), sceneName(name), projectSceneType(projectSceneType) {};
		Base::Uuid sceneId;
		std::string sceneName;
		ProjectSceneType projectSceneType;
		
	};

	struct ProjectInfo
	{
		explicit ProjectInfo(const Base::Uuid &id, const std::string &name) : projectId(id), projectName(name) {};
		Base::Uuid projectId;
		std::string projectName;
		std::vector<SceneInfo> scenes;
	};

	class IGraphQLManager
	{
		using Node = Model::Node;
	public:
		using Ptr = std::unique_ptr<IGraphQLManager>;
		virtual ~IGraphQLManager() {};

		virtual std::unique_ptr<Node> GetModificationTree(const Base::Uuid &sceneId) const = 0;
		virtual std::unique_ptr<Node> GetSceneTree(const Base::Uuid &sceneId) const = 0;
		virtual std::unique_ptr<Node> GetProjectFromScene(const Base::Uuid &sceneId) const = 0;
		virtual std::unique_ptr<Node> GetSceneDetails(const Base::Uuid &sceneId) const = 0;
		virtual std::unique_ptr<Node> GetSceneNodeDetails(const Base::Uuid &nodeId) const = 0;
		virtual std::unique_ptr<Node> CreateScene(const Base::Uuid &projectId, const std::string &name) = 0;
		
		virtual std::unique_ptr<Node> CreateSceneGroupNode(const Base::Uuid &parentNodeId,
								   const std::string &name,
								   const SceneNodeTransformation &transformation,
								   bool visible) = 0;
		virtual std::unique_ptr<Node> CreateSceneLeafNode(const Base::Uuid &parentNodeId,
								  const std::string &name,
								  const Base::Uuid &groupedAssetId,
								  const SceneNodeTransformation &transformation,
								  bool visible) = 0;
		virtual std::unique_ptr<Node> UpdateSceneNode(const Base::Uuid &sceneId, const std::string &name) = 0;
		virtual std::unique_ptr<Node> UpdateSceneGroupNode(const Base::Uuid &sceneId,
								   const Base::Uuid &parentNodeId,
								   const std::string &name,
								   const SceneNodeTransformation &transformation,
								   bool visible) = 0;
		virtual std::unique_ptr<Node> UpdateSceneLeafNode(const Base::Uuid &sceneId,
								  const Base::Uuid &parentNodeId,
								  const std::string &name,
								  const Base::Uuid &groupedAssetId,
								  const SceneNodeTransformation &transformation,
								  bool visible,
								  std::span<const Base::Uuid> visibleArtifactIds = {}) = 0;
		virtual std::unique_ptr<Node> DeleteScene(const Base::Uuid &sceneId) = 0;
		virtual std::unique_ptr<Node> DeleteSceneNode(const Base::Uuid &nodeId) = 0;
		virtual std::unique_ptr<Node> CreateLabelAnnotation(const Base::Uuid &parentId, const std::string &title,
								    const std::string &description,
								    std::span<const LinkData> links,
								    const Helpers::Math::Vector3d &position,
								    const AnnotationLookAtData &data,
								    std::span<const AnnotationFile> files,
								    std::span<const AnnotationCategory> categories) = 0;
		virtual std::unique_ptr<Node> CreateMeasurementAnnotation(const Base::Uuid &parentId, const std::string &title,
									  const std::string &description,
									  std::span<const LinkData> links,
									  const Helpers::Math::Vector3d &points,
									  const AnnotationLookAtData &data,
									  std::span<const AnnotationFile> files,
									  std::span<const AnnotationCategory> categories) = 0;
		virtual std::unique_ptr<Node> UpdateLabelAnnotation(const Base::Uuid &annotationId, const std::string &title,
								    const std::string &description,
								    std::span<const LinkData> links,
								    const Helpers::Math::Vector3d &position,
								    const AnnotationLookAtData &data,
								    std::span<const AnnotationFile> files,
								    std::span<const AnnotationCategory> categories) = 0;
		virtual std::unique_ptr<Node> UpdateMeasurementAnnotation(const Base::Uuid &annotationId, const std::string &title,
									  const std::string &description,
									  std::span<const LinkData> links,
									  const Helpers::Math::Vector3d &points,
									  const AnnotationLookAtData &data,
									  std::span<const AnnotationFile> files,
									  std::span<const AnnotationCategory> categories) = 0;
		virtual std::unique_ptr<Node> CreateLimitBoxAnnotation(const Base::Uuid &parentId, const std::string &title,
								       const std::string &description,
								       std::span<const LinkData> links,
								       const LimitBoxData &limitBox,
								       const AnnotationLookAtData &lookAt,
								       std::span<const AnnotationFile> files,
								       std::span<const AnnotationCategory> categories) = 0;
		virtual std::unique_ptr<Node> UpdateLimitBoxAnnotation(const Base::Uuid &annotationId, const std::string &title,
								       const std::string &description,
								       std::span<const LinkData> links,
								       const LimitBoxData &limitBox,
								       const AnnotationLookAtData &lookAt,
								       std::span<const AnnotationFile> files,
								       std::span<const AnnotationCategory> categories) = 0;

		// Annotation Categories and Labels
		virtual std::unique_ptr<Node> CreateAnnotationCategory(const Base::Uuid &projectId,
								       const std::string &name,
								       int priority,
								       std::span<const CategoryValue> values) = 0;
		virtual std::unique_ptr<Node> CreateAnnotationLabel(const Base::Uuid &projectId,
								    const std::string &name,
								    int priority) = 0;
		virtual std::unique_ptr<Node> UpdateAnnotationCategory(const Base::Uuid &categoryId,
								       const std::string &name,
								       int priority,
								       std::span<const CategoryValue> values) = 0;
		virtual std::unique_ptr<Node> UpdateAnnotationLabel(const Base::Uuid &labelId,
								    const std::string &name,
								    int priority) = 0;
		virtual std::unique_ptr<Node> DeleteAnnotationCategory(const Base::Uuid &categoryId) = 0;
		virtual std::unique_ptr<Node> DeleteAnnotation(const Base::Uuid &annotationId) = 0;
		virtual std::unique_ptr<Node> GetAnnotationCategories(const Base::Uuid &projectId) const = 0;

		virtual std::unique_ptr<Node> CreatePlaceholderAsset(const Base::Uuid &folderId, const std::string &name = "empty") = 0;
		virtual std::unique_ptr<Node> DeleteAsset(const Base::Uuid &groupedAssetId) = 0;
		virtual std::unique_ptr<Node> CreateArtifact(const Base::Uuid &groupedAssetId) = 0;
		virtual bool GetFolder(CSL::CloudFolder &outputFolder, const Base::Uuid &folderId) const = 0;
		virtual std::shared_ptr<HxDR::File> FindFile(const Base::Uuid &parentFolderId, const std::string &name) const = 0;
		virtual std::unique_ptr<Node> CreateFolder(const CSL::CloudFolder &parentFolder, const std::string &name) = 0;
		virtual bool DeleteFolder(const Base::Uuid &folderId) = 0;
		virtual std::unique_ptr<Node> PatchArtifact(const Base::Uuid &artifactId, const Base::Uuid &groupedAssetId, const std::string &name) = 0;
		virtual std::unique_ptr<Node> CompleteUpload(const Base::Uuid &artifactId, const Base::Uuid &groupedAssetId, const std::string &name) = 0;
		virtual DownloadDelegate::Ptr Download(IDownloadStrategy::Ptr downloadStrategy,
						       const Base::Uuid &folderId,
						       const Base::Uuid &groupedAssetId,
						       std::span<const Base::Uuid> subfileIds,
						       const std::filesystem::path &destinationDirectory) = 0;
		virtual UploadDelegate::Ptr Upload(IUploadStrategy::Ptr uploadStrategy,
						   const Base::Uuid &assetFolderId,
						   const std::vector<std::filesystem::path> &files,
						   const Base::Uuid &assetId = Base::Uuid::Null()) = 0;
		virtual std::unique_ptr<Node> CreateCustomMetadata(const Base::Uuid &parentId,
								   Model::NodeType type,
								   const std::string &content) = 0;
		virtual std::unique_ptr<Node> UpdateCustomMetadata(const Base::Uuid &customDocumentId,
								   int version,
								   const std::string &content) = 0;
		virtual std::unique_ptr<Node> DeleteCustomMetadata(const Base::Uuid &customDocumentId) = 0;
		virtual std::unique_ptr<Node> CreateThumbnail(const Base::Uuid &ownerId,
							      Model::NodeType ownerType,
							      std::filesystem::path &thumbnailPath) = 0;
		virtual std::unique_ptr<Node> UploadThumbnailToAnnotation(const Base::Uuid &annotationId,
									  std::filesystem::path &thumbnailPath) = 0;
		virtual std::unique_ptr<Node> DeleteThumbnail(const Base::Uuid &thumbnailId) = 0;
		virtual bool DownloadThumbnail(const std::filesystem::path &outputPath, const std::string &thumbnailPath) = 0;
		virtual std::unique_ptr<Node> StartTransaction(const std::string &name, std::span<const Base::Uuid> sceneNodeIds) = 0;
		virtual std::unique_ptr<Node> CommitTransaction(const Base::Uuid &transactionId) = 0;
		virtual std::unique_ptr<Node> RollbackTransaction(const Base::Uuid &transactionId) = 0;
		virtual std::unique_ptr<Node> CreateLock(const std::string &name, std::span<const Base::Uuid> sceneNodeIds) = 0;
		virtual std::unique_ptr<Node> ReleaseLock(const Base::Uuid &lockId) = 0;
		virtual std::unique_ptr<Node> AddToSceneLock(const Base::Uuid &lockId, std::span<const Base::Uuid> sceneNodeIds) const = 0;
		virtual std::unique_ptr<Node> ListLocks(const Base::Uuid &sceneId) const = 0;

		virtual std::optional<ProjectInfo> GetProject(const Base::Uuid &projectId) const = 0;
		virtual std::vector<ProjectInfo> GetProjects() const = 0;

		virtual UserInfo GetCurrentUser() const = 0;

		// FIXME: Do not expose this
		virtual Base::Uuid CreateCollaborativeProject(const std::string &name) = 0;
	};
}

#endif // __HEXAGON_ORION_CLOUD_IGRAPHQL_MANAGER_H__
