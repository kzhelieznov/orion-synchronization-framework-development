//------------------------------------------------------------
// Name: GenericParser.cpp
//
// Description: GenericParser class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Converters.h"
#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Model/ResultNode.h"
#include "Cloud/Parsers/GenericParser.h"
#include "Cloud/Parsers/CommonKeys.h"
#include <nlohmann/json.hpp>


namespace Hexagon::Orion::Cloud::Parser
{
	using Node = Model::Node;
	struct GenericParser::Impl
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

				if (jsonData.contains(kDataKey))
				{
					const auto &responseData = jsonData[kDataKey];
					for (const auto &[key, value] : responseData.items())
					{
						if (responseData[key].contains(kIdKey))
						{
							auto &nodeData = responseData[key];
							auto result = Model::Node::Create();
							result->SetId(nodeData[kIdKey].get<std::string>());
							if (nodeData.contains(kOriginalIdKey))
							{
								result->SetOriginalId(nodeData[kOriginalIdKey].get<std::string>());
							}
							if (nodeData.contains(kDefaultVersionKey))
							{
								result->SetDefault(nodeData[kDefaultVersionKey].get<bool>());
							}
							SetLockData(nodeData, *result);
							return result;
						}
						if (responseData[key].contains(kMessageKey))
						{
							throw Model::RequestError(responseData[key][kMessageKey].get<std::string>());
						}
					}
				}

				return Model::Node::Create();
			}
			catch (const std::exception &e)
			{
				return Model::ErrorNode::Create(e.what());
			}
		}
	private:

	};

	GenericParser::GenericParser() : m_pImpl(std::make_unique<Impl>())
	{
	}

	GenericParser::~GenericParser() = default;

	GenericParser::Ptr GenericParser::Create()
	{
		return Ptr(new GenericParser());
	}

	Node::Ptr GenericParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}
