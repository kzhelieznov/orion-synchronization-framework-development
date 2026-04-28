//------------------------------------------------------------
// Name: AnnotationCommonParser.h
//
// Description: AnnotationCommonParser header
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_PARSERS_ANNOTATION_COMMON_PARSER_H__
#define __HEXAGON_ORION_CLOUD_PARSERS_ANNOTATION_COMMON_PARSER_H__

#include "Cloud/Parsers/IInternalParser.h"

#include <memory>

namespace Hexagon::Orion::Cloud::Parser
{

	class AnnotationCommonParser : public IInternalParser
	{
	public:
		using Ptr = std::unique_ptr<AnnotationCommonParser>;

		~AnnotationCommonParser() override;

		static Ptr Create();

		Model::Node &Parse(const nlohmann::json &jsonObject, Model::Node &node) override;

	private:
		AnnotationCommonParser();

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};

} // namespace Hexagon::Orion::Cloud::Parser

#endif // __HEXAGON_ORION_CLOUD_PARSERS_ANNOTATION_COMMON_PARSER_H__
