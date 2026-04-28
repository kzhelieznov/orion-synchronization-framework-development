//------------------------------------------------------------
// Name: CreateLimitingBoxAnnotationParser.cpp
//
// Description: CreateLimitingBoxAnnotationParser implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/LimitingBoxAnnotationNode.h"
#include "Cloud/Parsers/CreateLimitingBoxAnnotationParser.h"
#include "Cloud/Parsers/AnnotationCreateMutationParser.h"
#include "Cloud/Parsers/LimitingBoxAnnotationOutputParser.h"
#include "Cloud/Parsers/CommonKeys.h"

namespace Hexagon::Orion::Cloud::Parser
{
	using Node = Model::Node;

	struct CreateLimitingBoxAnnotationParser::Impl
	{
		AnnotationCreateMutationParser::Ptr m_responseParser;

		Impl()
			: m_responseParser(AnnotationCreateMutationParser::Create(
				kCreateOrUpdateLimitingBoxAnnotationKey,
				[]() { return Model::LimitingBoxAnnotationNode::Create(); },
				[]() { return LimitingBoxAnnotationOutputParser::Create(); }
			))
		{
		}

		Node::Ptr Parse(const std::string &response)
		{
			return m_responseParser->Parse(response);
		}
	};

	CreateLimitingBoxAnnotationParser::CreateLimitingBoxAnnotationParser()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	CreateLimitingBoxAnnotationParser::~CreateLimitingBoxAnnotationParser() = default;

	CreateLimitingBoxAnnotationParser::Ptr CreateLimitingBoxAnnotationParser::Create()
	{
		return Ptr(new CreateLimitingBoxAnnotationParser());
	}

	Model::Node::Ptr CreateLimitingBoxAnnotationParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}
