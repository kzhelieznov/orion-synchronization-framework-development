//------------------------------------------------------------
// Name: AnnotationCommonParser.cpp
//
// Description: AnnotationCommonParser implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Converters.h"
#include "Cloud/Parsers/AnnotationCommonParser.h"
#include "Cloud/Parsers/CustomDocumentsOutputParser.h"
#include "Cloud/Parsers/CommonParsers.h"
#include "Cloud/Parsers/CommonKeys.h"
#include "Cloud/Model/AnnotationNode.h"

#include <stdexcept>

namespace Hexagon::Orion::Cloud::Parser
{
	using Node = Model::Node;

	namespace
	{
		constexpr auto kMediaTypeKey = "mediaType";
		constexpr auto kVisualizablePathKey = "visualizablePath";

		Model::AnnotationFileData ParseFile(const nlohmann::json &jsonObject)
		{
			Model::AnnotationFileData result;
			if (jsonObject.contains(kIdKey))
			{
				result.id = Base::Uuid(jsonObject[kIdKey].get<std::string>());
			}
			if (jsonObject.contains(kOriginalIdKey))
			{
				result.originalId = Base::Uuid(jsonObject[kOriginalIdKey].get<std::string>());
			}
			if (jsonObject.contains(kFileNameKey))
			{
				result.fileName = jsonObject[kFileNameKey].get<std::string>();
			}
			if (jsonObject.contains(kMediaTypeKey) && !jsonObject[kMediaTypeKey].is_null())
			{
				result.mediaType = jsonObject[kMediaTypeKey].get<std::string>();
			}
			if (jsonObject.contains(kPathKey) && !jsonObject[kPathKey].is_null())
			{
				result.path = jsonObject[kPathKey].get<std::string>();
			}
			if (jsonObject.contains(kUploadUrlKey) && !jsonObject[kUploadUrlKey].is_null())
			{
				result.uploadUrl = jsonObject[kUploadUrlKey].get<std::string>();
			}
			if (jsonObject.contains(kVisualizablePathKey) && !jsonObject[kVisualizablePathKey].is_null())
			{
				result.visualizablePath = jsonObject[kVisualizablePathKey].get<std::string>();
			}

			return result;
		}

		Model::AnnotationLinkData ParseLink(const nlohmann::json &jsonObject)
		{
			Model::AnnotationLinkData result;
			if (jsonObject.contains(kLinkKey))
			{
				result.link = jsonObject[kLinkKey].get<std::string>();
			}
			return result;
		}

		Model::AnnotationCategoryData ParseCategory(const nlohmann::json &jsonObject)
		{
			Model::AnnotationCategoryData result;
			if (jsonObject.contains(kCategoryIdKey))
			{
				result.categoryId = Base::Uuid(jsonObject[kCategoryIdKey].get<std::string>());
			}

			if (jsonObject.contains(kCategoryNameKey))
			{
				result.categoryName = jsonObject[kCategoryNameKey].get<std::string>();
			}
			if (jsonObject.contains(kColorKey))
			{
				if (!jsonObject[kColorKey].is_null())
				{
					result.color = jsonObject[kColorKey].get<std::string>();
					result.categoryType = Model::AnnotationCategoryData::CategoryType::PredefinedList;
				}
				else
				{
					result.categoryType = Model::AnnotationCategoryData::CategoryType::Text;
				}

			}
			if (jsonObject.contains(kPriorityKey))
			{
				result.priority = jsonObject[kPriorityKey].get<int>();
			}
			if (jsonObject.contains(kValueKey))
			{
				result.value = jsonObject[kValueKey].get<std::string>();
			}
			return result;
		}

		Model::AnnotationLookAt ParseLookAt(const nlohmann::json &jsonObject)
		{
			if (!jsonObject.contains(kPitchKey) || !jsonObject.contains(kDistanceKey) ||
			    !jsonObject.contains(kRollKey) || !jsonObject.contains(kYawKey) || !jsonObject.contains(kRefKey))
			{
				throw std::runtime_error("[AnnotationCommonParser] ParseLookAt: Missing required field (pitch, distance, roll, yaw, or ref)");
			}

			Model::AnnotationLookAt lookAt;
			lookAt.pitch = jsonObject[kPitchKey].get<double>();
			lookAt.distance = jsonObject[kDistanceKey].get<double>();
			lookAt.roll = jsonObject[kRollKey].get<double>();
			lookAt.yaw = jsonObject[kYawKey].get<double>();
			lookAt.ref = ParseVector3d(jsonObject[kRefKey]);
			return lookAt;
		}
	}

