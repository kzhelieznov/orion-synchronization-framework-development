//------------------------------------------------------------
// Name: GraphQLManager.cpp
//
// Description: GraphQLManager class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#include "Base/Logger.h"
#include "Cloud/GraphQLManager.h"
#include "Cloud/GraphQL/AnnotationMutations.h"
#include "Cloud/GraphQL/AnnotationQueries.h"
#include "Cloud/GraphQL/ArtifactMutations.h"
#include "Cloud/GraphQL/AssetMutations.h"
#include "Cloud/GraphQL/ChangeDetectionQueries.h"
#include "Cloud/GraphQL/CustomMetadataMutations.h"
#include "Cloud/GraphQL/PerformanceLogger.h"
#include "Cloud/GraphQL/SceneLockingMutations.h"
#include "Cloud/GraphQL/SceneLockingQueries.h"
#include "Cloud/GraphQL/SceneMutations.h"
#include "Cloud/GraphQL/SceneQueries.h"
#include "Cloud/GraphQL/ThumbnailsMutations.h"
#include "Cloud/Model/ThumbnailNode.h"
#include "Cloud/Parsers/AnnotationCategoriesQueryParser.h"
#include "Cloud/Parsers/CreateAnnotationCategoryParser.h"
#include "Cloud/Parsers/CreateAnnotationLabelParser.h"
#include "Cloud/Parsers/CreateCustomMetadataParser.h"
#include "Cloud/Parsers/CreateLabelAnnotationParser.h"
#include "Cloud/Parsers/CreateLimitingBoxAnnotationParser.h"
#include "Cloud/Parsers/CreateLockParser.h"
#include "Cloud/Parsers/CreateMeasurementAnnotationParser.h"
#include "Cloud/Parsers/CreateMutationParser.h"
#include "Cloud/Parsers/CreateThumbnailParser.h"
#include "Cloud/Parsers/DeleteMutationParser.h"
#include "Cloud/Parsers/DeleteWithIdAsResultParser.h"
#include "Cloud/Parsers/GetProjectFromSceneQueryParser.h"
#include "Cloud/Parsers/GetProjectScenesParser.h"
#include "Cloud/Parsers/GenericParser.h"
#include "Cloud/Parsers/ModificationQueryParser.h"
#include "Cloud/Parsers/ReleaseLockParser.h"
#include "Cloud/Parsers/SceneDetailsQueryParser.h"
#include "Cloud/Parsers/SceneLocksParser.h"
#include "Cloud/Parsers/SceneNodeDetailsQueryParser.h"
#include "Cloud/Parsers/UpdateMutationParser.h"
#include "Cloud/Parsers/UpdateCustomMetadataParser.h"
#include "Cloud/Parsers/UploadThumbnailToAnnotationParser.h"
#include "Cloud/SessionManager.h"
#include "Configuration/ConfigurationManager.h"
#include "Helpers/MathTypes.h"
#include "SynchronizationFramework.h"

#include <bridgesdk/core/CloudSessionManager.h>
#include <bridgesdk/core/filesystem.hpp>
#include <bridgesdk/hxdr/IHxDRSession.h>
#include <algorithm>
#include <sstream>
#include <type_traits>
#include <utility>
#include <vector>

namespace Hexagon::Orion::Cloud
{
	namespace
	{
		using NameValuePairList = std::vector<std::pair<std::string, std::string>>;
		using Node = Model::Node;
		using Vector3d = Helpers::Math::Vector3d;

		inline ProjectSceneType FromModel(Model::ProjectSceneType sceneType)
		{
			switch(sceneType)
			{
				case Model::ProjectSceneType::Generic:
					return ProjectSceneType::Generic;
				case Model::ProjectSceneType::Alignment:
					return ProjectSceneType::Alignment;
				case Model::ProjectSceneType::SwarmScanning:
					return ProjectSceneType::SwarmScanning;
			}

			return ProjectSceneType::Generic;
		}

		inline std::string ToHxDRSceneType(ProjectSceneType sceneType)
		{
			switch(sceneType)
			{
				case ProjectSceneType::Generic:
					return "GENERIC";
				case ProjectSceneType::Alignment:
					return "ALIGNMENT";
				case ProjectSceneType::SwarmScanning:
					return "SWARM_SCANNING";
			}

			return "GENERIC";
		}

		inline std::string ToJson(const NameValuePairList &nvPair)
		{
			std::stringstream ss;
			ss << "{";
			for (const auto &[name, value] : nvPair)
			{
				ss << "\"" << name << "\":" << value << ",";
			}
			ss.seekp(-1, std::ios_base::end);
			ss << "}";
			return ss.str();
		}

		inline std::string ToJson(const std::string &str)
		{
			return "\"" + str + "\"";
		}

		inline std::string ToJson(const Base::Uuid &objectId)
		{
			return "\"" + objectId.ToString() + "\"";
		}

		inline std::stringstream &ToJson(std::stringstream &ss, const Vector3d &vector)
		{
			ss << R"({"x":)" << vector.x << R"(,"y":)" << vector.y << R"(,"z":)" << vector.z << "}";
			return ss;
		}

		inline std::string ToJson(const Vector3d &vector)
		{
			std::stringstream ss;
			ToJson(ss, vector);
			return ss.str();
		}

		inline std::string ToJson(const AnnotationFile &file)
		{
			std::stringstream ss;
			ss << R"({"fileName":")" << file.name << R"(", "id":")" << (file.uuid.IsNull() ? "" : file.uuid.ToString()) << R"("})";
			return ss.str();
		}

		inline std::string ToJson(const AnnotationCategory &category)
		{
			std::stringstream ss;
			ss << R"({"categoryId":")" << category.categoryId.ToString() << R"(", "value":")" << category.value << R"("})";
			return ss.str();
		}

		inline std::string ToJson(const CategoryValue &value)
		{
			std::stringstream ss;
			ss << R"({"id":")" << (value.id.IsNull() ? "" : value.id.ToString()) << R"(", "value":")" << value.value << R"(", "color":")" << value.color << R"("})";
			return ss.str();
		}

		inline std::string ToJson(const AnnotationLookAtData &data)
		{
			std::stringstream ss;
			ss << R"({"ref":)";
				ToJson(ss, data.ref) << R"(,"yaw":)" << data.yaw << R"(,"roll":)" << data.roll <<
				R"(,"pitch":)" << data.pitch << R"(,"distance":)" << data.distance << "}";
			return ss.str();
		}

		inline std::string ToJson(const LinkData &linkData)
		{
			std::stringstream ss;
			ss << R"({"link":")" << linkData.link << R"("})";
			return ss.str();
		}

		inline std::string ToJson(const SceneNodeTransformation &transformation)
		{
			std::stringstream ss;
			ss << R"({"position":)";
			ToJson(ss, transformation.position) << R"(,"rotation":)";
			ToJson(ss, transformation.rotation) << R"(,"scale":)";
			ToJson(ss, transformation.scale) << "}";
			return ss.str();
		}

		inline std::string BuildVariables(const NameValuePairList &nvPair)
		{
			return ToJson({{"variables", ToJson(nvPair)}});
		}

		inline std::string ToJson(bool value)
		{
			return value ? "true" : "false";
		}

		template<class T>
		inline std::string ToJson(std::span<const T> span)
		{
			std::stringstream ss;

			ss << '[';

			for (int i = 0; i < span.size(); ++i) {
				ss << ToJson(span[i]);

				if (i != span.size() - 1) {
					ss << ',';
				}
			}

			ss << ']';

			return ss.str();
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
				case Model::NodeType::LabelAnnotation:
				case Model::NodeType::MeasurementAnnotation:
				case Model::NodeType::LimitingBoxAnnotation:
					return "ANNOTATION";
				case Model::NodeType::Project:
					return "PROJECT";
				case Model::NodeType::Asset:
					return "GROUPED_ASSET";
				default:
					return "UNKNOWN";
			}
		}

#ifdef ENABLE_PERFORMANCE_LOGGER
#		define PERFORMANCE_LOGGER(origin, query, variables, response) \
			GraphQL::PerformanceLogger logger(origin, query, variables, response);
#else
#		define PERFORMANCE_LOGGER(origin, query, variables, response) { void(); }
#endif

