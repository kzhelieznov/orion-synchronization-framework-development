//------------------------------------------------------------
// Name: AnnotationCategoriesQueryParser.cpp
//
// Description: AnnotationCategoriesQueryParser implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Parsers/AnnotationCategoriesQueryParser.h"
#include "Cloud/Parsers/AnnotationCategoryOutputParser.h"
#include "Cloud/Parsers/AnnotationLabelOutputParser.h"
#include "Cloud/Parsers/CommonKeys.h"

#include "nlohmann/json.hpp"

namespace Hexagon::Orion::Cloud::Parser
{
	using Node = Model::Node;
	using NodeType = Model::NodeType;

	struct AnnotationCategoriesQueryParser::Impl
	{
		Impl() = default;

		Node::Ptr Parse(const std::string &response) try
		{
			using namespace nlohmann;
			const auto jsonData = json::parse(response);

			if (jsonData.contains(kErrorsKey))
			{
				const auto &errors = jsonData[kErrorsKey];
				if (errors.is_array() && !errors.empty() && errors[0].contains(kMessageKey))
				{
					throw Model::RequestError(errors[0][kMessageKey].get<std::string>());
				}
				else if (errors.contains(kMessageKey))
				{
					throw Model::RequestError(errors[kMessageKey].get<std::string>());
				}
				else
				{
					throw Model::RequestError("Unknown request error");
				}
			}

			const auto &responseData = jsonData[kDataKey];
			if (!responseData.contains(kAnnotationCategoriesKey))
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

			const auto &annotationCategories = responseData[kAnnotationCategoriesKey];
			if (annotationCategories.contains(kMessageKey))
			{
				throw Model::RequestError(annotationCategories[kMessageKey].get<std::string>());
			}

			auto rootNode = Node::Create();
			rootNode->SetType(NodeType::AnnotationCategoriesContainer);

			if (!annotationCategories.contains(kCategoriesKey))
			{
				return rootNode;
			}

			const auto &categories = annotationCategories[kCategoriesKey];
			if (!categories.is_array())
			{
				return rootNode;
			}

			auto categoryOutputParser = AnnotationCategoryOutputParser::Create();
			auto labelOutputParser = AnnotationLabelOutputParser::Create();

			for (const auto &category : categories)
			{
				// If the category has "values" array, it's an AnnotationCategoryPredefinedList
				// Otherwise, it's an AnnotationTextCategory (label)
				if (category.contains(kValuesKey) && category[kValuesKey].is_array())
				{
					categoryOutputParser->Parse(category, *rootNode);
				}
				else
				{
					labelOutputParser->Parse(category, *rootNode);
				}
			}

			return rootNode;
		}
		catch (const std::exception &e)
		{
			return Model::ErrorNode::Create(e.what());
		}
	};

	AnnotationCategoriesQueryParser::AnnotationCategoriesQueryParser()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	AnnotationCategoriesQueryParser::~AnnotationCategoriesQueryParser() = default;

	AnnotationCategoriesQueryParser::Ptr AnnotationCategoriesQueryParser::Create()
	{
		return Ptr(new AnnotationCategoriesQueryParser());
	}

	Model::Node::Ptr AnnotationCategoriesQueryParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}
