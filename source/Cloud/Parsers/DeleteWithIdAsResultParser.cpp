//------------------------------------------------------------
// Name: DeleteWithIdAsResultParser.cpp
//
// Description: DeleteWithIdAsResultParser class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Converters.h"
#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Model/ResultNode.h"
#include "Cloud/Parsers/DeleteWithIdAsResultParser.h"
#include "Cloud/Parsers/CommonKeys.h"
#include <nlohmann/json.hpp>


namespace Hexagon::Orion::Cloud::Parser
{
	namespace
	{
		constexpr auto kDeleteCustomDocumentKey = "deleteWithIdResult";
	}
	using Node = Model::Node;
	struct DeleteWithIdAsResultParser::Impl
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
				const auto &output = responseData[kDeleteCustomDocumentKey];
				if (output.contains(kIdKey))
				{
					return Model::ResultNode::Create(!Base::Uuid(output[kIdKey].get<std::string>()).IsNull());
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
				return Model::ResultNode::Create(output[kIdKey].get<bool>());
			}
			catch (const std::exception &e)
			{
				return Model::ErrorNode::Create(e.what());
			}
		}
	private:

	};

	DeleteWithIdAsResultParser::DeleteWithIdAsResultParser() : m_pImpl(std::make_unique<Impl>())
	{
	}

	DeleteWithIdAsResultParser::~DeleteWithIdAsResultParser() = default;

	DeleteWithIdAsResultParser::Ptr DeleteWithIdAsResultParser::Create()
	{
		return Ptr(new DeleteWithIdAsResultParser());
	}

	Node::Ptr DeleteWithIdAsResultParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}
