//------------------------------------------------------------
// Name: CreateMeasurementAnnotationParser.cpp
//
// Description: CreateMeasurementAnnotationParser implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/MeasurementAnnotationNode.h"
#include "Cloud/Parsers/CreateMeasurementAnnotationParser.h"
#include "Cloud/Parsers/AnnotationCreateMutationParser.h"
#include "Cloud/Parsers/MeasurementAnnotationOutputParser.h"
#include "Cloud/Parsers/CommonKeys.h"

namespace Hexagon::Orion::Cloud::Parser
{
	using Node = Model::Node;

	struct CreateMeasurementAnnotationParser::Impl
	{
		AnnotationCreateMutationParser::Ptr m_responseParser;

		Impl()
			: m_responseParser(AnnotationCreateMutationParser::Create(
				kCreateOrUpdateMeasurementAnnotationKey,
				[]() { return Model::MeasurementAnnotationNode::Create(); },
				[]() { return MeasurementAnnotationOutputParser::Create(); }
			))
		{
		}

		Node::Ptr Parse(const std::string &response)
		{
			return m_responseParser->Parse(response);
		}
	};

	CreateMeasurementAnnotationParser::CreateMeasurementAnnotationParser()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	CreateMeasurementAnnotationParser::~CreateMeasurementAnnotationParser() = default;

	CreateMeasurementAnnotationParser::Ptr CreateMeasurementAnnotationParser::Create()
	{
		return Ptr(new CreateMeasurementAnnotationParser());
	}

	Model::Node::Ptr CreateMeasurementAnnotationParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}
