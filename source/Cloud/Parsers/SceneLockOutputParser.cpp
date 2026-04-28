//------------------------------------------------------------
// Name: SceneLockOutputParser.h
//
// Description: SceneLockOutputParser implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Model/LockNode.h"
#include "Cloud/Model/SceneNodeFactory.h"
#include "Cloud/Parsers/CommonKeys.h"
#include "Cloud/Parsers/SceneLockOutputParser.h"
#include "Cloud/Parsers/SceneNodeCommonParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	namespace
	{
		constexpr auto kOperationScopesKey = "operationScopes";
		constexpr auto kOwnerRestrictionKey = "ownerRestriction";
		constexpr auto kSceneNodesKey = "sceneNodes";
	}
	struct SceneLockOutputParser::Impl
	{
		Impl() = default;

		Model::LockNode::OperationScope ToOperationScope(const std::string &operationScope)
		{
			const std::unordered_map<std::string, Model::LockNode::OperationScope> operationScopeMap = {
				{"TRANSFORMATION", Model::LockNode::OperationScope::Transformation},
				{"ALL", Model::LockNode::OperationScope::All}};
			const auto it = operationScopeMap.find(operationScope);
			if (it != operationScopeMap.cend())
			{
				return it->second;
			}
			// Return all by default
			return Model::LockNode::OperationScope::All;
		}

		Model::LockNode::OwnerRestriction ToOwnerRestriction(const std::string &ownerRestriction)
		{
			const std::unordered_map<std::string, Model::LockNode::OwnerRestriction> ownerRestrictionMap = {
				{"NONE", Model::LockNode::OwnerRestriction::None},
				{"DEFAULT_VERSIONS", Model::LockNode::OwnerRestriction::DefaultVersions},
				{"FULL", Model::LockNode::OwnerRestriction::Full}};
			const auto it = ownerRestrictionMap.find(ownerRestriction);
			if (it != ownerRestrictionMap.cend())
			{
				return it->second;
			}
			// Return none by default
			return Model::LockNode::OwnerRestriction::None;
		}
		Model::Node &Parse(const nlohmann::json &object, Model::Node &node)
		{
			if (object.contains(kErrorsKey))
			{
				const auto &errors = object[kErrorsKey];
				if (errors.contains(kMessageKey))
				{
					throw Model::RequestError(errors[kMessageKey].get<std::string>());
				}
				else
				{
					throw Model::RequestError("Unknown request error");
				}
			}
			std::unique_ptr<Model::LockNode> lockNode = Model::LockNode::Create();
			auto sceneNodeCommonParser = SceneNodeCommonParser::Create();
			sceneNodeCommonParser->Parse(object, *lockNode);


			if (object.contains(kTransactionLockKey))
			{
				lockNode->SetTransactionLock(object[kTransactionLockKey].get<bool>());
			}
			if (object.contains(kOwnerKey))
			{
				const auto &ownerData = object[kOwnerKey];
				if (ownerData.contains(kIdKey))
				{
					lockNode->SetOwnerId(ownerData[kIdKey].get<std::string>());
				}
			}
			if (object.contains(kOperationScopesKey))
			{
				const auto &scopes = object[kOperationScopesKey];
				if (scopes.is_array())
				{
					std::set<Model::LockNode::OperationScope> operationScopes;
					for (const auto &scope : scopes)
					{
						operationScopes.insert(ToOperationScope(scope.get<std::string>()));
					}
					lockNode->SetOperationScopes(operationScopes);
				}
			}
			if (object.contains(kOwnerRestrictionKey))
			{
				lockNode->SetOwnerRestriction(ToOwnerRestriction(object[kOwnerRestrictionKey].get<std::string>()));
			}

			if (object.contains(kSceneNodesKey))
			{
				const auto &sceneNodes = object[kSceneNodesKey];
				if (sceneNodes.is_array())
				{
					for (const auto &sceneNodeData : sceneNodes)
					{
						auto sceneNode = Model::SceneNodeFactory::Create(sceneNodeData[kTypeNameKey]);
						sceneNodeCommonParser->Parse(sceneNodeData, *sceneNode);
						lockNode->AddChild(std::move(sceneNode));
					}
				}
			}
			node.AddChild(std::move(lockNode));
			return node;
		}
	};

	SceneLockOutputParser::SceneLockOutputParser()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	SceneLockOutputParser::~SceneLockOutputParser() = default;

	SceneLockOutputParser::Ptr SceneLockOutputParser::Create()
	{
		return Ptr(new SceneLockOutputParser());
	}

	Model::Node &SceneLockOutputParser::Parse(const nlohmann::json &object, Model::Node &node)
	{
		return m_pImpl->Parse(object, node);
	}
}
