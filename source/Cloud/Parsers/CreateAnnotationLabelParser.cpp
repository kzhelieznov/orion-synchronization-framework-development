//------------------------------------------------------------
// Name: CreateAnnotationLabelParser.cpp
//
// Description: CreateAnnotationLabelParser implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Parsers/CreateAnnotationLabelParser.h"
#include "Cloud/Parsers/AnnotationLabelOutputParser.h"
#include "Cloud/Parsers/CommonKeys.h"

#include "nlohmann/json.hpp"

namespace Hexagon::Orion::Cloud::Parser
{
	using Node = Model::Node;

	namespace
	{
		constexpr auto kCreateOrUpdateLabelKey = "createOrUpdateLabel";
	}

	struct CreateAnnotationLabelParser::Impl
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
			if (!responseData.contains(kCreateOrUpdateLabelKey))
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

			const auto &labelData = responseData[kCreateOrUpdateLabelKey];
			if (labelData.contains(kMessageKey))
			{
				throw Model::RequestError(labelData[kMessageKey].get<std::string>());
			}

			auto rootNode = Node::Create();
			auto labelOutputParser = AnnotationLabelOutputParser::Create();
			labelOutputParser->Parse(labelData, *rootNode);

			return rootNode;
		}
		catch (const std::exception &e)
		{
			return Model::ErrorNode::Create(e.what());
		}
	};

	CreateAnnotationLabelParser::CreateAnnotationLabelParser()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	CreateAnnotationLabelParser::~CreateAnnotationLabelParser() = default;

	CreateAnnotationLabelParser::Ptr CreateAnnotationLabelParser::Create()
	{
		return Ptr(new CreateAnnotationLabelParser());
	}

	Model::Node::Ptr CreateAnnotationLabelParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}
