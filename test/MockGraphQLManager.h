//------------------------------------------------------------
// Name: MockGraphQLManager.h
//
// Description: Header for MockGraphQLManager class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_TEST_MOCK_GRAPHQL_MANAGER_H__
#define __HEXAGON_ORION_TEST_MOCK_GRAPHQL_MANAGER_H__

#include <Base/Uuid.h>
#include <Cloud/IGraphQLManager.h>
#include "Cloud/Model/Node.h"
#include "Helpers/MathTypes.h"

#include <memory>

namespace Hexagon::Orion::Cloud
{
	class MockGraphQLManager : public IGraphQLManager
	{
		using Node = Model::Node;
	public:
		using Ptr = std::unique_ptr<MockGraphQLManager>;
		~MockGraphQLManager() override;

		static Ptr Create();

		std::unique_ptr<Node> GetModificationTree(const Base::Uuid &sceneId) const override;
		std::unique_ptr<Node> GetSceneTree(const Base::Uuid &sceneId) const override;
		std::unique_ptr<Node> GetSceneDetails(const Base::Uuid &sceneId) const override;
		std::unique_ptr<Node> GetSceneNodeDetails(const Base::Uuid &nodeId) const override;
		std::unique_ptr<Node> GetProjectFromScene(const Base::Uuid &sceneId) const override;
		std::unique_ptr<Node> CreateScene(const Base::Uuid &projectId, const std::string &name) override;
		
		std::unique_ptr<Node> CreateSceneGroupNode(const Base::Uuid &parentNodeId,
							   const std::string &name,
							   const SceneNodeTransformation &transformation,
							   bool visible) override;
		std::unique_ptr<Node> CreateSceneLeafNode(const Base::Uuid &parentNodeId,
							  const std::string &name,
							  const Base::Uuid &groupedAssetId,
							  const SceneNodeTransformation &transformation,
							  bool visible) override;
		std::unique_ptr<Node> UpdateSceneNode(const Base::Uuid &sceneId, const std::string &name)  override;
		std::unique_ptr<Node> UpdateSceneGroupNode(const Base::Uuid &sceneId,
							   const Base::Uuid &parentNodeId,
							   const std::string &name,
							   const SceneNodeTransformation &transformation,
							   bool visible) override;
		std::unique_ptr<Node> UpdateSceneLeafNode(const Base::Uuid &sceneId,
							  const Base::Uuid &parentNodeId,
							  const std::string &name,
							  const Base::Uuid &groupedAssetId,
							  const SceneNodeTransformation &transformation,
							  bool visible,
							  std::span<const Base::Uuid> visibleArtifactIds = {}) override;
		std::unique_ptr<Node> DeleteScene(const Base::Uuid &sceneId) override;
		std::unique_ptr<Node> DeleteSceneNode(const Base::Uuid &nodeId) override;
		std::unique_ptr<Node> CreateLabelAnnotation(const Base::Uuid &parentId, const std::string &title,
							    const std::string &description,
							    std::span<const LinkData> links,
							    const Helpers::Math::Vector3d &position,
							    const AnnotationLookAtData &data,
							    std::span<const AnnotationFile> files,
							    std::span<const AnnotationCategory> categories) override;
		std::unique_ptr<Node> CreateMeasurementAnnotation(const Base::Uuid &parentId, const std::string &title,
								  const std::string &description,
								  std::span<const LinkData> links,
								  const Helpers::Math::Vector3d &points,
								  const AnnotationLookAtData &data,
								  std::span<const AnnotationFile> files,
								  std::span<const AnnotationCategory> categories) override;
		std::unique_ptr<Node> UpdateLabelAnnotation(const Base::Uuid &annotationId, const std::string &title,
							    const std::string &description,
							    std::span<const LinkData> links,
							    const Helpers::Math::Vector3d &position,
							    const AnnotationLookAtData &data,
							    std::span<const AnnotationFile> files,
							    std::span<const AnnotationCategory> categories) override;
		std::unique_ptr<Node> UpdateMeasurementAnnotation(const Base::Uuid &annotationId, const std::string &title,
								  const std::string &description,
								  std::span<const LinkData> links,
								  const Helpers::Math::Vector3d &points,
								  const AnnotationLookAtData &data,
								  std::span<const AnnotationFile> files,
								  std::span<const AnnotationCategory> categories) override;
		std::unique_ptr<Node> CreateLimitBoxAnnotation(const Base::Uuid &parentId, const std::string &title,
							       const std::string &description,
							       std::span<const LinkData> links,
							       const LimitBoxData &limitBox,
							       const AnnotationLookAtData &lookAt,
							       std::span<const AnnotationFile> files,
							       std::span<const AnnotationCategory> categories) override;
		std::unique_ptr<Node> UpdateLimitBoxAnnotation(const Base::Uuid &annotationId, const std::string &title,
							       const std::string &description,
							       std::span<const LinkData> links,
							       const LimitBoxData &limitBox,
							       const AnnotationLookAtData &lookAt,
							       std::span<const AnnotationFile> files,
							       std::span<const AnnotationCategory> categories) override;

