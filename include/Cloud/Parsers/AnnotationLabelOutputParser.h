//------------------------------------------------------------
// Name: AnnotationLabelOutputParser.h
//
// Description: AnnotationLabelOutputParser header
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_PARSER_ANNOTATION_LABEL_OUTPUT_PARSER_H__
#define __HEXAGON_ORION_CLOUD_PARSER_ANNOTATION_LABEL_OUTPUT_PARSER_H__

#include "Cloud/Model/Node.h"
#include "IInternalParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class AnnotationLabelOutputParser : public IInternalParser
	{
	public:
		using Ptr = std::shared_ptr<AnnotationLabelOutputParser>;

		~AnnotationLabelOutputParser() override;

		static Ptr Create();

		Model::Node &Parse(const nlohmann::json &object, Model::Node &node) override;

	private:
		AnnotationLabelOutputParser();
		AnnotationLabelOutputParser(const AnnotationLabelOutputParser &) = delete;
		AnnotationLabelOutputParser &operator=(const AnnotationLabelOutputParser &) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_PARSER_ANNOTATION_LABEL_OUTPUT_PARSER_H__
