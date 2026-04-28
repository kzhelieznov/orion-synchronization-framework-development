//------------------------------------------------------------
// Name: CreateLockParser.cpp
//
// Description: CreateLockParser implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Model/LockNode.h"
#include "Cloud/Model/SceneNodeFactory.h"
#include "Cloud/Parsers/CommonKeys.h"
#include "Cloud/Parsers/CreateLockParser.h"
#include "Cloud/Parsers/SceneLockOutputParser.h"
#include "Cloud/Parsers/SceneNodeCommonParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	namespace
	{
		const std::string kCreateLockKey = "createLock";
	}
	struct CreateLockParser::Impl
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
			if (!responseData.contains(kCreateLockKey))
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
			const auto &sceneLock = responseData[kCreateLockKey];
			auto rootNode = Model::Node::Create();
			rootNode->SetType(Model::NodeType::LocksContainer);
			auto sceneLockOutputParser = SceneLockOutputParser::Create();
			sceneLockOutputParser->Parse(sceneLock, *rootNode);
			return rootNode;
		}
		catch (const std::exception &e)
		{
			return Model::ErrorNode::Create(e.what());
		}
	};

	CreateLockParser::CreateLockParser()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	CreateLockParser::~CreateLockParser() = default;

	CreateLockParser::Ptr CreateLockParser::Create()
	{
		return Ptr(new CreateLockParser());
	}

	Model::Node::Ptr CreateLockParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}
