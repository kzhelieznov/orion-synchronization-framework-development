//------------------------------------------------------------
// Name: CreateMeasurementAnnotationParser.h
//
// Description: CreateMeasurementAnnotationParser header
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_PARSER_CREATE_MEASUREMENT_ANNOTATION_PARSER_H__
#define __HEXAGON_ORION_CLOUD_PARSER_CREATE_MEASUREMENT_ANNOTATION_PARSER_H__

#include "Cloud/Parsers/IResponseParser.h"

#include <memory>

namespace Hexagon::Orion::Cloud::Parser
{
	class CreateMeasurementAnnotationParser : public IResponseParser
	{
	public:
		using Ptr = std::shared_ptr<CreateMeasurementAnnotationParser>;

		static Ptr Create();

		~CreateMeasurementAnnotationParser() override;

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		CreateMeasurementAnnotationParser();

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_PARSER_CREATE_MEASUREMENT_ANNOTATION_PARSER_H__