		template<typename PARSER,
			 typename = std::enable_if_t<std::is_base_of<Parser::IResponseParser, PARSER>::value>>
		inline std::unique_ptr<Node> ExecuteQuery(const std::string &query, const std::string &variables, const std::string &origin)
		{
			std::string response, message;
			auto &sm = SynchronizationFramework::GetInstance().GetSessionManager();

			if (auto hxdrSession = std::dynamic_pointer_cast<CSL::IHxDRSession>(sm.GetSession()))
			{
				bool success = false;
				{
					PERFORMANCE_LOGGER(origin, query, variables, response);

					success = (hxdrSession->CustomGraphQLExecution(query, variables, CSL::HttpMethod::HTTP_POST, response, message) == CSL::RetrieveStatus::RetrieveStatus_Successful);
				}

				if (success)
				{
					auto parser = PARSER::Create();
					return parser->Parse(response);
				}
				else
				{
					Base::Logger::Log(Base::LogLevel::Warning, "[GraphQLManager][{}] Failed to execute query: {}, message: {}", origin, query, message);
				}
			}
			else
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[GraphQLManager][{}] Session is not IHxDRSession", origin);
			}

			return nullptr;
		}

#		define EXECUTE_QUERY(PARSER, QUERY, VARIABLES) \
			ExecuteQuery<PARSER>(QUERY, VARIABLES, __func__)

	}
	struct GraphQLManager::Impl
	{
		Impl()
		{

		}

		std::unique_ptr<Node> GetModificationTree(const Base::Uuid &sceneId) const
		{
			const std::string variables = BuildVariables({{"sceneId", ToJson(sceneId)}});
			return EXECUTE_QUERY(Parser::ModificationQueryParser,
					     GraphQL::Query::kModificationQuery,
					     variables);

		}

		std::unique_ptr<Node> GetSceneTree(const Base::Uuid &sceneId)
		{
			const std::string variables = BuildVariables({{"sceneId", ToJson(sceneId)}});
			auto &framework = SynchronizationFramework::GetInstance();
			auto &sm = framework.GetSessionManager();
			if (auto session = sm.GetSession())
			{
				if (std::string response, message;
				    std::dynamic_pointer_cast<CSL::IHxDRSession>(session)->CustomGraphQLExecution(GraphQL::Query::kGetAllScenes, variables,
								    CSL::HttpMethod::HTTP_POST, response, message)
				    == CSL::RetrieveStatus::RetrieveStatus_Successful)
				{
					std::cout << response << std::endl;
				}
			}
			return nullptr;
		}

		std::unique_ptr<Node> GetSceneDetails(const Base::Uuid &sceneId) const
		{
			const std::string variables = BuildVariables({{"sceneId", ToJson(sceneId)}});
			return EXECUTE_QUERY(Parser::SceneDetailsQueryParser,
					     GraphQL::Query::kGetSceneDetailsQuery,
					     variables);
		}

		std::unique_ptr<Node> GetSceneNodeDetails(const Base::Uuid &nodeId) const
		{
			const std::string variables = BuildVariables({{"nodeId", ToJson(nodeId)}});
			return EXECUTE_QUERY(Parser::SceneNodeDetailsQueryParser,
					     GraphQL::Query::kGetSceneNodeDetailsQuery,
					     variables);
		}

		std::unique_ptr<Node> GetProjectFromScene(const Base::Uuid &sceneId) const
		{
			const std::string variables = BuildVariables({{"sceneId", ToJson(sceneId)}});
			return EXECUTE_QUERY(Parser::GetProjectFromSceneQueryParser,
					     GraphQL::Query::kGetProjectFromSceneQuery,
					     variables);
		}

		std::unique_ptr<Node> CreateScene(const Base::Uuid &projectId,
						 const std::string &name)
		{
			const std::string variables = BuildVariables({
				{"projectId", ToJson(projectId)},
				{"name", ToJson(name)}
			});
			return EXECUTE_QUERY(Parser::CreateMutationParser,
					     GraphQL::Mutation::kCreateSceneDataMutation,
					     variables);
		}

		std::unique_ptr<Node> CreateSceneGroupNode(const Base::Uuid &parentNodeId,
							   const std::string &name,
							   const SceneNodeTransformation& transformation,
							   bool visible)
		{
			const std::string variables = BuildVariables({
				{"parentNodeId", ToJson(parentNodeId)},
				{"name", ToJson(name)},
				{"transformation", ToJson(transformation)},
				{"visible", ToJson(visible)}
			});
			return EXECUTE_QUERY(Parser::CreateMutationParser,
					     GraphQL::Mutation::kCreateSceneGroupNodeMutation,
					     variables);
		}

		std::unique_ptr<Node> CreateSceneLeafNode(const Base::Uuid &parentNodeId,
							  const std::string &name,
							  const Base::Uuid &groupedAssetId,
							  const SceneNodeTransformation& transformation,
							  bool visible)
		{
			const std::string variables = BuildVariables({
				{"parentNodeId", ToJson(parentNodeId)},
				{"name", ToJson(name)},
				{"groupedAssetId", ToJson(groupedAssetId)},
				{"transformation", ToJson(transformation)},
				{"visible", ToJson(visible)}
			});
			return EXECUTE_QUERY(Parser::CreateMutationParser,
					     GraphQL::Mutation::kCreateSceneLeafNodeMutation,
					     variables);
		}

		std::unique_ptr<Node> UpdateSceneNode(const Base::Uuid &sceneId, const std::string &name)
		{
			const std::string variables = BuildVariables({
				{"sceneId", ToJson(sceneId)},
				{"name", ToJson(name)}
			});
			return EXECUTE_QUERY(Parser::UpdateMutationParser,
					     GraphQL::Mutation::kUpdateSceneMutation,
					     variables);
		}

		std::unique_ptr<Node> UpdateSceneGroupNode(const Base::Uuid &sceneId,
							   const Base::Uuid &parentNodeId,
							   const std::string &name,
							   const SceneNodeTransformation& transformation,
							   bool visible)
		{
			const std::string variables = BuildVariables({
				{"sceneId", ToJson(sceneId)},
				{"parentNodeId", ToJson(parentNodeId)},
				{"name", ToJson(name)},
				{"transformation", ToJson(transformation)},
				{"visible", ToJson(visible)}
			});
			return EXECUTE_QUERY(Parser::UpdateMutationParser,
					     GraphQL::Mutation::kUpdateSceneGroupNodeMutation,
					     variables);
		}

		std::unique_ptr<Node> UpdateSceneLeafNode(const Base::Uuid &sceneId,
							  const Base::Uuid &parentNodeId,
							  const std::string &name,
							  const Base::Uuid &groupedAssetId,
							  const SceneNodeTransformation& transformation,
							  bool visible,
							  std::span<const Base::Uuid> visibleArtifactIds)
		{
			const std::string variables = BuildVariables({
				{"sceneId", ToJson(sceneId)},
				{"parentNodeId", ToJson(parentNodeId)},
				{"name", ToJson(name)},
				{"groupedAssetId", ToJson(groupedAssetId)},
				{"transformation", ToJson(transformation)},
				{"visible", ToJson(visible)},
				{"visibleArtifactIds", ToJson(visibleArtifactIds)}
			});
			return EXECUTE_QUERY(Parser::UpdateMutationParser,
					     GraphQL::Mutation::kUpdateSceneLeafNodeMutation,
					     variables);
		}

		std::unique_ptr<Node> DeleteScene(const Base::Uuid &sceneId)
		{
			const std::string variables = BuildVariables({
				{"sceneId", ToJson(sceneId)}
			});
			return EXECUTE_QUERY(Parser::DeleteMutationParser,
					     GraphQL::Mutation::kDeleteSceneMutation,
					     variables);
		}

		std::unique_ptr<Node> DeleteSceneNode(const Base::Uuid &nodeId)
		{
			const std::string variables = BuildVariables({
				{"sceneNodeId", ToJson(nodeId)}
			});
			return EXECUTE_QUERY(Parser::DeleteMutationParser,
					     GraphQL::Mutation::kDeleteSceneNodeMutation,
					     variables);
		}

		std::unique_ptr<Node> CreateLabelAnnotation(const Base::Uuid &parentId, const std::string &title,
							    const std::string &description,
							    std::span<const LinkData> links,
							    const Helpers::Math::Vector3d &position,
							    const AnnotationLookAtData &data,
							    std::span<const AnnotationFile> files,
							    std::span<const AnnotationCategory> categories)
		{
			const std::string variables = BuildVariables({
				{"parentId", ToJson(parentId)},
				{"title", ToJson(title)},
				{"description", ToJson(description)},
				{"links", ToJson(links)},
				{"position", ToJson(position)},
				{"lookAt", ToJson(data)},
				{"files", ToJson(files)},
				{"categories", ToJson(categories)}
			});
			return EXECUTE_QUERY(Parser::CreateLabelAnnotationParser,
					     GraphQL::Mutation::kCreateLabelAnnotationMutation,
					     variables);
		}

		std::unique_ptr<Node> CreateMeasurementAnnotation(const Base::Uuid &parentId, const std::string &title,
								  const std::string &description,
								  std::span<const LinkData> links,
								  const Helpers::Math::Vector3d &points,
								  const AnnotationLookAtData &data,
								  std::span<const AnnotationFile> files,
								  std::span<const AnnotationCategory> categories)
		{
			const std::string variables = BuildVariables({
				{"parentId", ToJson(parentId)},
				{"title", ToJson(title)},
				{"description", ToJson(description)},
				{"links", ToJson(links)},
				{"points", ToJson(points)},
				{"lookAt", ToJson(data)},
				{"files", ToJson(files)},
				{"categories", ToJson(categories)}
			});
			return EXECUTE_QUERY(Parser::CreateMeasurementAnnotationParser,
					     GraphQL::Mutation::kCreateMeasurementAnnotation,
					     variables);
		}

		std::unique_ptr<Node> UpdateLabelAnnotation(const Base::Uuid &annotationId, const std::string &title,
							    const std::string &description,
							    std::span<const LinkData> links,
							    const Helpers::Math::Vector3d &position,
							    const AnnotationLookAtData &data,
							    std::span<const AnnotationFile> files,
							    std::span<const AnnotationCategory> categories)
		{
			const std::string variables = BuildVariables({
				{"annotationId", ToJson(annotationId)},
				{"title", ToJson(title)},
				{"description", ToJson(description)},
				{"links", ToJson(links)},
				{"position", ToJson(position)},
				{"lookAt", ToJson(data)},
				{"files", ToJson(files)},
				{"categories", ToJson(categories)}
			});
			return EXECUTE_QUERY(Parser::CreateLabelAnnotationParser,
					     GraphQL::Mutation::kUpdateLabelAnnotation,
					     variables);
		}

		std::unique_ptr<Node> UpdateMeasurementAnnotation(const Base::Uuid &annotationId, const std::string &title,
								  const std::string &description,
								  std::span<const LinkData> links,
								  const Helpers::Math::Vector3d &points,
								  const AnnotationLookAtData &data,
								  std::span<const AnnotationFile> files,
								  std::span<const AnnotationCategory> categories)
		{
			const std::string variables = BuildVariables({
				{"annotationId", ToJson(annotationId)},
				{"title", ToJson(title)},
				{"description", ToJson(description)},
				{"links", ToJson(links)},
				{"points", ToJson(points)},
				{"lookAt", ToJson(data)},
				{"files", ToJson(files)},
				{"categories", ToJson(categories)}
			});
			return EXECUTE_QUERY(Parser::CreateMeasurementAnnotationParser,
					     GraphQL::Mutation::kUpdateMeasurementAnnotation,
					     variables);
		}

		std::unique_ptr<Node> CreateLimitBoxAnnotation(const Base::Uuid &parentId, const std::string &title,
							       const std::string &description,
							       std::span<const LinkData> links,
							       const LimitBoxData &limitBox,
							       const AnnotationLookAtData &lookAt,
							       std::span<const AnnotationFile> files,
							       std::span<const AnnotationCategory> categories)
		{
			const std::string variables = BuildVariables({
				{"parentId", ToJson(parentId)},
				{"title", ToJson(title)},
				{"description", ToJson(description)},
				{"links", ToJson(links)},
				{"minX", std::to_string(limitBox.min.x)},
				{"minY", std::to_string(limitBox.min.y)},
				{"minZ", std::to_string(limitBox.min.z)},
				{"maxX", std::to_string(limitBox.max.x)},
				{"maxY", std::to_string(limitBox.max.y)},
				{"maxZ", std::to_string(limitBox.max.z)},
				{"offset", ToJson(limitBox.offset)},
				{"rotation", ToJson(limitBox.rotation)},
				{"lookAt", ToJson(lookAt)},
				{"files", ToJson(files)},
				{"categories", ToJson(categories)}
			});
			return EXECUTE_QUERY(Parser::CreateLimitingBoxAnnotationParser,
					     GraphQL::Mutation::kCreateLimitBoxAnnotation,
					     variables);
		}

		std::unique_ptr<Node> UpdateLimitBoxAnnotation(const Base::Uuid &annotationId, const std::string &title,
							       const std::string &description,
							       std::span<const LinkData> links,
							       const LimitBoxData &limitBox,
							       const AnnotationLookAtData &lookAt,
							       std::span<const AnnotationFile> files,
							       std::span<const AnnotationCategory> categories)
		{
			const std::string variables = BuildVariables({
				{"annotationId", ToJson(annotationId)},
				{"title", ToJson(title)},
				{"description", ToJson(description)},
				{"links", ToJson(links)},
				{"minX", std::to_string(limitBox.min.x)},
				{"minY", std::to_string(limitBox.min.y)},
				{"minZ", std::to_string(limitBox.min.z)},
				{"maxX", std::to_string(limitBox.max.x)},
				{"maxY", std::to_string(limitBox.max.y)},
				{"maxZ", std::to_string(limitBox.max.z)},
				{"offset", ToJson(limitBox.offset)},
				{"rotation", ToJson(limitBox.rotation)},
				{"lookAt", ToJson(lookAt)},
				{"files", ToJson(files)},
				{"categories", ToJson(categories)}
			});
			return EXECUTE_QUERY(Parser::CreateLimitingBoxAnnotationParser,
					     GraphQL::Mutation::kUpdateLimitBoxAnnotation,
					     variables);
		}

		// Annotation Categories and Labels
		std::unique_ptr<Node> CreateAnnotationCategory(const Base::Uuid &projectId,
							       const std::string &name,
							       int priority,
							       std::span<const CategoryValue> values)
		{
			const std::string variables = BuildVariables({
				{"projectId", ToJson(projectId)},
				{"name", ToJson(name)},
				{"priority", std::to_string(priority)},
				{"values", ToJson(values)}
			});
			return EXECUTE_QUERY(Parser::CreateAnnotationCategoryParser,
					     GraphQL::Mutation::kCreateAnnotationCategory,
					     variables);
		}

		std::unique_ptr<Node> CreateAnnotationLabel(const Base::Uuid &projectId,
							    const std::string &name,
							    int priority)
		{
			const std::string variables = BuildVariables({
				{"projectId", ToJson(projectId)},
				{"name", ToJson(name)},
				{"priority", std::to_string(priority)}
			});
			return EXECUTE_QUERY(Parser::CreateAnnotationLabelParser,
					     GraphQL::Mutation::kCreateAnnotationLabel,
					     variables);
		}

		std::unique_ptr<Node> UpdateAnnotationCategory(const Base::Uuid &categoryId,
							       const std::string &name,
							       int priority,
							       std::span<const CategoryValue> values)
		{
			const std::string variables = BuildVariables({
				{"id", ToJson(categoryId)},
				{"name", ToJson(name)},
				{"priority", std::to_string(priority)},
				{"values", ToJson(values)}
			});
			return EXECUTE_QUERY(Parser::CreateAnnotationCategoryParser,
					     GraphQL::Mutation::kUpdateAnnotationCategory,
					     variables);
		}

		std::unique_ptr<Node> UpdateAnnotationLabel(const Base::Uuid &labelId,
							    const std::string &name,
							    int priority)
		{
			const std::string variables = BuildVariables({
				{"id", ToJson(labelId)},
				{"name", ToJson(name)},
				{"priority", std::to_string(priority)}
			});
			return EXECUTE_QUERY(Parser::CreateAnnotationLabelParser,
					     GraphQL::Mutation::kUpdateAnnotationLabel,
					     variables);
		}

		std::unique_ptr<Node> DeleteAnnotationCategory(const Base::Uuid &categoryId)
		{
			const std::string variables = BuildVariables({
				{"categoryId", ToJson(categoryId)}
			});
			return EXECUTE_QUERY(Parser::DeleteWithIdAsResultParser,
					     GraphQL::Mutation::kDeleteAnnotationCategory,
					     variables);
		}

		std::unique_ptr<Node> DeleteAnnotation(const Base::Uuid &annotationId)
		{
			const std::string variables = BuildVariables({
				{"annotationId", ToJson(annotationId)}
			});
			return EXECUTE_QUERY(Parser::DeleteMutationParser,
					     GraphQL::Mutation::kDeleteAnnotation,
					     variables);
		}

		std::unique_ptr<Node> GetAnnotationCategories(const Base::Uuid &projectId) const
		{
			const std::string variables = BuildVariables({
				{"projectId", ToJson(projectId)}
			});
			return EXECUTE_QUERY(Parser::AnnotationCategoriesQueryParser,
					     GraphQL::Query::kGetAnnotationCategories,
					     variables);
		}

		std::unique_ptr<Node> CreatePlaceholderAsset(const Base::Uuid &folderId, const std::string &name)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &sessionManager = framework.GetSessionManager();
			auto &configurationManager = framework.GetConfigurationManager();
			if (auto session = sessionManager.GetSession())
			{
				const std::filesystem::path emptyFile = std::filesystem::temp_directory_path() / name;
				{
					std::ofstream ofs(emptyFile, std::ios::trunc);
				}
				CSL::CloudFolder folder;
				HxDR::AssetParameters assetParameters;
				HxDR::HxDRUploadParameters uploadParameters;
				folder.SetId(folderId.ToString());
				folder.SetProjectId(configurationManager.GetCurrentProjectId().ToString());
				if (session->GetData(folder) != CSL::RetrieveStatus::RetrieveStatus_Successful)
				{
					Base::Logger::Log(Base::LogLevel::Warning, "[GraphQLManager] CreateAsset: Can't get folder data for: {}", folderId.ToString());
					return nullptr;
				}
				assetParameters.SetAssetType(HxDR::AssetTypes::CYCLONE_F360_UPLOAD);
				assetParameters.SetDescription("Placeholder for point cloud data");
				assetParameters.SetAssetPath(emptyFile);
				uploadParameters.SetPathFolder(folder);
				uploadParameters.AddFile(assetParameters);
				uploadParameters.EnableSyncMode(true);
				CSL::FileUploadStatus result = session->Upload(uploadParameters, nullptr);

				if (result == CSL::FileUploadStatus::FileUploadStatus_UploadCompleted ||
				    result == CSL::FileUploadStatus::FileUploadStatus_DuplicateFile)
				{
					if (session->GetData(folder) == CSL::RetrieveStatus::RetrieveStatus_Successful)
					{
						for (const auto &cloudFile : folder.GetFiles())
						{
							if (cloudFile->GetName() == emptyFile.filename().string())
							{
								auto node = Node::Create();
								node->SetId(cloudFile->GetId());
								node->SetType(Model::NodeType::Asset);
								return node;
							}
						}
					}
					else
					{
						Base::Logger::Log(Base::LogLevel::Warning, "[GraphQLManager] CreateAsset: Can't get folder data for: {}", folderId.ToString());
						return nullptr;
					}
				}
			}
			return nullptr;
		}
		std::unique_ptr<Node> DeleteAsset(const Base::Uuid &groupedAssetId)
		{
			const std::string variables = BuildVariables({
				{"groupedAssetId", ToJson(groupedAssetId)}
			});
			return EXECUTE_QUERY(Parser::DeleteMutationParser,
					     GraphQL::Mutation::kDeleteAssetMutation,
					     variables);
		}

		std::unique_ptr<Node> CreateArtifact(const Base::Uuid &groupedAssetId)
		{
			const std::string variables = BuildVariables({
				{"groupedAssetId", ToJson(groupedAssetId)}
			});
			return EXECUTE_QUERY(Parser::CreateMutationParser,
					     GraphQL::Mutation::kCreateDummyArtifactMutation,
					     variables);
		}

		std::unique_ptr<Node> PatchArtifact(const Base::Uuid &artifactId, const Base::Uuid &groupedAssetId, const std::string &name)
		{
			const std::string variables = BuildVariables({
				{"groupedAssetId", ToJson(groupedAssetId)},
				{"artifactId", ToJson(artifactId)},
				{"filename", ToJson(name)}
			});
			return EXECUTE_QUERY(Parser::GenericParser,
					     GraphQL::Mutation::kPatchArtifactMutation,
					     variables);
			/*if (!result)
			{
				return false;
			}
			if (result->GetType() != Model::NodeType::Error)
			{
				const auto &errorNode = static_cast<Model::ErrorNode &>(*result.get());
				Base::Logger::Log(Base::LogLevel::Warning, "[GraphQLManager] PatchArtifact ended with error: {}", errorNode.GetMessage());
				return false;
			}

			return true;*/
		}

		std::unique_ptr<Node> CompleteUpload(const Base::Uuid &artifactId, const Base::Uuid &groupedAssetId, const std::string &name)
		{
			const std::string variables = BuildVariables({
				{"artifactId", ToJson(artifactId)},
				{"groupedAssetId", ToJson(groupedAssetId)},
				{"filename", ToJson(name)}
			});
			return EXECUTE_QUERY(Parser::GenericParser,
					     GraphQL::Mutation::kCompleteUpload,
					     variables);
		}

		std::shared_ptr<CSL::CloudFolder> FindFolderById(const CSL::CloudFolder &location, const Base::Uuid &folderId)
		{
			const auto &children = location.GetFolders();
			auto it = std::find_if(children.begin(), children.end(),
				[&folderId](const std::shared_ptr<CSL::CloudFolder> &child)
				{
					return folderId == Base::Uuid(child->GetId());
				});
			if (it == children.cend())
			{
				return nullptr;
			}

			return *it;
		}

		std::shared_ptr<CSL::CloudFolder> FindFolderByName(const CSL::CloudFolder &location, const std::string &name)
		{
			const auto &children = location.GetFolders();
			auto it = std::find_if(children.begin(), children.end(),
					[&name](const std::shared_ptr<CSL::CloudFolder> &child)
					{
						return name == child->GetName();
					});
			if (it == children.cend())
			{
				return nullptr;
			}

			return *it;
		}

		bool GetFolder(CSL::CloudFolder &outputFolder, const Base::Uuid &folderId) const
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &sessionManager = framework.GetSessionManager();
			auto &configurationManager = framework.GetConfigurationManager();
			outputFolder.SetId(folderId);
			outputFolder.SetProjectId(configurationManager.GetCurrentProjectId());

			if (auto session = sessionManager.GetSession())
			{
				if (session->GetData(outputFolder) == CSL::RetrieveStatus::RetrieveStatus_Successful)
				{
					return true;
				}
			}
			return false;
		}

		std::unique_ptr<Node> CreateFolder(const CSL::CloudFolder &parentFolder, const std::string &name)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &sessionManager = framework.GetSessionManager();
			std::shared_ptr<CSL::CloudFolder> folder;
			if (auto session = sessionManager.GetSession())
			{
				//session->GetData(parentFolder);
				folder = FindFolderByName(parentFolder, name);
				if (!folder)
				{
					folder = std::make_shared<CSL::CloudFolder>();
					if (session->CreateFolder(name, parentFolder, *folder) != CSL::FileUploadStatus::FileUploadStatus_UploadCompleted)
					{
						return nullptr;
					}
				}
			}
			if (!folder->GetId().empty())
			{
				auto node = Node::Create();
				node->SetId(folder->GetId());
				node->SetType(Model::NodeType::Folder);
				return node;
			}

			return nullptr;
		}

		std::unique_ptr<HxDR::File> FindFile(const Base::Uuid &folderId, const std::string &name)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &sessionManager = framework.GetSessionManager();
			auto &configurationManager = framework.GetConfigurationManager();
			HxDR::HxDRCloudFolder folder;
			folder.SetId(folderId);
			folder.SetProjectId(configurationManager.GetCurrentProjectId());

			if (auto session = sessionManager.GetSession())
			{
				if (session->GetData(folder, true) == CSL::RetrieveStatus::RetrieveStatus_Successful)
				{
					for (const auto &hxdrFile : folder.GetHxDRFiles())
					{
						const auto &hxdrFiles = hxdrFile->GetFiles();
						if (hxdrFiles.has_value())
						{
							for (const auto &innerFile : hxdrFiles.value())
							{
								if (innerFile.GetFileName() == name)
								{
									return std::make_unique<HxDR::File>(innerFile);
								}
							}
						}
					}
				}
			}
			return nullptr;
		}

		bool DeleteFolder(const Base::Uuid &folderId)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &sessionManager = framework.GetSessionManager();
			auto &configurationManager = framework.GetConfigurationManager();
			CSL::CloudFolder folder;
			folder.SetId(folderId);
			folder.SetProjectId(configurationManager.GetCurrentProjectId());
			if (auto session = sessionManager.GetSession())
			{
				if (session->Delete({folder}, true) == CSL::RetrieveStatus::RetrieveStatus_Successful)
				{
					return true;
				}
			}
			return false;
		}

		DownloadDelegate::Ptr Download(IDownloadStrategy::Ptr downloadStrategy,
					       const Base::Uuid &folderId,
					       const Base::Uuid &groupedAssetId,
					       std::span<const Base::Uuid> subfileIds,
					       const std::filesystem::path &destinationDirectory)
		{
			auto delegate = DownloadDelegate::Create(downloadStrategy, folderId, groupedAssetId, subfileIds, destinationDirectory);
			return delegate;
		}

		UploadDelegate::Ptr Upload(IUploadStrategy::Ptr uploadStrategy,
					   const Base::Uuid &assetFolderId,
					   const std::vector<std::filesystem::path> &files,
					   const Base::Uuid &assetId = Base::Uuid::Null())
		{
			auto delegate = UploadDelegate::Create(uploadStrategy, assetFolderId, files, assetId);
			return delegate;
		}

		std::unique_ptr<Node> CreateCustomMetadata(const Base::Uuid &parentId,
							   Model::NodeType type,
							   const std::string &content)
		{
			const std::string variables = BuildVariables({
				{"parentId", ToJson(parentId)},
				{"document", content},
				{"parentType", ToJson(NodeTypeToDocumentType(type))}
			});
			return EXECUTE_QUERY(Parser::CreateCustomMetadataParser,
					     GraphQL::Mutation::kCreateCustomDocumentMutation,
					     variables);
		}
		std::unique_ptr<Node> UpdateCustomMetadata(const Base::Uuid &customDocumentId,
							   int version,
							   const std::string &content)
		{
			const std::string variables = BuildVariables({
				{"id", ToJson(customDocumentId)},
				{"version", std::to_string(version) },
				{"document", content}
			});
			Base::Logger::Log(Base::LogLevel::Debug, "[GraphQLManager] UpdateCustomMetadata: Updating custom metadata with ID: {}, version: {}", customDocumentId.ToString(), version);
			return EXECUTE_QUERY(Parser::UpdateCustomMetadataParser,
					     GraphQL::Mutation::kUpdateCustomDocumentMutation,
					     variables);
		}
		std::unique_ptr<Node> DeleteCustomMetadata(const Base::Uuid &customDocumentId)
		{
			const std::string variables = BuildVariables({
				{"customDocumentId", ToJson(customDocumentId)}
			});
			return EXECUTE_QUERY(Parser::DeleteWithIdAsResultParser,
					     GraphQL::Mutation::kDeleteCustomDocumentMutation,
					     variables);
		}

		std::unique_ptr<Node> CreateThumbnail(const Base::Uuid &ownerId,
						      Model::NodeType ownerType,
						      std::filesystem::path &thumbnailPath)
		{
			Model::Node::Ptr node;
			switch (ownerType)
			{
				case Model::NodeType::Project:
				{
					const std::string variables = BuildVariables({
						{"projectId", ToJson(ownerId)}
					});
					node = EXECUTE_QUERY(Parser::UploadThumbnailParser,
							     GraphQL::Mutation::kUploadThumbnailToProjectMutation,
							     variables);
				}
				break;
				case Model::NodeType::LabelAnnotation:
				case Model::NodeType::LimitingBoxAnnotation:
				case Model::NodeType::MeasurementAnnotation:
				{
					const std::string variables = BuildVariables({
						{"annotationId", ToJson(ownerId)}
					});
					node = EXECUTE_QUERY(Parser::UploadThumbnailParser,
							     GraphQL::Mutation::kUploadThumbnailToAnnotationMutation,
							     variables);
				}
				break;
				default:
				{
					const std::string variables = BuildVariables({
						{"entityId", ToJson(ownerId)},
						{"entityType", ToJson(NodeTypeToDocumentType(ownerType))}
					});
					node = EXECUTE_QUERY(Parser::CreateThumbnailParser,
							     GraphQL::Mutation::kCreateThumbnailMutation,
							     variables);
				}
				break;
			}

			if (!node || node->GetType() != Model::NodeType::Thumbnail)
			{
				return node;
			}
			auto thumbnailNode = static_cast<Model::ThumbnailNode *>(node.get());
			auto url = thumbnailNode->GetUploadUrl();
			if (url.empty())
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[GraphQLManager] CreateThumbnail: Upload URL is empty");
				return nullptr;
			}
			auto &sm = SynchronizationFramework::GetInstance().GetSessionManager();
			if (auto hxdrSession = std::dynamic_pointer_cast<CSL::IHxDRSession>(sm.GetSession()))
			{
				std::string message;
				auto result = hxdrSession->CustomUpload(url, thumbnailPath.string(), message);
				if (result == CSL::FileUploadStatus::FileUploadStatus_UploadCompleted)
				{
					return node;
				}
				else
				{
					Base::Logger::Log(Base::LogLevel::Warning, "[GraphQLManager] CreateThumbnail: Upload failed: {}", message);
				}
			}
			return nullptr;
		}

		std::unique_ptr<Node> UploadThumbnailToAnnotation(const Base::Uuid &annotationId,
								  std::filesystem::path &thumbnailPath)
		{
			const std::string variables = BuildVariables({
				{"annotationId", ToJson(annotationId)}
			});
			auto node = EXECUTE_QUERY(Parser::UploadThumbnailParser,
						  GraphQL::Mutation::kUploadThumbnailToAnnotationMutation,
						  variables);
			auto thumbnailNode = static_cast<Model::ThumbnailNode *>(node.get());
			auto url = thumbnailNode->GetUploadUrl();
			if (url.empty())
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[GraphQLManager] UploadThumbnailToAnnotation: Upload URL is empty");
				return nullptr;
			}
			auto &sm = SynchronizationFramework::GetInstance().GetSessionManager();
			if (auto hxdrSession = std::dynamic_pointer_cast<CSL::IHxDRSession>(sm.GetSession()))
			{
				std::string message;
				auto result = hxdrSession->CustomUpload(url, thumbnailPath.string(), message);
				if (result == CSL::FileUploadStatus::FileUploadStatus_UploadCompleted)
				{
					return node;
				}
				else
				{
					Base::Logger::Log(Base::LogLevel::Warning, "[GraphQLManager] UploadThumbnailToAnnotation: Upload failed: {}", message);
				}
			}
			return nullptr;
		}

		std::unique_ptr<Node> DeleteThumbnail(const Base::Uuid &thumbnailId)
		{
			const std::string variables = BuildVariables({
				{"thumbnailId", ToJson(thumbnailId)}
			});
			return EXECUTE_QUERY(Parser::DeleteMutationParser,
					     GraphQL::Mutation::kDeleteThumbnailMutation,
					     variables);
		}

		bool DownloadThumbnail(const std::filesystem::path &outputPath, const std::string &thumbnailPath)
		{
			auto &sm = SynchronizationFramework::GetInstance().GetSessionManager();
			if (auto hxdrSession = std::dynamic_pointer_cast<CSL::IHxDRSession>(sm.GetSession()))
			{
				std::string message;
				std::string name = outputPath.filename().string();
				if (CSL::FileDownloadStatus::FileDownloadStatus_DownloadCompleted == hxdrSession->DownloadThumbnail(outputPath, thumbnailPath, name, message, nullptr))
				{
					return true;
				}

				else
				{
					Base::Logger::Log(Base::LogLevel::Warning, "[GraphQLManager] DownloadThumbnail failed: {}", message);
				}
			}
			return false;
		}

		std::optional<ProjectInfo> FetchProjectWithScenes(const std::string &projectId) const
		{
			auto projectNode = GetScenesForProject(Base::Uuid(projectId));
			if (!projectNode || projectNode->GetType() != Model::NodeType::Project)
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[GraphQLManager][FetchProjectWithScenes] project node missing in response");

				return std::nullopt;
			}
			ProjectInfo projectInfo(projectNode->GetId(), projectNode->GetName());
			const auto &scenes = projectNode->GetChildren();
			for (const auto &scene : scenes)
			{
				if (scene->GetType() == Model::NodeType::Scene)
				{
					const auto projectScene = static_cast<Model::ProjectSceneNode*>(scene.get());
					projectInfo.scenes.emplace_back(scene->GetId(), scene->GetName(),
									FromModel(projectScene->GetProjectSceneType()));
				}
				else
				{
					Base::Logger::Log(Base::LogLevel::Warning, "[GraphQLManager][FetchProjectWithScenes] Non-scene node found under project: {}", scene->GetId().ToString());
				}
			}
			return projectInfo;
		}

		Node::Ptr GetScenesForProject(const Base::Uuid &projectId) const
		{
			auto &sm = SynchronizationFramework::GetInstance().GetSessionManager();
			if (auto hxdrSession = std::dynamic_pointer_cast<CSL::IHxDRSession>(sm.GetSession()))
			{
				std::string message;
				const std::string variables = BuildVariables({{"projectId", ToJson(projectId)}});
				return EXECUTE_QUERY(Parser::GetProjectScenesParser,
						     GraphQL::Query::kGetProjectScenesQuery,
						     variables);

			}
			return nullptr;
		}

		std::vector<ProjectInfo> GetProjects() const
		{
			std::vector<ProjectInfo> projects;
			auto &framework = SynchronizationFramework::GetInstance();
			auto &sessionManager = framework.GetSessionManager();
			if (auto session = sessionManager.GetSession())
			{
				CSL::CloudFolder folder;
				session->GetData(folder);

				auto projectFolders = folder.GetFolders();
				for (const auto &project : folder.GetFolders())
				{
					const auto projectId = project->GetProjectId();
					if (auto projectInfo = FetchProjectWithScenes(projectId))
					{
						projects.push_back(projectInfo.value());
					}
				}
				return projects;
				
			}

			return {};
		}

		std::optional<ProjectInfo> GetProject(const Base::Uuid &projectId) const
		{
			auto projectInfo = FetchProjectWithScenes(projectId);
			if (!projectInfo)
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[GraphQLManager][GetProject] project node missing or invalid for scene: {}", projectId.ToString());
				return std::nullopt;
			}
			else
			{
				return projectInfo;
			}
		}
		

		UserInfo GetCurrentUser() const
		{
			static UserInfo result;

			CSL::UserInfo userInfo;
			auto &framework = SynchronizationFramework::GetInstance();
			auto &sessionManager = framework.GetSessionManager();
			if (auto session = sessionManager.GetSession())
			{
				if (session->GetUserInfo(userInfo) == CSL::RetrieveStatus::RetrieveStatus_Successful)
				{
					result.userId = Base::Uuid(userInfo.GetUserId());
					result.userName = userInfo.GetUsername();
					return result;
				}

			}
			throw std::runtime_error("[GraphQLManager] GetCurrentUser: Unable to get user info");
		}

		Base::Uuid CreateCollaborativeProject(const std::string &name)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &sessionManager = framework.GetSessionManager();
			auto &gm = framework.GetGraphQLManager();

			CSL::CloudFolder root;
			CSL::CloudFolder projectFolder;
			root.SetFolderType(CSL::FolderType::FolderType_Root);
			if (auto session = sessionManager.GetSession())
			{
				auto result = session->CreateFolder(name, root, projectFolder);
				if (result != CSL::FileUploadStatus::FileUploadStatus_UploadCompleted)
				{
					return Base::Uuid::Null();
				}

				auto projectId = projectFolder.GetProjectId();
				auto scene = gm.CreateScene(projectId, name);
				if (!scene || scene->GetType() == Model::NodeType::Error)
				{
					return Base::Uuid::Null();
				}

				return scene->GetId();
			}

			return Base::Uuid::Null();
		}

		std::unique_ptr<Node> StartTransaction(const std::string &name, std::span<const Base::Uuid> sceneNodeIds)
		{
			const std::string variables = BuildVariables({
				{"name", ToJson(name)},
				{"sceneNodeIds", ToJson(sceneNodeIds)}
			});
			return EXECUTE_QUERY(Parser::CreateLockParser,
					     GraphQL::Mutation::kStartTransactionMutation,
					     variables);
		}

		std::unique_ptr<Node> EndTransaction(const Base::Uuid &transactionId, bool result)
		{
			const std::string variables = BuildVariables({
				{"commit", ToJson(result)},
				{"sceneLockId", ToJson(transactionId)}
			});
			return EXECUTE_QUERY(Parser::ReleaseLockParser,
					     GraphQL::Mutation::kEndTransactionMutation,
					     variables);
		}

		std::unique_ptr<Node> CommitTransaction(const Base::Uuid &transactionId)
		{
			return EndTransaction(transactionId, true);
		}

		std::unique_ptr<Node> RollbackTransaction(const Base::Uuid &transactionId)
		{
			return EndTransaction(transactionId, false);
		}

		std::unique_ptr<Node> CreateLock(const std::string &name, std::span<const Base::Uuid> sceneNodeIds)
		{
			const std::string variables = BuildVariables({
				{"name", ToJson(name)},
				{"sceneNodeIds", ToJson(sceneNodeIds)}
			});
			return EXECUTE_QUERY(Parser::CreateLockParser,
					     GraphQL::Mutation::kCreateSceneLockMutation,
					     variables);
		}

		std::unique_ptr<Node> ReleaseLock(const Base::Uuid &lockId)
		{
			const std::string variables = BuildVariables({
				{"sceneLockId", ToJson(lockId)}
			});
			return EXECUTE_QUERY(Parser::ReleaseLockParser,
					     GraphQL::Mutation::kReleaseSceneLockMutation,
					     variables);
		}

		std::unique_ptr<Node> AddToSceneLock(const Base::Uuid &lockId, std::span<const Base::Uuid> sceneNodeIds) const
		{
			const std::string variables = BuildVariables({
				{"sceneLockId", ToJson(lockId)},
				{"sceneNodeIds", ToJson(sceneNodeIds)}
			});
			return EXECUTE_QUERY(Parser::CreateLockParser,
					     GraphQL::Mutation::kAddToSceneLockMutation,
					     variables);
		}

		std::unique_ptr<Node> ListLocks(const Base::Uuid &sceneId) const
		{
			const std::string variables = BuildVariables({
				{"sceneId", ToJson(sceneId)}
			});
			return EXECUTE_QUERY(Parser::SceneLocksParser,
					     GraphQL::Query::kSceneLocksQuery,
					     variables);
		}
	private:
	};

	GraphQLManager::GraphQLManager() : m_pImpl(std::make_unique<Impl>())
	{
	}

	GraphQLManager::~GraphQLManager() = default;

	GraphQLManager::Ptr GraphQLManager::Create()
	{
		return Ptr(new GraphQLManager());
	}

	std::unique_ptr<Node> GraphQLManager::GetModificationTree(const Base::Uuid &sceneId) const
	{
		return m_pImpl->GetModificationTree(sceneId);
	}

	std::unique_ptr<Node> GraphQLManager::GetSceneTree(const Base::Uuid &sceneId) const
	{
		return m_pImpl->GetSceneTree(sceneId);
	}

	std::unique_ptr<Node> GraphQLManager::GetSceneDetails(const Base::Uuid &sceneId) const
	{
		return m_pImpl->GetSceneDetails(sceneId);
	}

	std::unique_ptr<Node> GraphQLManager::GetSceneNodeDetails(const Base::Uuid &nodeId) const
	{
		return m_pImpl->GetSceneNodeDetails(nodeId);
	}

	std::unique_ptr<Node> GraphQLManager::GetProjectFromScene(const Base::Uuid &sceneId) const
	{
		return m_pImpl->GetProjectFromScene(sceneId);
	}

	std::unique_ptr<Node> GraphQLManager::CreateScene(const Base::Uuid &projectId,
						const std::string &name)
	{
		return m_pImpl->CreateScene(projectId, name);
	}
	std::unique_ptr<Node> GraphQLManager::CreateSceneGroupNode(const Base::Uuid &parentNodeId,
						   const std::string &name,
						   const SceneNodeTransformation& transformation,
						   bool visible)
	{
		return m_pImpl->CreateSceneGroupNode(parentNodeId, name, transformation, visible);
	}
	std::unique_ptr<Node> GraphQLManager::CreateSceneLeafNode(const Base::Uuid &parentNodeId,
						  const std::string &name,
						  const Base::Uuid &groupedAssetId,
						  const SceneNodeTransformation& transformation,
						  bool visible)
	{
		return m_pImpl->CreateSceneLeafNode(parentNodeId, name, groupedAssetId, transformation, visible);
	}
	std::unique_ptr<Node> GraphQLManager::UpdateSceneNode(const Base::Uuid &sceneId, const std::string &name)
	{
		return m_pImpl->UpdateSceneNode(sceneId, name);
	}
	std::unique_ptr<Node> GraphQLManager::UpdateSceneGroupNode(const Base::Uuid &sceneId,
						   const Base::Uuid &parentNodeId,
						   const std::string &name,
						   const SceneNodeTransformation& transformation,
						   bool visible)
	{
		return m_pImpl->UpdateSceneGroupNode(sceneId, parentNodeId, name, transformation, visible);
	}
	std::unique_ptr<Node> GraphQLManager::UpdateSceneLeafNode(const Base::Uuid &sceneId,
						  const Base::Uuid &parentNodeId,
						  const std::string &name,
						  const Base::Uuid &groupedAssetId,
						  const SceneNodeTransformation& transformation,
						  bool visible,
						  std::span<const Base::Uuid> visibleArtifactIds)
	{
		return m_pImpl->UpdateSceneLeafNode(sceneId, parentNodeId, name, groupedAssetId, transformation, visible, visibleArtifactIds);
	}
	std::unique_ptr<Node> GraphQLManager::DeleteScene(const Base::Uuid &sceneId)
	{
		return m_pImpl->DeleteScene(sceneId);
	}
	std::unique_ptr<Node> GraphQLManager::DeleteSceneNode(const Base::Uuid &nodeId)
	{
		return m_pImpl->DeleteSceneNode(nodeId);
	}
	std::unique_ptr<Node> GraphQLManager::CreateLabelAnnotation(const Base::Uuid &parentId, const std::string &title,
						    const std::string &description,
						    std::span<const LinkData> links,
						    const Helpers::Math::Vector3d &position, const AnnotationLookAtData &data,
						    std::span<const AnnotationFile> files,
						    std::span<const AnnotationCategory> categories)
	{
		return m_pImpl->CreateLabelAnnotation(parentId, title, description, links, position, data, files, categories);
	}
	std::unique_ptr<Node> GraphQLManager::CreateMeasurementAnnotation(const Base::Uuid &parentId, const std::string &title,
							  const std::string &description,
							  std::span<const LinkData> links,
							  const Helpers::Math::Vector3d &points, const AnnotationLookAtData &data,
							  std::span<const AnnotationFile> files,
							  std::span<const AnnotationCategory> categories)
	{
		return m_pImpl->CreateMeasurementAnnotation(parentId, title, description, links, points, data, files, categories);
	}
	std::unique_ptr<Node> GraphQLManager::UpdateLabelAnnotation(const Base::Uuid &annotationId, const std::string &title,
						    const std::string &description,
						    std::span<const LinkData> links,
						    const Helpers::Math::Vector3d &position, const AnnotationLookAtData &data,
						    std::span<const AnnotationFile> files,
						    std::span<const AnnotationCategory> categories)
	{
		return m_pImpl->UpdateLabelAnnotation(annotationId, title, description, links, position, data, files, categories);
	}
	std::unique_ptr<Node> GraphQLManager::UpdateMeasurementAnnotation(const Base::Uuid &annotationId, const std::string &title,
							  const std::string &description,
							  std::span<const LinkData> links,
							  const Helpers::Math::Vector3d &points, const AnnotationLookAtData &data,
							  std::span<const AnnotationFile> files,
							  std::span<const AnnotationCategory> categories)
	{
		return m_pImpl->UpdateMeasurementAnnotation(annotationId, title, description, links, points, data, files, categories);
	}
	std::unique_ptr<Node> GraphQLManager::CreateLimitBoxAnnotation(const Base::Uuid &parentId, const std::string &title,
							       const std::string &description,
							       std::span<const LinkData> links,
							       const LimitBoxData &limitBox,
							       const AnnotationLookAtData &lookAt,
							       std::span<const AnnotationFile> files,
							       std::span<const AnnotationCategory> categories)
	{
		return m_pImpl->CreateLimitBoxAnnotation(parentId, title, description, links, limitBox, lookAt, files, categories);
	}
	std::unique_ptr<Node> GraphQLManager::UpdateLimitBoxAnnotation(const Base::Uuid &annotationId, const std::string &title,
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
	std::unique_ptr<Node> GraphQLManager::CreateAnnotationCategory(const Base::Uuid &projectId,
								       const std::string &name,
								       int priority,
								       std::span<const CategoryValue> values)
	{
		return m_pImpl->CreateAnnotationCategory(projectId, name, priority, values);
	}

	std::unique_ptr<Node> GraphQLManager::CreateAnnotationLabel(const Base::Uuid &projectId,
								    const std::string &name,
								    int priority)
	{
		return m_pImpl->CreateAnnotationLabel(projectId, name, priority);
	}

	std::unique_ptr<Node> GraphQLManager::UpdateAnnotationCategory(const Base::Uuid &categoryId,
								       const std::string &name,
								       int priority,
								       std::span<const CategoryValue> values)
	{
		return m_pImpl->UpdateAnnotationCategory(categoryId, name, priority, values);
	}

	std::unique_ptr<Node> GraphQLManager::UpdateAnnotationLabel(const Base::Uuid &labelId,
								    const std::string &name,
								    int priority)
	{
		return m_pImpl->UpdateAnnotationLabel(labelId, name, priority);
	}

	std::unique_ptr<Node> GraphQLManager::DeleteAnnotationCategory(const Base::Uuid &categoryId)
	{
		return m_pImpl->DeleteAnnotationCategory(categoryId);
	}

	std::unique_ptr<Node> GraphQLManager::DeleteAnnotation(const Base::Uuid &annotationId)
	{
		return m_pImpl->DeleteAnnotation(annotationId);
	}

	std::unique_ptr<Node> GraphQLManager::GetAnnotationCategories(const Base::Uuid &projectId) const
	{
		return m_pImpl->GetAnnotationCategories(projectId);
	}

	std::unique_ptr<Node> GraphQLManager::CreatePlaceholderAsset(const Base::Uuid &folderId, const std::string &name)
	{
		return m_pImpl->CreatePlaceholderAsset(folderId, name);
	}

	std::unique_ptr<Node> GraphQLManager::DeleteAsset(const Base::Uuid &groupedAssetId)
	{
		return m_pImpl->DeleteAsset(groupedAssetId);
	}

	std::unique_ptr<Node> GraphQLManager::CreateArtifact(const Base::Uuid &groupedAssetId)
	{
		return m_pImpl->CreateArtifact(groupedAssetId);
	}

	std::unique_ptr<Node> GraphQLManager::PatchArtifact(const Base::Uuid &artifactId, const Base::Uuid &groupedAssetId, const std::string &name)
	{
		return m_pImpl->PatchArtifact(artifactId, groupedAssetId, name);
	}

	std::unique_ptr<Node> GraphQLManager::CompleteUpload(const Base::Uuid &artifactId, const Base::Uuid &groupedAssetId, const std::string &name)
	{
		return m_pImpl->CompleteUpload(artifactId, groupedAssetId, name);
	}

	bool GraphQLManager::GetFolder(CSL::CloudFolder &outputFolder, const Base::Uuid &folderId) const
	{
		return m_pImpl->GetFolder(outputFolder, folderId);
	}

	std::shared_ptr<HxDR::File> GraphQLManager::FindFile(const Base::Uuid &parentFolderId, const std::string &name) const
	{
		return m_pImpl->FindFile(parentFolderId, name);
	}

	std::unique_ptr<Node> GraphQLManager::CreateFolder(const CSL::CloudFolder &parentFolder, const std::string &name)
	{
		return m_pImpl->CreateFolder(parentFolder, name);
	}

	bool GraphQLManager::DeleteFolder(const Base::Uuid &folderId)
	{
		return m_pImpl->DeleteFolder(folderId);
	}

	DownloadDelegate::Ptr GraphQLManager::Download(IDownloadStrategy::Ptr downloadStrategy,
						       const Base::Uuid &folderId,
						       const Base::Uuid &groupedAssetId,
						       std::span<const Base::Uuid> subfileIds,
						       const std::filesystem::path &destinationDirectory)
	{
		return m_pImpl->Download(downloadStrategy, folderId, groupedAssetId, subfileIds, destinationDirectory);
	}

	UploadDelegate::Ptr GraphQLManager::Upload(IUploadStrategy::Ptr uploadStrategy,
						   const Base::Uuid &assetFolderId,
						   const std::vector<std::filesystem::path> &files,
						   const Base::Uuid &assetId)
	{
		return m_pImpl->Upload(uploadStrategy, assetFolderId, files, assetId);
	}

	std::unique_ptr<Node> GraphQLManager::CreateCustomMetadata(const Base::Uuid &parentId,
								   Model::NodeType type,
								   const std::string &content)
	{
		return m_pImpl->CreateCustomMetadata(parentId, type, content);
	}

	std::unique_ptr<Node> GraphQLManager::UpdateCustomMetadata(const Base::Uuid &customDocumentId,
								   int version,
								   const std::string &content)
	{
		return m_pImpl->UpdateCustomMetadata(customDocumentId, version, content);
	}

	std::unique_ptr<Node> GraphQLManager::DeleteCustomMetadata(const Base::Uuid &customDocumentId)
	{
		return m_pImpl->DeleteCustomMetadata(customDocumentId);
	}
	std::unique_ptr<Node> GraphQLManager::CreateThumbnail(const Base::Uuid &ownerId,
					      Model::NodeType ownerType,
					      std::filesystem::path &thumbnailPath)
	{
		return m_pImpl->CreateThumbnail(ownerId, ownerType, thumbnailPath);
	}

	std::unique_ptr<Node> GraphQLManager::UploadThumbnailToAnnotation(const Base::Uuid &annotationId,
							  std::filesystem::path &thumbnailPath)
	{
		return m_pImpl->UploadThumbnailToAnnotation(annotationId, thumbnailPath);
	}

	std::unique_ptr<Node> GraphQLManager::DeleteThumbnail(const Base::Uuid &thumbnailId)
	{
		return m_pImpl->DeleteThumbnail(thumbnailId);
	}

	bool GraphQLManager::DownloadThumbnail(const std::filesystem::path &outputPath, const std::string &thumbnailPath)
	{
		return m_pImpl->DownloadThumbnail(outputPath, thumbnailPath);
	}

	std::vector<ProjectInfo> GraphQLManager::GetProjects() const
	{
		return m_pImpl->GetProjects();
	}

	std::optional<ProjectInfo> GraphQLManager::GetProject(const Base::Uuid &projectId) const
	{
		return m_pImpl->GetProject(projectId);
	}

	UserInfo GraphQLManager::GetCurrentUser() const
	{
		return m_pImpl->GetCurrentUser();
	}

	Base::Uuid GraphQLManager::CreateCollaborativeProject(const std::string &name)
	{
		return m_pImpl->CreateCollaborativeProject(name);
	}

	std::unique_ptr<Node> GraphQLManager::StartTransaction(const std::string &name, std::span<const Base::Uuid> sceneNodeIds)
	{
		return m_pImpl->StartTransaction(name, sceneNodeIds);
	}

	std::unique_ptr<Node> GraphQLManager::CommitTransaction(const Base::Uuid &transactionId)
	{
		return m_pImpl->CommitTransaction(transactionId);
	}

	std::unique_ptr<Node> GraphQLManager::RollbackTransaction(const Base::Uuid &transactionId)
	{
		return m_pImpl->RollbackTransaction(transactionId);
	}

	std::unique_ptr<Node> GraphQLManager::CreateLock(const std::string &name, std::span<const Base::Uuid> sceneNodeIds)
	{
		return m_pImpl->CreateLock(name, sceneNodeIds);
	}

	std::unique_ptr<Node> GraphQLManager::ReleaseLock(const Base::Uuid &lockId)
	{
		return m_pImpl->ReleaseLock(lockId);
	}

	std::unique_ptr<Node> GraphQLManager::AddToSceneLock(const Base::Uuid &lockId, std::span<const Base::Uuid> sceneNodeIds) const
	{
		return m_pImpl->AddToSceneLock(lockId, sceneNodeIds);
	}

	std::unique_ptr<Node> GraphQLManager::ListLocks(const Base::Uuid &sceneId) const
	{
		return m_pImpl->ListLocks(sceneId);
	}
}
