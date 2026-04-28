//------------------------------------------------------------
// Name: UpdateCustomMetadataParser.cpp
//
// Description: UpdateCustomMetadataParser class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Converters.h"
#include "Cloud/Model/CustomMetadataNode.h"
#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Parsers/CommonKeys.h"
#include "Cloud/Parsers/UpdateCustomMetadataParser.h"
#include <nlohmann/json.hpp>

#include <cstdio>
#include <ctime>

namespace Hexagon::Orion::Cloud::Parser
{
	namespace
	{
		constexpr auto kUpdateCustomDocumentKey = "updateCustomDocument";
	}
	using Node = Model::Node;
	struct UpdateCustomMetadataParser::Impl
	{
		Impl()
		{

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
				const auto &output = responseData[kUpdateCustomDocumentKey];

				if (!output.contains(kIdKey))
				{
					if (output.contains(kMessageKey))
					{
						throw Model::RequestError(output[kMessageKey].get<std::string>());
					}
					else
					{
						throw Model::RequestError("Unknown request error");
					}
				}

				auto node = Model::CustomMetadataNode::Create();
				node->SetId(output[kIdKey].get<std::string>());
				node->SetModificationTime(Base::Converters::ToTimestamp(output[kCreatedAtKey].get<std::string>()));
				node->SetVersion(output[kVersionKey].get<int>());

				return node;
			}
			catch (const std::exception &e)
			{
				return Model::ErrorNode::Create(e.what());
			}
		}
	private:

	};

	UpdateCustomMetadataParser::UpdateCustomMetadataParser() : m_pImpl(std::make_unique<Impl>())
	{
	}

	UpdateCustomMetadataParser::~UpdateCustomMetadataParser() = default;

	UpdateCustomMetadataParser::Ptr UpdateCustomMetadataParser::Create()
	{
		return Ptr(new UpdateCustomMetadataParser());
	}

	Node::Ptr UpdateCustomMetadataParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}

