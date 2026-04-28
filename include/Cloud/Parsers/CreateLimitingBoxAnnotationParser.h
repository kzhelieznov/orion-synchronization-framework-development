//------------------------------------------------------------
// Name: CreateLimitingBoxAnnotationParser.h
//
// Description: CreateLimitingBoxAnnotationParser header
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_PARSER_CREATE_LIMITING_BOX_ANNOTATION_PARSER_H__
#define __HEXAGON_ORION_CLOUD_PARSER_CREATE_LIMITING_BOX_ANNOTATION_PARSER_H__

#include "Cloud/Parsers/IResponseParser.h"

#include <memory>

namespace Hexagon::Orion::Cloud::Parser
{
	class CreateLimitingBoxAnnotationParser : public IResponseParser
	{
	public:
		using Ptr = std::shared_ptr<CreateLimitingBoxAnnotationParser>;

		static Ptr Create();

		~CreateLimitingBoxAnnotationParser() override;

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		CreateLimitingBoxAnnotationParser();

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_PARSER_CREATE_LIMITING_BOX_ANNOTATION_PARSER_H__