	struct AnnotationCommonParser::Impl
	{
		Impl() = default;

		Node &Parse(const nlohmann::json &annotationData, Node &node)
		{
			auto &annotationNode = static_cast<Model::AnnotationNode &>(node);

			// Parse ID - required field, throw if missing
			if (!annotationData.contains(kIdKey))
			{
				throw std::runtime_error("[AnnotationCommonParser] Missing required 'id' field");
			}
			annotationNode.SetId(annotationData[kIdKey].get<std::string>());
			if (annotationData.contains(kOriginalIdKey))
			{
				annotationNode.SetOriginalId(annotationData[kOriginalIdKey].get<std::string>());
			}

			if (annotationData.contains(kTitleKey))
			{
				annotationNode.SetTitle(annotationData[kTitleKey].get<std::string>());
			}

			if (annotationData.contains(kDescriptionKey))
			{
				annotationNode.SetDescription(annotationData[kDescriptionKey].get<std::string>());
			}

			if (annotationData.contains(kModifiedAtKey))
			{
				annotationNode.SetModificationTime(Base::Converters::ToTimestamp(annotationData[kModifiedAtKey].get<std::string>()));
			}

			if (annotationData.contains(kModifiedByKey) && annotationData[kModifiedByKey].contains(kIdKey))
			{
				annotationNode.SetLastEditorId(annotationData[kModifiedByKey][kIdKey].get<std::string>());
			}

			if (annotationData.contains(kCreatedAtKey))
			{
				annotationNode.SetCreationTime(Base::Converters::ToTimestamp(annotationData[kCreatedAtKey].get<std::string>()));
			}

			if (annotationData.contains(kCreatedByKey) && annotationData[kCreatedByKey].contains(kIdKey))
			{
				annotationNode.SetCreatorId(annotationData[kCreatedByKey][kIdKey].get<std::string>());
			}

			if (annotationData.contains(kCascadeModifiedAtKey))
			{
				annotationNode.SetCascadeModificationTime(Base::Converters::ToTimestamp(annotationData[kCascadeModifiedAtKey].get<std::string>()));
			}

			if (annotationData.contains(kThumbnailPathKey) && !annotationData[kThumbnailPathKey].is_null())
			{
				annotationNode.SetThumbnailPath(annotationData[kThumbnailPathKey].get<std::string>());
			}

			// Parse files
			if (annotationData.contains(kFilesKey) && annotationData[kFilesKey].is_array())
			{
				for (const auto &fileJson : annotationData[kFilesKey])
				{
					if (!fileJson.contains(kIdKey))
					{
						throw std::runtime_error("[AnnotationCommonParser] Missing required 'id' field in file");
					}
					annotationNode.AddFile(ParseFile(fileJson));
				}
			}

			// Parse links
			if (annotationData.contains(kLinksKey) && annotationData[kLinksKey].is_array())
			{
				for (const auto &linkJson : annotationData[kLinksKey])
				{
					annotationNode.AddLink(ParseLink(linkJson));
				}
			}

			// Parse categories
			if (annotationData.contains(kCategoriesKey) && annotationData[kCategoriesKey].is_array())
			{
				for (const auto &categoryJson : annotationData[kCategoriesKey])
				{
					if (!categoryJson.contains(kCategoryIdKey))
					{
						throw std::runtime_error("[AnnotationCommonParser] Missing required 'categoryId' field in category");
					}
					annotationNode.AddCategory(ParseCategory(categoryJson));
				}
			}

			// Parse customDocuments
			if (annotationData.contains(kCustomDocumentsKey))
			{
				auto customDocumentsParser = CustomDocumentsOutputParser::Create();
				customDocumentsParser->Parse(annotationData[kCustomDocumentsKey], annotationNode);
			}

			// Parse data.lookAt - common to all annotation types
			if (annotationData.contains(kDataKey))
			{
				const auto &dataObject = annotationData[kDataKey];
				if (dataObject.contains(kLookAtKey))
				{
					annotationNode.SetLookAt(ParseLookAt(dataObject[kLookAtKey]));
				}
			}

			return node;
		}
	};

	AnnotationCommonParser::AnnotationCommonParser()
	: m_pImpl(std::make_unique<Impl>())
	{
	}

	AnnotationCommonParser::~AnnotationCommonParser() = default;

	AnnotationCommonParser::Ptr AnnotationCommonParser::Create()
	{
		return Ptr(new AnnotationCommonParser());
	}

	Model::Node &AnnotationCommonParser::Parse(const nlohmann::json &jsonObject, Model::Node &node)
	{
		return m_pImpl->Parse(jsonObject, node);
	}
}
