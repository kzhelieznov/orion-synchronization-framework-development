//------------------------------------------------------------
// Name: UpdateMutationParser.cpp
//
// Description: UpdateMutationParser class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Converters.h"
#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Parsers/CommonKeys.h"
#include "Cloud/Parsers/UpdateMutationParser.h"
#include <nlohmann/json.hpp>

#include <cstdio>
#include <ctime>

namespace Hexagon::Orion::Cloud::Parser
{
	namespace
	{
		constexpr auto kUpdateMutationKey = "updateMutation";
	}
	using Node = Model::Node;
	struct UpdateMutationParser::Impl
	{
		Impl()
		{

		}

		inline void SetLockData(const nlohmann::json &object, Node &node)
		{
			if (object.contains(kLockKey))
			{
				const auto &lockData = object[kLockKey];
				if (lockData.is_null())
				{
					return;
				}
				Node::Lock lock;
				if (lockData.contains(kIdKey))
				{
					lock.id = lockData[kIdKey].get<std::string>();
				}
				if (lockData.contains(kNameKey))
				{
					lock.name = lockData[kNameKey].get<std::string>();
				}
				if (lockData.contains(kTransactionLockKey))
				{
					lock.transactionLock = lockData[kTransactionLockKey].get<bool>();
				}
				if (lockData.contains(kOwnerKey))
				{
					const auto &lockOwner = lockData[kOwnerKey];
					if (lockOwner.is_null())
					{
						return;
					}
					if (lockOwner.contains(kIdKey))
					{
						lock.owner = lockOwner[kIdKey].get<std::string>();
					}
				}
				node.SetLock(lock);
			}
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
				const auto &output = responseData[kUpdateMutationKey];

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

				auto node = Node::Create();
				node->SetId(output[kIdKey].get<std::string>());
				node->SetName(output[kNameKey].get<std::string>());
				node->SetModificationTime(Base::Converters::ToTimestamp(output[kModifiedAtKey].get<std::string>()));
				if (output.contains(kCascadeModifiedAtKey))
				{
					node->SetCascadeModificationTime(Base::Converters::ToTimestamp(output[kCascadeModifiedAtKey].get<std::string>()));
				}
				if (output.contains(kOriginalIdKey))
				{
					node->SetOriginalId(output[kOriginalIdKey].get<std::string>());
				}
				if (output.contains(kDefaultVersionKey))
				{
					node->SetDefault(output[kDefaultVersionKey].get<bool>());
				}
				SetLockData(output, *node);
				if (output.contains(kRootNodeKey))
				{
					const auto &rootNodeData = output[kRootNodeKey];
					auto rootNode = Node::Create();
					rootNode->SetId(rootNodeData[kIdKey].get<std::string>());
					if (rootNodeData.contains(kCascadeModifiedAtKey))
					{
						rootNode->SetCascadeModificationTime(Base::Converters::ToTimestamp(rootNodeData[kCascadeModifiedAtKey].get<std::string>()));
					}
					if (rootNodeData.contains(kOriginalIdKey))
					{
						rootNode->SetOriginalId(rootNodeData[kOriginalIdKey].get<std::string>());
					}
					if (rootNodeData.contains(kDefaultVersionKey))
					{
						rootNode->SetDefault(rootNodeData[kDefaultVersionKey].get<bool>());
					}
					node->AddChild(std::move(rootNode));
				}

				return node;
			}
			catch (const std::exception &e)
			{
				return Model::ErrorNode::Create(e.what());
			}
		}
	private:

	};

	UpdateMutationParser::UpdateMutationParser() : m_pImpl(std::make_unique<Impl>())
	{
	}

	UpdateMutationParser::~UpdateMutationParser() = default;

	UpdateMutationParser::Ptr UpdateMutationParser::Create()
	{
		return Ptr(new UpdateMutationParser());
	}

	Node::Ptr UpdateMutationParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}