		// Annotation Categories and Labels
		std::unique_ptr<Node> CreateAnnotationCategory(const Base::Uuid &projectId,
							       const std::string &name,
							       int priority,
							       std::span<const CategoryValue> values) override;
		std::unique_ptr<Node> CreateAnnotationLabel(const Base::Uuid &projectId,
							    const std::string &name,
							    int priority) override;
		std::unique_ptr<Node> UpdateAnnotationCategory(const Base::Uuid &categoryId,
							       const std::string &name,
							       int priority,
							       std::span<const CategoryValue> values) override;
		std::unique_ptr<Node> UpdateAnnotationLabel(const Base::Uuid &labelId,
							    const std::string &name,
							    int priority) override;
		std::unique_ptr<Node> DeleteAnnotationCategory(const Base::Uuid &categoryId) override;
		std::unique_ptr<Node> DeleteAnnotation(const Base::Uuid &annotationId) override;
		std::unique_ptr<Node> GetAnnotationCategories(const Base::Uuid &projectId) const override;

		std::unique_ptr<Node> CreatePlaceholderAsset(const Base::Uuid &folderId, const std::string &name = "empty") override;
		std::unique_ptr<Node> DeleteAsset(const Base::Uuid &groupedAssetId) override;
		std::unique_ptr<Node> CreateArtifact(const Base::Uuid &groupedAssetId) override;
		bool GetFolder(CSL::CloudFolder &outputFolder, const Base::Uuid &folderId) const override;
		std::shared_ptr<HxDR::File> FindFile(const Base::Uuid &parentFolderId, const std::string &name) const override;
		std::unique_ptr<Node> CreateFolder(const CSL::CloudFolder &parentFolder, const std::string &name) override;
		bool DeleteFolder(const Base::Uuid &folderId) override;
		std::unique_ptr<Node> PatchArtifact(const Base::Uuid &artifactId, const Base::Uuid &groupedAssetId, const std::string &name) override;
		std::unique_ptr<Node> CompleteUpload(const Base::Uuid &artifactId, const Base::Uuid &groupedAssetId, const std::string &name) override;
		DownloadDelegate::Ptr Download(IDownloadStrategy::Ptr downloadStrategy,
					       const Base::Uuid &folderId,
					       const Base::Uuid &groupedAssetId,
					       std::span<const Base::Uuid> subfileIds,
					       const std::filesystem::path &destinationDirectory) override;
		UploadDelegate::Ptr Upload(IUploadStrategy::Ptr uploadStrategy,
					   const Base::Uuid &assetFolderId,
					   const std::vector<std::filesystem::path> &files,
					   const Base::Uuid &assetId = Base::Uuid::Null()) override;
		std::unique_ptr<Node> CreateCustomMetadata(const Base::Uuid &parentId,
							   Model::NodeType type,
							   const std::string &content) override;
		std::unique_ptr<Node> UpdateCustomMetadata(const Base::Uuid &customDocumentId,
							   int version,
							   const std::string &content) override;
		std::unique_ptr<Node> DeleteCustomMetadata(const Base::Uuid &customDocumentId) override;
		std::unique_ptr<Node> CreateThumbnail(const Base::Uuid &ownerId,
						      Model::NodeType ownerType,
						      std::filesystem::path &thumbnailPath) override;
		std::unique_ptr<Node> UploadThumbnailToAnnotation(const Base::Uuid &annotationId,
								  std::filesystem::path &thumbnailPath) override;
		std::unique_ptr<Node> DeleteThumbnail(const Base::Uuid &thumbnailId) override;
		bool DownloadThumbnail(const std::filesystem::path &outputPath, const std::string &thumbnailPath) override;
		std::vector<ProjectInfo> GetProjects() const override;
		std::optional<ProjectInfo> GetProject(const Base::Uuid &projectId) const override;
		Base::Uuid CreateCollaborativeProject(const std::string &name) override;

		std::unique_ptr<Node> StartTransaction(const std::string &name, std::span<const Base::Uuid> sceneNodeIds) override;
		std::unique_ptr<Node> CommitTransaction(const Base::Uuid &transactionId) override;
		std::unique_ptr<Node> RollbackTransaction(const Base::Uuid &transactionId) override;
		std::unique_ptr<Node> CreateLock(const std::string &name, std::span<const Base::Uuid> sceneNodeIds) override;
		std::unique_ptr<Node> ReleaseLock(const Base::Uuid &lockId) override;
		std::unique_ptr<Node> AddToSceneLock(const Base::Uuid &lockId, std::span<const Base::Uuid> sceneNodeIds) const override;
		std::unique_ptr<Node> ListLocks(const Base::Uuid &sceneId) const override;

		UserInfo GetCurrentUser() const override;

		Base::Uuid GetProjectId() const;
		Base::Uuid GetProjectRootId() const;
		Base::Uuid GetSceneId() const;
		Base::Uuid GetSceneRootId() const;

	private:
		MockGraphQLManager();
		MockGraphQLManager(const MockGraphQLManager&) = delete;
		MockGraphQLManager &operator=(const MockGraphQLManager&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_TEST_MOCK_GRAPHQL_MANAGER_H__
