//------------------------------------------------------------
// Name: CreateAnnotationCategoryParser.cpp
//
// Description: CreateAnnotationCategoryParser implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Parsers/CreateAnnotationCategoryParser.h"
#include "Cloud/Parsers/AnnotationCategoryOutputParser.h"
#include "Cloud/Parsers/CommonKeys.h"

#include "nlohmann/json.hpp"

namespace Hexagon::Orion::Cloud::Parser
{
	using Node = Model::Node;

	namespace
	{
		constexpr auto kCreateOrUpdateCategoryKey = "createOrUpdateCategory";
	}

	struct CreateAnnotationCategoryParser::Impl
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
			if (!responseData.contains(kCreateOrUpdateCategoryKey))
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

			const auto &categoryData = responseData[kCreateOrUpdateCategoryKey];
			if (categoryData.contains(kMessageKey))
			{
				throw Model::RequestError(categoryData[kMessageKey].get<std::string>());
			}

			auto rootNode = Node::Create();
			auto categoryOutputParser = AnnotationCategoryOutputParser::Create();
			categoryOutputParser->Parse(categoryData, *rootNode);

			return rootNode;
		}
		catch (const std::exception &e)
		{
			return Model::ErrorNode::Create(e.what());
		}
	};

	CreateAnnotationCategoryParser::CreateAnnotationCategoryParser()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	CreateAnnotationCategoryParser::~CreateAnnotationCategoryParser() = default;

	CreateAnnotationCategoryParser::Ptr CreateAnnotationCategoryParser::Create()
	{
		return Ptr(new CreateAnnotationCategoryParser());
	}

	Model::Node::Ptr CreateAnnotationCategoryParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}
