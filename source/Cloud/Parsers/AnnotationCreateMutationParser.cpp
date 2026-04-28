//------------------------------------------------------------
// Name: AnnotationCreateMutationParser.cpp
//
// Description: AnnotationCreateMutationParser implementation - common
//              parser for annotation mutation responses
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Parsers/AnnotationCreateMutationParser.h"
#include "Cloud/Parsers/CommonKeys.h"

#include "nlohmann/json.hpp"

namespace Hexagon::Orion::Cloud::Parser
{
	using Node = Model::Node;

	struct AnnotationCreateMutationParser::Impl
	{
		std::string m_responseKey;
		NodeFactory m_nodeFactory;
		InternalParserFactory m_parserFactory;

		Impl(const std::string &responseKey, NodeFactory nodeFactory, InternalParserFactory parserFactory)
			: m_responseKey(responseKey)
			, m_nodeFactory(std::move(nodeFactory))
			, m_parserFactory(std::move(parserFactory))
		{
		}

		Node::Ptr Parse(const std::string &response) try
		{
			using namespace nlohmann;
			const auto jsonData = json::parse(response);

			if (jsonData.contains(kErrorsKey))
			{
				const auto &errors = jsonData[kErrorsKey];
				if (errors.is_array() && !errors.empty() && errors[0].contains(kMessageKey))
				{
					throw Model::RequestError(errors[0][kMessageKey].get<std::string>());
				}
				else if (errors.contains(kMessageKey))
				{
					throw Model::RequestError(errors[kMessageKey].get<std::string>());
				}
				else
				{
					throw Model::RequestError("Unknown request error");
				}
			}

			const auto &responseData = jsonData[kDataKey];

			if (!responseData.contains(m_responseKey))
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

			const auto &annotationData = responseData[m_responseKey];
			if (annotationData.contains(kMessageKey))
			{
				throw Model::RequestError(annotationData[kMessageKey].get<std::string>());
			}

			auto rootNode = m_nodeFactory();
			auto outputParser = m_parserFactory();
			outputParser->Parse(annotationData, *rootNode);

			return rootNode;
		}
		catch (const std::exception &e)
		{
			return Model::ErrorNode::Create(e.what());
		}
	};

	AnnotationCreateMutationParser::AnnotationCreateMutationParser(const std::string &responseKey, NodeFactory nodeFactory, InternalParserFactory parserFactory)
		: m_pImpl(std::make_unique<Impl>(responseKey, std::move(nodeFactory), std::move(parserFactory)))
	{
	}

	AnnotationCreateMutationParser::~AnnotationCreateMutationParser() = default;

	AnnotationCreateMutationParser::Ptr AnnotationCreateMutationParser::Create(const std::string &responseKey, NodeFactory nodeFactory, InternalParserFactory parserFactory)
	{
		return Ptr(new AnnotationCreateMutationParser(responseKey, std::move(nodeFactory), std::move(parserFactory)));
	}

	Model::Node::Ptr AnnotationCreateMutationParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}
