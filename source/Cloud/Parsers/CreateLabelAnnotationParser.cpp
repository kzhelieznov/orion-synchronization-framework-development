//------------------------------------------------------------
// Name: CreateLabelAnnotationParser.cpp
//
// Description: CreateLabelAnnotationParser implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/LabelAnnotationNode.h"
#include "Cloud/Parsers/CreateLabelAnnotationParser.h"
#include "Cloud/Parsers/AnnotationCreateMutationParser.h"
#include "Cloud/Parsers/LabelAnnotationOutputParser.h"
#include "Cloud/Parsers/CommonKeys.h"

namespace Hexagon::Orion::Cloud::Parser
{
	using Node = Model::Node;

	struct CreateLabelAnnotationParser::Impl
	{
		AnnotationCreateMutationParser::Ptr m_responseParser;

		Impl()
			: m_responseParser(AnnotationCreateMutationParser::Create(
				kCreateOrUpdateLabelAnnotationKey,
				[]() { return Model::LabelAnnotationNode::Create(); },
				[]() { return LabelAnnotationOutputParser::Create(); }
			))
		{
		}

		Node::Ptr Parse(const std::string &response)
		{
			return m_responseParser->Parse(response);
		}
	};

	CreateLabelAnnotationParser::CreateLabelAnnotationParser()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	CreateLabelAnnotationParser::~CreateLabelAnnotationParser() = default;

	CreateLabelAnnotationParser::Ptr CreateLabelAnnotationParser::Create()
	{
		return Ptr(new CreateLabelAnnotationParser());
	}

	Model::Node::Ptr CreateLabelAnnotationParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}
