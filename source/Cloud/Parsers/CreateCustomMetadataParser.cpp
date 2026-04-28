//------------------------------------------------------------
// Name: CreateCustomMetadataParser.cpp
//
// Description: CreateCustomMetadataParser class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Converters.h"
#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Model/CustomMetadataNode.h"
#include "Cloud/Parsers/CreateCustomMetadataParser.h"
#include "Cloud/Parsers/CommonKeys.h"
#include <nlohmann/json.hpp>


namespace Hexagon::Orion::Cloud::Parser
{
	namespace
	{
		constexpr auto kCreateCustomDocumentKey = "createCustomDocument";
	}
	using Node = Model::Node;
	struct CreateCustomMetadataParser::Impl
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
				const auto &output = responseData[kCreateCustomDocumentKey];

				auto node = Model::CustomMetadataNode::Create();
				if (output.contains(kIdKey))
				{
					node->SetId(output[kIdKey].get<std::string>());
				}
				else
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

				if (output.contains(kCreatedAtKey))
				{
					node->SetModificationTime(Base::Converters::ToTimestamp(output[kCreatedAtKey].get<std::string>()));
				}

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

	CreateCustomMetadataParser::CreateCustomMetadataParser() : m_pImpl(std::make_unique<Impl>())
	{
	}

	CreateCustomMetadataParser::~CreateCustomMetadataParser() = default;

	CreateCustomMetadataParser::Ptr CreateCustomMetadataParser::Create()
	{
		return Ptr(new CreateCustomMetadataParser());
	}

	Node::Ptr CreateCustomMetadataParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}
