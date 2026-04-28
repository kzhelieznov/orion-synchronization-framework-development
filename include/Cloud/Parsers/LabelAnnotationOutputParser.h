//------------------------------------------------------------
// Name: LabelAnnotationOutputParser.h
//
// Description: LabelAnnotationOutputParser header
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_PARSER_LABEL_ANNOTATION_OUTPUT_PARSER_H__
#define __HEXAGON_ORION_CLOUD_PARSER_LABEL_ANNOTATION_OUTPUT_PARSER_H__

#include "Cloud/Model/Node.h"
#include "IInternalParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class LabelAnnotationOutputParser : public IInternalParser
	{
	public:
		using Ptr = std::shared_ptr<LabelAnnotationOutputParser>;

		~LabelAnnotationOutputParser() override;

		static Ptr Create();

		Model::Node &Parse(const nlohmann::json &jsonObject, Model::Node &node) override;

	private:
		LabelAnnotationOutputParser();
		LabelAnnotationOutputParser(const LabelAnnotationOutputParser &) = delete;
		LabelAnnotationOutputParser &operator=(const LabelAnnotationOutputParser &) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_PARSER_LABEL_ANNOTATION_OUTPUT_PARSER_H__
