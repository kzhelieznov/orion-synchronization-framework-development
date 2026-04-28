//------------------------------------------------------------
// Name: CustomDocumentsOutputParser.cpp
//
// Description: CustomDocumentsOutputParser implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/CustomMetadataNode.h"
#include "Cloud/Parsers/CustomDocumentsOutputParser.h"
#include "Cloud/Parsers/CommonKeys.h"

#include <stdexcept>

namespace Hexagon::Orion::Cloud::Parser
{
	using Node = Model::Node;

	struct CustomDocumentsOutputParser::Impl
	{
		Impl() = default;

		Model::CustomMetadataNode::Ptr ParseSingleDocument(const nlohmann::json &content)
		{
			if (!content.contains(kIdKey))
			{
				throw std::runtime_error("CustomDocumentsOutputParser: Missing required 'id' field in custom document");
			}

			auto customMetadataNode = Model::CustomMetadataNode::Create();
			customMetadataNode->SetId(content[kIdKey].get<std::string>());

			if (content.contains(kOriginalIdKey))
			{
				customMetadataNode->SetOriginalId(content[kOriginalIdKey].get<std::string>());
			}

			if (content.contains(kParentIdKey))
			{
				customMetadataNode->SetParentId(Base::Uuid(content[kParentIdKey].get<std::string>()));
			}

			if (content.contains(kParentTypeKey))
			{
				customMetadataNode->SetParentType(content[kParentTypeKey].get<std::string>());
			}

			if (content.contains(kDocumentKey))
			{
				const auto &document = content[kDocumentKey];
				if (document.is_object())
				{
					auto bson = nlohmann::json::to_bson(document);
					customMetadataNode->SetDocument(bson);
				}
			}

			if (content.contains(kVersionKey))
			{
				customMetadataNode->SetVersion(content[kVersionKey].get<int>());
			}

			return customMetadataNode;
		}

		Node &Parse(const nlohmann::json &jsonObject, Node &node)
		{
			if (!jsonObject.contains(kContentsKey))
			{
				return node;
			}

			const auto &contents = jsonObject[kContentsKey];
			if (!contents.is_array())
			{
				return node;
			}

			for (const auto &content : contents)
			{
				auto customMetadataNode = ParseSingleDocument(content);
				node.AddChild(std::move(customMetadataNode));
			}

			return node;
		}
	};

	CustomDocumentsOutputParser::CustomDocumentsOutputParser()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	CustomDocumentsOutputParser::~CustomDocumentsOutputParser() = default;

	CustomDocumentsOutputParser::Ptr CustomDocumentsOutputParser::Create()
	{
		return Ptr(new CustomDocumentsOutputParser());
	}

	Model::Node &CustomDocumentsOutputParser::Parse(const nlohmann::json &jsonObject, Model::Node &node)
	{
		return m_pImpl->Parse(jsonObject, node);
	}
}
