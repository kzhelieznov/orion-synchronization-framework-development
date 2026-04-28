//------------------------------------------------------------
// Name: LimitingBoxAnnotationOutputParser.h
//
// Description: LimitingBoxAnnotationOutputParser header - parses
//              the LimitingBoxAnnotationOutput from GraphQL response
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_PARSER_LIMITING_BOX_ANNOTATION_OUTPUT_PARSER_H__
#define __HEXAGON_ORION_CLOUD_PARSER_LIMITING_BOX_ANNOTATION_OUTPUT_PARSER_H__

#include "Cloud/Parsers/IInternalParser.h"

#include <memory>

namespace Hexagon::Orion::Cloud::Parser
{
	class LimitingBoxAnnotationOutputParser : public IInternalParser
	{
	public:
		using Ptr = std::shared_ptr<LimitingBoxAnnotationOutputParser>;

		static Ptr Create();

		~LimitingBoxAnnotationOutputParser() override;

		Model::Node &Parse(const nlohmann::json &jsonObject, Model::Node &node) override;

	private:
		LimitingBoxAnnotationOutputParser();

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_PARSER_LIMITING_BOX_ANNOTATION_OUTPUT_PARSER_H__
