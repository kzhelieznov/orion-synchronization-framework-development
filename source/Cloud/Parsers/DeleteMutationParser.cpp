//------------------------------------------------------------
// Name: DeleteMutationParser.cpp
//
// Description: DeleteMutationParser class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Converters.h"
#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Model/ResultNode.h"
#include "Cloud/Parsers/DeleteMutationParser.h"
#include "Cloud/Parsers/CommonKeys.h"
#include <nlohmann/json.hpp>


namespace Hexagon::Orion::Cloud::Parser
{
	namespace
	{
		constexpr auto kDeleteMutationKey = "deleteMutation";
	}
	using Node = Model::Node;
	struct DeleteMutationParser::Impl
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
				const auto &output = responseData[kDeleteMutationKey];
				if (!output.contains(kSuccessKey))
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
				return Model::ResultNode::Create(output[kSuccessKey].get<bool>());
			}
			catch (const std::exception &e)
			{
				return Model::ErrorNode::Create(e.what());
			}
		}
	private:

	};

	DeleteMutationParser::DeleteMutationParser() : m_pImpl(std::make_unique<Impl>())
	{
	}

	DeleteMutationParser::~DeleteMutationParser() = default;

	DeleteMutationParser::Ptr DeleteMutationParser::Create()
	{
		return Ptr(new DeleteMutationParser());
	}

	Node::Ptr DeleteMutationParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}
