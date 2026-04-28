//------------------------------------------------------------
// Name: ReleaseLockParser.cpp
//
// Description: ReleaseLockParser implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Model/ResultNode.h"
#include "Cloud/Parsers/CommonKeys.h"
#include "Cloud/Parsers/ReleaseLockParser.h"
#include "nlohmann/json.hpp"

namespace Hexagon::Orion::Cloud::Parser
{
	namespace
	{
		const std::string kReleaseLockKey = "releaseLock";
	}
	struct ReleaseLockParser::Impl
	{
		Impl() = default;
		Model::Node::Ptr Parse(const std::string &response) try
		{
			using namespace nlohmann;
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
			if (!responseData.contains(kReleaseLockKey))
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
			const auto &sceneLock = responseData[kReleaseLockKey];
			if (!sceneLock.contains(kIdKey))
			{
				if (sceneLock.contains(kMessageKey))
				{
					throw Model::RequestError(sceneLock[kMessageKey].get<std::string>());
				}
				else
				{
					throw Model::RequestError("Unknown request error");
				}
			}
			auto rootNode = Model::ResultNode::Create(true);
			rootNode->SetId(sceneLock[kIdKey].get<std::string>());
			return rootNode;
		}
		catch (const std::exception &e)
		{
			return Model::ErrorNode::Create(e.what());
		}
	};

	ReleaseLockParser::ReleaseLockParser()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	ReleaseLockParser::~ReleaseLockParser() = default;

	ReleaseLockParser::Ptr ReleaseLockParser::Create()
	{
		return Ptr(new ReleaseLockParser());
	}

	Model::Node::Ptr ReleaseLockParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}
