//------------------------------------------------------------
// Name: SceneLocksParser.cpp
//
// Description: SceneLocksParser implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Converters.h"
#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Parsers/SceneLocksParser.h"
#include "Cloud/Parsers/SceneLockOutputParser.h"
#include "Cloud/Parsers/CommonKeys.h"

#include "nlohmann/json.hpp"

namespace Hexagon::Orion::Cloud::Parser
{
	using Node = Model::Node;
	using NodeType = Model::NodeType;

	namespace
	{
		const std::string kSceneLocksKey = "sceneLocks";
	}

	struct SceneLocksParser::Impl
	{
		Impl() = default;
		Node::Ptr Parse(const std::string &response) try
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
			if (!responseData.contains(kSceneLocksKey))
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
			auto rootNode = Model::Node::Create();
			rootNode->SetType(NodeType::LocksContainer);
			const auto &sceneLocks = responseData[kSceneLocksKey];
			if (!sceneLocks.contains(kSceneLocksKey))
			{
				return rootNode;
			}
			const auto &innerSceneLocks = sceneLocks[kSceneLocksKey];
			if (innerSceneLocks.is_array())
			{
				auto sceneLockOutputParser = SceneLockOutputParser::Create();
				for (const auto &sceneLock : innerSceneLocks)
				{
					sceneLockOutputParser->Parse(sceneLock, *rootNode);
				}
			}
			return rootNode;
		}
		catch (const std::exception &e)
		{
			return Model::ErrorNode::Create(e.what());
		}
	};

	SceneLocksParser::SceneLocksParser()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	SceneLocksParser::~SceneLocksParser() = default;

	SceneLocksParser::Ptr SceneLocksParser::Create()
	{
		return Ptr(new SceneLocksParser());
	}

	Model::Node::Ptr SceneLocksParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}
