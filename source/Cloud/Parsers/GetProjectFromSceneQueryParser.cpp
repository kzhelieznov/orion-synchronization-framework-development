//------------------------------------------------------------
// Name: GetProjectFromSceneQueryParser.cpp
//
// Description: GetProjectFromSceneQueryParser class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Converters.h"
#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Model/SceneNodeFactory.h"
#include "Cloud/Parsers/CommonKeys.h"
#include "Cloud/Parsers/GetProjectFromSceneQueryParser.h"
#include <nlohmann/json.hpp>

namespace Hexagon::Orion::Cloud::Parser
{
	using Node = Model::Node;
	using NodeType = Model::NodeType;

	struct GetProjectFromSceneQueryParser::Impl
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
				const auto &sceneData = responseData[kSceneKey];
				if (sceneData.empty())
				{
					throw Model::RequestError("Scene not found");
				}
				if (sceneData.contains(kMessageKey))
				{
					throw Model::RequestError(sceneData[kMessageKey].get<std::string>());
				}

				auto scene = Model::Node::Create();
				scene->SetId(sceneData[kIdKey].get<std::string>());
				scene->SetType(Model::NodeType::Scene);

				const auto &projectNodeData = sceneData[kProjectKey];
				auto projectNode = Model::Node::Create();
				projectNode->SetId(projectNodeData[kIdKey].get<std::string>());
				projectNode->SetType(Model::NodeType::Project);

				const auto &rootFolderData = projectNodeData[kRootFolderKey];
				auto rootFolderNode = Model::Node::Create();
				rootFolderNode->SetId(rootFolderData[kIdKey].get<std::string>());
				rootFolderNode->SetType(Model::NodeType::Folder);
				projectNode->AddChild(std::move(rootFolderNode));
				scene->AddChild(std::move(projectNode));

				return scene;
			}
			catch (const std::exception &e)
			{
				return Model::ErrorNode::Create(e.what());
			}
		}
	private:

	};

	GetProjectFromSceneQueryParser::GetProjectFromSceneQueryParser() : m_pImpl(std::make_unique<Impl>())
	{
	}

	GetProjectFromSceneQueryParser::~GetProjectFromSceneQueryParser() = default;

	GetProjectFromSceneQueryParser::Ptr GetProjectFromSceneQueryParser::Create()
	{
		return Ptr(new GetProjectFromSceneQueryParser());
	}

	Node::Ptr GetProjectFromSceneQueryParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}

